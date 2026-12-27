#ifndef GAME_MENU_EFFECTS_H
#define GAME_MENU_EFFECTS_H

#include "psx.h"

typedef struct MENU_WAVE
{
    POLY_GT4 packet[2][30];
    uint32 phase;
    uint32 tail[2][3];
} MENU_WAVE;

extern MENU_WAVE menu_wave;

void menu_wave_init(void);
void menu_wave_draw(sint32 x, sint32 y);

enum
{
    MENU_GRID_COLS = 7,
    MENU_GRID_ROWS = 10,
    MENU_GRID_TYPES = 6,
    MENU_GRID_PER_TYPE = 6
};

typedef struct MENU_GRID
{
    uint8 cell[MENU_GRID_COLS * MENU_GRID_ROWS];
    uint8 remaining[MENU_GRID_TYPES];
    POLY_F4 quad[MENU_GRID_COLS * MENU_GRID_ROWS * 2];
    POLY_F3 triangle[2][2];
} MENU_GRID;

extern MENU_GRID menu_grid;

void menu_grid_init(void);

#endif
