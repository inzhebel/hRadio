#ifndef wifimenu_h
#define wifimenu_h
#include <stddef.h>

/* Konfiguracja WiFi samą gałką: telefon / ręczne hasło / zapisane sieci.
   Na radiu bez połączenia to menu jest ekranem podstawowym. */
void wifiMenuOpen();
bool wifiMenuActive();
bool wifiMenuIdle();                 // radio bez sieci i nikt od 30 s niczego nie wybiera
bool wifiMenuScanning();
enum wifiState_e { WIFI_IDLE, WIFI_CONNECTING, WIFI_DONE, WIFI_FAILED };
wifiState_e wifiMenuState();
void wifiMenuPending();           // zlecenie ze strony przyjęte: stary wynik nieaktualny
void wifiMenuConnect(const char *name, const char *password);   // próba połączenia zlecona ze strony WWW
void wifiMenuTrial();                 // próba wpisywania hasła: nic nie łączy ani nie zapisuje
bool wifiMenuTrialEnded();            // true raz po zakończeniu próby
bool wifiMenuRaw();                   // dolny wiersz ma już kody LCD, nie UTF-8
void wifiMenuTurn(int delta);
void wifiMenuClick();
void wifiMenuHold();
void wifiMenuLoop();
void wifiMenuText(char *top, size_t topSize, char *bottom, size_t bottomSize);

#endif
