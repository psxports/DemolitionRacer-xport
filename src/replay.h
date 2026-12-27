#ifndef GAME_REPLAY_H
#define GAME_REPLAY_H

#include "xport.h"
#include "vectors.h"

#define REPLAY_WORD_COUNT 7152u

typedef struct REPLAY_CHANNEL
{
    uint16 initialized;
    uint32 cursor;
    uint32 remaining;
    uint32 repeat;
    GAME_VECTOR end_position;
} REPLAY_CHANNEL;

typedef struct REPLAY_STATE
{
    uint16 capacity;
    uint16 attract_marker;
    REPLAY_CHANNEL channels[2];
    uint32 words[REPLAY_WORD_COUNT];
} REPLAY_STATE;

extern REPLAY_STATE replay;

void replay_init(void);
void replay_record(uint32 flags, uint32 player);
uint32 replay_read(uint32 player);

#endif
