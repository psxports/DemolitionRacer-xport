#ifndef GAME_FLARE_H
#define GAME_FLARE_H

#include "xport.h"

typedef struct FLARE_SPRITE
{
    sint16 width;
    sint16 height;
    uint32 packet[2][10];
} FLARE_SPRITE;

typedef struct FLARE_STATE
{
    FLARE_SPRITE sprite[9];
    uint32 ot[2][2];
    uint32 mode[2][2];
    uint32 move[2][6];
    uint32 overlay[2][6];
    uint32 brightness;
    uint16 capture[256];
    uint32 valid[2];
} FLARE_STATE;

extern FLARE_STATE flare;

void flare_init(void);
void flare_sample(void);
void flare_build(void);

#endif
