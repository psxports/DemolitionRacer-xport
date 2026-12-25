#ifndef GAME_RACE_FLOW_H
#define GAME_RACE_FLOW_H

#include "xport.h"

typedef struct RACE_STANDING
{
    uint32 score_tick;
    sint16 points;
    sint16 pending_points;
    sint8 popup_kind;
    uint16 finish_ticks;
    uint8 rank;
    uint8 finished;
} RACE_STANDING;

typedef struct RACE_FLOW
{
    uint8 control_kind[16];
    uint32 finish_state;
    uint32 replay_active;
    uint32 attract_active;
    uint8 replay_requested;
    uint8 repeat_requested;
    uint32 fade_requested;
    uint32 result;
    uint32 finish_input_ticks;
    uint32 finish_hold_ticks;
    uint32 exit_single;
    uint32 exit_split;
    uint32 stop_single;
    uint32 stop_split;
    uint32 pause_exit;
    uint8 order[16];
    RACE_STANDING standings[16];
} RACE_FLOW;

typedef struct RACE_CLOCK
{
    uint32 tick;
    uint32 step;
    uint32 elapsed;
} RACE_CLOCK;

extern RACE_CLOCK race_clock;

extern const RACE_FLOW race_flow_defaults;
extern RACE_FLOW race_flow;

uint32 race_reset_scores(void);
uint32 race_update_scores_and_shields(void);
sint32 race_score_event(uint32 player, uint32 event);
sint32 race_score_impact(uint32 player, sint32 strength);
uint32 race_result_points(uint32 vehicle);

uint32 race_run(void);
uint32 race_run_single(void);
uint32 race_run_split(void);

#endif
