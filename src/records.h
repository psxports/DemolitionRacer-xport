#ifndef GAME_RECORDS_H
#define GAME_RECORDS_H

#include "xport.h"

typedef struct HIGH_SCORE
{
    char name[20];
    uint32 ticks;
    uint32 points;
    uint32 track;
} HIGH_SCORE;

typedef struct HIGH_SCORES
{
    HIGH_SCORE demolition[10];
    HIGH_SCORE chase[10];
    HIGH_SCORE chicken[10];
    HIGH_SCORE last_man_standing[3];
    HIGH_SCORE suicide[3];
} HIGH_SCORES;

extern HIGH_SCORES high_scores;

void records_init_defaults(void);
uint32 records_menu_update(void);

#endif
