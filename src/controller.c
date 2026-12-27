#include <stdlib.h>

#include "game.h"
#include "controller.h"

const PAD_SETTINGS pad_settings_defaults[2] = {
    {0, 0, 0, 0, 0, 0, 4, 4, 1, 0, 0, 128, 0, 255, 0},
    {0, 0, 0, 0, 0, 0, 4, 4, 1, 0, 0, 128, 0, 255, 0},
};
PAD_SETTINGS pad_settings[2];
uint32 pad_calibrated_type[2];
uint32 pad_vibration[2];

const uint16 pad_digital_keys[8][5] = {
    {171, 172, 177, 171, 173},
    {172, 171, 172, 173, 171},
    {180, 180, 180, 180, 180},
    {181, 181, 181, 181, 181},
    {175, 177, 171, 172, 172},
    {177, 175, 175, 177, 177},
    {173, 173, 174, 176, 174},
    {170, 170, 173, 175, 176},
};

const uint16 pad_steering_keys[8][5] = {
    {188, 188, 188, 188, 188},
    {189, 189, 189, 189, 189},
    {196, 196, 196, 196, 196},
    {197, 197, 197, 197, 197},
    {179, 186, 179, 187, 186},
    {186, 187, 178, 180, 179},
    {178, 180, 180, 181, 180},
    {187, 181, 181, 186, 181},
};

const uint16 pad_analog_keys[8][5] = {
    {198, 171, 171, 198, 198},
    {199, 172, 172, 199, 199},
    {184, 184, 184, 184, 184},
    {185, 185, 185, 185, 185},
    {175, 173, 173, 171, 177},
    {177, 175, 175, 170, 175},
    {173, 177, 174, 173, 173},
    {170, 170, 170, 172, 170},
};

static uint32 key_mask(uint32 key)
{
    FUNCTION_MARKER(0x8002B41C, "SLUS_009.69");
    static const uint16 masks[37] = {0x1000, 0x4000, 0x8000, 0x2000, 0x400, 0x100, 0, 0x200, 0x10, 0x40, 0x80, 0x20, 0x10, 0x40, 0x80, 0x20, 0x2000, 0x1000, 0x4000, 0, 0x400, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    uint32 index = key - 170;
    return index < 37 ? masks[index] : 0;
}

void pad_apply_settings(uint32 port)
{
    FUNCTION_MARKER(0x8008F9A8, "GAME.BIN");
    static const uint32 source_rows[8] = {0, 1, 2, 3, 4, 6, 5, 7};
    RACE_ACTION_MAP *map = race_input.maps + port;
    uint16 *destinations[8] = {&map->acceleration_button, &map->brake_button, &map->steer_positive_button, &map->steer_negative_button, &map->reverse_button, &map->horn_button, &map->rear_view_button, &map->camera_button};
    uint32 type = pad_inputs[port].type, choice = 0, i;
    const uint16(*table)[5];
    if (type == 0x4000)
        table = pad_digital_keys;
    else if (type == 0x2000)
        table = pad_steering_keys;
    else if (type == 0x5000 || type == 0x7000)
        table = pad_analog_keys;
    else
        return;
    if (type == pad_calibrated_type[port])
    {
        const PAD_SETTINGS *cfg = pad_settings + port;
        sint32 middle = cfg->axis_center;
        sint32 extent = middle - cfg->axis_min, other = cfg->axis_max - middle;
        sint32 divisor = cfg->sensitivity + 1;
        choice = cfg->preset;
        race_input.maps[port].steering_center = (uint16)middle;
        if (extent < other)
            extent = other;
        XASSERT(divisor);
        race_input.maps[port].steering_extent = extent / divisor > 0 ? (uint16)(extent / divisor) : 1u;
        race_input.maps[port].steering_deadzone = (uint32)cfg->deadzone << 3;
    }
    else
    {
        race_input.maps[port].steering_center = 128;
        race_input.maps[port].steering_extent = 25;
        race_input.maps[port].steering_deadzone = 32;
    }
    XASSERT(choice < 5);
    for (i = 0; i < 8; ++i)
    {
        uint32 mapped = key_mask(table[source_rows[i]][choice]);
        *destinations[i] = (uint16)mapped;
        if (i == 0)
            pad_inputs[port].acceleration_mask = (sint32)(sint16)mapped;
        if (i == 1)
            pad_inputs[port].brake_mask = (sint32)(sint16)mapped;
    }
}
