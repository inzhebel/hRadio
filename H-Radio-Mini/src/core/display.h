#ifndef display_h
#define display_h
#include "Arduino.h"
#include "common.h"

#define LCD_COLS 16
#define LCD_ROWS 2

/* Ekran LCD 1602 na I2C. Do samego wyświetlacza pisze wyłącznie zadanie DspTask;
   reszta programu wysyła mu polecenia przez putRequest(). */
class Display {
  public:
    volatile uint16_t currentPlItem = 0;   // stacja wskazana na liście
  public:
    void init();
    void loop();
    bool ready() { return _ready; }
    displayMode_e mode() { return _mode; }
    void putRequest(displayRequestType_e type, int payload=0);
    void resetQueue();
    bool deepsleep();
    void wakeup();
  private:
    struct Line {
      char     text[BUFLEN*2];
      uint16_t len;
      uint16_t pos;
      uint32_t next;
    };
    volatile displayMode_e _mode = PLAYER;
    volatile bool _ready = false;
    volatile bool _wantOn = true, _isOn = true;
    bool _started = false;
    bool _formatShown = false;             // przez chwilę po włączeniu stacji: format zamiast tytułu
    uint32_t _formatPlay = 0, _formatAt = 0;
    Line _line[LCD_ROWS];
    char _shown[LCD_ROWS][LCD_COLS];       // co jest teraz w pamięci LCD
    char _slot[8];                         // polska litera wgrana do każdego z 8 własnych znaków (0 = brak)
    void _set(uint8_t row, const char *utf8);
    void _setRaw(uint8_t row, const char *ascii);
    void _render();
    void _loadPolish(char frame[LCD_ROWS][LCD_COLS]);
    void _handle(const requestParams_t &request);
    void _start();
    void _draw();
    void _drawVolume();
    void _drawPlayer();
    bool _formatTime();
    void _drawStation();
    void _drawMenu();
    void _createDspTask();
};

extern Display display;

#endif
