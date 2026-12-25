#include "draft_signatures.h"
#include <limits.h>
extern uint32 ai_route_boundary(AI_DRIVER *cache);
extern uint32 game_800B5EA4(uint32, uint32, uint32);

static sint32 route_add(sint32 a, sint32 b)
{
    return (sint32)((uint32)a + (uint32)b);
}

static sint32 route_sub(sint32 a, sint32 b)
{
    return (sint32)((uint32)a - (uint32)b);
}

static sint32 route_half_value(sint32 a)
{
    return route_add(a, (sint32)((uint32)a >> 31)) >> 1;
}

static sint32 route_div(sint32 a, sint32 b)
{
    if (!b)
        xport_mips_break(7u);
    if (a == INT_MIN && b == -1)
        xport_mips_break(6u);
    return a / b;
}

static sint32 route_mod(sint32 a, sint32 b)
{
    if (!b)
        xport_mips_break(7u);
    if (a == INT_MIN && b == -1)
        xport_mips_break(6u);
    return a % b;
}

static uint32 route_object(uint32 car)
{
    return 0x80066D14u + car * 952u;
}

static sint32 route_distance(sint32 difference, sint32 period)
{
    sint32 offset = route_half_value(route_add(route_add(period, period), period));
    return route_sub(route_mod(route_add(difference, offset), period), route_half_value(period));
}

/* Full B4F18 scans nearby route records and chooses a passing side */
void ai_find_obstacle(AI_DRIVER *ai)
{
    FUNCTION_MARKER(0x800B4F18u, "GAME.BIN");
    uint32 start = ai->order, cursor = start, owner = route_object(ai->car);
    AI_DRIVER *other_ai;
    uint32 other_object, other_car, model, classification;
    sint32 period, difference, ratio, own_speed, other_speed, offset, left, right, center, first, second;
    ai->obstacle = 255u;
    for (;;)
    {
        cursor += 1u;
        if (cursor == race_config.vehicle_count)
            cursor = 0u;
        if (cursor == start)
            return;
        other_car = (uint32)ai_section_order[cursor].car;
        other_ai = &ai_drivers[other_car];
        if (ai->right != other_ai->right)
            continue;
        /* Original sample index uses cursor rather than mapped car */
        other_object = route_object(cursor);
        period = (sint32)track_world.lap_period;
        difference = route_sub((sint16)vehicle_track[(((other_object) - 0x80066D14u) / 952u)].next_section, (sint16)vehicle_track[(((owner) - 0x80066D14u) / 952u)].next_section);
        if ((uint32)route_distance(difference, period) >= 20u)
            return;
        own_speed = ai->forward_speed;
        other_speed = other_ai->forward_speed;
        if (own_speed == other_speed)
            ratio = 192000;
        else
        {
            difference = route_sub((sint16)vehicle_track[(((route_object(other_ai->car)) - 0x80066D14u) / 952u)].section, (sint16)vehicle_track[(((route_object(ai->car)) - 0x80066D14u) / 952u)].section);
            ratio = route_div((sint32)((uint32)difference * 1500u), route_sub(own_speed, other_speed));
        }
        if ((uint32)ratio >= 301u)
            continue;
        if (ai->route != other_ai->route)
        {
            if (other_ai->route == &ai_right_route)
            {
                ai->route = other_ai->route;
                ai->offset = ai->right_offset;
            }
            else
            {
                ai->offset = ai->left_offset;
                ai->route = &ai_left_route;
            }
        }
        if (ai->route == &ai_right_route)
        {
            ai->route_min = ai->right_min;
            ai->route_max = ai->right_max;
        }
        else
        {
            ai->route_min = ai->left_min;
            ai->route_max = ai->left_max;
        }
        classification = ai_route_boundary(ai);
        if (classification == 1u || classification == 2u)
        {
            uint32 section = (uint32)(sint16)vehicle_track[cursor].next_section;
            offset = (sint32)game_800B5EA4((uint32)(sint16)vehicle_track[(((other_object) - 0x80066D14u) / 952u)].section, classification == 1u ? 256u : 0u, ai_route_point(other_ai->route, section)->lateral);
            model = r_u32(owner);
            offset = route_sub(route_add(offset, r_s16(model + (classification == 1u ? 0u : 8u))), 128);
        }
        else
            offset = ai->offset;
        model = r_u32(owner);
        left = route_add(r_s16(model), route_sub(offset, 128));
        first = other_ai->route_max;
        if (first < left)
            continue;
        right = route_add(r_s16(model + 8u), route_add(offset, 128));
        second = other_ai->route_min;
        if (right < second)
            continue;
        center = route_half_value(route_add(first, second));
        first = route_sub(left, center);
        if (first < 0)
            first = route_sub(center, left);
        second = route_sub(right, center);
        if (second < 0)
            second = route_sub(center, right);
        ai->obstacle = (uint8)other_car;
        ai->passing_side = (uint8)(first >= second);
        return;
    }
}

/* Full B5418 eases route offset toward zero */
void ai_center_offset(uint32 car)
{
    FUNCTION_MARKER(0x800B5418u, "GAME.BIN");
    AI_DRIVER *ai = &ai_drivers[car];
    sint32 value = ai->offset;
    if (value < 0)
    {
        value = route_add(value, 20);
        ai->offset = (sint16)value;
        if ((sint16)value <= 0)
            return;
        ai->offset = 0u;
        value = ai->offset;
    }
    if (value > 0)
    {
        value = route_sub(value, 20);
        ai->offset = (sint16)value;
        if ((sint16)value < 0)
            ai->offset = 0u;
    }
}

/* Full B54B8 adjusts offset relative to the selected nearby car */
void ai_adjust_passing_offset(uint32 car)
{
    FUNCTION_MARKER(0x800B54B8u, "GAME.BIN");
    AI_DRIVER *ai = &ai_drivers[car];
    uint32 target = route_object(ai->obstacle);
    uint32 progress = vehicle_track[(((target) - 0x80066D14u) / 952u)].lane, side = ai->passing_side;
    const TRACK_SECTION *section;
    sint32 difference, period, amount, high;
    if (!progress)
        side = 0u;
    else
    {
        section = track_section((uint32)(sint16)vehicle_track[(((target) - 0x80066D14u) / 952u)].section);
        if (progress == (section->lanes & 15u))
            side = 1u;
    }
    difference = route_sub((sint16)vehicle_track[(((target) - 0x80066D14u) / 952u)].next_section, (sint16)vehicle_track[(((route_object(car)) - 0x80066D14u) / 952u)].next_section);
    period = (sint32)track_world.lap_period;
    difference = route_distance(difference, period);
    amount = (sint32)((uint32)route_sub(20, difference) << 7);
    high = (sint32)(((int64_t)amount * 0x66666667) >> 32);
    amount = route_sub(high >> 3, amount >> 31);
    ai->offset = (sint16)((side == 1u ? (uint16)ai->offset - (uint32)amount : (uint16)ai->offset + (uint32)amount));
}
