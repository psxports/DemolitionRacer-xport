#include "game.h"

uint32 race_check_finish(void)
{
    FUNCTION_MARKER(0x8001372C, "SLUS_009.69");
    uint32 mode = game_selection.mode, count, finished = 0, i;
    if (online_active())
    {
        if (online_finished())
            race_flow.stop_single = 1;
        return 1;
    }
    if (game_selection.player_count == 1)
    {
        if (mode >= 12)
            return 0;
        switch (mode)
        {
            case 0u:
            case 8u:
            case 9u:
            case 10u:
            case 11u:
                if (vehicle_damage[0].flags & 1)
                {
                    race_flow.result = 1;
                    race_flow.finish_state = 2;
                }
                if (race_flow.standings[0].finished == 1)
                {
                    race_flow.result = 1;
                    race_flow.finish_state = 1;
                }
                return 1;
            case 1u:
            case 2u:
                if (vehicle_damage[0].flags & 1)
                {
                    race_flow.result = 0;
                    race_flow.finish_state = 2;
                }
                if (race_flow.standings[0].finished == 1)
                {
                    race_flow.result = race_flow.standings[0].rank ? 0 : 1;
                    race_flow.finish_state = 1;
                }
                return 1;
            case 4u:
                if (!(vehicle_damage[0].flags & 1))
                    return 1;
                race_flow.result = 1;
                race_flow.finish_state = 2;
                return 2;
            case 3u:
            case 7u:
                if (vehicle_damage[0].flags & 1)
                {
                    race_flow.result = 0;
                    race_flow.finish_state = 2;
                    return 2;
                }
                break;
            default:
                /* Original jump-table target remains the unused V0 carrier */
                return 0x80013A90;
        }
    }
    else
    {
        if (mode - 1 >= 6)
            return 0;
        switch (mode)
        {
            case 1u:
            case 2u:
            case 5u:
            case 6u:
                if ((vehicle_damage[0].flags & 1 || race_flow.standings[0].finished == 1) && (vehicle_damage[1].flags & 1 || race_flow.standings[1].finished == 1))
                {
                    race_flow.result = 1;
                    race_flow.finish_state = 1;
                }
                return 1;
            case 4u:
                if (!(vehicle_damage[0].flags & 1))
                    return 0;
                if (!(vehicle_damage[1].flags & 1))
                    return 1;
                race_flow.result = 1;
                race_flow.finish_state = 2;
                return 2;
            case 3u:
                if (vehicle_damage[0].flags & 1 && vehicle_damage[1].flags & 1)
                {
                    race_flow.result = 0;
                    race_flow.finish_state = 2;
                    return 2;
                }
                break;
        }
    }
    count = race_config.vehicle_count;
    for (i = 0; (sint32)i < (sint32)count; ++i)
    {
        if (vehicle_damage[i].flags & 1)
            ++finished;
    }
    if (finished == count - 1)
    {
        race_flow.result = 1;
        race_flow.finish_state = 1;
    }
    return 1;
}
