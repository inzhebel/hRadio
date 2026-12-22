#ifndef timekeeper_h
#define timekeeper_h
#pragma once
#include <stdint.h>

/* Odliczanie zdarzeń okresowych i opóźnionych. Zegara i synchronizacji czasu tu nie ma. */
class TimeKeeper {
  public:
    void loop0();   // rdzeń 0 (DspTask)
    void loop1();   // rdzeń 1 (odtwarzacz)
    void waitAndReturnPlayer(uint8_t time_s);
    void waitAndDo(uint32_t time_s, void (*callback)());
  private:
    volatile uint32_t _returnPlayerTime = 0, _doAfterTime = 0;
    void (*_aftercallback)() = nullptr;
    void _upRSSI();
    void _returnPlayer();
    void _doAfterWait();
};

extern TimeKeeper timekeeper;

#endif
