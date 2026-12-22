#ifndef lcdtext_h
#define lcdtext_h
#include <stddef.h>
#include <stdint.h>

/* Polskie litery mają kody PL_FIRST..PL_FIRST+PL_COUNT-1. Ich kształty są w plGlyph;
   LCD mieści naraz 8 własnych znaków, więc display.cpp wgrywa te, które są na ekranie. */
#define PL_FIRST 0x80
#define PL_COUNT 18
extern const uint8_t plGlyph[PL_COUNT][8];
extern const char    plPlain[PL_COUNT+1];   // odpowiedniki bez ogonków

/* UTF-8 -> jeden bajt na znak: ASCII i kody polskich liter.
   Inne łacińskie znaki tracą znaki diakrytyczne, cyrylica jest transliterowana.
   Zwraca długość wyniku. */
size_t lcdText(const char *utf8, char *out, size_t outSize);

/* Kopiuje tekst jako zawartość napisu JSON: ucieka cudzysłowy, ukośniki i znaki
   sterujące, a bajty, które nie są poprawnym UTF-8, zamienia na '?'
   (przeglądarka zrywa WebSocket po błędnym UTF-8). */
size_t jsonText(const char *in, char *out, size_t outSize);

#endif
