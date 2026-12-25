#ifndef GAME_RACE_INPUT_H
#define GAME_RACE_INPUT_H

#include "xport.h"

typedef struct RACE_ACTION_MAP
{
    uint16 acceleration_button;
    uint16 brake_button;
    uint16 reverse_button;
    uint16 steer_positive_button;
    uint16 steer_negative_button;
    uint16 horn_button;
    uint16 camera_button;
    uint16 rear_view_button;
    uint16 steering_center;
    uint16 steering_extent;
    uint16 steering_deadzone;
    uint16 brake_min;
    uint16 brake_max;
    uint16 acceleration_min;
    uint16 acceleration_max;
    uint16 throttle_scale;
} RACE_ACTION_MAP;

typedef struct RACE_INPUT_STATE
{
    RACE_ACTION_MAP maps[2];
    uint16 commands[2];
    uint32 balance_limit;
    uint32 rumble_limit;
    uint32 rumble_scale;
    uint32 sound_flags[2];
    uint16 rumble_timer[2];
    uint32 rumble_accumulator[2];
} RACE_INPUT_STATE;

extern const RACE_INPUT_STATE race_input_defaults;
extern RACE_INPUT_STATE race_input;

void race_input_encode(uint32 port);
void race_input_apply(uint32 player, uint32 port);
uint32 race_input_balance_throttle(void);

#endif
