#include "options.h"
#include "Arduino.h"
#include "WiFi.h"
#include "config.h"
#include "network.h"
#include "player.h"
#include "menu.h"
#include "wifiscan.h"

enum menuItem_e : uint8_t { MI_IP, MI_NAME, MI_WIFI, MI_VOLSTEP, MI_BASS, MI_TREBLE, MI_AUTOPLAY, MI_REBOOT, MI_EXIT, MI_COUNT };

static const char *const titles[MI_COUNT] = {
  "Adres IP", "Nazwa w sieci", "Sieć WiFi", "Krok głośności", "Tony niskie", "Tony wysokie", "Graj po starcie", "Restart radia", "Wyjście"
};

static volatile uint8_t item = MI_IP;
static volatile bool    editing = false;

static bool editable(uint8_t i) { return i == MI_VOLSTEP || i == MI_BASS || i == MI_TREBLE; }

void menuOpen() { item = MI_IP; editing = false; }

bool menuOnWifi() { return item == MI_WIFI; }

void menuTurn(bool forward) {
  const int d = forward ? 1 : -1;
  if(!editing) { item = (item + MI_COUNT + d) % MI_COUNT; return; }
  switch(item) {
    case MI_VOLSTEP: config.saveValue(&config.store.volsteps, (uint8_t)constrain(config.store.volsteps + d, 1, 20)); break;
    case MI_BASS:    config.setTone(constrain(config.store.bass + d, -16, 16), config.store.middle, config.store.trebble); break;
    case MI_TREBLE:  config.setTone(config.store.bass, config.store.middle, constrain(config.store.trebble + d, -16, 16)); break;
    default: break;
  }
}

bool menuClick() {
  if(editable(item)) { editing = !editing; return true; }
  switch(item) {
    // 2 = wyłączone, 1 = grało, 0 = nie grało (patrz Config::setSmartStart)
    case MI_AUTOPLAY: config.setSmartStart(config.store.smartstart != 2 ? 2 : (player.isRunning() ? 1 : 0)); return true;
    case MI_REBOOT:   ESP.restart(); return true;
    case MI_EXIT:     return false;
    default:          return true;
  }
}

void menuText(char *title, size_t titleSize, char *value, size_t valueSize) {
  const uint8_t i = item;
  const bool online = network.status == CONNECTED;
  int number = 0;
  strlcpy(title, titles[i], titleSize);
  value[0] = 0;
  switch(i) {
    case MI_IP:       strlcpy(value, online ? WiFi.localIP().toString().c_str() : "brak WiFi", valueSize); return;
    case MI_NAME:     snprintf(value, valueSize, "%s.local", config.store.mdnsname); return;
    case MI_WIFI:
      if(online) snprintf(value, valueSize, "%s, zasięg %s", WiFi.SSID().c_str(), signalName(WiFi.RSSI()));
      else strlcpy(value, "brak WiFi", valueSize);
      return;
    case MI_AUTOPLAY: strlcpy(value, config.store.smartstart != 2 ? "tak" : "nie", valueSize); return;
    case MI_REBOOT:
    case MI_EXIT:     strlcpy(value, "kliknij", valueSize); return;
    case MI_VOLSTEP:  number = config.store.volsteps; break;
    case MI_BASS:     number = config.store.bass; break;
    case MI_TREBLE:   number = config.store.trebble; break;
  }
  snprintf(value, valueSize, editing ? "< %d >" : "%d", number);
}
