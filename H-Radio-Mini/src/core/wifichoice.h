#ifndef wifichoice_h
#define wifichoice_h
#include <stdint.h>

/* Kolejność prób połączenia z zapisanymi sieciami.
   rssi[i]: siła sygnału sieci i (0 = nie widać). Kolejność na liście to pierwszeństwo:
   1. sieci o dobrym sygnale (>= good) w kolejności z listy,
   2. pozostałe widoczne, od najsilniejszej,
   3. niewidoczne (mogą być ukryte), w kolejności z listy. */
inline void wifiOrder(const int8_t *rssi, uint8_t count, int8_t good, uint8_t *order) {
  uint8_t n = 0;
  for(uint8_t i=0; i<count; i++) if(rssi[i] && rssi[i] >= good) order[n++] = i;
  const uint8_t weak = n;
  for(uint8_t i=0; i<count; i++) if(rssi[i] && rssi[i] < good){
    uint8_t at = n++;
    while(at > weak && rssi[order[at-1]] < rssi[i]) { order[at] = order[at-1]; at--; }
    order[at] = i;
  }
  for(uint8_t i=0; i<count; i++) if(!rssi[i]) order[n++] = i;
}

#endif
