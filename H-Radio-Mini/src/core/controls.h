#ifndef controls_h
#define controls_h
#include "common.h"

/* Jedna gałka (enkoder z przyciskiem):
     obrót               - wybór stacji
     wciśnięcie + obrót  - głośność
     kliknięcie          - start/stop, a podczas wybierania: zatwierdzenie stacji
     przytrzymanie       - menu (adres IP, ustawienia); w menu: wyjście
     dwuklik             - przełączenie radio/karta SD (tylko gdy skonfigurowano SDC_CS) */
void initControls();
void loopControls();
void setEncAcceleration(uint16_t acc);

extern __attribute__((weak)) void ctrls_on_loop();

#endif
