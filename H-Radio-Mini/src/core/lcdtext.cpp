#include "lcdtext.h"
#include <stdint.h>
#include <string.h>

/* Dekoduje jeden znak. Zwraca liczbę bajtów albo 0, gdy to nie jest poprawny UTF-8. */
static uint8_t decode(const char *s, uint32_t &cp) {
  const uint8_t *p = (const uint8_t *)s;
  uint8_t n;
  uint32_t min;
  if (p[0] < 0x80) { cp = p[0]; return 1; }
  if ((p[0] & 0xE0) == 0xC0)      { n = 2; cp = p[0] & 0x1F; min = 0x80; }
  else if ((p[0] & 0xF0) == 0xE0) { n = 3; cp = p[0] & 0x0F; min = 0x800; }
  else if ((p[0] & 0xF8) == 0xF0) { n = 4; cp = p[0] & 0x07; min = 0x10000; }
  else return 0;
  for (uint8_t i = 1; i < n; i++) {
    if ((p[i] & 0xC0) != 0x80) return 0;   // zatrzymuje się też na '\0'
    cp = (cp << 6) | (p[i] & 0x3F);
  }
  if (cp < min || cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF)) return 0;
  return n;
}

static const uint16_t plCode[PL_COUNT] = { 0x0105, 0x0107, 0x0119, 0x0142, 0x0144, 0x00F3, 0x015B, 0x017A, 0x017C, 0x0104, 0x0106, 0x0118, 0x0141, 0x0143, 0x00D3, 0x015A, 0x0179, 0x017B };
const char plPlain[PL_COUNT+1] = "acelnoszzACELNOSZZ";
const uint8_t plGlyph[PL_COUNT][8] = {
  { 0b00000, 0b00000, 0b01110, 0b00001, 0b01111, 0b10001, 0b01111, 0b00010 },  // ą
  { 0b00010, 0b00100, 0b01110, 0b10000, 0b10000, 0b10001, 0b01110, 0b00000 },  // ć
  { 0b00000, 0b00000, 0b01110, 0b10001, 0b11111, 0b10000, 0b01110, 0b00010 },  // ę
  { 0b01100, 0b00100, 0b00110, 0b00100, 0b01100, 0b00100, 0b01110, 0b00000 },  // ł
  { 0b00010, 0b00100, 0b10110, 0b11001, 0b10001, 0b10001, 0b10001, 0b00000 },  // ń
  { 0b00010, 0b00100, 0b01110, 0b10001, 0b10001, 0b10001, 0b01110, 0b00000 },  // ó
  { 0b00010, 0b00100, 0b01110, 0b10000, 0b01110, 0b00001, 0b11110, 0b00000 },  // ś
  { 0b00010, 0b00100, 0b11111, 0b00010, 0b00100, 0b01000, 0b11111, 0b00000 },  // ź
  { 0b00100, 0b00000, 0b11111, 0b00010, 0b00100, 0b01000, 0b11111, 0b00000 },  // ż
  { 0b01110, 0b10001, 0b10001, 0b11111, 0b10001, 0b10001, 0b10001, 0b00010 },  // Ą
  { 0b00010, 0b00100, 0b01110, 0b10001, 0b10000, 0b10000, 0b10001, 0b01110 },  // Ć
  { 0b11111, 0b10000, 0b10000, 0b11110, 0b10000, 0b10000, 0b11111, 0b00010 },  // Ę
  { 0b01000, 0b01000, 0b01010, 0b01100, 0b11000, 0b01000, 0b01111, 0b00000 },  // Ł
  { 0b00010, 0b00100, 0b10001, 0b11001, 0b10101, 0b10011, 0b10001, 0b10001 },  // Ń
  { 0b00010, 0b00100, 0b01110, 0b10001, 0b10001, 0b10001, 0b10001, 0b01110 },  // Ó
  { 0b00010, 0b00100, 0b01111, 0b10000, 0b01110, 0b00001, 0b00001, 0b11110 },  // Ś
  { 0b00010, 0b00100, 0b11111, 0b00010, 0b00100, 0b01000, 0b10000, 0b11111 },  // Ź
  { 0b00100, 0b00000, 0b11111, 0b00010, 0b00100, 0b01000, 0b10000, 0b11111 },  // Ż
};

static char polish(uint32_t cp) {
  for (uint8_t i = 0; i < PL_COUNT; i++) if (plCode[i] == cp) return (char)(PL_FIRST + i);
  return 0;
}

/* U+00C0..U+00FF */
static const char *const latin1[] = {
  "A","A","A","A","A","A","AE","C","E","E","E","E","I","I","I","I",
  "D","N","O","O","O","O","O","x","O","U","U","U","U","Y","Th","ss",
  "a","a","a","a","a","a","ae","c","e","e","e","e","i","i","i","i",
  "d","n","o","o","o","o","o","/","o","u","u","u","u","y","th","y"
};
/* U+0100..U+017F */
static const char latinA[] =
  "AaAaAaCcCcCcCcDdDdEeEeEeEeEeGgGgGgGgHhHhIiIiIiIiIiIiJjKkkLlLlLlL"
  "lLlNnNnNnnNnOoOoOoOoRrRrRrSsSsSsSsTtTtTtUuUuUuUuUuUuWwYyYZzZzZzs";
/* U+0430..U+044F */
static const char *const cyr[] = {
  "a","b","v","g","d","e","zh","z","i","y","k","l","m","n","o","p",
  "r","s","t","u","f","h","ts","ch","sh","shch","'","y","'","e","yu","ya"
};

size_t lcdText(const char *s, char *out, size_t outSize) {
  size_t o = 0;
  if (outSize == 0) return 0;
  while (*s) {
    uint32_t cp;
    uint8_t n = decode(s, cp);
    char one[2] = { '?', 0 };
    const char *t = one;
    bool upper = false;
    if (n == 0) { n = 1; }
    else if (cp < 0x20 || cp == 0x7F || cp == 0xA0) one[0] = ' ';
    else if (cp == '\\') one[0] = '/';          // w ROM A00 w tym miejscu jest znak jena
    else if (cp == '~')  one[0] = '-';          // a tu strzałka
    else if (cp < 0x7F)  one[0] = (char)cp;
    else if (polish(cp)) one[0] = polish(cp);
    else if (cp == 0xB0) one[0] = (char)0xDF;   // stopień
    else if (cp >= 0xC0 && cp <= 0xFF)   t = latin1[cp - 0xC0];
    else if (cp >= 0x100 && cp <= 0x17F) one[0] = latinA[cp - 0x100];
    else if (cp >= 0x218 && cp <= 0x21B) one[0] = "SsTt"[cp - 0x218];
    else if (cp >= 0x410 && cp <= 0x42F) { t = cyr[cp - 0x410]; upper = true; }
    else if (cp >= 0x430 && cp <= 0x44F) t = cyr[cp - 0x430];
    else if (cp == 0x401) { t = "yo"; upper = true; }
    else if (cp == 0x451) t = "yo";
    else if (cp >= 0x300 && cp <= 0x36F) t = "";   // znaki łączące
    else if (cp >= 0x2010 && cp <= 0x2015) one[0] = '-';
    else if (cp >= 0x2018 && cp <= 0x201B) one[0] = '\'';
    else if (cp >= 0x201C && cp <= 0x201F) one[0] = '"';
    else if (cp == 0x2022 || cp == 0xB7) one[0] = '*';
    else if (cp == 0x2026) t = "...";
    s += n;
    size_t len = strlen(t);
    if (o + len >= outSize) break;
    for (size_t i = 0; i < len; i++) {
      char c = t[i];
      if (upper && i == 0 && c >= 'a' && c <= 'z') c -= 32;
      out[o++] = c;
    }
  }
  out[o] = 0;
  return o;
}

size_t jsonText(const char *s, char *out, size_t outSize) {
  size_t o = 0;
  if (outSize == 0) return 0;
  while (*s) {
    uint32_t cp;
    uint8_t n = decode(s, cp);
    char buf[4];
    uint8_t len;
    if (n == 0)                       { buf[0] = '?';  len = 1; n = 1; }
    else if (cp == '"' || cp == '\\') { buf[0] = '\\'; buf[1] = (char)cp; len = 2; }
    else if (cp < 0x20)               { buf[0] = ' ';  len = 1; }
    else                              { memcpy(buf, s, n); len = n; }
    if (o + len >= outSize) break;
    memcpy(out + o, buf, len);
    o += len;
    s += n;
  }
  out[o] = 0;
  return o;
}
