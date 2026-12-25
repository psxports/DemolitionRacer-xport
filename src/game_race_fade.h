#ifndef GAME_RACE_FADE_H
#define GAME_RACE_FADE_H

#include "psx.h"

typedef struct RACE_FADE
{
    uint8 active;
    uint8 done;
    uint32 level;
    POLY_FT4 packet[4];
} RACE_FADE;

extern RACE_FADE race_fade;

uint32 race_fade_init(void);
uint32 race_fade_draw(uint32 player);

#endif
