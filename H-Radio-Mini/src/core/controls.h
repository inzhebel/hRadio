#ifndef controls_h
#define controls_h
#include "common.h"

/* Jedna gałka (enkoder z przyciskiem):
     obrót                - wybór stacji (w menu: następna pozycja)
     krótkie naciśnięcie  - menu (w menu: wybór; przy wybieraniu stacji: włącz od razu)
     długie naciśnięcie   - głośność (w menu: wyjście)
     bez połączenia gałka obsługuje menu WiFi (wifimenu.cpp) */
void initControls();
void loopControls();
void setEncAcceleration(uint16_t acc);

extern __attribute__((weak)) void ctrls_on_loop();

#endif
