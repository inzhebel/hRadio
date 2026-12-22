#ifndef myoptions_h
#define myoptions_h

/* Skopiuj ten plik do katalogu yoRadio/ (obok yoRadio.ino) i wpisz swoje piny. */

/*  GAŁKA (enkoder z przyciskiem) - wymagane  */
#define ENC_BTNL              32            /*  CLK. Jeśli gałka działa odwrotnie, zamień ENC_BTNL z ENC_BTNR */
#define ENC_BTNR              33            /*  DT  */
#define ENC_BTNB              14            /*  SW (przycisk)  */
//#define ENC_INTERNALPULLUP  true          /*  false dla pinów 34-39: nie mają wewnętrznego podciągania  */
//#define ENC_HALFQUARD       false         /*  false / true / 255: zmień, gdy jeden ząbek daje 0 lub 2 kroki  */
//#define STATION_SELECT_DELAY 2000         /*  ms od ostatniego obrotu do włączenia stacji; 0 = tylko kliknięciem  */

/*  WYŚWIETLACZ LCD 1602 I2C  */
//#define I2C_SDA             21
//#define I2C_SCL             22
//#define SCREEN_ADDRESS      0x27          /*  gdy ekran świeci, ale jest pusty, spróbuj 0x3F  */
//#define LCD_SCROLL_DELAY    2000          /*  ms postoju przed przewijaniem długiego tekstu  */
//#define LCD_SCROLL_STEP     350           /*  ms na znak  */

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

/*  KARTA SD (SCK 18, MISO 19, MOSI 23) - opcjonalnie; dwuklik gałki przełącza radio/SD  */
//#define SDC_CS              255

/*  INNE  */
//#define LED_BUILTIN         255
//#define MUTE_PIN            255           /*  wyciszanie wzmacniacza, gdy radio nie gra  */
//#define MUTE_VAL            HIGH
//#define WAKE_PIN            ENC_BTNB      /*  wybudzanie z uśpienia  */
//#define HTTP_USER           "user"        /*  hasło na stronę WWW  */
//#define HTTP_PASS           "password"

#endif
