#ifndef netserver_h
#define netserver_h
#include "../AsyncWebServer/ESPAsyncWebServer.h"

enum requestType_e : uint8_t { STARTERLIST, PLAYLISTSAVED, STATION, TITLE, VOLUME, NRSSI, BITRATE, MODE, EQUALIZER, GETINDEX, GETSYSTEM, GETABOUT, GETNETS };
enum import_e      : uint8_t { IMDONE=0, IMPL=1, IMWIFI=2 };

struct nsRequestParams_t
{
  requestType_e type;
  uint8_t clientId;
};

class NetServer {
  public:
    volatile import_e importRequest;
    volatile bool resumePlay = false;   // wznowić granie po zapisaniu listy stacji
    char chunkedPathBuffer[40];
    char nsBuf[BUFLEN], nsBuf2[BUFLEN];
  public:
    NetServer() {};
    bool begin(bool quiet=false);
    void loop();
    void requestOnChange(requestType_e request, uint8_t clientId);
    void setRSSI(int val) { rssi = val; };
    int  getRSSI()        { return rssi; };
    void sendFile(AsyncWebServerRequest *request, const char * path);
    void onWsMessage(void *arg, uint8_t *data, size_t len, uint8_t clientId);
    void resetQueue();
    void sendSystem(AsyncWebServerRequest *request);
  private:
    QueueHandle_t nsQueue = NULL;
    char _wscmd[65], _wsval[65];
    char wsBuf[BUFLEN*3];
    int rssi = 0;
    bool importPlaylist();
    static size_t sendFileCallback(uint8_t* buffer, size_t maxLen, size_t index);
    void processQueue();
    void _systemJson(char *out, size_t size);
    void _playlistSaved();
    int _readPlaylistLine(File &file, char * line, size_t size);
};

extern NetServer netserver;
extern AsyncWebSocket websocket;

#endif
