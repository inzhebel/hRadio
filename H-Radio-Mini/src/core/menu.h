#ifndef menu_h
#define menu_h
#include <stddef.h>

/* Menu na LCD: górny wiersz to nazwa pozycji, dolny to jej wartość.
   Zmianami steruje controls.cpp, a rysuje display.cpp przez menuText(). */
void menuOpen();                 // od pierwszej pozycji
void menuTurn(bool forward);     // następna pozycja albo zmiana wartości
bool menuClick();                // false = wyjście z menu
bool menuOnWifi();               // wskazana jest sieć WiFi (kliknięcie otwiera wifimenu)
void menuText(char *title, size_t titleSize, char *value, size_t valueSize);

#endif
