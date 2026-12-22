#include "Arduino.h"
#include "options.h"
#include "controls.h"
#include "config.h"
#include "player.h"
#include "display.h"
#include "network.h"
#include "menu.h"
#include "wifimenu.h"
#include "../pluginsManager/pluginsManager.h"
#include "../OneButton/OneButton.h"
#include "../yoEncoder/yoEncoder.h"

#if ENC_HALFQUARD==255
  #define ENCODER_STEPS 1
#elif ENC_HALFQUARD
  #define ENCODER_STEPS 2
#else
  #define ENCODER_STEPS 4
#endif

static yoEncoder encoder(ENC_BTNL, ENC_BTNR, ENCODER_STEPS, ENC_INTERNALPULLUP);
static OneButton button(ENC_BTNB, true, ENC_INTERNALPULLUP);

static bool     selecting = false;       // trwa wybieranie stacji
static uint32_t lastStep  = 0;           // czas ostatniego kroku na liście
static bool     inVolume = false;        // widać ekran głośności
static uint32_t volumeTime = 0;

static void IRAM_ATTR readEncoderISR() { encoder.readEncoder_ISR(); }

static bool     inMenu = false;
static uint32_t menuTime = 0;            // ostatnia czynność w menu

static bool canPlay() { return network.status == CONNECTED; }

static void showMenu() {
  menuTime = millis();
  display.putRequest(NEWMODE, MENU);
}

static void closeMenu() {
  inMenu = false;
  display.putRequest(NEWMODE, PLAYER);
}

static void openWifi() {
  selecting = inMenu = inVolume = false;
  wifiMenuOpen();
}

static void openVolume() {
  selecting = false;
  inVolume = true;
  volumeTime = millis();
  display.putRequest(NEWMODE, VOL);
}

static void closeVolume() {
  inVolume = false;
  display.putRequest(NEWMODE, PLAYER);
}

static void playSelected() {
  selecting = false;
  const uint16_t item = display.currentPlItem;
  if(item == config.lastStation() && player.isRunning()) display.putRequest(NEWMODE, PLAYER);
  else player.sendCommand({PR_PLAY, item});
}

static void stepStation(bool forward) {
  const uint16_t count = config.playlistLength();
  if(count == 0) return;
  int item = selecting ? display.currentPlItem : config.lastStation();
  item += forward ? 1 : -1;
  item = constrain(item, 1, (int)count);  // lista kończy się na pierwszej i ostatniej stacji
  display.currentPlItem = item;
  display.putRequest(selecting && display.mode() == STATIONS ? DRAWPLAYLIST : NEWMODE, STATIONS);
  selecting = true;
  lastStep = millis();
}

static void stepVolume(int delta) {
  delta = constrain(delta, -4, 4);       // szybki obrót przyspiesza, ale bez dużych skoków
  const int volume = constrain((int)config.store.volume + delta * config.store.volsteps, 0, 254);
  volumeTime = millis();
  if(display.mode() != VOL) display.putRequest(NEWMODE, VOL);
  player.setVol((uint8_t)volume);
}

/* Krótkie naciśnięcie */
static void onClick() {
  controlEvt_e id = EVT_ENCBTNB;
  pm.on_btn_click(id);
  if(id != EVT_ENCBTNB) return;
  if(wifiMenuActive()) { wifiMenuClick(); return; }
  if(inMenu) {
    switch(menuClick()) {
      case MENU_STAY:  showMenu(); break;
      case MENU_CLOSE: closeMenu(); break;
      case MENU_WIFI:  openWifi(); break;
      case MENU_TRIAL: inMenu = false; wifiMenuTrial(); break;
    }
    return;
  }
  if(inVolume)  { closeVolume(); return; }
  if(selecting) { playSelected(); return; }
  if(!canPlay() || display.mode() == LOST) { openWifi(); return; }
  inMenu = true;
  menuOpen();
  showMenu();
}

/* Długie naciśnięcie */
static void onHold() {
  if(wifiMenuActive()) { wifiMenuHold(); return; }
  if(inMenu)   { closeMenu(); return; }
  if(inVolume) { closeVolume(); return; }
  if(!canPlay() || display.mode() == LOST) { openWifi(); return; }
  openVolume();
}

void initControls() {
  encoder.begin();
  encoder.setup(readEncoderISR);
  encoder.setBoundaries(0, 254, true);
  encoder.setAcceleration(config.store.encacc);
  button.attachClick(onClick);
  button.attachLongPressStart(onHold);
  button.setClickTicks(BTN_CLICK_TICKS);
  button.setPressTicks(BTN_PRESS_TICKS);
}

void loopControls() {
  if(display.mode() == UPDATING) return;
  if(ctrls_on_loop) ctrls_on_loop();

  const int8_t delta = encoder.encoderChanged();
  const bool pressed = digitalRead(ENC_BTNB) == LOW;

  const int turn = pressed ? 0 : delta;    // ruch przy wciskaniu gałki jest przypadkowy

  if(wifiMenuActive()) {
    if(turn) wifiMenuTurn(turn);
    button.tick();
    wifiMenuLoop();
    if(wifiMenuTrialEnded()) { inMenu = true; menuOpenTest(); showMenu(); }
    return;
  }

  if(!canPlay() || display.mode() == LOST) selecting = inMenu = inVolume = false;
  else if(turn) {
    if(inMenu)        { menuTurn(turn > 0); showMenu(); }
    else if(inVolume) stepVolume(turn);
    else              stepStation(turn > 0);
  }

  button.tick();

  if(inMenu && millis() - menuTime >= MENU_TIMEOUT) closeMenu();
  if(inVolume && !pressed && millis() - volumeTime >= VOLUME_TIMEOUT) closeVolume();

#if STATION_SELECT_DELAY > 0
  if(selecting && !pressed && millis() - lastStep >= STATION_SELECT_DELAY) playSelected();
#else
  if(selecting && millis() - lastStep >= 10000) { selecting = false; display.putRequest(NEWMODE, PLAYER); }
#endif
}

void setEncAcceleration(uint16_t acc){
  config.saveValue(&config.store.encacc, acc);
  encoder.setAcceleration(config.store.encacc);
}
