#ifndef GAME_SETTINGS_H
#define GAME_SETTINGS_H

#include "xport.h"

typedef struct GAME_SETTINGS
{
    uint32 scr_x;
    uint32 scr_y;
    uint32 music_volume;
    uint32 sfx_volume;
    uint32 powerups_enabled;
    uint32 chase_laps;
    uint32 split_vertical;
    uint32 language;
} GAME_SETTINGS;

extern const GAME_SETTINGS settings_defaults;
extern GAME_SETTINGS game_settings;

#endif
