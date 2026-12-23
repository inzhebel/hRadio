#ifndef player_h
#define player_h

#if I2S_DOUT!=255 || I2S_INTERNAL
  #include "../audioI2S/AudioEx.h"
#else
  #include "../audioVS1053/audioVS1053Ex.h"
#endif

#ifndef PLQ_SEND_DELAY
  #define PLQ_SEND_DELAY pdMS_TO_TICKS(1000) //portMAX_DELAY
#endif

enum playerRequestType_e : uint8_t { PR_PLAY = 1, PR_STOP = 2, PR_PREV = 3, PR_NEXT = 4, PR_VOL = 5, PR_TOGGLE = 9 };
struct playerRequestParams_t
{
  playerRequestType_e type;
  int payload;
};

enum plStatus_e : uint8_t{ PLAYING = 1, STOPPED = 2 };

class Player: public Audio {
  private:
    uint32_t    _volTicks;   /* delayed volume save  */
    bool        _volTimer;   /* delayed volume save  */
    plStatus_e  _status;
    //char        _plError[PLERR_LN];
  private:
    void _stop(bool alreadyStopped = false);
    void _play(uint16_t stationId);
    void _loadVol(uint8_t volume);
    bool _hasError;
    volatile bool _want = false;     // ma grać; po zerwaniu strumienia radio próbuje samo
    uint32_t _retryAt = 0;
    volatile uint32_t _playingSince = 0;
    uint8_t  _retries = 0;
    void _scheduleRetry();
  public:
    bool lockOutput = true;
    volatile bool connproc = true;
  public:
    Player();
    void init();
    void loop();
    void setError();
    void setError(const char *e);
    //bool hasError() { return strlen(_plError)>0; }
    void sendCommand(playerRequestParams_t request);
    void resetQueue();
    plStatus_e status() { return _status; }
    void prev();
    void next();
    void toggle();
    bool wantsPlay() { return _want; }
    uint32_t playingSince() { return _playingSince; }
    void stepVol(bool up);
    void setVol(uint8_t volume);
    uint8_t volToI2S(uint8_t volume);
    void stopInfo();
    void setOutputPins(bool isPlaying);
};

extern Player player;

extern __attribute__((weak)) void player_on_start_play();
extern __attribute__((weak)) void player_on_stop_play();
extern __attribute__((weak)) void player_on_track_change();
extern __attribute__((weak)) void player_on_station_change();

#endif
