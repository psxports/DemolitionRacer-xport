#include "draft_signatures.h"

uint32 sub_8001372C(void)
{
    uint32 mode = game_selection.mode, count, finished = 0u, i;
    if (game_selection.player_count == 1u)
    {
        if (mode >= 12u)
            return 0u;
        switch (mode)
        {
            case 0u:
            case 8u:
            case 9u:
            case 10u:
            case 11u:
                if (vehicle_damage[0].flags & 1u)
                {
                    race_flow.result = 1u;
                    race_flow.finish_state = 2u;
                }
                if (race_flow.standings[0].finished == 1u)
                {
                    race_flow.result = 1u;
                    race_flow.finish_state = 1u;
                }
                return 1u;
            case 1u:
            case 2u:
                if (vehicle_damage[0].flags & 1u)
                {
                    race_flow.result = 0u;
                    race_flow.finish_state = 2u;
                }
                if (race_flow.standings[0].finished == 1u)
                {
                    race_flow.result = race_flow.standings[0].rank ? 0u : 1u;
                    race_flow.finish_state = 1u;
                }
                return 1u;
            case 4u:
                if (!(vehicle_damage[0].flags & 1u))
                    return 1u;
                race_flow.result = 1u;
                race_flow.finish_state = 2u;
                return 2u;
            case 3u:
            case 7u:
                if (vehicle_damage[0].flags & 1u)
                {
                    race_flow.result = 0u;
                    race_flow.finish_state = 2u;
                    return 2u;
                }
                break;
            default:
                /* Original jump-table target remains the unused V0 carrier */
                return 0x80013A90u;
        }
    }
    else
    {
        if (mode - 1u >= 6u)
            return 0u;
        switch (mode)
        {
            case 1u:
            case 2u:
            case 5u:
            case 6u:
                if (((vehicle_damage[0].flags & 1u) || race_flow.standings[0].finished == 1u) && ((vehicle_damage[1].flags & 1u) || race_flow.standings[1].finished == 1u))
                {
                    race_flow.result = 1u;
                    race_flow.finish_state = 1u;
                }
                return 1u;
            case 4u:
                if (!(vehicle_damage[0].flags & 1u))
                    return 0u;
                if (!(vehicle_damage[1].flags & 1u))
                    return 1u;
                race_flow.result = 1u;
                race_flow.finish_state = 2u;
                return 2u;
            case 3u:
                if ((vehicle_damage[0].flags & 1u) && (vehicle_damage[1].flags & 1u))
                {
                    race_flow.result = 0u;
                    race_flow.finish_state = 2u;
                    return 2u;
                }
                break;
        }
    }
    count = race_config.vehicle_count;
    for (i = 0u; (sint32)i < (sint32)count; ++i)
        if (vehicle_damage[i].flags & 1u)
            ++finished;
    if (finished == count - 1u)
    {
        race_flow.result = 1u;
        race_flow.finish_state = 1u;
    }
    return 1u;
}
