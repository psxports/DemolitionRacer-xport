#ifndef GAME_CONTROLLER_H
#define GAME_CONTROLLER_H

#include "xport.h"

typedef struct PAD_SETTINGS
{
    sint16 mode_available;
    uint16 saved_reserved0;
    uint32 pad_type;
    uint32 detected_pad_type;
    uint32 preset_pad_type;
    sint16 preset;
    sint16 deadzone;
    sint16 sensitivity;
    sint16 vibration;
    sint16 sel_row;
    sint16 stage;
    sint16 axis_center;
    sint16 axis_min;
    sint16 axis_max;
    uint16 saved_reserved1;
} PAD_SETTINGS;

extern const PAD_SETTINGS pad_settings_defaults[2];
extern PAD_SETTINGS pad_settings[2];
extern uint32 pad_calibrated_type[2];
extern uint32 pad_vibration[2];
extern const uint16 pad_digital_keys[8][5];
extern const uint16 pad_steering_keys[8][5];
extern const uint16 pad_analog_keys[8][5];

void pad_apply_settings(uint32 port);

#endif
