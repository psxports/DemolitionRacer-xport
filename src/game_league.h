#ifndef GAME_LEAGUE_H
#define GAME_LEAGUE_H

#include "xport.h"

typedef struct LEAGUE_ENTRY
{
    uint8 id;
    char name[23];
    uint32 last_points;
    uint32 total_points;
} LEAGUE_ENTRY;

typedef struct LEAGUE_SESSION
{
    uint32 stage;
    uint32 save_stage;
    LEAGUE_ENTRY entries[16];
    LEAGUE_ENTRY standings[16];
} LEAGUE_SESSION;

typedef struct LEAGUE_PROGRESS
{
    uint32 valid;
    uint32 vehicle;
    uint32 mode;
    LEAGUE_ENTRY entries[16];
    uint32 stage;
} LEAGUE_PROGRESS;

extern LEAGUE_SESSION league_session;
extern LEAGUE_PROGRESS league_progress;

uint32 league_transfer_snapshot(uint32 restore);

#endif
