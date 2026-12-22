#ifndef optionschecker_h
#define optionschecker_h

#if ENC_BTNL==255 || ENC_BTNR==255 || ENC_BTNB==255
#  error USTAW PINY GALKI: ENC_BTNL, ENC_BTNR I ENC_BTNB W PLIKU myoptions.h
#endif

#if REAL_LEDBUILTIN==VS1053_RST
#  error LED_BUILTIN IS THE SAME AS VS1053_RST. Check it in myoptions.h
#endif

#if (I2S_DOUT!=255) && (VS1053_CS!=255)
#  error YOU MUST CHOOSE BETWEEN I2S DAC AND VS1053 BY DISABLING THE SECOND MODULE IN THE myoptions.h
#endif

#if !(defined(ARDUINO_ESP32_DEV) || defined(ARDUINO_ESP32S3_DEV) || defined(ARDUINO_ESP32C3_DEV))
#  error ONLY MODULES "ESP32 Dev Module", "ESP32 Wrover Module" AND "ESP32 S3 Dev Module" ARE SUPPORTED. PLEASE SELECT ONE OF THEM IN THE MENU >> TOOLS >> BOARD
#endif

static_assert(sizeof(AP_SSID) > 1 && sizeof(AP_SSID) <= 33, "AP_SSID w myoptions.h: nazwa sieci musi miec od 1 do 32 znakow");
static_assert(sizeof(AP_PASSWORD) == 1 || (sizeof(AP_PASSWORD) >= 9 && sizeof(AP_PASSWORD) <= 64), "AP_PASSWORD w myoptions.h: haslo musi miec od 8 do 63 znakow (albo \"\" dla sieci otwartej)");
static_assert(sizeof(APP_HOST) > 1 && sizeof(APP_HOST) <= 24, "APP_HOST w myoptions.h: nazwa musi miec od 1 do 23 znakow");

#endif


