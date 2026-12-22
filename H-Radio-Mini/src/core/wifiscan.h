#ifndef wifiscan_h
#define wifiscan_h
#include <stdint.h>

#define MAX_FOUND 15
struct found_t { char ssid[33]; int8_t rssi; bool open; };

/* Przepisuje wynik WiFi.scanNetworks(): każda nazwa raz (najsilniejszy nadajnik), od najsilniejszej. */
uint8_t collectNetworks(int count, found_t *found);
const char *signalName(int rssi);      // "dobry", "średni", "słaby"

#endif
