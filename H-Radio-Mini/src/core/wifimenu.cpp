#include "options.h"
#include "Arduino.h"
#include "WiFi.h"
#include "config.h"
#include "network.h"
#include "player.h"
#include "display.h"
#include "wifimenu.h"

#define MAX_FOUND        15
#define CONNECT_TIME     15000
#define MESSAGE_TIME     3000
#define IDLE_TIME        120000     // po tylu ms bezczynności menu się zamyka

enum screen_e : uint8_t { WS_ROOT, WS_PHONE, WS_SCAN, WS_FOUND, WS_HINT, WS_PASS, WS_CONNECT, WS_MESSAGE, WS_SAVED, WS_ACTION };
enum root_e   : uint8_t { WR_PHONE, WR_MANUAL, WR_SAVED, WR_BACK };

struct found_t { char ssid[33]; int8_t rssi; bool open; };

static volatile bool     active = false;
static volatile screen_e screen = WS_ROOT;
static volatile int16_t  item = 0;             // wskazana pozycja bieżącego ekranu
static uint32_t lastUse = 0, since = 0;
static screen_e nextScreen = WS_ROOT;          // dokąd po skanowaniu albo komunikacie
static bool     restartAfter = false;
static bool     disconnected = false;          // próba połączenia zerwała poprzednie: wyjście wymaga restartu
static found_t  found[MAX_FOUND];
static volatile uint8_t foundCount = 0;
static uint8_t  savedItem = 0;
static char     ssid[33], pass[WIFI_PASS_SIZE];
static char     message[2][34];

/* ---------- znaki hasła ---------- */

static const char *const charsets[] = {
  "abcdefghijklmnopqrstuvwxyz",
  "ABCDEFGHIJKLMNOPQRSTUVWXYZ",
  "0123456789",
  "!@#$%&*()-_=+[]{};:'\",.<>/?|^` \\~"
};
#define CHARSETS 4
static volatile uint8_t charset = 0;
enum special_e { SP_CANCEL, SP_DELETE, SP_DONE, SP_COUNT };   // za ostatnim znakiem; w lewo od pierwszego jest "gotowe"

static int charCount() { return strlen(charsets[charset]); }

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

/* Każda nazwa raz (najsilniejszy nadajnik), od najsilniejszej. */
static void readScan(int count) {
  uint8_t n = 0;
  for(int i=0; i<count; i++){
    const String name = WiFi.SSID(i);
    if(name.length()==0 || name.length()>32) continue;
    const int8_t rssi = WiFi.RSSI(i);
    int at = -1;
    for(uint8_t k=0; k<n; k++) if(strcmp(found[k].ssid, name.c_str())==0) at = k;
    if(at >= 0) { if(rssi <= found[at].rssi) continue; }
    else if(n < MAX_FOUND) at = n++;
    else { at = n-1; if(rssi <= found[at].rssi) continue; }
    strlcpy(found[at].ssid, name.c_str(), sizeof(found[at].ssid));
    found[at].rssi = rssi;
    found[at].open = WiFi.encryptionType(i) == WIFI_AUTH_OPEN;
    while(at > 0 && found[at-1].rssi < found[at].rssi) { const found_t t = found[at]; found[at] = found[at-1]; found[at-1] = t; at--; }
  }
  foundCount = n;
  WiFi.scanDelete();
}

static void closeMenu() {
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
      network.resumeAfterRestart();
      player.lockOutput = true;
      player.sendCommand({PR_STOP, 0});
      player.loop();
    }
  }
  WiFi.disconnect();
  WiFi.begin(ssid, pass[0] ? pass : NULL);
  show(WS_CONNECT);
}

static void choosePassword() {
  charset = 0;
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
    case WS_PASS:   return charCount() + SP_COUNT;
    default:        return 1;
  }
}

/* ---------- obsługa gałki ---------- */

void wifiMenuOpen() {
  active = true;
  show(WS_ROOT);
}

bool wifiMenuActive() { return active; }

bool wifiMenuIdle() { return active && setupMode() && !disconnected && screen==WS_ROOT && millis()-lastUse > 30000; }

void wifiMenuTurn(int delta) {
  lastUse = millis();
  if(screen == WS_HINT) { show(WS_PASS); return; }
  const int count = itemCount();
  if(count < 2) return;
  delta = screen == WS_PASS ? constrain(delta, -3, 3) : (delta > 0 ? 1 : -1);
  item = ((item + delta) % count + count) % count;
  redraw();
}

void wifiMenuHold() {
  lastUse = millis();
  switch(screen){
    case WS_HINT:
    case WS_PASS: {
      const bool letters = charset < 2 && item < charCount();
      charset = (charset + 1) % CHARSETS;
      show(WS_PASS, letters && charset == 1 ? item : 0);     // a -> A zostaje na tej samej literze
      break;
    }
    case WS_CONNECT:
    case WS_MESSAGE: break;
    case WS_ROOT:   closeMenu(); break;
    default:        show(WS_ROOT); break;
  }
}

static void clickPassword() {
  const int n = charCount();
  const size_t len = strlen(pass);
  if(item < n){
    if(len + 1 >= sizeof(pass)) return;
    pass[len+1] = 0;
    pass[len] = charsets[charset][item];
    redraw();
    return;
  }
  switch(item - n){
    case SP_CANCEL: if(disconnected) closeMenu(); else show(WS_ROOT); break;
    case SP_DELETE: if(len) pass[len-1] = 0; redraw(); break;
    case SP_DONE:
      if(len < 8) showMessage("Hasło za krótkie", "min. 8 znaków", WS_PASS);
      else startConnect();
      break;
  }
}

void wifiMenuClick() {
  lastUse = millis();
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
    case WS_HINT: show(WS_PASS); break;
    case WS_PASS: clickPassword(); break;
    default: break;
  }
}

void wifiMenuLoop() {
  if(!active) return;
  const uint32_t now = millis();
  switch(screen){
    case WS_SCAN: {
      const int n = WiFi.scanComplete();
      if(n >= 0) { readScan(n); show(nextScreen); }
      else if(now - since > 15000 || (n == WIFI_SCAN_FAILED && now - since > 3000)) showMessage("Błąd szukania", "spróbuj ponownie", WS_ROOT);
      break;
    }
    case WS_HINT: if(now - since > 2500) show(WS_PASS); break;
    case WS_CONNECT:
      if(now - since < 1500) break;            // poprzednie połączenie może się jeszcze kończyć
      if(WiFi.status()==WL_CONNECTED && WiFi.SSID()==ssid){
        config.putNetworkFirst(ssid, pass);
        restartAfter = true;
        showMessage("Połączono", WiFi.localIP().toString().c_str(), WS_ROOT);
      }
      else if(now - since > CONNECT_TIME){
        WiFi.disconnect();
        const bool secured = pass[0] != 0;
        if(secured) charset = 0;
        showMessage("Nie połączono", secured ? "sprawdź hasło" : ssid, secured ? WS_PASS : WS_ROOT);
      }
      break;
    case WS_MESSAGE:
      if(now - since < MESSAGE_TIME) break;
      if(restartAfter) { ESP.restart(); return; }
      show(nextScreen);
      break;
    default:
      if(now - lastUse > IDLE_TIME && !(setupMode() && screen==WS_ROOT)) closeMenu();
      break;
  }
}

/* ---------- tekst na ekran ---------- */

static void passwordText(char *top, size_t topSize, char *bottom, size_t bottomSize) {
  const size_t len = strlen(pass);
  snprintf(top, topSize, "%s_", pass + (len > 15 ? len - 15 : 0));
  const char *set = charsets[charset];
  const int n = charCount(), i = item;
  if(i >= n){
    static const char *const names[SP_COUNT] = { "[anuluj]", "[usuń znak]", "[GOTOWE]" };
    if(i - n < SP_COUNT) strlcpy(bottom, names[i - n], bottomSize);   // rysuje inne zadanie: zestaw znaków mógł się właśnie zmienić
    return;
  }
  // tych znaków LCD nie ma albo ich nie widać
  if(set[i] == ' ')  { strlcpy(bottom, "[spacja]", bottomSize); return; }
  if(set[i] == '\\') { strlcpy(bottom, "[ukośnik lewy]", bottomSize); return; }
  if(set[i] == '~')  { strlcpy(bottom, "[tylda]", bottomSize); return; }
  char row[17];
  for(int c=0; c<16; c++){
    const int k = c < 6 ? i - 6 + c : i + c - 8;
    row[c] = c==6 ? '[' : c==7 ? set[i] : c==8 ? ']' : (k>=0 && k<n ? set[k] : ' ');
  }
  row[16] = 0;
  strlcpy(bottom, row, bottomSize);
}

void wifiMenuText(char *top, size_t topSize, char *bottom, size_t bottomSize) {
  const int i = item;
  top[0] = bottom[0] = 0;
  switch(screen){
    case WS_ROOT: {
      static const char *const names[] = { "> Użyj telefonu", "> Wpisz ręcznie", "> Zapisane sieci", "> Wróć" };
      strlcpy(top, !setupMode() ? "Sieć WiFi" : config.ssidsCount ? "Brak sieci WiFi" : "Połącz z WiFi", topSize);
      strlcpy(bottom, names[rootItem(i)], bottomSize);
      break;
    }
    case WS_PHONE:
      if(setupMode()){
        snprintf(top, topSize, "WiFi: %s", AP_SSID);
        snprintf(bottom, bottomSize, "%s%s, strona: %s", sizeof(AP_PASSWORD)>1 ? "hasło: " : "bez hasła", AP_PASSWORD, WiFi.softAPIP().toString().c_str());
      } else {
        strlcpy(top, "Otwórz stronę:", topSize);
        strlcpy(bottom, WiFi.localIP().toString().c_str(), bottomSize);
      }
      break;
    case WS_SCAN: strlcpy(top, "Szukam sieci...", topSize); break;
    case WS_FOUND:
      if(i < foundCount){
        strlcpy(top, found[i].ssid, topSize);
        snprintf(bottom, bottomSize, "%d dBm%s", found[i].rssi, savedIndex(found[i].ssid)>=0 ? " zapis." : found[i].open ? " otwarta" : "");
      } else {
        strlcpy(top, foundCount ? "Lista sieci" : "Brak sieci", topSize);
        strlcpy(bottom, i == foundCount ? "> Szukaj znowu" : "> Wróć", bottomSize);
      }
      break;
    case WS_SAVED:
      if(i < config.ssidsCount){
        const int rssi = signalOf(config.ssids[i].ssid);
        snprintf(top, topSize, "%d. %s", i+1, config.ssids[i].ssid);
        if(rssi) snprintf(bottom, bottomSize, "%d dBm", rssi); else strlcpy(bottom, "poza zasięgiem", bottomSize);
      } else {
        strlcpy(top, "Zapisane sieci", topSize);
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
      strlcpy(top, "Przytrzymaj:", topSize);
      strlcpy(bottom, "zmiana a/A/1/#", bottomSize);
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
