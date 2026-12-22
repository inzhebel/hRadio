#include "Arduino.h"
#include "WiFi.h"
#include "wifiscan.h"

uint8_t collectNetworks(int count, found_t *found) {
  uint8_t n = 0;
  for(int i=0; i<count; i++){
    const String name = WiFi.SSID(i);
    if(name.length()==0 || name.length()>32) continue;
    const int8_t rssi = WiFi.RSSI(i);
    int at = -1;
    for(uint8_t k=0; k<n; k++) if(strcmp(found[k].ssid, name.c_str())==0) at = k;
    if(at >= 0) { if(rssi <= found[at].rssi) continue; }
    else if(n < MAX_FOUND) at = n++;
    else { at = n-1; if(rssi <= found[at].rssi) continue; }
    strlcpy(found[at].ssid, name.c_str(), sizeof(found[at].ssid));
    found[at].rssi = rssi;
    found[at].open = WiFi.encryptionType(i) == WIFI_AUTH_OPEN;
    while(at > 0 && found[at-1].rssi < found[at].rssi) { const found_t t = found[at]; found[at] = found[at-1]; found[at-1] = t; at--; }
  }
  WiFi.scanDelete();
  return n;
}

const char *signalName(int rssi) {
  return rssi >= -65 ? "dobry" : rssi >= -75 ? "średni" : "słaby";
}
