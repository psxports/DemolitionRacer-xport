#include "game.h"
#include <limits.h>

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
    return route_add(a, (uint32)a >> 31) >> 1;
}

static sint32 route_div(sint32 a, sint32 b)
{
    if (!b)
        xport_mips_break(7);
    if (a == INT_MIN && b == -1)
        xport_mips_break(6);
    return a / b;
}

static sint32 route_mod(sint32 a, sint32 b)
{
    if (!b)
        xport_mips_break(7);
    if (a == INT_MIN && b == -1)
        xport_mips_break(6);
    return a % b;
}

static sint32 route_distance(sint32 difference, sint32 period)
{
    sint32 offset = route_half_value(route_add(route_add(period, period), period));
    return route_sub(route_mod(route_add(difference, offset), period), route_half_value(period));
}

/* Full B4F18 scans nearby route records and chooses a passing side */
void ai_find_obstacle(AI_DRIVER *ai)
{
    FUNCTION_MARKER(0x800B4F18, "GAME.BIN");
    uint32 start = ai->order, cursor = start;
    AI_DRIVER *other_ai;
    uint32 other_car, classification;
    sint32 period, difference, ratio, own_speed, other_speed, offset, left, right, center, first, second;
    ai->obstacle = 255;
    for (;;)
    {
        cursor += 1;
        if (cursor == race_config.vehicle_count)
            cursor = 0;
        if (cursor == start)
            return;
        other_car = ai_section_order[cursor].car;
        other_ai = &ai_drivers[other_car];
        if (ai->right != other_ai->right)
            continue;
        /* Original sample index uses cursor rather than mapped car */
        period = track_world.lap_period;
        difference = route_sub(vehicle_track[cursor].next_section, vehicle_track[ai->car].next_section);
        if ((uint32)route_distance(difference, period) >= 20)
            return;
        own_speed = ai->forward_speed;
        other_speed = other_ai->forward_speed;
        if (own_speed == other_speed)
            ratio = 192000;
        else
        {
            difference = route_sub(vehicle_track[other_ai->car].section, vehicle_track[ai->car].section);
            ratio = route_div((sint32)(difference * 1500u), route_sub(own_speed, other_speed));
        }
        if ((uint32)ratio >= 301)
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
        if (classification == 1 || classification == 2)
        {
            uint32 section = vehicle_track[cursor].next_section;
            offset = track_lateral_distance(vehicle_track[cursor].section, classification == 1 ? 256 : 0, ai_route_point(other_ai->route, section)->lateral);
            offset = route_sub(route_add(offset, vehicle_collision_points[classification == 1 ? 0 : 1].vx), 128);
        }
        else
            offset = ai->offset;
        left = route_add(vehicle_collision_points[0].vx, route_sub(offset, 128));
        first = other_ai->route_max;
        if (first < left)
            continue;
        right = route_add(vehicle_collision_points[1].vx, route_add(offset, 128));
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
    FUNCTION_MARKER(0x800B5418, "GAME.BIN");
    AI_DRIVER *ai = &ai_drivers[car];
    sint32 value = ai->offset;
    if (value < 0)
    {
        value = route_add(value, 20);
        ai->offset = (sint16)value;
        if ((sint16)value <= 0)
            return;
        ai->offset = 0;
        value = ai->offset;
    }
    if (value > 0)
    {
        value = route_sub(value, 20);
        ai->offset = (sint16)value;
        if ((sint16)value < 0)
            ai->offset = 0;
    }
}

/* Full B54B8 adjusts offset relative to the selected nearby car */
void ai_adjust_passing_offset(uint32 car)
{
    FUNCTION_MARKER(0x800B54B8, "GAME.BIN");
    AI_DRIVER *ai = &ai_drivers[car];
    uint32 target = ai->obstacle;
    uint32 progress = vehicle_track[target].lane, side = ai->passing_side;
    const TRACK_SECTION *section;
    sint32 difference, amount;
    if (!progress)
        side = 0;
    else
    {
        section = track_section(vehicle_track[target].section);
        if (progress == (section->lanes & 15u))
            side = 1;
    }
    difference = route_sub(vehicle_track[target].next_section, vehicle_track[car].next_section);
    difference = route_distance(difference, ((sint32)track_world.lap_period));
    amount = (uint32)route_sub(20, difference) << 7;
    amount = route_sub(((sint32)(((sint64)amount * 0x66666667) >> 32)) >> 3, amount >> 31);
    ai->offset = (sint16)(side == 1 ? (uint16)ai->offset - (uint32)amount : (uint16)ai->offset + (uint32)amount);
}

void ai_select_target(AI_DRIVER *ai_record)
{
    FUNCTION_MARKER(0x800B52F0, "GAME.BIN");
    uint32 self = ai_record->car, selected = self;
    uint32 candidate = 0;
    sint32 nearest = 8, period, period_half, three_halves;
    if ((sint32)race_config.vehicle_count <= 0)
    {
        ai_record->target = (uint8)selected;
        return;
    }
    period = track_world.lap_period;
    {
        uint32 triple = period * 3u;
        three_halves = (sint32)(triple + (triple >> 31)) >> 1;
        period_half = (sint32)((uint32)period + ((uint32)period >> 31)) >> 1;
    }
    do
    {
        if (candidate != self && ai_record->right == ai_drivers[candidate].right)
        {
            sint32 numerator = (uint32)vehicle_track[candidate].progress - (uint32)vehicle_track[self].progress + (uint32)three_halves;
            sint32 distance;
            if (!period)
                xport_mips_break(7);
            if (numerator == INT_MIN && period == -1)
                xport_mips_break(6);
            distance = (uint32)(numerator % period) - (uint32)period_half;
            if (distance > 0 && distance < nearest)
            {
                selected = candidate;
                nearest = distance;
            }
        }
        ++candidate;
    } while ((sint32)candidate < (sint32)race_config.vehicle_count);
    ai_record->target = (uint8)selected;
}
