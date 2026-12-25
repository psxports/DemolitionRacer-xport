#ifndef GAME_MENU_WAVE_H
#define GAME_MENU_WAVE_H

#include "xport.h"

typedef struct MENU_WAVE
{
    uint32 packet[2][30][13];
    uint32 phase;
    uint32 tail[2][3];
} MENU_WAVE;

extern MENU_WAVE menu_wave;

void menu_wave_init(void);
void menu_wave_draw(sint32 x, sint32 y);

#endif
