#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "draft_signatures.h"

const RACE_CONFIG race_config_defaults = {0u, 0u, 0u, 0u, 1u, 1u, 0u, 0u, 1u, 0u, 0u, 0u, 40u, 0u, {0u, 0u}, {0}};
RACE_CONFIG race_config;

const RACE_OPTIONS race_options_defaults = {0u, 6u, 2u, 4u, 1u, 0u};
RACE_OPTIONS race_options;

const uint8 race_level_music[32] = {
    4u, 2u, 2u, 3u, 0u, 0u, 5u, 3u,
    6u, 6u, 0u, 0u, 3u, 0u, 7u, 7u,
    4u, 0u, 0u, 0u, 0u, 3u, 0u, 5u,
    0u, 1u, 6u, 0u, 2u, 5u, 0u, 0u
};

static uint32 race_format_level_path(void)
{
    FUNCTION_MARKER(0x800162A4u, "SLUS_009.69");
    char level[20];
    sint32 length = snprintf(level, sizeof(level), "LEVEL%d\\", (int32_t)race_config.level);
    strcpy(race_config.level_path, level);
    return (uint32)length;
}

/* Full original MIPS and complete canonical pseudocode 800161CC */
uint32 race_apply_options(void)
{
    FUNCTION_MARKER(0x800161CCu, "SLUS_009.69");
    uint32 alternate = race_options.alternate;
    uint32 mode = game_selection.mode;
    uint32 value, scale, setting, state;
    race_config.reset_words[0] = 0u;
    race_config.reset_words[1] = 0u;
    race_config.alternate = alternate ^ 1u;
    value = mode == 1u ? game_settings.chase_laps : race_options.lap_idx + 1u;
    race_config.lap_count = value;
    scale = race_options.camera_rate;
    setting = race_options.balance;
    race_config.camera_rate = scale * 5u + 15u;
    value = setting * 7u;
    race_input.balance_limit = value;
    if ((int32_t)value < 0)
        value = 0u;
    else if ((int32_t)value >= 65)
        value = 64u;
    state = race_options.entry_state;
    race_input.balance_limit = value;
    if (state == 0u || state == 5u)
    {
        race_config.level = race_config.requested_level;
        return race_format_level_path();
    }
    return 5u;
}
