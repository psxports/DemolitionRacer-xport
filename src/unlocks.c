#include "game.h"
#include "unlocks.h"

typedef char TRACK_LOCK_ALIAS_CHECK[sizeof(TRACK_LOCKS) == 32 && offsetof(TRACK_LOCKS, routes.reverse) == 16 ? 1 : -1];

const UNLOCKS unlock_defaults = {
    {{
        {0, 1, 0, 0, 1, 1, 1, 1, 0, 1, 0, 1, 1, 1, 1, 0},
        {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0},
    }},
    {0, 0, 0, 1, 1, 1, 1, 1},
    {0, 1, 1, 0, 1, 0, 0},
    {0, 0, 1, 1, 1},
};
UNLOCKS unlocks;

void progress_unlock_all(void)
{
    FUNCTION_MARKER(0x80092970, "PRES.BIN");
    uint32 index;
    for (index = 0; index < 15; ++index)
    {
        unlocks.tracks.routes.reverse[index] = (uint8)0;
        unlocks.tracks.routes.normal[index] = (uint8)0;
    }
    for (index = 0; index < 8; ++index)
    {
        unlocks.vehicle_locked[7 - index] = 0;
    }
    for (index = 0; index < 7; ++index)
    {
        unlocks.mode_locked[6 - index] = 0;
    }
    unlocks.league_locked[0] = 0;
    unlocks.league_locked[1] = 0;
    unlocks.league_locked[2] = 0;
    unlocks.league_locked[3] = 0;
    unlocks.league_locked[4] = 0;
    for (index = 0; index < 16; ++index)
    {
        menu_commands.command[15 - index] = 0;
    }
    audio_play_menu_sound(1);
    audio_play_menu_sound(1);
    audio_play_menu_sound(1);
    audio_play_menu_sound(1);
}

void progress_unlock_league(uint32 mode)
{
    switch (mode)
    {
        case 7:
            unlocks.vehicle_locked[6] = 0;
            unlocks.mode_locked[4] = 0;
            break;
        case 8:
            unlocks.league_locked[2] = 0;
            unlocks.vehicle_locked[4] = 0;
            unlocks.vehicle_locked[5] = 0;
            unlocks.tracks.routes.normal[6] = 0;
            unlocks.mode_locked[1] = 0;
            break;
        case 9:
            unlocks.league_locked[3] = 0;
            unlocks.mode_locked[2] = 0;
            unlocks.vehicle_locked[3] = 0;
            unlocks.tracks.routes.normal[14] = 0;
            unlocks.tracks.routes.normal[7] = 0;
            unlocks.tracks.routes.normal[9] = 0;
            unlocks.tracks.routes.normal[12] = 0;
            break;
        case 10:
            unlocks.league_locked[4] = 0;
            unlocks.tracks.routes.normal[1] = 0;
            unlocks.tracks.routes.normal[11] = 0;
            unlocks.tracks.routes.normal[13] = 0;
            break;
        case 11:
            unlocks.vehicle_locked[7] = 0;
            unlocks.tracks.routes.reverse[14] = 0;
            unlocks.tracks.routes.reverse[7] = 0;
            unlocks.tracks.routes.reverse[9] = 0;
            unlocks.tracks.routes.reverse[12] = 0;
            unlocks.tracks.routes.reverse[0] = 0;
            unlocks.tracks.routes.reverse[2] = 0;
            unlocks.tracks.routes.reverse[3] = 0;
            unlocks.tracks.routes.reverse[10] = 0;
            unlocks.tracks.routes.reverse[1] = 0;
            unlocks.tracks.routes.reverse[11] = 0;
            unlocks.tracks.routes.reverse[13] = 0;
            break;
    }
}
