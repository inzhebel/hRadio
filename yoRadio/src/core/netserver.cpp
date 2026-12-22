#include "options.h"
#include "Arduino.h"
#include <SPIFFS.h>
#include <Update.h>
#include "config.h"
#include "netserver.h"
#include "player.h"
#include "telnet.h"
#include "display.h"
#include "network.h"
#include "mqtt.h"
#include "commandhandler.h"
#include "timekeeper.h"
#include "lcdtext.h"
#include "webpage.h"      // strona WWW wygenerowana z yoRadio/web/index.html

#ifndef NSQ_SEND_DELAY
  #define NSQ_SEND_DELAY       pdMS_TO_TICKS(300)
#endif

//#define CORS_DEBUG //Enable CORS policy: 'Access-Control-Allow-Origin' (for testing)

NetServer netserver;

AsyncWebServer webserver(80);
AsyncWebSocket websocket("/ws");

const char emergency_form[] PROGMEM = R"(<!DOCTYPE html><meta charset="utf-8"><title>yoRadio</title>
<form method="POST" action="/update" enctype="multipart/form-data">
  <label for="f">Plik firmware (.bin)</label> <input type="file" id="f" accept=".bin" name="update">
  <input type="submit" value="Wgraj">
</form>)";

void handleUpload(AsyncWebServerRequest *request, String filename, size_t index, uint8_t *data, size_t len, bool final);
void handleRequest(AsyncWebServerRequest * request);
void onWsEvent(AsyncWebSocket *server, AsyncWebSocketClient *client, AwsEventType type, void *arg, uint8_t *data, size_t len);

volatile bool shouldReboot = false;
#ifdef MQTT_ROOT_TOPIC
volatile bool mqttplaylistblock = false;
void mqttplaylistSend() {
  mqttplaylistblock = true;
  mqttPublishPlaylist();
  mqttplaylistblock = false;
}
#endif

static String updateError() {
  return String("Błąd aktualizacji: ") + Update.errorString();
}

bool NetServer::begin(bool quiet) {
  if(network.status==SDREADY) return true;
  if(!quiet) Serial.print("##[BOOT]#\tnetserver.begin\t");
  importRequest = IMDONE;
  nsQueue = xQueueCreate( 20, sizeof( nsRequestParams_t ) );
  while(nsQueue==NULL){;}

  websocket.onEvent(onWsEvent);
  webserver.addHandler(&websocket);
  webserver.onNotFound(handleRequest);     // jedno miejsce obsługuje wszystkie adresy
  webserver.onFileUpload(handleUpload);
#ifdef CORS_DEBUG
  DefaultHeaders::Instance().addHeader(F("Access-Control-Allow-Origin"), F("*"));
  DefaultHeaders::Instance().addHeader(F("Access-Control-Allow-Headers"), F("content-type"));
#endif
  webserver.begin();
  if(!quiet) Serial.println("done");
  return true;
}

size_t NetServer::sendFileCallback(uint8_t* buffer, size_t maxLen, size_t index){
  const char *path = netserver.chunkedPathBuffer;
  File file = strcmp(path, PLAYLIST_SD_PATH)==0 ? config.SDPLFS()->open(path, "r") : SPIFFS.open(path, "r");
  if (!file) return 0;
  size_t left = file.size() > index ? file.size() - index : 0;
  if (left > maxLen) left = maxLen;
  if (left) {
    file.seek(index, SeekSet);
    left = file.read(buffer, left);
  }
  file.close();
  return left;
}

void NetServer::sendFile(AsyncWebServerRequest *request, const char * path) {
  strlcpy(chunkedPathBuffer, path, sizeof(chunkedPathBuffer));
  AsyncWebServerResponse *response = request->beginChunkedResponse("text/plain; charset=utf-8", sendFileCallback);
  response->addHeader("Cache-Control","no-store");
  request->send(response);
}

static const char *getFormat(BitrateFormat format) {
  switch (format) {
    case BF_MP3:  return "MP3";
    case BF_AAC:  return "AAC";
    case BF_FLAC: return "FLAC";
    case BF_OGG:  return "OGG";
    case BF_WAV:  return "WAV";
    default:      return "";
  }
}

void NetServer::_playlistSaved() {
  if(config.getMode()==PM_WEB){
    config.indexPlaylist();
    const uint16_t count = config.playlistLength();
    uint16_t station = config.lastStation();
    if(station < 1 || station > count) station = count ? 1 : 0;
    config.lastStation(station);
    config.loadStation(station);
    display.putRequest(NEWSTATION);
    if(resumePlay && count) player.sendCommand({PR_PLAY, station});
  }
  resumePlay = false;
#ifdef MQTT_ROOT_TOPIC
  timekeeper.waitAndDo(5, mqttplaylistSend);
#endif
}

void NetServer::processQueue(){
  if(nsQueue==NULL) return;
  nsRequestParams_t request;
  if(!xQueueReceive(nsQueue, &request, 0)) return;
  const uint8_t clientId = request.clientId;
  char text[BUFLEN*2];
  wsBuf[0]='\0';
  switch (request.type) {
    case PLAYLISTSAVED:
      _playlistSaved();
      strlcpy(wsBuf, "{\"playlist\":1}", sizeof(wsBuf));
      requestOnChange(STATION, 0);
      break;
    case GETINDEX:
      requestOnChange(GETSYSTEM, clientId);
      requestOnChange(GETPLAYERMODE, clientId);
      requestOnChange(STATION, clientId);
      requestOnChange(TITLE, clientId);
      requestOnChange(VOLUME, clientId);
      requestOnChange(BITRATE, clientId);
      requestOnChange(MODE, clientId);
      requestOnChange(EQUALIZER, clientId);
      return;
    case GETSYSTEM:
      jsonText(config.store.mdnsname, text, sizeof(text));
      snprintf(wsBuf, sizeof(wsBuf), "{\"sys\":{\"ver\":\"%s\",\"ap\":%d,\"ip\":\"%s\",\"smartstart\":%d,\"volsteps\":%d,\"encacc\":%d,\"mdns\":\"%s\"}}",
               YOVERSION, network.status==SOFT_AP, WiFi.localIP().toString().c_str(), config.store.smartstart!=2, config.store.volsteps, config.store.encacc, text);
      break;
    case GETPLAYERMODE:
      snprintf(wsBuf, sizeof(wsBuf), "{\"source\":\"%s\",\"sd\":%d}", config.getMode()==PM_SDCARD?"sd":"web", SDC_CS!=255);
      break;
    case STATION:
      jsonText(config.station.name, text, sizeof(text));
      snprintf(wsBuf, sizeof(wsBuf), "{\"name\":\"%s\",\"current\":%d}", text, config.lastStation());
      break;
    case TITLE:
      jsonText(config.station.title, text, sizeof(text));
      snprintf(wsBuf, sizeof(wsBuf), "{\"title\":\"%s\"}", text);
      telnet.printf("##CLI.META#: %s\n> ", config.station.title);
      break;
    case VOLUME:
      snprintf(wsBuf, sizeof(wsBuf), "{\"volume\":%d}", config.store.volume);
      telnet.printf("##CLI.VOL#: %d\n", config.store.volume);
      break;
    case NRSSI:
      snprintf(wsBuf, sizeof(wsBuf), "{\"rssi\":%d}", rssi);
      break;
    case BITRATE:
      snprintf(wsBuf, sizeof(wsBuf), "{\"bitrate\":%d,\"fmt\":\"%s\"}", config.station.bitrate, getFormat(config.configFmt));
      break;
    case MODE:
      snprintf(wsBuf, sizeof(wsBuf), "{\"playing\":%d}", player.status() == PLAYING);
      telnet.info();
      break;
    case EQUALIZER:
      snprintf(wsBuf, sizeof(wsBuf), "{\"bass\":%d,\"middle\":%d,\"trebble\":%d,\"balance\":%d}", config.store.bass, config.store.middle, config.store.trebble, config.store.balance);
      break;
    case CHANGEMODE:
      #ifdef USE_SD
        config.changeMode(config.newConfigMode);
      #endif
      return;
  }
  if (wsBuf[0]=='\0') return;
  if (clientId == 0) websocket.textAll(wsBuf); else websocket.text(clientId, wsBuf);
#ifdef MQTT_ROOT_TOPIC
  if (clientId == 0 && (request.type == STATION || request.type == TITLE || request.type == MODE)) mqttPublishStatus();
  if (clientId == 0 && request.type == VOLUME) mqttPublishVolume();
#endif
}

void NetServer::loop() {
  if(network.status==SDREADY) return;
  if (shouldReboot) {
    Serial.println("Rebooting...");
    delay(500);
    ESP.restart();
  }
  processQueue();
  websocket.cleanupClients();
  switch (importRequest) {
    case IMPL:    importRequest = IMDONE;
                  if(!importPlaylist() && resumePlay){ resumePlay = false; player.sendCommand({PR_PLAY, config.lastStation()}); }
                  break;
    case IMWIFI:  importRequest = IMDONE; config.saveWifi(); break;
    default:      break;
  }
}

void NetServer::onWsMessage(void *arg, uint8_t *data, size_t len, uint8_t clientId) {
  AwsFrameInfo *info = (AwsFrameInfo*)arg;
  if (!(info->final && info->index == 0 && info->len == len && info->opcode == WS_TEXT)) return;
  char message[sizeof(_wscmd)];
  if (len >= sizeof(message)) return;
  memcpy(message, data, len);
  message[len] = 0;
  if (!config.parseWsCommand(message, _wscmd, _wsval, sizeof(_wscmd))) return;
  if (strcmp(_wscmd, "trebble") == 0) { config.setTone(config.store.bass, config.store.middle, atoi(_wsval)); return; }
  if (strcmp(_wscmd, "middle") == 0)  { config.setTone(config.store.bass, atoi(_wsval), config.store.trebble); return; }
  if (strcmp(_wscmd, "bass") == 0)    { config.setTone(atoi(_wsval), config.store.middle, config.store.trebble); return; }
  cmd.exec(_wscmd, _wsval, clientId);
}

int NetServer::_readPlaylistLine(File &file, char * line, size_t size){
  int bytesRead = file.readBytesUntil('\n', line, size);
  if(bytesRead>0){
    line[bytesRead] = 0;
    if(line[bytesRead-1]=='\r') line[bytesRead-1]=0;
  }
  return bytesRead;
}

bool NetServer::importPlaylist() {
  if(config.getMode()==PM_SDCARD) return false;
  //player.sendCommand({PR_STOP, 0});
  File tempfile = SPIFFS.open(TMP_PATH, "r");
  if (!tempfile) {
    return false;
  }
  char linePl[BUFLEN*3];
  int sOvol;
  _readPlaylistLine(tempfile, linePl, sizeof(linePl)-1);
  if (config.parseCSV(linePl, nsBuf, nsBuf2, sOvol)) {
    tempfile.close();
    SPIFFS.remove(PLAYLIST_PATH);
    SPIFFS.rename(TMP_PATH, PLAYLIST_PATH);
    requestOnChange(PLAYLISTSAVED, 0);
    return true;
  }
  if (config.parseJSON(linePl, nsBuf, nsBuf2, sOvol)) {
    File playlistfile = SPIFFS.open(PLAYLIST_PATH, "w");
    snprintf(linePl, sizeof(linePl)-1, "%s\t%s\t%d", nsBuf, nsBuf2, 0);
    playlistfile.println(linePl);
    while (tempfile.available()) {
      _readPlaylistLine(tempfile, linePl, sizeof(linePl)-1);
      if (config.parseJSON(linePl, nsBuf, nsBuf2, sOvol)) {
        snprintf(linePl, sizeof(linePl)-1, "%s\t%s\t%d", nsBuf, nsBuf2, 0);
        playlistfile.println(linePl);
      }
    }
    playlistfile.flush();
    playlistfile.close();
    tempfile.close();
    SPIFFS.remove(TMP_PATH);
    requestOnChange(PLAYLISTSAVED, 0);
    return true;
  }
  tempfile.close();
  SPIFFS.remove(TMP_PATH);
  return false;
}

void NetServer::requestOnChange(requestType_e request, uint8_t clientId) {
  if(nsQueue==NULL) return;
  nsRequestParams_t nsrequest;
  nsrequest.type = request;
  nsrequest.clientId = clientId;
  xQueueSend(nsQueue, &nsrequest, NSQ_SEND_DELAY);
}

void NetServer::resetQueue(){
  if(nsQueue!=NULL) xQueueReset(nsQueue);
}

static bool authorized(AsyncWebServerRequest *request) {
#if defined(HTTP_USER) && defined(HTTP_PASS)
  return request->authenticate(HTTP_USER, HTTP_PASS);
#else
  return true;
#endif
}

void handleUpload(AsyncWebServerRequest *request, String filename, size_t index, uint8_t *data, size_t len, bool final) {
  if(!authorized(request)) return;
  static size_t freeSpace = 0;
  if(request->url()=="/upload"){          // lista stacji albo sieci WiFi
    if (!index) {
      const size_t limit = SPIFFS.totalBytes()/100*68, used = SPIFFS.usedBytes();
      freeSpace = limit > used ? limit - used : 0;
      request->_tempFile = SPIFFS.open(TMP_PATH , "w");
    }
    if (len && freeSpace > index+len) request->_tempFile.write(data, len);
    if (final) {
      request->_tempFile.close();
      if(freeSpace <= index+len) SPIFFS.remove(TMP_PATH);   // nie zmieściło się: zostaje poprzednia lista
    }
  }else if(request->url()=="/update"){    // firmware
    if (!index) {
      Serial.printf("Update Start: %s\n", filename.c_str());
      player.sendCommand({PR_STOP, 0});
      display.putRequest(NEWMODE, UPDATING);
      if (!Update.begin(UPDATE_SIZE_UNKNOWN, U_FLASH)) Update.printError(Serial);
    }
    if (!Update.hasError() && Update.write(data, len) != len) Update.printError(Serial);
    if (final) {
      if (Update.end(true)) Serial.printf("Update Success: %uB\n", index + len);
      else Update.printError(Serial);
    }
  }
}

void onWsEvent(AsyncWebSocket *server, AsyncWebSocketClient *client, AwsEventType type, void *arg, uint8_t *data, size_t len) {
  if(type == WS_EVT_DATA) netserver.onWsMessage(arg, data, len, client->id());
}

static bool isDataFile(const String &url) {
  return url==PLAYLIST_PATH || url==SSIDS_PATH;
}

/* Polecenia w adresie: /?play=3, /?vol=120, /?toggle=1, /?sleep=60&after=5 ... */
static bool execParams(AsyncWebServerRequest *request) {
  if(request->hasArg("sleep")) {
    const int sleepFor = request->arg("sleep").toInt(), after = request->arg("after").toInt();
    if(sleepFor <= 0 || after < 0) return false;
    request->send(200, "text/plain", "");
    config.sleepForAfter(sleepFor, after);
    return true;
  }
  if(request->hasArg("trebble") && request->hasArg("middle") && request->hasArg("bass")) {
    config.setTone(request->arg("bass").toInt(), request->arg("middle").toInt(), request->arg("trebble").toInt());
  } else {
    if(request->params() != 1) return false;
    AsyncWebParameter* p = request->getParam(0);
    if(!cmd.exec(p->name().c_str(), p->value().c_str())) return false;
  }
  request->send(200, "text/plain", "");
  return true;
}

void handleRequest(AsyncWebServerRequest * request) {
  if (!authorized(request)) { request->requestAuthentication(); return; }
  const String &url = request->url();

  if (request->method() == HTTP_POST) {
    if(url=="/upload"){
      if (request->hasParam("plfile", true, true))      { netserver.importRequest = IMPL;   request->send(200); return; }
      if (request->hasParam("wifile", true, true))      { netserver.importRequest = IMWIFI; request->send(200); return; }
    }
    if(url=="/update" && request->hasParam("update", true, true)){
      const bool ok = !Update.hasError();
      AsyncWebServerResponse *response = request->beginResponse(200, "text/plain; charset=utf-8", ok ? String("OK") : updateError());
      response->addHeader("Connection", "close");
      request->send(response);
      if(ok) shouldReboot = true;
      else display.putRequest(NEWMODE, PLAYER);
      return;
    }
  } else if (request->method() == HTTP_GET) {
    if(url=="/") {
      if(request->params() == 0) {
        AsyncWebServerResponse *response = request->beginResponse_P(200, "text/html; charset=utf-8", webpage_gz, webpage_gz_len);
        response->addHeader("Content-Encoding", "gzip");
        response->addHeader("Cache-Control", "no-cache");
        request->send(response);
        return;
      }
      if(network.status == CONNECTED && execParams(request)) return;
    }
    if(isDataFile(url)) {
#ifdef MQTT_ROOT_TOPIC
      while (mqttplaylistblock) vTaskDelay(5);
#endif
      netserver.sendFile(request, url==PLAYLIST_PATH && config.getMode()==PM_SDCARD ? PLAYLIST_SD_PATH : url.c_str());
      return;
    }
    if(url=="/emergency") { request->send_P(200, "text/html", emergency_form); return; }
    if(url=="/settings.html" || url=="/update.html" || url=="/index.html") { request->redirect("/"); return; }
    if(url=="/favicon.ico") { request->send(204); return; }
  }
  request->send(404, "text/plain", "Not found");
}
