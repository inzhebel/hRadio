#ifndef wifimenu_h
#define wifimenu_h
#include <stddef.h>

/* Konfiguracja WiFi samą gałką: telefon / ręczne hasło / zapisane sieci.
   Na radiu bez połączenia to menu jest ekranem podstawowym. */
void wifiMenuOpen();
bool wifiMenuActive();
bool wifiMenuIdle();                 // radio bez sieci i nikt od 30 s niczego nie wybiera
void wifiMenuTurn(int delta);
void wifiMenuClick();
void wifiMenuHold();
void wifiMenuLoop();
void wifiMenuText(char *top, size_t topSize, char *bottom, size_t bottomSize);

#endif
