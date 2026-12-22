#ifndef myoptions_h
#define myoptions_h

/* Skopiuj ten plik do katalogu H-Radio-Mini/ (obok H-Radio-Mini.ino) i wpisz swoje piny. */

/*  GAŁKA (enkoder z przyciskiem) - wymagane  */
#define ENC_BTNL              32            /*  CLK. Jeśli gałka działa odwrotnie, zamień ENC_BTNL z ENC_BTNR */
#define ENC_BTNR              33            /*  DT  */
#define ENC_BTNB              14            /*  SW (przycisk)  */
//#define ENC_INTERNALPULLUP  true          /*  false dla pinów 34-39: nie mają wewnętrznego podciągania  */
//#define ENC_HALFQUARD       false         /*  false / true / 255: zmień, gdy jeden ząbek daje 0 lub 2 kroki  */

/*  WYŚWIETLACZ LCD 1602 I2C  */
//#define I2C_SDA             21
//#define I2C_SCL             22
//#define SCREEN_ADDRESS      0x27          /*  gdy ekran świeci, ale jest pusty, spróbuj 0x3F  */

/*  PRZETWORNIK I2S (PCM5102, MAX98357...)  */
//#define I2S_DOUT            27            /*  DIN. 255, gdy używasz VS1053  */
//#define I2S_BCLK            26            /*  BCK / BCLK  */
//#define I2S_LRC             25            /*  LCK / LRC / WSEL  */
//#define PLAYER_FORCE_MONO   false

/*  albo VS1053 (SCK 18, MISO 19, MOSI 23)  */
//#define VS1053_CS           255
//#define VS1053_DCS          25
//#define VS1053_DREQ         26
//#define VS1053_RST          -1

/*  INNE  */
//#define LED_BUILTIN         255
//#define MUTE_PIN            255           /*  wyciszanie wzmacniacza, gdy radio nie gra  */
//#define MUTE_VAL            HIGH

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
