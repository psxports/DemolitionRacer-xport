#ifndef GAME_SELECTION_H
#define GAME_SELECTION_H

#include "xport.h"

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
