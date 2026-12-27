#ifndef GAME_FINISH_SKULL_H
#define GAME_FINISH_SKULL_H

#include "psx.h"
#include "textures.h"

enum
{
    FINISH_SKULL_TILE_COUNT = 20
};

typedef struct FINISH_SKULL
{
    POLY_FT4 packet[2 * FINISH_SKULL_TILE_COUNT];
    uint16 origin[FINISH_SKULL_TILE_COUNT][2];
    uint32 progress;
    const TEXTURE_RECORD *tex;
} FINISH_SKULL;

extern FINISH_SKULL finish_skull;

uint32 finish_skull_init(void);
void finish_skull_draw(void);

#endif
