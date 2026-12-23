#ifndef menu_h
#define menu_h
#include <stddef.h>
#include <stdint.h>

/* Menu na LCD. W < > stoi to, co zmienia gałka: pozycja albo wartość.
   Gałką steruje controls.cpp, rysuje display.cpp przez menuText(). */
enum menuResult_e : uint8_t { MENU_STAY, MENU_CLOSE, MENU_WIFI };

void menuOpen();
void menuTurn(bool forward);
menuResult_e menuClick();
void menuChoice(char *out, size_t size, const char *text);     // "< tekst >"
void menuText(char *top, size_t topSize, char *bottom, size_t bottomSize);

#endif
