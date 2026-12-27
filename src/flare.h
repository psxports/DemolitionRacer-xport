#ifndef GAME_FLARE_H
#define GAME_FLARE_H

#include "xport.h"
#include "psx.h"

typedef struct FLARE_SPRITE
{
    sint16 width;
    sint16 height;
    POLY_FT4 packet[2];
} FLARE_SPRITE;

typedef struct FLARE_STATE
{
    FLARE_SPRITE sprite[9];
    uint32 ot[2][2];
    DR_MODE mode[2];
    DR_MOVE move[2];
    POLY_F4 overlay[2];
    uint32 brightness;
    uint16 capture[256];
    uint32 valid[2];
} FLARE_STATE;

extern FLARE_STATE flare;

void flare_init(void);
void flare_sample(void);
void flare_build(void);

#endif
