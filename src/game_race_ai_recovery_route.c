#include "draft_signatures.h"
#include <limits.h>

void ai_select_target(AI_DRIVER *ai_record)
{
    FUNCTION_MARKER(0x800B52F0u, "GAME.BIN");
    uint32 self = ai_record->car, selected = self;
    uint32 object = 0x80066D14u + self * 952u;
    uint32 candidate = 0u, other_object = 0x80066D14u;
    sint32 nearest = 8, period, period_half, three_halves;
    if ((sint32)race_config.vehicle_count <= 0)
    {
        ai_record->target = (uint8)selected;
        return;
    }
    period = (sint32)track_world.lap_period;
    {
        uint32 triple = (uint32)period * 3u;
        three_halves = (sint32)(triple + (triple >> 31u)) >> 1;
        period_half = (sint32)((uint32)period + ((uint32)period >> 31u)) >> 1;
    }
    do
    {
        if (candidate != self && ai_record->right == ai_drivers[candidate].right)
        {
            sint32 numerator = (sint32)((uint32)(sint32)(sint16)(uint16)vehicle_track[(((other_object) - 0x80066D14u) / 952u)].progress - (uint32)(sint32)(sint16)(uint16)vehicle_track[(((object) - 0x80066D14u) / 952u)].progress + (uint32)three_halves);
            sint32 distance;
            if (!period)
                xport_mips_break(7u);
            if (numerator == INT_MIN && period == -1)
                xport_mips_break(6u);
            distance = (sint32)((uint32)(numerator % period) - (uint32)period_half);
            if (distance > 0 && distance < nearest)
            {
                selected = candidate;
                nearest = distance;
            }
        }
        other_object += 952u;
        ++candidate;
    } while ((sint32)candidate < (sint32)race_config.vehicle_count);
    ai_record->target = (uint8)selected;
}
