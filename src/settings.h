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

typedef struct GAME_SELECTION
{
    uint32 mode;
    uint32 player_count;
    uint32 track;
    uint32 vehicle;
    uint32 language;
} GAME_SELECTION;

extern const GAME_SELECTION selection_defaults;
extern GAME_SELECTION game_selection;

void menu_load_vehicle_preview(uint32 model);

extern const uint8 vehicle_ratings[][4];
extern const uint8 track_routes[192];
extern const uint8 track_attract_levels[10];

#endif
