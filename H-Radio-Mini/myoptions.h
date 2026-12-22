#ifndef myoptions_h
#define myoptions_h

/* Ustawienia mojego radia. Pełna lista opcji: examples/myoptions.h.
   Nie wpisuj tu haseł: ten plik trafia do repozytorium. */

/*  GAŁKA  */
#define ENC_BTNL              33            /*  CLK  */
#define ENC_BTNR              32            /*  DT  */
#define ENC_BTNB              35            /*  SW; pin bez wewnętrznego podciągania  */
#define ENC_INTERNALPULLUP    false

/*  LCD 1602 I2C  */
#define I2C_SDA               19
#define I2C_SCL               21
#define SCREEN_ADDRESS        0x27

/*  PRZETWORNIK I2S  */
#define I2S_DOUT              26            /*  DIN  */
#define I2S_BCLK              25            /*  BCK  */
#define I2S_LRC               27            /*  LCK  */

#endif
