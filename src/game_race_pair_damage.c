#include "draft_signatures.h"
#include <stdio.h>
#include <stdlib.h>

static const sint16 event_points[13] = {5, 10, 15, 25, 5, 5, 10, 25, 50, 10, 60, 75, 500};

static sint32 damage_add(sint32 a, sint32 b)
{
    return (sint32)((uint32)a + (uint32)b);
}

static sint32 score_accumulate(uint32 player, sint32 amount, uint32 event)
{
    RACE_STANDING *standing = &race_flow.standings[player];
    sint32 result = standing->points;
    if ((sint32)race_config.last_local_player >= (sint32)player)
    {
        sint32 pending = standing->pending_points;
        if (pending >= 0)
        {
            result = damage_add(result, pending);
            standing->pending_points = (sint16)amount;
            standing->score_tick = race_clock.tick;
        }
        else
            result = damage_add(result, amount);
    }
    else
        result = damage_add(result, amount);
    standing->points = (sint16)result;
    standing->popup_kind = (sint8)event;
    return result;
}

sint32 race_score_event(uint32 player, uint32 event)
{
    FUNCTION_MARKER(0x8001532Cu, "SLUS_009.69");
    sint32 amount = event_points[event];
    if (race_flow.standings[player].finished)
        return 0;
    return score_accumulate(player, amount, event);
}

sint32 race_score_impact(uint32 player, sint32 strength)
{
    FUNCTION_MARKER(0x800153DCu, "SLUS_009.69");
    uint32 i;
    if (strength < (sint32)level_info.damage_threshold[0])
        return 0;
    for (i = 0; i < 3u; ++i)
    {
        if (strength < (sint32)level_info.damage_threshold[i + 1u])
        {
            sint32 amount = event_points[i + 5u];
            if (race_flow.standings[player].finished)
                return 0;
            return score_accumulate(player, amount, i + 5u);
        }
    }
    i = race_flow.standings[player].finished;
    {
        sint32 amount = event_points[8];
        if (i)
            return 0;
        return score_accumulate(player, amount, 8u);
    }
}

sint32 vehicle_apply_damage(uint32 player, uint32 region, sint32 strength)
{
    FUNCTION_MARKER(0x80030110u, "SLUS_009.69");
    uint32 object = 0x80066D14u + player * 952u;
    sint32 old, value, increment, limit;
    if (race_flow.standings[player].finished || race_flow.finish_state)
        return 0;
    if ((vehicle_damage[player].flags & 0x41u) || !strength)
        return 0;
    old = vehicle_damage[player].region[region];
    value = damage_add(old, strength);
    if (value > 1024)
        value = 1024;
    else if (value >= 512)
    {
        increment = damage_add(value, -512);
        if (increment >= strength)
            increment = strength;
        value = damage_add(value, -(increment / 2));
    }
    if (old != value)
    {
        vehicle_damage[player].region[region] = (sint16)value;
        vehicle_update_damage_region(player, object, region, value);
    }
    old = vehicle_damage[player].region[12];
    increment = strength >> 3;
    value = damage_add(old, increment);
    if (value > 1024)
        value = 1024;
    else if (value >= 512)
    {
        sint32 excess = damage_add(value, -512);
        if (excess < increment)
            increment = excess;
        value = damage_add(value, -(increment / 2));
    }
    if (old != value)
    {
        vehicle_damage[player].region[12] = (sint16)value;
        vehicle_update_damage_region(player, object, 12u, value);
    }
    old = vehicle_damage[player].total;
    limit = vehicle_damage[player].limit;
    value = damage_add(old, strength);
    if (limit < value)
    {
        vehicle_destroy(player, object);
        return -1;
    }
    {
        uint32 flags = vehicle_damage[player].flags;
        vehicle_damage[player].total = (sint16)value;
        if (!(flags & 2u))
        {
            limit = vehicle_damage[player].limit;
            if (damage_add(limit, -(limit / 4)) < value)
            {
                vehicle_damage[player].flags = (uint8)(flags | 2u);
                return -2;
            }
        }
    }
    return (sint32)((uint32)value - (uint32)old);
}
