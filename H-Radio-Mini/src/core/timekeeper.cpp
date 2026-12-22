#include "options.h"
#include "Arduino.h"
#include "timekeeper.h"
#include "config.h"
#include "network.h"
#include "display.h"
#include "player.h"
#include "netserver.h"
#include "../pluginsManager/pluginsManager.h"

TimeKeeper timekeeper;

void TimeKeeper::loop0(){
  if (network.status != CONNECTED) return;
  static uint32_t _last2s = 0;
  if (millis() - _last2s >= 2000) {
    _last2s = millis();
    _upRSSI();
  }
}

void TimeKeeper::loop1(){
  static uint32_t _last1s = 0;
  if (millis() - _last1s >= 1000) {
    _last1s = millis();
    pm.on_ticker();
    _returnPlayer();
    _doAfterWait();
  }
}

void TimeKeeper::waitAndReturnPlayer(uint8_t time_s){
  _returnPlayerTime = millis()+time_s*1000;
}
void TimeKeeper::_returnPlayer(){
  if(_returnPlayerTime>0 && millis()>=_returnPlayerTime){
    _returnPlayerTime = 0;
    if(display.mode()==VOL || display.mode()==STATIONS) display.putRequest(NEWMODE, PLAYER);
  }
}

void TimeKeeper::waitAndDo(uint32_t time_s, void (*callback)()){
  _aftercallback = callback;
  _doAfterTime = millis()+time_s*1000;
}
void TimeKeeper::_doAfterWait(){
  if(_doAfterTime>0 && millis()>=_doAfterTime){
    _doAfterTime = 0;
    _aftercallback();
  }
}

void TimeKeeper::_upRSSI(){
  netserver.setRSSI(WiFi.RSSI());
  netserver.requestOnChange(NRSSI, 0);
#ifdef USE_SD
  if(display.mode()!=SDCHANGE) player.sendCommand({PR_CHECKSD, 0});
#endif
}
