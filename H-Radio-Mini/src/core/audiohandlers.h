#ifndef AUDIOHANDLERS_H
#define AUDIOHANDLERS_H

//=============================================//
//              Audio handlers                 //
//=============================================//

static void setFormat(BitrateFormat format) {
  config.setBitrateFormat(format);
  display.putRequest(NEWSTATION);
  netserver.requestOnChange(BITRATE, 0);
}

/* Tytuł złożony z samych spacji i myślników (np. " - ") traktujemy jak brak tytułu. */
static bool hasText(const char *info) { return info[strspn(info, " -\t")] != 0; }

void audio_info(const char *info) {
  if(player.lockOutput) return;
  if(config.store.audioinfo) telnet.printf("##AUDIO.INFO#: %s\n", info);
  if (strstr(info, "format is aac")  != NULL) { setFormat(BF_AAC); }
  if (strstr(info, "format is flac") != NULL) { setFormat(BF_FLAC); }
  if (strstr(info, "format is mp3")  != NULL) { setFormat(BF_MP3); }
  if (strstr(info, "format is wav")  != NULL) { setFormat(BF_WAV); }
  if (strstr(info, "format is ogg")  != NULL) { setFormat(BF_OGG); }
  if (strstr(info, "skip metadata") != NULL) config.setTitle("");
  if (strstr(info, "Account already in use") != NULL || strstr(info, "HTTP/1.0 401") != NULL) {
    player.setError(info);
    
  }
  char* ici; char b[20]={0};
  if ((ici = strstr(info, "BitRate: ")) != NULL) {
    strlcpy(b, ici + 9, sizeof(b));
    audio_bitrate(b);
  }
}

void audio_bitrate(const char *info)
{
  if(config.store.audioinfo) telnet.printf("%s %s\n", "##AUDIO.BITRATE#:", info);
  config.station.bitrate = atoi(info) / 1000;
  display.putRequest(NEWSTATION);
  netserver.requestOnChange(BITRATE, 0);
}

void audio_showstreamtitle(const char *info) {
  // zamiast tytułu biblioteka podaje tu też odpowiedź serwera, np. "HTTP/1.1 404 Not Found"
  if (strncasecmp(info, "HTTP/", 5) == 0 || strstr(info, "Account already in use") != NULL) { player.setError(info); return; }
  #ifdef DEBUG_TITLES
    config.setTitle(DEBUG_TITLES);
  #else
    config.setTitle(hasText(info) ? info : "");
  #endif
}

void audio_error(const char *info) {
  player.setError(info);
}

void audio_id3artist(const char *info){
  config.setStation(info);
  display.putRequest(NEWSTATION);
  netserver.requestOnChange(STATION, 0);
}

void audio_id3album(const char *info){
  if(player.lockOutput) return;
  if(strlen(config.station.title)==0){
    config.setTitle(info);
  }else{
    char tmp[BUFLEN+3];
    snprintf(tmp, BUFLEN+3, "%s - %s", config.station.title, info);
    config.setTitle(tmp);
  }
}

void audio_id3title(const char *info){
  audio_id3album(info);
}

void audio_id3data(const char *info){  //id3 metadata
    if(player.lockOutput) return;
    telnet.printf("##AUDIO.ID3#: %s\n", info);
}

void audio_eof_stream(const char *info){
  player.sendCommand({PR_STOP, 1});
}

#endif
