#ifndef GAME_INPUT_H
#define GAME_INPUT_H

#include "xport.h"

typedef struct PAD_INPUT
{
    uint32 type;
    uint32 steering;
    uint32 acceleration;
    uint32 brake;
    uint32 acceleration_mask;
    uint32 brake_mask;
    uint32 previous_buttons;
    uint32 inactive_reset_word;
    uint16 buttons;
    uint16 pressed;
} PAD_INPUT;

typedef struct PAD_ACTUATOR
{
    uint8 command[2];
    uint8 aligned;
    uint8 reserved;
} PAD_ACTUATOR;

extern PAD_INPUT pad_inputs[2];
extern PAD_ACTUATOR pad_actuators[2];
extern uint8 pad_packet_bytes[2][34];

uint32 pads_init(void);
uint32 pads_sample(void);
uint32 pads_set_rumble(uint32 player, uint32 first, uint32 second);

#endif
