#include <stdlib.h>

#include "draft_signatures.h"
#include "game_controller.h"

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
    FUNCTION_MARKER(0x8002B41Cu, "SLUS_009.69");
    static const uint16 masks[37] = {0x1000u, 0x4000u, 0x8000u, 0x2000u, 0x400u, 0x100u, 0u, 0x200u, 0x10u, 0x40u, 0x80u, 0x20u, 0x10u, 0x40u, 0x80u, 0x20u, 0x2000u, 0x1000u, 0x4000u, 0u, 0x400u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u};
    uint32 index = key - 170u;
    return index < 37u ? masks[index] : 0u;
}

void pad_apply_settings(uint32 port)
{
    FUNCTION_MARKER(0x8008F9A8u, "GAME.BIN");
    static const uint32 source_rows[8] = {0u, 1u, 2u, 3u, 4u, 6u, 5u, 7u};
    RACE_ACTION_MAP *map = race_input.maps + port;
    uint16 *destinations[8] = {
        &map->acceleration_button, &map->brake_button, &map->steer_positive_button, &map->steer_negative_button,
        &map->reverse_button, &map->horn_button, &map->rear_view_button, &map->camera_button
    };
    uint32 type = pad_inputs[port].type, choice = 0u, i;
    const uint16 (*table)[5];
    if (type == 0x4000u)
        table = pad_digital_keys;
    else if (type == 0x2000u)
        table = pad_steering_keys;
    else if (type == 0x5000u || type == 0x7000u)
        table = pad_analog_keys;
    else
        return;
    if (type == pad_calibrated_type[port])
    {
        const PAD_SETTINGS *cfg = pad_settings + port;
        sint32 middle = cfg->axis_center;
        sint32 lower = cfg->axis_min;
        sint32 upper = cfg->axis_max;
        sint32 extent = middle - lower, other = upper - middle;
        sint32 divisor = cfg->sensitivity + 1;
        choice = (uint32)(sint32)cfg->preset;
        race_input.maps[port].steering_center = (uint16)middle;
        if (extent < other)
            extent = other;
        if (!divisor)
        {
            draft_agent1_missing_diagnostic("Original GAME 8008F9A8 division by zero\n");
            abort();
        }
        race_input.maps[port].steering_extent = extent / divisor > 0 ? (uint16)(extent / divisor) : 1u;
        race_input.maps[port].steering_deadzone = (uint32)(sint32)cfg->deadzone << 3;
    }
    else
    {
        race_input.maps[port].steering_center = 128u;
        race_input.maps[port].steering_extent = 25u;
        race_input.maps[port].steering_deadzone = 32u;
    }
    if (choice >= 5u)
    {
        xport_message_error("Demolition Racer: controller", "Invalid controller preset");
        abort();
    }
    for (i = 0; i < 8u; ++i)
    {
        uint32 mapped = key_mask(table[source_rows[i]][choice]);
        *destinations[i] = (uint16)mapped;
        if (i == 0u)
            pad_inputs[port].acceleration_mask = (uint32)(sint32)(sint16)mapped;
        if (i == 1u)
            pad_inputs[port].brake_mask = (uint32)(sint32)(sint16)mapped;
    }
}
