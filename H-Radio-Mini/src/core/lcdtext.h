#ifndef lcdtext_h
#define lcdtext_h
#include <stddef.h>

/* UTF-8 -> znaki, które potrafi pokazać HD44780 (ASCII).
   Polskie i inne łacińskie znaki tracą ogonki, cyrylica jest transliterowana.
   Zwraca długość wyniku. */
size_t lcdText(const char *utf8, char *out, size_t outSize);

/* Kopiuje tekst jako zawartość napisu JSON: ucieka cudzysłowy, ukośniki i znaki
   sterujące, a bajty, które nie są poprawnym UTF-8, zamienia na '?'
   (przeglądarka zrywa WebSocket po błędnym UTF-8). */
size_t jsonText(const char *in, char *out, size_t outSize);

#endif
