#ifndef myoptions_h
#define myoptions_h

/*
  H-Radio Mini - konfiguracja
  ESP32 HW-394 + LCD 1602 I2C (PCF8574) + DAC HW-936 (UDA1334A) + enkoder

  Ten plik trafia do repozytorium. Jeśli będzie ono publiczne, nie zostawiaj tu prawdziwych haseł.
*/

/* ---------- PODŁĄCZENIE ---------- */

/* Wyświetlacz LCD 16x2 przez I2C */
#define I2C_SDA               19      // P5, pomarańczowy
#define I2C_SCL               21      // P5, żółty
#define SCREEN_ADDRESS        0x27    // gdy ekran świeci, ale jest pusty, spróbuj 0x3F

/* DAC HW-936 (UDA1334A) przez I2S */
#define I2S_LRC               27      // P2 -> WSEL, zielony
#define I2S_DOUT              26      // P2 -> DIN,  niebieski
#define I2S_BCLK              25      // P2 -> BCLK, fioletowy

/* Gałka. Jeśli kierunek jest odwrotny, zamień 33 i 32. */
#define ENC_BTNL              33      // P3 -> S1,  niebieski
#define ENC_BTNR              32      // P3 -> S2,  zielony
#define ENC_BTNB              35      // P3 -> KEY, żółty
#define ENC_INTERNALPULLUP    false   // moduł ma własne rezystory 10k
//#define ENC_HALFQUARD       true    // odkomentuj, jeśli kroki są nierówne

/* ---------- OPCJE KOMPILACJI ---------- */

/* Serwer telnet (port 23). Nie ma hasła: każdy w sieci może sterować radiem i odczytać hasła WiFi.
   Bez niego te same polecenia działają przez kabel USB (115200). */
#define USE_TELNET            false

/* Sieć, którą radio tworzy, gdy nie zna żadnego WiFi. Hasło: 8-63 znaki albo "" (sieć otwarta). */
#define AP_SSID               "hRadio"
#define AP_PASSWORD           "12345987"

/* Domyślny adres w sieci: hradio.local. Nazwa zmieniona na stronie WWW ma pierwszeństwo. */
#define APP_HOST              "hradio"

/* Hasło do strony WWW i plików z hasłami WiFi: usuń // z obu wierszy, aby włączyć.
   Nie chroni samych poleceń (np. zmiany stacji) przed kimś, kto zna ich format. */
//#define HTTP_USER           "radio"
//#define HTTP_PASS           "zmien-mnie"

/* Czasy w milisekundach */
#define STATION_SELECT_DELAY  2000    // od ostatniego obrotu do włączenia stacji; 0 = tylko kliknięciem
#define LCD_PAGE_TIME         2500    // na każdy fragment długiego tekstu
#define MENU_TIMEOUT          20000   // bezczynność, po której menu się zamyka
#define SPLASH_TIME           1500    // ekran powitalny

#endif
