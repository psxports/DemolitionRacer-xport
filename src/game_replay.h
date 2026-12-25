#ifndef GAME_REPLAY_H
#define GAME_REPLAY_H

#include "xport.h"

#define REPLAY_WORD_COUNT 7152u

typedef struct REPLAY_CHANNEL
{
    uint16 initialized;
    uint32 cursor;
    uint32 remaining;
    uint32 repeat;
    uint32 end_position[3];
} REPLAY_CHANNEL;

typedef struct REPLAY_STATE
{
    uint16 capacity;
    uint16 attract_marker;
    uint16 reset_words[2];
    uint32 setup_reset;
    REPLAY_CHANNEL channels[2];
    uint32 words[REPLAY_WORD_COUNT];
} REPLAY_STATE;

extern REPLAY_STATE replay;

sint32 replay_init(void);
void replay_record(uint32 flags, uint32 player);
uint32 replay_read(uint32 player);

#endif
