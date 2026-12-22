#include "options.h"
#include "Arduino.h"
#include "WiFi.h"
#include "config.h"
#include "network.h"
#include "player.h"
#include "display.h"
#include "wifimenu.h"
#include "wifiscan.h"
#include "lcdtext.h"

#define CONNECT_TIME     15000
#define MESSAGE_TIME     3000
#define IDLE_TIME        120000     // po tylu ms bezczynności menu się zamyka

enum screen_e : uint8_t { WS_ROOT, WS_PHONE, WS_SCAN, WS_FOUND, WS_HINT, WS_HINT2, WS_PASS, WS_CONNECT, WS_MESSAGE, WS_SAVED, WS_ACTION };
enum root_e   : uint8_t { WR_PHONE, WR_MANUAL, WR_SAVED, WR_BACK };

static volatile bool     active = false;
static volatile screen_e screen = WS_ROOT;
static volatile int16_t  item = 0;             // wskazana pozycja bieżącego ekranu
static uint32_t lastUse = 0, since = 0;
static screen_e nextScreen = WS_ROOT;          // dokąd po skanowaniu albo komunikacie
static bool     restartAfter = false;
static volatile bool trial = false;
static bool     trialEnded = false;
static uint32_t trialStart = 0;
static bool     trialDone = false;             // pokazujemy wynik próby
static bool     fromWeb = false;               // hasło wpisano na stronie, nie gałką
static uint32_t messageTime = MESSAGE_TIME;
static volatile wifiState_e state = WIFI_IDLE;
static bool     disconnected = false;          // próba połączenia zerwała poprzednie: wyjście wymaga restartu
static found_t  found[MAX_FOUND];
static volatile uint8_t foundCount = 0;
static uint8_t  savedItem = 0;
static char     ssid[33], pass[WIFI_PASS_SIZE];
static char     message[2][34];

/* ---------- znaki hasła ---------- */

/* Wszystkie pozycje leżą w jednym zapętlonym rzędzie. Kody poniżej spacji to polecenia i odstępy między grupami. */
#define K_BACK    '\001'
#define K_CONNECT '\002'
#define K_DELETE  '\003'
#define K_GAP     '\004'      // odstęp: widać go, ale nie da się na nim stanąć
static const char keys[] =
  "\001\002\003\004" "abcdefghijklmnopqrstuvwxyz" "\004" "ABCDEFGHIJKLMNOPQRSTUVWXYZ" "\004"
  "0123456789" "\004" "!@#$%&*()-_=+[]{};:'\",.<>/?|^` \\~" "\004";
#define KEY_COUNT   ((int)sizeof(keys) - 1)
#define KEY_CONNECT 1
#define KEY_FIRST   4         // "a"

static const char *keyWord(char key) {
  switch(key){
    case K_BACK:    return "Wróć";
    case K_CONNECT: return "Połącz";
    case K_DELETE:  return "Usuń";
    // tych znaków LCD nie ma albo ich nie widać
    case ' ':       return "spacja";
    case '\\':      return "ukośnik";
    case '~':       return "tylda";
    default:        return NULL;
  }
}

/* ---------- pomocnicze ---------- */

static bool setupMode() { return network.status == SOFT_AP; }

static void show(screen_e s, int16_t i = 0) {
  item = i;
  screen = s;
  since = lastUse = millis();
  display.putRequest(NEWMODE, WIFIMENU);
}

static void redraw() { display.putRequest(NEWMODE, WIFIMENU); }

static void showMessage(const char *top, const char *bottom, screen_e next) {
  strlcpy(message[0], top, sizeof(message[0]));
  strlcpy(message[1], bottom, sizeof(message[1]));
  nextScreen = next;
  messageTime = MESSAGE_TIME;
  show(WS_MESSAGE);
}

static void startScan(screen_e next) {
  nextScreen = next;
  foundCount = 0;
  if(network.beginReconnect) { WiFi.setAutoReconnect(false); WiFi.disconnect(); }
  WiFi.scanDelete();
  WiFi.scanNetworks(true);
  show(WS_SCAN);
}

static int signalOf(const char *name) {
  for(uint8_t i=0; i<foundCount; i++) if(strcmp(found[i].ssid, name)==0) return found[i].rssi;
  return 0;                                    // 0 = poza zasięgiem
}

static int savedIndex(const char *name) {
  for(uint8_t i=0; i<config.ssidsCount; i++) if(strcmp(config.ssids[i].ssid, name)==0) return i;
  return -1;
}

static void closeMenu() {
  if(trial) { trial = false; trialEnded = true; active = false; return; }
  if(disconnected) { ESP.restart(); return; }
  if(setupMode()) { show(WS_ROOT); return; }
  active = false;
  if(network.beginReconnect) { WiFi.setAutoReconnect(true); WiFi.reconnect(); }
  display.putRequest(NEWMODE, network.beginReconnect ? LOST : PLAYER);
}

static void startConnect() {
  if(!setupMode() && !disconnected){
    network.switching = true;                  // to my rozłączamy, nie awaria
    disconnected = true;
    if(player.isRunning()){
      player.lockOutput = true;
      player.sendCommand({PR_STOP, 0});
      player.loop();
    }
  }
  state = WIFI_CONNECTING;
  WiFi.disconnect();
  WiFi.begin(ssid, pass[0] ? pass : NULL);
  show(WS_CONNECT);
}

static void openPassword() {
  if(trial && !trialStart) trialStart = millis();
  show(WS_PASS, KEY_FIRST);
}

static void choosePassword() {
  show(WS_HINT);
}

static uint8_t rootCount() { return 2 + (config.ssidsCount>0) + !setupMode(); }
static root_e rootItem(uint8_t i) {
  if(i < 2) return (root_e)i;
  return i==2 && config.ssidsCount>0 ? WR_SAVED : WR_BACK;
}

static int itemCount() {
  switch(screen){
    case WS_ROOT:   return rootCount();
    case WS_FOUND:  return foundCount + 2;     // + szukaj ponownie, wróć
    case WS_SAVED:  return config.ssidsCount + 1;
    case WS_ACTION: return 3;
    case WS_PASS:   return KEY_COUNT;
    default:        return 1;
  }
}

/* ---------- obsługa gałki ---------- */

void wifiMenuOpen() {
  active = true;
  show(WS_ROOT);
}

void wifiMenuTrial() {
  active = trial = true;
  pass[0] = 0;
  trialStart = 0;
  show(WS_HINT);
}

bool wifiMenuTrialEnded() { const bool ended = trialEnded; trialEnded = false; return ended; }

bool wifiMenuRaw() { return screen == WS_PASS; }

bool wifiMenuActive() { return active; }

bool wifiMenuIdle() { return active && setupMode() && !disconnected && screen==WS_ROOT && millis()-lastUse > 30000; }

bool wifiMenuScanning() { return active && screen==WS_SCAN; }

wifiState_e wifiMenuState() { return state; }
void wifiMenuPending() { state = WIFI_CONNECTING; }

void wifiMenuConnect(const char *name, const char *password) {
  active = true;
  fromWeb = true;
  strlcpy(ssid, name, sizeof(ssid));
  strlcpy(pass, password, sizeof(pass));
  startConnect();
}

void wifiMenuTurn(int delta) {
  lastUse = millis();
  if(screen != WS_CONNECT && screen != WS_MESSAGE) fromWeb = false;
  if(screen == WS_HINT || screen == WS_HINT2) { openPassword(); return; }
  const int count = itemCount();
  if(count < 2) return;
  delta = screen == WS_PASS ? constrain(delta, -6, 6) : (delta > 0 ? 1 : -1);
  int next = ((item + delta) % count + count) % count;
  if(screen == WS_PASS) while(keys[next] == K_GAP) next = (next + (delta > 0 ? 1 : -1) + count) % count;
  item = next;
  redraw();
}

static void cancelPassword() { if(disconnected || trial) closeMenu(); else show(WS_ROOT); }

static void deleteChar() {
  const size_t len = strlen(pass);
  if(len) pass[len-1] = 0;
  redraw();
}

void wifiMenuHold() {
  lastUse = millis();
  switch(screen){
    case WS_PASS:
      switch(config.passwordHold()){
        case 0: item = KEY_CONNECT; redraw(); break;
        case 1: deleteChar(); break;
        case 2: cancelPassword(); break;
      }
      break;
    case WS_CONNECT:
    case WS_MESSAGE: break;
    default: closeMenu(); break;               // tak jak w całym menu: długie naciśnięcie to wyjście
  }
}

static void clickPassword() {
  const size_t len = strlen(pass);
  switch(keys[item]){
    case K_BACK:   cancelPassword(); break;
    case K_DELETE: deleteChar(); break;
    case K_CONNECT:
      if(trial){
        char time[34];
        snprintf(time, sizeof(time), "%u znaków w %u s", (unsigned)len, (unsigned)((millis() - trialStart) / 1000));
        showMessage(pass[0] ? pass : "(puste)", time, WS_PASS);
        messageTime = 8000;
        trialDone = true;
      }
      else if(len < 8) showMessage("Hasło za krótkie", "min. 8 znaków", WS_PASS);
      else startConnect();
      break;
    default:
      if(len + 1 >= sizeof(pass)) return;
      pass[len+1] = 0;
      pass[len] = keys[item];
      redraw();
      break;
  }
}

void wifiMenuClick() {
  lastUse = millis();
  if(screen != WS_CONNECT && screen != WS_MESSAGE) fromWeb = false;
  switch(screen){
    case WS_ROOT:
      switch(rootItem(item)){
        case WR_PHONE:  show(WS_PHONE); break;
        case WR_MANUAL: startScan(WS_FOUND); break;
        case WR_SAVED:  startScan(WS_SAVED); break;
        case WR_BACK:   closeMenu(); break;
      }
      break;
    case WS_PHONE: show(WS_ROOT); break;
    case WS_FOUND: {
      if(item == foundCount)     { startScan(WS_FOUND); break; }
      if(item == foundCount + 1) { show(WS_ROOT); break; }
      strlcpy(ssid, found[item].ssid, sizeof(ssid));
      const int saved = savedIndex(ssid);
      if(saved >= 0) { savedItem = saved; show(WS_ACTION); break; }
      pass[0] = 0;
      if(found[item].open) startConnect(); else choosePassword();
      break;
    }
    case WS_SAVED:
      if(item >= config.ssidsCount) { show(WS_ROOT, 2); break; }
      savedItem = item;
      show(WS_ACTION);
      break;
    case WS_ACTION:
      if(item == 1) { config.removeNetwork(savedItem); showMessage("Sieć usunięta", "", config.ssidsCount ? WS_SAVED : WS_ROOT); break; }
      if(item == 2) { show(WS_SAVED); break; }
      strlcpy(ssid, config.ssids[savedItem].ssid, sizeof(ssid));
      strlcpy(pass, config.ssids[savedItem].password, sizeof(pass));
      if(!setupMode() && !disconnected && WiFi.status()==WL_CONNECTED && WiFi.SSID()==ssid){
        config.putNetworkFirst(ssid, pass);
        showMessage("Ta sieć działa", "będzie pierwsza", WS_ROOT);
      }
      else if(signalOf(ssid)==0) showMessage("Poza zasięgiem", ssid, WS_SAVED);
      else startConnect();
      break;
    case WS_HINT:  show(WS_HINT2); break;
    case WS_HINT2: openPassword(); break;
    case WS_PASS: clickPassword(); break;
    case WS_MESSAGE: if(trialDone) { trialDone = false; closeMenu(); } break;
    default: break;
  }
}

void wifiMenuLoop() {
  if(!active) return;
  const uint32_t now = millis();
  switch(screen){
    case WS_SCAN: {
      const int n = WiFi.scanComplete();
      if(n >= 0) { foundCount = collectNetworks(n, found); show(nextScreen); }
      else if(now - since > 15000 || (n == WIFI_SCAN_FAILED && now - since > 3000)) showMessage("Błąd szukania", "spróbuj ponownie", WS_ROOT);
      break;
    }
    case WS_HINT:  if(now - since > 3000) show(WS_HINT2); break;
    case WS_HINT2: if(now - since > 3000) openPassword(); break;
    case WS_CONNECT:
      if(now - since < 1500) break;            // poprzednie połączenie może się jeszcze kończyć
      if(WiFi.status()==WL_CONNECTED && WiFi.SSID()==ssid){
        config.putNetworkFirst(ssid, pass);
        restartAfter = true;
        showMessage("Połączono", WiFi.localIP().toString().c_str(), WS_ROOT);
        if(fromWeb) messageTime = 10000;         // strona musi zdążyć odebrać wynik
        state = WIFI_DONE;
      }
      else if(now - since > CONNECT_TIME){
        WiFi.disconnect();
        state = WIFI_FAILED;
        const bool secured = pass[0] != 0;
        showMessage("Nie połączono", secured ? "sprawdź hasło" : ssid, secured && !fromWeb ? WS_PASS : WS_ROOT);
      }
      break;
    case WS_MESSAGE:
      if(now - since < messageTime) break;
      if(restartAfter) { ESP.restart(); return; }
      if(trialDone) { trialDone = false; closeMenu(); return; }
      show(nextScreen, nextScreen == WS_PASS ? KEY_FIRST : 0);
      break;
    default:
      if(now - lastUse > IDLE_TIME && !(setupMode() && screen==WS_ROOT)) closeMenu();
      break;
  }
}

/* ---------- tekst na ekran ---------- */

/* Dopisuje pozycję rzędu jako kody LCD (jeden bajt = jedno pole ekranu). */
static uint8_t keyCells(int index, char *out) {
  const char key = keys[(index % KEY_COUNT + KEY_COUNT) % KEY_COUNT];
  const char *word = keyWord(key);
  if(key == K_GAP) { out[0] = ' '; return 1; }
  if(!word)        { out[0] = key; return 1; }
  char name[12];
  const uint8_t n = lcdText(word, name, sizeof(name));
  out[0] = ' ';
  memcpy(out + 1, name, n);
  out[n+1] = ' ';
  return n + 2;
}

/* Rozstaw: 0 "abcd [ e ] fgh", 1 "c d [ e ] f g", 2 "abcde [e] fgh", 3 "abcdef[g]hij" */
static void passwordText(char *top, size_t topSize, char *bottom, size_t bottomSize) {
  const size_t len = strlen(pass);
  snprintf(top, topSize, "%s_", pass + (len > 15 ? len - 15 : 0));
  const uint8_t style = config.passwordSpacing();
  const int at = item;
  char mark[16], name[12] = { keys[at], 0 };
  if(keyWord(keys[at])) lcdText(keyWord(keys[at]), name, sizeof(name));
  snprintf(mark, sizeof(mark), style < 2 ? " [ %s ] " : style == 2 ? " [%s] " : "[%s]", name);
  const int width = strlen(mark), left = width < 16 ? (16 - width) / 2 : 0;
  char row[17];
  memset(row, ' ', 16);
  row[16] = 0;
  memcpy(row + left, mark, width < 16 ? width : 16);
  char cells[12];
  for(int x = left - 1, k = at - 1; x >= 0; k--){                  // sąsiedzi z lewej
    const uint8_t n = keyCells(k, cells);
    for(int c = n - 1; c >= 0 && x >= 0; c--) row[x--] = cells[c];
    if(style == 1) x--;
  }
  for(int x = left + width, k = at + 1; x < 16; k++){              // i z prawej
    const uint8_t n = keyCells(k, cells);
    for(int c = 0; c < n && x < 16; c++) row[x++] = cells[c];
    if(style == 1) x++;
  }
  strlcpy(bottom, row, bottomSize);
}

void wifiMenuText(char *top, size_t topSize, char *bottom, size_t bottomSize) {
  const int i = item;
  top[0] = bottom[0] = 0;
  switch(screen){
    case WS_ROOT: {
      static const char *const names[] = { "> Telefonem", "> Pokrętłem", "> Znane sieci", "> Wróć" };
      strlcpy(top, !setupMode() ? "Połącz z WiFi" : config.ssidsCount ? "Brak sieci WiFi: kręć i kliknij" : "Połącz z WiFi: kręć i kliknij", topSize);
      strlcpy(bottom, names[rootItem(i)], bottomSize);
      break;
    }
    case WS_PHONE:
      if(setupMode()){
        snprintf(top, topSize, "WiFi: %s", AP_SSID);
        snprintf(bottom, bottomSize, "%s%s potem strona %s", sizeof(AP_PASSWORD)>1 ? "hasło: " : "bez hasła", AP_PASSWORD, WiFi.softAPIP().toString().c_str());
      } else {
        strlcpy(top, "Otwórz stronę:", topSize);
        strlcpy(bottom, WiFi.localIP().toString().c_str(), bottomSize);
      }
      break;
    case WS_SCAN: strlcpy(top, "Szukam sieci...", topSize); break;
    case WS_FOUND:
      if(i < foundCount){
        strlcpy(top, found[i].ssid, topSize);
        snprintf(bottom, bottomSize, "zasięg %s%s", signalName(found[i].rssi), savedIndex(found[i].ssid)>=0 ? ", zapisana" : found[i].open ? ", bez hasła" : "");
      } else {
        strlcpy(top, foundCount ? "Lista sieci" : "Brak sieci", topSize);
        strlcpy(bottom, i == foundCount ? "> Szukaj znowu" : "> Wróć", bottomSize);
      }
      break;
    case WS_SAVED:
      if(i < config.ssidsCount){
        const int rssi = signalOf(config.ssids[i].ssid);
        snprintf(top, topSize, "%d. %s", i+1, config.ssids[i].ssid);
        if(rssi) snprintf(bottom, bottomSize, "zasięg %s", signalName(rssi)); else strlcpy(bottom, "poza zasięgiem", bottomSize);
      } else {
        strlcpy(top, "Znane sieci", topSize);
        strlcpy(bottom, "> Wróć", bottomSize);
      }
      break;
    case WS_ACTION: {
      static const char *const names[] = { "> Połącz", "> Usuń sieć", "> Wróć" };
      strlcpy(top, config.ssids[savedItem].ssid, topSize);
      strlcpy(bottom, names[i], bottomSize);
      break;
    }
    case WS_HINT:
      strlcpy(top, "Kręć: szukaj", topSize);
      strlcpy(bottom, "Kliknij: wpisz", bottomSize);
      break;
    case WS_HINT2:
      strlcpy(top, "Na końcu wybierz", topSize);
      strlcpy(bottom, "Połącz", bottomSize);
      break;
    case WS_PASS: passwordText(top, topSize, bottom, bottomSize); break;
    case WS_CONNECT:
      strlcpy(top, "Łączę...", topSize);
      strlcpy(bottom, ssid, bottomSize);
      break;
    case WS_MESSAGE:
      strlcpy(top, message[0], topSize);
      strlcpy(bottom, message[1], bottomSize);
      break;
  }
}
