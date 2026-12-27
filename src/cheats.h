#ifndef GAME_CHEATS_H
#define GAME_CHEATS_H

#include "xport.h"

enum
{
    CHEAT_CAMERA = 0,
    CHEAT_COUNTER = 1,
    CHEAT_FINISH = 2,
    CHEAT_COUNT
};

typedef struct CHEATS
{
    uint32 sequence;
    uint32 progress;
    uint8 flags[CHEAT_COUNT];
} CHEATS;

extern const CHEATS cheats_defaults;
extern CHEATS cheats;

void cheats_update(void);

#endif
