#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "game.h"

const RACE_CONFIG race_config_defaults = {0, 0, 0, 1, 1, 0, 0, 1, 0, 0, 0, 40, 0, {0}};
RACE_CONFIG race_config;

const RACE_OPTIONS race_options_defaults = {0, 6, 2, 4, 1, 0};
RACE_OPTIONS race_options;

const uint8 race_level_music[32] = {4, 2, 2, 3, 0, 0, 5, 3, 6, 6, 0, 0, 3, 0, 7, 7, 4, 0, 0, 0, 0, 3, 0, 5, 0, 1, 6, 0, 2, 5, 0, 0};

static uint32 race_format_level_path(void)
{
    FUNCTION_MARKER(0x800162A4, "SLUS_009.69");
    char level[20];
    sint32 length = snprintf(level, sizeof(level), "LEVEL%d\\", (sint32)race_config.level);
    strcpy(race_config.level_path, level);
    return length;
}

/* Full original MIPS and complete canonical pseudocode 800161CC */
uint32 race_apply_options(void)
{
    FUNCTION_MARKER(0x800161CC, "SLUS_009.69");
    uint32 alternate = race_options.alternate;
    uint32 mode = game_selection.mode;
    uint32 value, setting, state;
    race_config.alternate = alternate ^ 1;
    race_config.lap_count = (mode == 1 ? game_settings.chase_laps : race_options.lap_idx + 1);
    setting = race_options.balance;
    race_config.camera_rate = race_options.camera_rate * 5 + 15;
    value = setting * 7;
    race_input.balance_limit = value;
    if ((sint32)value < 0)
        value = 0;
    else if ((sint32)value >= 65)
        value = 64;
    state = race_options.entry_state;
    race_input.balance_limit = value;
    if (state == 0 || state == 5)
    {
        race_config.level = race_config.requested_level;
        return race_format_level_path();
    }
    return 5;
}

const RACE_FLOW race_flow_defaults = {
    {0, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2},
    0, 0, 0, 0, 0, 0, 0, 60, 60, 0, 0, 0, 0, 0, 0, 0, {0},
    {{0}},
    0, 0, 0, 0
};
RACE_FLOW race_flow;
RACE_CLOCK race_clock;

uint32 race_intro_start(void)
{
    FUNCTION_MARKER(0x80019F30, "SLUS_009.69");
    race_flow.intro_ticks = race_config.split_active ? 60 : 120;
    return race_flow.intro_ticks;
}

uint32 race_intro_tick(void)
{
    FUNCTION_MARKER(0x80019F54, "SLUS_009.69");
    uint32 previous = race_flow.intro_ticks;
    if (previous)
        race_flow.intro_ticks = previous - 1;
    return previous - 1;
}
