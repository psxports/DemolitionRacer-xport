#ifndef GAME_UNLOCKS_H
#define GAME_UNLOCKS_H

#include "xport.h"

enum
{
    UNLOCK_TRACK_COUNT = 15,
    UNLOCK_VEHICLE_COUNT = 8,
    UNLOCK_MODE_COUNT = 7,
    UNLOCK_LEAGUE_COUNT = 5
};

typedef union TRACK_LOCKS
{
    struct
    {
        uint8 normal[16];
        uint8 reverse[16];
    } routes;

    /* Reverse confirmation also reads through the contiguous selection slots */
    uint8 selection_slots[32];
} TRACK_LOCKS;

typedef struct UNLOCKS
{
    TRACK_LOCKS tracks;
    uint8 vehicle_locked[UNLOCK_VEHICLE_COUNT];
    uint8 mode_locked[UNLOCK_MODE_COUNT];
    uint32 league_locked[UNLOCK_LEAGUE_COUNT];
} UNLOCKS;

extern const UNLOCKS unlock_defaults;
extern UNLOCKS unlocks;

void progress_unlock_all(void);
void progress_unlock_league(uint32 mode);

#endif
