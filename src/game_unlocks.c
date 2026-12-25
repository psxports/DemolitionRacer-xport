#include "draft_signatures.h"
#include "game_unlocks.h"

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
    FUNCTION_MARKER(0x80092970u, "PRES.BIN");
    uint32 index;
    for (index = 0u; index < 15u; ++index)
    {
        (unlocks.tracks.routes.reverse[index] = (uint8)(0u));
        (unlocks.tracks.routes.normal[index] = (uint8)(0u));
    }
    for (index = 0u; index < 8u; ++index)
        (unlocks.vehicle_locked[7u - index] = (uint8)(0u));
    for (index = 0u; index < 7u; ++index)
        (unlocks.mode_locked[6u - index] = (uint8)(0u));
    (unlocks.league_locked[0] = 0u);
    (unlocks.league_locked[1] = 0u);
    (unlocks.league_locked[2] = 0u);
    (unlocks.league_locked[3] = 0u);
    (unlocks.league_locked[4] = 0u);
    for (index = 0u; index < 16u; ++index)
        w_u8(0x800ABB0Fu - index, 0u);
    sub_8001D01C(1u);
    sub_8001D01C(1u);
    sub_8001D01C(1u);
    sub_8001D01C(1u);
}

void progress_unlock_league(uint32 mode)
{
    switch (mode)
    {
        case 7:
            unlocks.vehicle_locked[6u] = 0;
            unlocks.mode_locked[4u] = 0;
            break;
        case 8:
            unlocks.league_locked[2] = 0;
            unlocks.vehicle_locked[4u] = 0;
            unlocks.vehicle_locked[5u] = 0;
            unlocks.tracks.routes.normal[6u] = 0;
            unlocks.mode_locked[1u] = 0;
            break;
        case 9:
            unlocks.league_locked[3] = 0;
            unlocks.mode_locked[2u] = 0;
            unlocks.vehicle_locked[3u] = 0;
            unlocks.tracks.routes.normal[14u] = 0;
            unlocks.tracks.routes.normal[7u] = 0;
            unlocks.tracks.routes.normal[9u] = 0;
            unlocks.tracks.routes.normal[12u] = 0;
            break;
        case 10:
            unlocks.league_locked[4] = 0;
            unlocks.tracks.routes.normal[1u] = 0;
            unlocks.tracks.routes.normal[11u] = 0;
            unlocks.tracks.routes.normal[13u] = 0;
            break;
        case 11:
            unlocks.vehicle_locked[7u] = 0;
            unlocks.tracks.routes.reverse[14u] = 0;
            unlocks.tracks.routes.reverse[7u] = 0;
            unlocks.tracks.routes.reverse[9u] = 0;
            unlocks.tracks.routes.reverse[12u] = 0;
            unlocks.tracks.routes.reverse[0u] = 0;
            unlocks.tracks.routes.reverse[2u] = 0;
            unlocks.tracks.routes.reverse[3u] = 0;
            unlocks.tracks.routes.reverse[10u] = 0;
            unlocks.tracks.routes.reverse[1u] = 0;
            unlocks.tracks.routes.reverse[11u] = 0;
            unlocks.tracks.routes.reverse[13u] = 0;
            break;
    }
}
