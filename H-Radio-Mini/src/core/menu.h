#ifndef menu_h
#define menu_h
#include <stddef.h>
#include <stdint.h>

/* Menu na LCD. Górny wiersz: gdzie jesteś albo co zmieniasz; dolny: wskazana pozycja albo wartość.
   Gałką steruje controls.cpp, rysuje display.cpp przez menuText(). */
enum menuResult_e : uint8_t { MENU_STAY, MENU_CLOSE, MENU_WIFI, MENU_TRIAL };

void menuOpen();
void menuOpenTest();             // powrót z próby wpisywania hasła
void menuTurn(bool forward);
menuResult_e menuClick();
void menuText(char *top, size_t topSize, char *bottom, size_t bottomSize);

#endif
