#ifndef GAME_MENU_GRID_H
#define GAME_MENU_GRID_H

#include "psx.h"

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
    uint32 reset_word;
    POLY_F4 quad[MENU_GRID_COLS * MENU_GRID_ROWS * 2];
    POLY_F3 triangle[2][2];
} MENU_GRID;

extern MENU_GRID menu_grid;

void menu_grid_init(void);

#endif
