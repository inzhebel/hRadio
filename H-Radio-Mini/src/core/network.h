#ifndef network_h
#define network_h
#include <WiFi.h>
#include "wifiscan.h"

enum n_Status_e { CONNECTED, SOFT_AP, FAILED };

class MyNetwork {
  public:
    n_Status_e status;
    volatile bool lostPlaying = false, beginReconnect = false;
    volatile bool switching = false;      // użytkownik właśnie zmienia sieć w menu
  public:
    MyNetwork() {};
    void begin();
    void loop();
    void setWifiParams();
    void resumeAfterRestart();            // po restarcie i połączeniu graj dalej
    bool takeResume();
    // zlecenia ze strony WWW; wykonuje je loop(), żeby WiFi obsługiwało jedno zadanie
    void requestScan()               { scanReady = false; _scanWanted = true; }
    void requestConnect(const char *ssid, const char *password);
    void requestMoveUp(uint8_t index) { _moveUp = index; }
    void requestRemove(uint8_t index) { _remove = index; }
    volatile bool scanReady = false;
    volatile uint8_t scanCount = 0;
    found_t scanFound[MAX_FOUND];
  private:
    volatile bool _scanWanted = false, _scanning = false, _connectWanted = false;
    volatile int8_t _moveUp = -1, _remove = -1;
    char _newSsid[33], _newPassword[64];
    void _webRequests();
    uint8_t _failed = 0;                  // sieci widoczne przy starcie, z którymi się nie udało (bity)
    volatile uint32_t _lostAt = 0;
    bool _connectBest();
    bool _connect(uint8_t index, uint32_t timeout);
    void _waitForKnown();
    void raiseSoftAP();
    static void WiFiLostConnection(WiFiEvent_t event, WiFiEventInfo_t info);
    static void WiFiReconnected(WiFiEvent_t event, WiFiEventInfo_t info);
};

extern MyNetwork network;

extern __attribute__((weak)) void network_on_connect();

#endif
