#ifndef COMMON_H
#define COMMON_H
#pragma once

enum displayMode_e { PLAYER, VOL, STATIONS, LOST, UPDATING, SLEEPING, SDCHANGE, MENU };

enum displayRequestType_e { BOOTSTRING, NEWMODE, NEWTITLE, NEWSTATION, DRAWPLAYLIST, DRAWVOL, DSP_START, WAITFORSD, SDFILEINDEX, NOPE };
struct requestParams_t
{
  displayRequestType_e type;
  int payload;
};

enum BitrateFormat { BF_UNKNOWN, BF_MP3, BF_AAC, BF_FLAC, BF_OGG, BF_WAV };

enum controlEvt_e { EVT_NONE=255, EVT_ENCBTNB=3 };

#endif
