#ifndef texts_h
#define texts_h
/* Teksty na LCD (i w tytule na stronie WWW). Pisz normalnie po polsku:
   na wyświetlaczu znaki diakrytyczne są zamieniane na litery ASCII (lcdtext.cpp). */
namespace LANG {
  const char const_PlReady[]   = "[gotowe]";
  const char const_PlStopped[] = "[stop]";
  const char const_PlPlaying[] = "[gra]";
  const char const_PlConnect[] = "[łączenie]";
  const char const_Volume[]    = "Głośność";
  const char const_Station[]   = "Stacja";
  const char const_Lost[]      = "Brak WiFi";
  const char const_LostSub[]   = "łączę ponownie";
  const char const_Update[]    = "Aktualizacja";
  const char const_UpdateSub[] = "nie wyłączaj";
  const char const_Sleep[]     = "Uśpienie";
  const char const_Sd[]        = "Czytam kartę SD";
  const char const_BootWifi[]  = "WiFi: ";
}
#endif
