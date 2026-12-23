#include "options.h"
#include "Arduino.h"
#include "WiFi.h"
#include "config.h"
#include "display.h"
#include "player.h"
#include "network.h"
#include "netserver.h"
#include "timekeeper.h"
#include "lcdtext.h"
#include "texts.h"
#include "menu.h"
#include "wifimenu.h"
#include "../pluginsManager/pluginsManager.h"
#include "../LiquidCrystalI2C/LiquidCrystalI2CEx.h"

#ifndef CORE_STACK_SIZE
  #define CORE_STACK_SIZE  1024*5
#endif
#ifndef DSP_TASK_PRIORITY
  #define DSP_TASK_PRIORITY  2
#endif
#ifndef DSP_TASK_CORE_ID
  #define DSP_TASK_CORE_ID  0
#endif
#ifndef DSP_TASK_DELAY
  #define DSP_TASK_DELAY pdMS_TO_TICKS(10)
#endif
#ifndef FORMAT_TIME
  #define FORMAT_TIME 3000      // ms pokazywania formatu po włączeniu stacji
#endif
#ifndef DSQ_SEND_DELAY
  #define DSQ_SEND_DELAY  pdMS_TO_TICKS(200)
#endif

Display display;
static LiquidCrystal_I2C lcd(SCREEN_ADDRESS, LCD_COLS, LCD_ROWS, I2C_SDA, I2C_SCL);
static QueueHandle_t displayQueue = NULL;

static void loopDspTask(void * pvParameters){
  while(true){
    timekeeper.loop0();
    display.loop();
  #ifndef NETSERVER_LOOP1
    netserver.loop();
  #endif
    vTaskDelay(DSP_TASK_DELAY);
  }
}

void Display::_createDspTask(){
  xTaskCreatePinnedToCore(loopDspTask, "DspTask", CORE_STACK_SIZE,  NULL,  DSP_TASK_PRIORITY, NULL, DSP_TASK_CORE_ID);
}

void Display::init() {
  Serial.print("##[BOOT]#\tdisplay.init\t");
  lcd.init();
  lcd.backlight();
  memset(_shown, ' ', sizeof(_shown));
  memset(_slot, 0, sizeof(_slot));
  _set(0, APP_NAME);
  _render();
  displayQueue = xQueueCreate( 8, sizeof( requestParams_t ) );
  while(displayQueue==NULL){;}
  _createDspTask();
  Serial.println("done");
}

void Display::putRequest(displayRequestType_e type, int payload){
  if(displayQueue==NULL) return;
  requestParams_t request;
  request.type = type;
  request.payload = payload;
  xQueueSend(displayQueue, &request, DSQ_SEND_DELAY);
}

void Display::resetQueue(){
  if(displayQueue!=NULL) xQueueReset(displayQueue);
}

/* ---------- linie i strony ---------- */

void Display::_setRaw(uint8_t row, const char *ascii) {
  Line &l = _line[row];
  if(strcmp(l.text, ascii)==0) return;       // ten sam tekst: nie wracaj na początek
  strlcpy(l.text, ascii, sizeof(l.text));
  l.len = strlen(l.text);
  l.pos = 0;
  l.next = millis() + LCD_PAGE_TIME;
}

void Display::_set(uint8_t row, const char *utf8) {
  char buf[sizeof(_line[0].text)];
  lcdText(utf8, buf, sizeof(buf));
  _setRaw(row, buf);
}

/* Koniec fragmentu zaczynającego się od pos: do 16 znaków, w miarę możności bez dzielenia słów. */
static uint16_t pageEnd(const char *text, uint16_t len, uint16_t pos) {
  uint16_t end = pos + LCD_COLS;
  if(end >= len) return len;
  if(text[end] == ' ') return end;
  for(uint16_t i=end-1; i>pos; i--) if(text[i] == ' ') return i;
  return end;                                // jedno słowo dłuższe niż ekran
}

/* Długi tekst jest pokazywany nieruchomymi fragmentami. Matryca LCD 1602 reaguje zbyt wolno
   na płynne przesuwanie: kolejne położenia liter nakładają się na siebie. */
void Display::_render() {
  char frame[LCD_ROWS][LCD_COLS];
  for(uint8_t row=0; row<LCD_ROWS; row++){
    Line &l = _line[row];
    uint16_t end = pageEnd(l.text, l.len, l.pos);
    if(l.len > LCD_COLS && (int32_t)(millis() - l.next) >= 0){
      l.pos = end;
      while(l.pos < l.len && l.text[l.pos] == ' ') l.pos++;
      if(l.pos >= l.len) l.pos = 0;
      l.next = millis() + LCD_PAGE_TIME;
      end = pageEnd(l.text, l.len, l.pos);
    }
    for(uint8_t col=0; col<LCD_COLS; col++){
      const uint16_t i = l.pos + col;
      frame[row][col] = i < end ? l.text[i] : ' ';
    }
  }
  _loadPolish(frame);
  for(uint8_t row=0; row<LCD_ROWS; row++){
    uint8_t cursor = 255;
    for(uint8_t col=0; col<LCD_COLS; col++){
      const char c = frame[row][col];
      if(_shown[row][col] == c) continue;    // na I2C idą tylko zmienione znaki
      if(cursor != col) lcd.setCursor(col, row);
      lcd.write((uint8_t)c);
      cursor = col + 1;
      _shown[row][col] = c;
    }
  }
}

static int polishIndex(char c) {
  const int i = (uint8_t)c - PL_FIRST;
  return i >= 0 && i < PL_COUNT ? i : -1;
}

/* Zamienia polskie litery w obrazie na numery własnych znaków LCD (0-7), wgrywając brakujące.
   Gdy na ekranie jest ich więcej niż 8 różnych, nadmiarowe są pokazywane bez ogonków. */
void Display::_loadPolish(char frame[LCD_ROWS][LCD_COLS]) {
  char *cell = &frame[0][0];
  bool used[8] = { false };
  for(uint8_t i=0; i<LCD_ROWS*LCD_COLS; i++)
    if(polishIndex(cell[i]) >= 0) for(uint8_t s=0; s<8; s++) if(_slot[s] == cell[i]) used[s] = true;
  for(uint8_t i=0; i<LCD_ROWS*LCD_COLS; i++){
    const int letter = polishIndex(cell[i]);
    if(letter < 0) continue;
    int8_t slot = -1;
    for(uint8_t s=0; s<8 && slot<0; s++) if(_slot[s] == cell[i]) slot = s;
    for(uint8_t s=0; s<8 && slot<0; s++) if(!used[s]) {
      uint8_t glyph[8];
      memcpy(glyph, plGlyph[letter], sizeof(glyph));
      lcd.createChar(s, glyph);
      _slot[s] = cell[i];
      used[s] = true;
      slot = s;
    }
    cell[i] = slot >= 0 ? (char)slot : plPlain[letter];
  }
}

/* ---------- ekrany ---------- */

void Display::_drawVolume() {
  char buf[LCD_COLS+1], label[LCD_COLS+1];
  const uint8_t percent = (config.store.volume * 100 + 127) / 254;
  lcdText(LANG::const_Volume, label, sizeof(label));
  snprintf(buf, sizeof(buf), "%-11.11s%4d%%", label, percent);
  _setRaw(0, buf);
  const uint8_t bars = (config.store.volume * LCD_COLS + 127) / 254;
  for(uint8_t i=0; i<LCD_COLS; i++) buf[i] = i<bars ? (char)0xFF : ' ';
  buf[LCD_COLS] = 0;
  _setRaw(1, buf);
}

void Display::_drawStation() {
  char buf[32];
  const uint16_t item = currentPlItem;
  snprintf(buf, sizeof(buf), "%s %u/%u", LANG::const_Station, item, config.playlistLength());
  _set(0, config.stationByNum(item));
  _set(1, buf);
}

void Display::_drawMenu() {
  char title[40], value[128];
  if(_mode == WIFIMENU) wifiMenuText(title, sizeof(title), value, sizeof(value));
  else menuText(title, sizeof(title), value, sizeof(value));
  _set(0, title);
  if(_mode == WIFIMENU && wifiMenuRaw()) _setRaw(1, value); else _set(1, value);
}

/* Przez FORMAT_TIME od poznania formatu stacji pokazujemy format, potem tytuł. */
bool Display::_formatTime() {
  if(player.status() != PLAYING) return false;
  const uint32_t play = player.playingSince(), now = millis();
  if(play != _formatPlay) { _formatPlay = play; _formatAt = 0; }
  if(!_formatAt){
    if(!config.station.bitrate || !*config.formatName()) return now - play < FORMAT_TIME;     // stacja mogła nie podać wszystkiego
    _formatAt = now - play < FORMAT_TIME ? now : play;
  }
  return now - _formatAt < FORMAT_TIME;
}

void Display::_drawPlayer() {
  _set(0, config.station.name);
  _formatShown = _formatTime();
  if(player.status() != PLAYING || (config.station.title[0] && !_formatShown)) { _set(1, config.station.title); return; }
  char buf[LCD_COLS+1];
  const char *format = config.formatName();
  if(config.station.bitrate) snprintf(buf, sizeof(buf), "%s%s%u kbps", format, *format ? " " : "", config.station.bitrate);
  else strlcpy(buf, *format ? format : _formatShown ? LANG::const_PlConnect : LANG::const_PlPlaying, sizeof(buf));
  _set(1, buf);
}

void Display::_draw() {
  switch(_mode){
    case PLAYER:   _drawPlayer(); break;
    case VOL:      _drawVolume(); break;
    case STATIONS: _drawStation(); break;
    case MENU:
    case WIFIMENU: _drawMenu(); break;
    case LOST:     _set(0, LANG::const_Lost);   _set(1, LANG::const_LostSub); break;
    case UPDATING: _set(0, LANG::const_Update); _set(1, LANG::const_UpdateSub); break;
  }
}

void Display::_start() {
  _started = true;
  if (network.status != CONNECTED) {
    _mode = WIFIMENU;
    _draw();
    _ready = true;
    return;
  }
  _mode = PLAYER;
  config.setTitle(config.playlistLength() > 0 ? LANG::const_PlConnect : LANG::const_PlReady);
  _draw();
  _ready = true;
  pm.on_display_player();
}

void Display::_handle(const requestParams_t &request) {
  const bool online = network.status == CONNECTED;
  switch (request.type){
    case BOOTSTRING: {
      if(request.payload < 0) { _set(1, LANG::const_BootScan); break; }
      char buf[48];
      snprintf(buf, sizeof(buf), "%s%s", LANG::const_BootWifi, config.ssids[request.payload].ssid);
      _set(1, buf);
      break;
    }
    case DSP_START: _start(); break;
    case NEWMODE: {
      const displayMode_e newmode = (displayMode_e)request.payload;
      if(!_started) break;
      if(!online && newmode != UPDATING && newmode != WIFIMENU) { if(newmode == PLAYER) _start(); break; }   // bez sieci ekranem podstawowym jest menu WiFi
      const bool toPlayer = newmode == PLAYER && _mode != PLAYER;
      _mode = newmode;
      if(newmode == STATIONS) timekeeper.waitAndReturnPlayer(30);
      _draw();
      if(toPlayer) pm.on_display_player();
      break;
    }
    case NEWTITLE:
      if(_started && online && _mode == PLAYER) _draw();
      if (player_on_track_change) player_on_track_change();
      pm.on_track_change();
      break;
    case NEWSTATION: if(_started && online && _mode == PLAYER) _draw(); break;
    case DRAWPLAYLIST: if(_mode == STATIONS) { timekeeper.waitAndReturnPlayer(30); _draw(); } break;
    case DRAWVOL: if(_mode == VOL) _draw(); break;
    default: break;
  }
}

void Display::loop() {
  if(_wantOn != _isOn){
    if(_wantOn) { lcd.display(); lcd.backlight(); } else { lcd.noDisplay(); lcd.noBacklight(); }
    _isOn = _wantOn;
  }
  requestParams_t request;
  while(xQueueReceive(displayQueue, &request, 0)){
    bool pm_result = true;
    pm.on_display_queue(request, pm_result);
    if(pm_result) _handle(request);
  }
  if(_formatShown && _mode == PLAYER && !_formatTime()) _draw();     // minęły 3 s: pora na tytuł
  _render();
}

/* Zmianę wykonuje DspTask (loop), żeby dwa zadania nie pisały naraz do LCD.
   Tu tylko czekamy, bo zaraz po deepsleep() procesor może zostać uśpiony. */
bool Display::deepsleep(){
  _wantOn = false;
  for(uint8_t i=0; i<50 && _isOn; i++) delay(10);
  return true;
}

void Display::wakeup(){ _wantOn = true; }
