#include "options.h"
#include "Arduino.h"
#include "WiFi.h"
#include "config.h"
#include "network.h"
#include "menu.h"
#include "wifiscan.h"

enum page_e   : uint8_t { PG_MAIN, PG_EQ, PG_INFO, PG_SETTINGS, PG_RESTART };
enum action_e : uint8_t { A_PAGE, A_VALUE, A_INFO, A_WIFI, A_RESTART, A_CLOSE };
enum value_e  : uint8_t { V_TREBLE, V_BASS, V_VOLSTEP };
enum info_e   : uint8_t { I_IP, I_NAME, I_WIFI, I_VERSION };

struct item_t { const char *name; action_e action; uint8_t arg; };

static const item_t mainItems[] = {
  { "Korektor",        A_PAGE,  PG_EQ },
  { "Sieć WiFi",       A_WIFI,  0 },
  { "Informacje",      A_PAGE,  PG_INFO },
  { "Ustawienia",      A_PAGE,  PG_SETTINGS },
  { "Wyjście",         A_CLOSE, 0 },
};
static const item_t eqItems[] = {
  { "Tony wysokie",    A_VALUE, V_TREBLE },
  { "Tony niskie",     A_VALUE, V_BASS },
  { "Wróć",            A_PAGE,  PG_MAIN },
};
static const item_t infoItems[] = {
  { "Adres IP",        A_INFO,  I_IP },
  { "Nazwa w sieci",   A_INFO,  I_NAME },
  { "Sieć i zasięg",   A_INFO,  I_WIFI },
  { "Wersja",          A_INFO,  I_VERSION },
  { "Wróć",            A_PAGE,  PG_MAIN },
};
static const item_t settingsItems[] = {
  { "Krok głośności",  A_VALUE, V_VOLSTEP },
  { "Restart radia",   A_PAGE,  PG_RESTART },
  { "Wróć",            A_PAGE,  PG_MAIN },
};
static const item_t restartItems[] = {
  { "nie",             A_PAGE,  PG_SETTINGS },
  { "tak",             A_RESTART, 0 },
};
struct pageDef_t { const char *title; const item_t *items; uint8_t count; };
#define PAGE(title, items) { title, items, sizeof(items)/sizeof(items[0]) }
static const pageDef_t pages[] = {
  PAGE("Menu", mainItems), PAGE("Korektor", eqItems), PAGE("Informacje", infoItems),
  PAGE("Ustawienia", settingsItems), PAGE("Uruchomić znowu?", restartItems)
};

static volatile uint8_t page = PG_MAIN;
static volatile uint8_t item = 0;
static volatile bool    editing = false;

static void open(uint8_t newPage) {
  // po powrocie wskazujemy pozycję, z której się wyszło
  uint8_t at = 0;
  if(newPage == PG_MAIN || newPage == PG_SETTINGS)
    for(uint8_t i=0; i<pages[newPage].count; i++)
      if(pages[newPage].items[i].action == A_PAGE && pages[newPage].items[i].arg == page && page != PG_MAIN) at = i;
  item = 0;
  page = newPage;
  item = at;
  editing = false;
}

void menuOpen() { page = PG_MAIN; open(PG_MAIN); }

void menuTurn(bool forward) {
  const int d = forward ? 1 : -1;
  const uint8_t count = pages[page].count;
  if(!editing) { item = (item + count + d) % count; return; }
  switch(pages[page].items[item].arg) {
    case V_TREBLE:  config.setTone(config.store.bass, config.store.middle, constrain(config.store.trebble + d, -16, 16)); break;
    case V_BASS:    config.setTone(constrain(config.store.bass + d, -16, 16), config.store.middle, config.store.trebble); break;
    case V_VOLSTEP: config.saveValue(&config.store.volsteps, (uint8_t)constrain(config.store.volsteps + d, 1, 20)); break;
  }
}

menuResult_e menuClick() {
  const item_t &i = pages[page].items[item];
  switch(i.action) {
    case A_PAGE:    open(i.arg); break;
    case A_VALUE:   editing = !editing; break;
    case A_INFO:    break;
    case A_WIFI:    return MENU_WIFI;
    case A_RESTART: ESP.restart(); break;
    case A_CLOSE:   return MENU_CLOSE;
  }
  return MENU_STAY;
}

static void valueText(uint8_t which, char *out, size_t size) {
  switch(which) {
    case V_TREBLE:  snprintf(out, size, "%d", config.store.trebble); break;
    case V_BASS:    snprintf(out, size, "%d", config.store.bass); break;
    case V_VOLSTEP: snprintf(out, size, "%d", config.store.volsteps); break;
  }
}

static void infoText(uint8_t which, char *out, size_t size) {
  const bool online = network.status == CONNECTED;
  switch(which) {
    case I_IP:      strlcpy(out, online ? WiFi.localIP().toString().c_str() : "brak WiFi", size); break;
    case I_NAME:    snprintf(out, size, "%s.local", config.store.mdnsname); break;
    case I_WIFI:
      if(online) snprintf(out, size, "%s, zasięg %s", WiFi.SSID().c_str(), signalName(WiFi.RSSI()));
      else strlcpy(out, "brak WiFi", size);
      break;
    case I_VERSION: strlcpy(out, YOVERSION, size); break;
  }
}

/* W nawiasach stoi zawsze to, co zmienia gałka. Dłuższe napisy są bez spacji, żeby zmieścić się w 16 znakach. */
void menuChoice(char *out, size_t size, const char *text) {
  uint8_t length = 0;
  for(const char *c = text; *c && length < 255; c++) if((*c & 0xC0) != 0x80) length++;      // znaki, nie bajty UTF-8
  snprintf(out, size, length <= 12 ? "< %s >" : "<%s>", text);
}

void menuText(char *top, size_t topSize, char *bottom, size_t bottomSize) {
  const pageDef_t &p = pages[page];
  const uint8_t at = item;
  if(at >= p.count) { top[0] = bottom[0] = 0; return; }
  const item_t &i = p.items[at];
  char text[96];
  switch(i.action) {
    case A_VALUE:
      valueText(i.arg, text, sizeof(text));
      if(editing) { strlcpy(top, i.name, topSize); menuChoice(bottom, bottomSize, text); }
      else        { menuChoice(top, topSize, i.name); strlcpy(bottom, text, bottomSize); }
      break;
    case A_INFO:
      menuChoice(top, topSize, i.name);
      infoText(i.arg, bottom, bottomSize);
      break;
    default:
      strlcpy(top, p.title, topSize);
      menuChoice(bottom, bottomSize, i.name);
      break;
  }
}
