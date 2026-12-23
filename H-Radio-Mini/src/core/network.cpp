#include "options.h"
#include <ESPmDNS.h>
#include <DNSServer.h>
#include "network.h"
#include "display.h"
#include "config.h"
#include "telnet.h"
#include "netserver.h"
#include "player.h"
#include "timekeeper.h"
#include "wifimenu.h"
#include "wifichoice.h"
#include "../pluginsManager/pluginsManager.h"

#ifndef WIFI_GOOD_SIGNAL
  #define WIFI_GOOD_SIGNAL  -75      // dBm; słabsza sieć ustępuje następnym z listy
#endif
#ifndef WIFI_LOST_RESTART
  #define WIFI_LOST_RESTART 60000    // ms bez połączenia do ponownego wyboru sieci
#endif

MyNetwork network;
static DNSServer dns;      // w sieci początkowej każdy adres prowadzi do radia, więc telefon sam otwiera stronę

void MyNetwork::WiFiReconnected(WiFiEvent_t event, WiFiEventInfo_t info){
  if(network.switching || !network.beginReconnect) return;
  network.beginReconnect = false;
  player.lockOutput = false;
  delay(100);
  if(!wifiMenuActive()) display.putRequest(NEWMODE, PLAYER);
  if (network.lostPlaying) player.sendCommand({PR_PLAY, config.lastStation()});
}

void MyNetwork::WiFiLostConnection(WiFiEvent_t event, WiFiEventInfo_t info){
  if(network.switching) return;
  if(!network.beginReconnect){
    Serial.println("Lost connection, reconnecting...");
    network._lostAt = millis();
    network.lostPlaying = player.wantsPlay();
    if (network.lostPlaying) { player.lockOutput = true; player.sendCommand({PR_STOP, 0}); }
    if(!wifiMenuActive()) display.putRequest(NEWMODE, LOST);
  }
  network.beginReconnect = true;
  if(!wifiMenuActive()) WiFi.reconnect();   // próby łączenia blokują szukanie sieci w menu
}

/* Siła sygnału każdej zapisanej sieci (najlepszy nadajnik); 0 = nie widać. */
static void knownSignals(int count, int8_t *rssi) {
  for(uint8_t k=0; k<config.ssidsCount; k++){
    rssi[k] = 0;
    for(int i=0; i<count; i++){
      if(WiFi.SSID(i) != config.ssids[k].ssid) continue;
      const int8_t r = WiFi.RSSI(i);
      if(rssi[k]==0 || r > rssi[k]) rssi[k] = r;
    }
  }
}

bool MyNetwork::_connect(uint8_t index, uint32_t timeout) {
  Serial.printf("##[BOOT]#\tAttempt to connect to %s\n##[BOOT]#\t", config.ssids[index].ssid);
  display.putRequest(BOOTSTRING, index);
  WiFi.begin(config.ssids[index].ssid, config.ssids[index].password[0] ? config.ssids[index].password : NULL);
  for(uint32_t start = millis(); millis() - start < timeout; ){
    if(WiFi.status() == WL_CONNECTED) { config.setLastSSID(index + 1); return true; }
    static uint32_t blink = 0;
    if(millis() - blink >= 500){
      blink = millis();
      Serial.print(".");
      if(REAL_LEDBUILTIN!=255) digitalWrite(REAL_LEDBUILTIN, !digitalRead(REAL_LEDBUILTIN));
    }
    delay(20);
  }
  Serial.println();
  WiFi.disconnect();
  delay(100);
  return false;
}

/* Pierwsza sieć z listy na kanale, na którym ostatnio działała: łączy bez szukania wszystkich sieci.
   Rezygnuje, gdy sieci nie ma albo sygnał jest słaby; wtedy wybiera _connectBest(). */
bool MyNetwork::_connectQuick() {
  const uint8_t channel = config.quickChannel();
  if(channel == 0) return false;
  display.putRequest(BOOTSTRING, 0);
  WiFi.setScanMethod(WIFI_FAST_SCAN);
  WiFi.begin(config.ssids[0].ssid, config.ssids[0].password[0] ? config.ssids[0].password : NULL, channel);
  for(uint32_t start = millis(); millis() - start < 8000; delay(20)){
    const wl_status_t s = WiFi.status();
    if(s == WL_CONNECTED){
      if(WiFi.RSSI() < WIFI_GOOD_SIGNAL) break;
      config.setLastSSID(1);
      config.saveQuickChannel(WiFi.channel());
      return true;
    }
    if(s == WL_NO_SSID_AVAIL || s == WL_CONNECT_FAILED) break;
  }
  WiFi.disconnect();
  delay(100);
  return false;
}

bool MyNetwork::_connectBest() {
  display.putRequest(BOOTSTRING, -1);
  // z kilku nadajników o tej samej nazwie wybierz najsilniejszy
  WiFi.setScanMethod(WIFI_ALL_CHANNEL_SCAN);
  WiFi.setSortMethod(WIFI_CONNECT_AP_BY_SIGNAL);
  int count = WiFi.scanNetworks();
  if(count <= 0) count = WiFi.scanNetworks();
  int8_t rssi[WIFI_MAX];
  uint8_t order[WIFI_MAX];
  knownSignals(count, rssi);
  WiFi.scanDelete();
  wifiOrder(rssi, config.ssidsCount, WIFI_GOOD_SIGNAL, order);
  for(uint8_t n=0; n<config.ssidsCount; n++){
    const uint8_t i = order[n];
    if(_connect(i, rssi[i] ? 12000 : 5000)) {
      // zapas 5 dB, żeby sygnał na granicy nie przełączał co chwilę sposobu łączenia
      const bool good = i == 0 && WiFi.RSSI() >= WIFI_GOOD_SIGNAL + 5;
      config.saveQuickChannel(good ? WiFi.channel() : 0);
      return true;
    }
    if(rssi[i]) _failed |= 1 << i;
  }
  return false;
}

void MyNetwork::begin() {
  BOOTLOG("network.begin");
  config.initNetwork();
  if (config.ssidsCount > 0) WiFi.mode(WIFI_STA);
  if (config.ssidsCount == 0 || (!_connectQuick() && !_connectBest())) {
    raiseSoftAP();
    Serial.println("##[BOOT]#\tdone");
    return;
  }
  Serial.println(".");
  status = CONNECTED;
  setWifiParams();
  Serial.println("##[BOOT]#\tdone");
  if(REAL_LEDBUILTIN!=255) digitalWrite(REAL_LEDBUILTIN, LOW);
  
  if (network_on_connect) network_on_connect();
  pm.on_connect();
}

/* Radio bez połączenia, ale z zapisanymi sieciami: co 30 s sprawdza, czy któraś się pojawiła
   (np. router wstaje po zaniku prądu dłużej niż radio). Nie przeszkadza w konfiguracji. */
void MyNetwork::_waitForKnown() {
  static bool scanning = false;
  static uint32_t last = 0;
  if(_scanWanted || _scanning || !wifiMenuIdle() || WiFi.softAPgetStationNum() > 0) { scanning = false; last = millis(); return; }
  if(!scanning){
    if(millis() - last < 30000) return;
    last = millis();
    WiFi.scanDelete();
    WiFi.scanNetworks(true);
    scanning = true;
    return;
  }
  const int count = WiFi.scanComplete();
  if(count == WIFI_SCAN_RUNNING && millis() - last < 15000) return;
  scanning = false;
  if(count <= 0) return;
  int8_t rssi[WIFI_MAX];
  knownSignals(count, rssi);
  WiFi.scanDelete();
  for(uint8_t i=0; i<config.ssidsCount; i++){
    // sieć, z którą już się nie udało (np. złe hasło), próbuj dopiero po 5 minutach
    if(rssi[i] && (!(_failed & (1 << i)) || millis() > 300000)) ESP.restart();
  }
}

void MyNetwork::requestConnect(const char *ssid, const char *password) {
  strlcpy(_newSsid, ssid, sizeof(_newSsid));
  strlcpy(_newPassword, password, sizeof(_newPassword));
  if(!password[0])      // puste hasło do znanej sieci = użyj zapisanego
    for(uint8_t i=0; i<config.ssidsCount; i++)
      if(strcmp(config.ssids[i].ssid, ssid)==0) strlcpy(_newPassword, config.ssids[i].password, sizeof(_newPassword));
  wifiMenuPending();
  _connectWanted = true;
}

void MyNetwork::_webRequests() {
  static uint32_t started = 0;
  if(_scanWanted && !_scanning && !wifiMenuScanning()){
    _scanWanted = false;
    WiFi.scanDelete();
    WiFi.scanNetworks(true);
    started = millis();
    _scanning = true;
  }
  if(_scanning){
    const int n = WiFi.scanComplete();
    if(n >= 0 || millis() - started > 12000){
      scanCount = n > 0 ? collectNetworks(n, scanFound) : 0;
      _scanning = false;
      scanReady = true;
    }
  }
  if(_connectWanted && !_scanning){
    _connectWanted = false;
    if(status == SOFT_AP) wifiMenuConnect(_newSsid, _newPassword);     // od razu sprawdza hasło
    else {
      // działające radio: zapisz i zacznij od nowa; przy złym haśle wróci do poprzedniej sieci
      config.putNetworkFirst(_newSsid, _newPassword);
      delay(500);
      ESP.restart();
    }
  }
  if(_moveUp >= 0 || _remove >= 0){
    if(_moveUp > 0 && _moveUp < config.ssidsCount) config.swapNetworks(_moveUp - 1, _moveUp);
    if(_remove >= 0) config.removeNetwork(_remove);
    _moveUp = _remove = -1;
    netserver.requestOnChange(GETNETS, 0);
  }
}

void MyNetwork::loop() {
  if(status == SOFT_AP) dns.processNextRequest();
  _webRequests();
  if(status == SOFT_AP) { if(config.ssidsCount > 0) _waitForKnown(); return; }
  // sieć nie wraca od minuty: zacznij od nowa, żeby móc wybrać inną z zapisanych
  if(beginReconnect && !switching && !wifiMenuActive() && millis() - _lostAt > WIFI_LOST_RESTART){
    ESP.restart();
  }
}

void MyNetwork::setWifiParams(){
  WiFi.setSleep(false);
  WiFi.onEvent(WiFiReconnected, WiFiEvent_t::ARDUINO_EVENT_WIFI_STA_GOT_IP);
  WiFi.onEvent(WiFiLostConnection, WiFiEvent_t::ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
  if(strlen(config.store.mdnsname)>0)
    MDNS.begin(config.store.mdnsname);
}

void rebootTime() {
  ESP.restart();
}

void MyNetwork::raiseSoftAP() {
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASSWORD);
  dns.start(53, "*", WiFi.softAPIP());
  Serial.println("##[BOOT]#");
  BOOTLOG("************************************************");
  BOOTLOG("Running in AP mode");
  BOOTLOG("Connect to AP %s with password %s", AP_SSID, AP_PASSWORD);
  BOOTLOG("and go to http:/192.168.4.1/ to configure");
  BOOTLOG("************************************************");
  status = SOFT_AP;
  if(config.store.softapdelay>0)
    timekeeper.waitAndDo(config.store.softapdelay*60, rebootTime);
}

