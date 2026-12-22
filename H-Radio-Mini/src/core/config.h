#ifndef config_h
#define config_h
#pragma once
#include "Arduino.h"
#include <SPI.h>
#include <SPIFFS.h>
#include <EEPROM.h>
#include "common.h"

#define EEPROM_SIZE       768
#define EEPROM_START      500
#define EEPROM_START_2    10
#define PLAYLIST_PATH     "/data/playlist.csv"
#define SSIDS_PATH        "/data/wifi.csv"
#define TMP_PATH          "/data/tmpfile.txt"
#define INDEX_PATH        "/data/index.dat"

#define WEATHERKEY_LENGTH 58
#define MDNS_LENGTH 24

#if ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 0, 0)
  #define ESP_ARDUINO_3 1
#endif

#define CONFIG_VERSION  5

void u8fix(char *src);

void checkAllTasksStack();

/* Układ pól jest taki sam jak w yoRadio 0.9.720, żeby ustawienia zapisane w EEPROM
   przez oryginalny firmware pozostały ważne. Pola zegara, pogody, wygaszacza,
   podczerwieni i innych ekranów nie są tu używane. */
struct config_t
{
  uint16_t  config_set; //must be 4262
  uint16_t  version;
  uint8_t   volume;
  int8_t    balance;
  int8_t    trebble;
  int8_t    middle;
  int8_t    bass;
  uint16_t  lastStation;
  uint16_t  countStation;
  uint8_t   lastSSID;
  bool      audioinfo;
  uint8_t   smartstart;
  int8_t    tzHour;
  int8_t    tzMin;
  uint16_t  timezoneOffset;
  bool      vumeter;
  uint8_t   softapdelay;
  bool      flipscreen;
  bool      invertdisplay;
  bool      numplaylist;
  bool      fliptouch;
  bool      dbgtouch;
  bool      dspon;
  uint8_t   brightness;
  uint8_t   contrast;
  char      sntp1[35];
  char      sntp2[35];
  bool      showweather;
  char      weatherlat[10];
  char      weatherlon[10];
  char      weatherkey[WEATHERKEY_LENGTH];
  uint16_t  passwordStyle;   // w yoRadio nieużywane; bity 0-1 rozstaw liter, 2-3 długie naciśnięcie
  uint16_t  lastSdStation;
  bool      sdsnuffle;
  uint8_t   volsteps;
  uint16_t  encacc;
  uint8_t   play_mode;  //0 WEB, 1 SD
  uint8_t   irtlp;
  bool      btnpullup;
  uint16_t  btnlongpress;
  uint16_t  btnclickticks;
  uint16_t  btnpressticks;
  bool      encpullup;
  bool      enchalf;
  bool      enc2pullup;
  bool      enc2half;
  bool      forcemono;
  bool      i2sinternal;
  bool      rotate90;
  bool      screensaverEnabled;
  uint16_t  screensaverTimeout;
  bool      screensaverBlank;
  bool      screensaverPlayingEnabled;
  uint16_t  screensaverPlayingTimeout;
  bool      screensaverPlayingBlank;
  char      mdnsname[24];
  bool      skipPlaylistUpDown;
  uint16_t  abuff;
  bool      telnet;
  bool      watchdog;
  uint16_t  timeSyncInterval;
  uint16_t  timeSyncIntervalRTC;
  uint16_t  weatherSyncInterval;
};

struct station_t
{
  char name[BUFLEN];
  char url[BUFLEN];
  char title[BUFLEN];
  uint16_t bitrate;
  int  ovol;
};

#define WIFI_MAX        5
#define WIFI_PASS_SIZE  64      // hasło WPA: do 63 znaków

struct neworkItem
{
  char ssid[33];
  char password[WIFI_PASS_SIZE];
};

class Config {
  public:
    config_t store;
    station_t station;
    BitrateFormat configFmt = BF_UNKNOWN;
    neworkItem ssids[WIFI_MAX];
    uint8_t ssidsCount;
    uint16_t vuThreshold;
    char      tmpBuf[BUFLEN];
    char     tmpBuf2[BUFLEN];
    char       ipBuf[16];
    char _stationBuf[BUFLEN/2];
  public:
    Config() {};
    //void save();
    void init();
    uint8_t setVolume(uint8_t val);
    void saveVolume();
    void setTone(int8_t bass, int8_t middle, int8_t trebble);
    void setBalance(int8_t balance);
    uint8_t setLastStation(uint16_t val);
    uint8_t setCountStation(uint16_t val);
    uint8_t setLastSSID(uint8_t val);
    void setTitle(const char* title);
    void setStation(const char* station);
    void escapeQuotes(const char* input, char* output, size_t maxLen);
    bool parseCSV(const char* line, char* name, char* url, int &ovol);
    bool parseJSON(const char* line, char* name, char* url, int &ovol);
    bool parseWsCommand(const char* line, char* cmd, char* val, uint8_t cSize);
    bool parseSsid(const char* line, char* ssid, char* pass);
    bool loadStation(uint16_t station);
    bool initNetwork();
    bool saveWifi();
    void putNetworkFirst(const char *ssid, const char *password);
    void removeNetwork(uint8_t index);
    void swapNetworks(uint8_t a, uint8_t b);
    bool saveWifiLine(const char* post);
    void writeStarterStations();
    uint8_t passwordSpacing() { return store.passwordStyle & 3; }
    uint8_t passwordHold()    { const uint8_t h = (store.passwordStyle >> 2) & 3; return h < 3 ? h : 0; }
    void setPasswordStyle(uint8_t spacing, uint8_t hold) { saveValue(&store.passwordStyle, (uint16_t)(spacing | hold << 2)); }
    void setBitrateFormat(BitrateFormat fmt) { configFmt = fmt; }
    const char *formatName();
    void initPlaylist();
    void indexPlaylist();
    uint16_t playlistLength();
    uint16_t lastStation(){ return store.lastStation; }
    void lastStation(uint16_t newstation){ saveValue(&store.lastStation, newstation); }
    char * stationByNum(uint16_t num);
    void setDspOn(bool dspon, bool saveval = true);
    void bootInfo();
    void initPlaylistMode();
    void reset();
    void forgetWifi();
    void factoryReset();
    void waitConnection();
    char * ipToStr(IPAddress ip);
    bool prepareForPlaying(uint16_t stationId);
    void configPostPlaying();
    template <typename T>
    size_t getAddr(const T *field) const {
      return (size_t)((const uint8_t *)field - (const uint8_t *)&store) + EEPROM_START;
    }
    template <typename T>
    void saveValue(T *field, const T &value, bool commit=true, bool force=false){
      if(*field == value && !force) return;
      *field = value;
      size_t address = getAddr(field);
      EEPROM.put(address, value);
      if(commit)
        EEPROM.commit();
    }
    void saveValue(char *field, const char *value, size_t N, bool commit=true, bool force=false) {
      if (strcmp(field, value) == 0 && !force) return;
      strlcpy(field, value, N);
      size_t address = getAddr(field);
      size_t fieldlen = strlen(field);
      for (size_t i = 0; i <=fieldlen ; i++) EEPROM.write(address + i, field[i]);
      if(commit)
        EEPROM.commit();
    }
    uint32_t getChipId(){
      uint32_t chipId = 0;
      for(int i=0; i<17; i=i+8) {
        chipId |= ((ESP.getEfuseMac() >> (40 - i)) & 0xff) << i;
      }
      return chipId;
    }
  private:
    void _writeNetworks();
    template <class T> int eepromWrite(int ee, const T& value);
    template <class T> int eepromRead(int ee, T& value);
    void setDefaults();
    void _setupVersion();
};

extern Config config;
#if VS_HSPI
extern SPIClass  SPI2;
#endif

#endif
