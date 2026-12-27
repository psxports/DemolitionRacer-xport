#include "game.h"
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>

static sint32 pair_add(sint32 a, sint32 b)
{
    return (sint32)((uint32)a + (uint32)b);
}

static sint32 pair_sub(sint32 a, sint32 b)
{
    return (sint32)((uint32)a - (uint32)b);
}

static sint32 pair_mul(sint32 a, sint32 b)
{
    return (sint32)((uint32)a * (uint32)b);
}

static sint32 pair_neg(sint32 a)
{
    return (sint32)(0u - a);
}

static sint32 pair_abs(sint32 a)
{
    return a < 0 ? pair_neg(a) : a;
}

static sint32 pair_shift(sint32 a, uint32 n)
{
    return pair_add(a, a < 0 ? (sint32)((1u << n) - 1u) : 0) >> n;
}

static sint32 pair_product(sint32 a, sint32 b, uint32 n)
{
    return pair_shift(pair_mul(a, b), n);
}

static sint32 pair_high(sint32 a, sint32 b)
{
    return (sint32)(((sint64)a * b) >> 32);
}

static sint32 pair_magic(sint32 a)
{
    return pair_sub(pair_high(a, 0x0C907DA5) >> 5, a >> 31);
}

static sint32 pair_div(sint32 a, sint32 b)
{
    if (!b)
        xport_mips_break(7);
    if (a == INT_MIN && b == -1)
        xport_mips_break(6);
    return a / b;
}

static uint32 pair_mod(uint32 a, uint32 b)
{
    if (!b)
        xport_mips_break(7);
    return a % b;
}

static sint32 pair_damage(uint32 owner, uint32 zone, sint32 force)
{
    return vehicle_apply_damage(owner, zone, force);
}

static sint32 pair_random_remainder(sint32 value, sint32 magic, uint32 shift, sint32 divisor)
{
    sint32 quotient = pair_sub(pair_high(value, magic) >> shift, value >> 31);
    return pair_sub(value, pair_mul(quotient, divisor));
}

static void pair_sound(uint32 vehicle, uint32 sound, sint32 volume)
{
    sint32 random = randPSX();
    sint32 frequency = pair_add(pair_random_remainder(random, 0x51EB851F, 7, 400), 3800);
    audio_play_sound(sound, -1, volume, frequency, vehicle_position[vehicle].component, NULL);
}

static void pair_abort_sound(uint32 second)
{
    uint32 owner = vehicle_motion[second].owner;
    if ((sint32)owner < (sint32)race_config.last_local_player)
        vehicle_set_impact_rumble(owner, 1024);
    pair_sound(second, pair_add(pair_random_remainder(randPSX(), 0x66666667, 1, 5), 4), 4096);
}

static uint32 pair_zone(sint32 x, sint32 z, sint32 width, sint32 rear, uint32 axis)
{
    sint32 value;
    if (axis)
    {
        value = pair_mul(x, 6);
        if (width < value)
            return z > 0 ? 2 : 6;
        if (pair_neg(width) < value)
            return z > 0 ? 1 : 7;
        return z < 1 ? 8 : 0;
    }
    value = pair_mul(z, 10);
    if (rear < value)
    {
        if (pair_mul(rear, 3) < value)
            return x > 0 ? 2 : 0;
        return x > 0 ? 3 : 11;
    }
    if (value < pair_neg(rear))
    {
        if (value < pair_mul(rear, -3))
            return x > 0 ? 6 : 8;
        return x > 0 ? 5 : 9;
    }
    return x > 0 ? 10 : 4;
}

static void pair_award(uint32 vehicle, sint32 value)
{
    if (value < 0)
        race_score_event(vehicle_motion[vehicle].owner, value == -1 ? 11 : 10);
    else
        race_score_impact(vehicle_motion[vehicle].owner, value >> 2);
}

static void pair_spin(uint32 vehicle, sint32 magnitude, sint32 mass, sint32 total_mass)
{
    sint32 force = pair_div((sint32)((uint32)pair_mul(magnitude, mass) << 1), total_mass), limit, offset;
    uint32 owner;
    if (force < 30001)
        return;
    limit = pair_sub(pair_high(force, 0x55555556), force >> 31);
    if (limit > 32767)
        limit = 32767;
    owner = vehicle_motion[vehicle].owner;
    offset = pair_sub((sint32)pair_mod(vehicle_random(owner), limit), pair_shift(limit, 1));
    vehicle_angular_velocity[vehicle].x = ((uint32)pair_add(vehicle_angular_velocity[vehicle].x, offset));
    offset = pair_sub((sint32)pair_mod(vehicle_random(owner), limit), pair_shift(limit, 1));
    vehicle_angular_velocity[vehicle].y = ((uint32)pair_add(vehicle_angular_velocity[vehicle].y, offset));
    offset = pair_sub((sint32)pair_mod(vehicle_random(owner), (uint32)limit << 1), limit);
    vehicle_velocity[vehicle].y = ((uint32)pair_sub(pair_high(force, 0x66666667) >> 1, force >> 31));
    vehicle_angular_velocity[vehicle].z = ((uint32)pair_add(vehicle_angular_velocity[vehicle].z, offset));
}

/* Full original GAME 92450 with native packed contact input */
void vehicle_resolve_pair_impact(uint32 first, uint32 second, const sint16 contact[4], sint32 angle, sint32 fraction, uint32 corner)
{
    FUNCTION_MARKER(0x80092450, "GAME.BIN");
    uint32 vehicles[2], axis, normal, index, component, classification, winner;
    sint32 c, s, velocity[2][2], angular[2], point[2][2], mass[2], extent_width, extent_rear;
    sint32 inertia, coefficient, impulse, magnitude, denominator, value, other, move_x, move_z;
    sint32 damage[2], squares[2], vx[2], vz[2], dot, category, low, high, rotation, scale, depth;
    vehicles[0] = first;
    vehicles[1] = second;
    angular[0] = vehicle_angular_velocity[first].y;
    angular[1] = vehicle_angular_velocity[second].y;
    c = rcos(angle);
    s = rsin(angle);
    for (index = 0; index < 2; ++index)
    {
        value = vehicle_velocity[vehicles[index]].x;
        other = vehicle_velocity[vehicles[index]].z;
        velocity[index][0] = pair_shift(pair_sub(pair_mul(value, c), pair_mul(other, s)), 12);
        velocity[index][1] = pair_shift(pair_add(pair_mul(value, s), pair_mul(other, c)), 12);
    }
    point[0][0] = contact[0];
    point[0][1] = contact[1];
    point[1][0] = contact[2];
    point[1][1] = contact[3];
    extent_width = vehicle_collision_points[1].vx;
    extent_rear = pair_neg(vehicle_collision_points[2].vz);
    mass[0] = vehicle_motion[first].mass;
    mass[1] = vehicle_motion[second].mass;
    value = pair_abs(pair_sub(extent_width, pair_abs(point[0][0])));
    other = point[0][1] > 0 ? pair_abs(pair_sub(vehicle_collision_points[0].vz, point[0][1])) : pair_abs(pair_add(extent_rear, point[0][1]));
    axis = value >= other;
    normal = axis ? 1 : 0;
    value = pair_sub(point[0][normal], point[1][normal]);
    if (!axis)
    {
        move_x = pair_shift(value > 0 ? c : pair_neg(c), 1);
        move_z = pair_shift(value > 0 ? pair_neg(s) : s, 1);
    }
    else
    {
        move_x = pair_shift(value > 0 ? s : pair_neg(s), 1);
        move_z = pair_shift(value > 0 ? c : pair_neg(c), 1);
    }
    vehicle_position[first].x = ((uint32)pair_sub(vehicle_position[first].x, move_x));
    vehicle_position[first].z = ((uint32)pair_sub(vehicle_position[first].z, move_z));
    vehicle_position[second].x = ((uint32)pair_add(vehicle_position[second].x, move_x));
    vehicle_position[second].z = ((uint32)pair_add(vehicle_position[second].z, move_z));
    inertia = PAIR_COLLISION_INERTIA;
    coefficient = pair_add(pair_mul(pair_add(inertia, pair_mul(point[1][1 - normal], point[1][1 - normal])), mass[0]), pair_mul(pair_add(inertia, pair_mul(point[0][1 - normal], point[0][1 - normal])), mass[1]));
    coefficient = pair_div((sint32)((uint32)pair_mul(pair_shift(inertia, 8), 17) << 8), pair_shift(coefficient, 8));
    value = pair_sub(pair_add(velocity[1][normal], pair_magic(pair_mul(angular[1], point[1][1 - normal]))), velocity[0][normal]);
    value = pair_sub(value, pair_magic(pair_mul(angular[0], point[0][1 - normal])));
    impulse = pair_product(coefficient, value, 12);
    if ((impulse ^ pair_sub(point[1][normal], point[0][normal])) < 0)
    {
        pair_abort_sound(second);
        return;
    }
    value = pair_div(pair_mul(pair_mul(impulse, point[0][1 - normal]), mass[0]), pair_magic(inertia));
    other = pair_div(pair_mul(pair_mul(impulse, point[1][1 - normal]), mass[1]), pair_magic(inertia));
    angular[0] = axis ? pair_sub(angular[0], value) : pair_add(angular[0], value);
    angular[1] = axis ? pair_add(angular[1], other) : pair_sub(angular[1], other);
    velocity[0][normal] = pair_add(velocity[0][normal], pair_mul(impulse, mass[0]));
    velocity[1][normal] = pair_sub(velocity[1][normal], pair_mul(impulse, mass[1]));
    magnitude = pair_abs(pair_mul(impulse, pair_add(mass[0], mass[1])));
    if (magnitude > 0 && (sint32)corner < 256)
    {
        scale = magnitude >> 8;
        damage[0] = pair_damage(vehicle_motion[first].owner, pair_zone(point[0][0], point[0][1], extent_width, extent_rear, axis), scale);
        damage[1] = pair_damage(vehicle_motion[second].owner, vehicle_corner_zone[corner], scale);
        if (!vehicle_motion[first].impact.tracking_spin && !vehicle_motion[second].impact.tracking_spin)
        {
            for (index = 0; index < 2; ++index)
            {
                vx[index] = vehicle_velocity[vehicles[index]].x >> 8;
                vz[index] = vehicle_velocity[vehicles[index]].z >> 8;
                squares[index] = pair_add(pair_mul(vx[index], vx[index]), pair_mul(vz[index], vz[index]));
            }
            if (squares[0] >= 1025 || squares[1] >= 1025)
            {
                winner = squares[0] < squares[1];
                if (squares[0] < 1025 || squares[1] < 1025)
                {
                    index = winner ? 0 : 1;
                    squares[index] = 900;
                    rotation = vehicle_angles[vehicles[index]].y >> 8;
                    vx[index] = pair_mul(rsin(rotation), 30) >> 12;
                    vz[index] = pair_mul(rcos(rotation), 30) >> 12;
                }
                dot = pair_add(pair_mul(vx[0], vx[1]), pair_mul(vz[0], vz[1])) >> 4;
                value = pair_mul(squares[1] >> 4, squares[0] >> 4);
                other = pair_mul(dot, (sint32)((uint32)dot << 1));
                if ((uint32)value < (uint32)other)
                {
                    if (axis)
                        classification = dot > 0 ? 3 : 4;
                    else
                    {
                        classification = 2;
                        low = pair_sub(vehicle_position[second].x, vehicle_position[first].x) >> 12;
                        high = pair_sub(vehicle_position[second].z, vehicle_position[first].z) >> 12;
                        value = pair_add(pair_mul(vx[0], low), pair_mul(vz[0], high));
                        winner = value < pair_neg(pair_add(pair_mul(vx[1], low), pair_mul(vz[1], high)));
                    }
                }
                else
                {
                    winner = 1 - axis;
                    index = winner ? 0 : 1;
                    rotation = vehicle_angles[vehicles[index]].y >> 8;
                    low = rsin(rotation);
                    high = rcos(rotation);
                    value = pair_add(pair_mul(point[index][1], low), pair_mul(point[index][0], high)) >> 12;
                    other = pair_sub(pair_mul(point[index][1], high), pair_mul(point[index][0], low)) >> 12;
                    depth = vehicle_bounds.radius >> 4;
                    denominator = pair_mul(pair_mul(squares[1 - index] >> 2, depth), depth);
                    value = pair_sub(pair_mul(value, vz[1 - index]), pair_mul(other, vx[1 - index])) >> 4;
                    classification = (uint32)denominator < (uint32)pair_mul(value, value);
                }
                for (index = 0; index < 2; ++index)
                {
                    uint32 vehicle = vehicles[index], opponent = vehicles[1 - index];
                    VEHICLE_IMPACT *impact = &vehicle_motion[vehicle].impact;
                    VEHICLE_MOTION *other_car = &vehicle_motion[opponent];
                    impact->classification = classification;
                    impact->spin_category = 0;
                    impact->recorded = 1;
                    impact->won = (uint8)(index == winner);
                    impact->wall_scored = 0;
                    for (component = 0; component < 3; ++component)
                    {
                        impact->position.component[component] = vehicle_position[vehicle].component[component];
                    }
                    impact->tick = race_clock.tick;
                    impact->yaw = vehicle_angles[vehicle].y;
                    impact->opponent = other_car->owner;
                    if (index == winner && damage[1 - index])
                    {
                        other_car->impact.tracking_spin = 1;
                        pair_award(vehicle, damage[1 - index]);
                    }
                    else
                        other_car->impact.tracking_spin = 0;
                    impact->wins = (uint16)(impact->wins + impact->won);
                    impact->spins = (uint16)(impact->spins + impact->tracking_spin);
                }
            }
        }
    }
    scale = pair_sub(256, fraction);
    for (index = 0; index < 2; ++index)
    {
        uint32 slot = vehicles[index];
        for (component = 0; component < 2; ++component)
        {
            uint32 axis_index = component * 2;
            value = pair_product(pair_product(scale, vehicle_velocity[slot].component[axis_index], 8), (sint32)race_clock.step, 8);
            vehicle_position[slot].component[axis_index] = pair_sub(vehicle_position[slot].component[axis_index], value);
        }
    }
    for (index = 0; index < 2; ++index)
    {
        value = pair_product(pair_product(scale, vehicle_angular_velocity[vehicles[index]].y, 8), ((sint32)race_clock.step), 8);
        vehicle_angles[vehicles[index]].y = ((uint32)pair_sub(vehicle_angles[vehicles[index]].y, value));
    }
    vehicle_angular_velocity[first].y = ((uint32)angular[0]);
    vehicle_angular_velocity[second].y = ((uint32)angular[1]);
    for (index = 0; index < 2; ++index)
    {
        value = pair_shift(pair_add(pair_mul(velocity[index][0], c), pair_mul(velocity[index][1], s)), 12);
        other = pair_shift(pair_add(pair_mul(pair_neg(velocity[index][0]), s), pair_mul(velocity[index][1], c)), 12);
        vehicle_velocity[vehicles[index]].x = ((uint32)value);
        vehicle_velocity[vehicles[index]].z = ((uint32)other);
    }
    for (index = 0; index < 2; ++index)
    {
        uint32 slot = vehicles[index];
        for (component = 0; component < 2; ++component)
        {
            uint32 axis_index = component * 2;
            value = pair_product(pair_product(scale, vehicle_velocity[slot].component[axis_index], 8), (sint32)race_clock.step, 8);
            vehicle_position[slot].component[axis_index] = pair_add(vehicle_position[slot].component[axis_index], value);
        }
    }
    for (index = 0; index < 2; ++index)
    {
        value = pair_product(pair_product(scale, vehicle_angular_velocity[vehicles[index]].y, 8), ((sint32)race_clock.step), 8);
        vehicle_angles[vehicles[index]].y = ((uint32)pair_add(vehicle_angles[vehicles[index]].y, value));
    }
    vehicle_motion[first].collision_partner = (sint8)vehicle_motion[second].owner;
    vehicle_motion[second].collision_partner = (sint8)vehicle_motion[first].owner;
    value = pair_abs(pair_shift(magnitude, 10));
    if (value >= 256)
        value = 255;
    vehicle_motion[second].impact_strength = (uint8)value;
    vehicle_motion[first].impact_strength = vehicle_motion[second].impact_strength;
    vehicle_refresh_wheel_contacts(first);
    vehicle_refresh_wheel_contacts(second);
    if (race_config.last_local_player && vehicle_motion[first].owner < 2 && vehicle_motion[second].owner < 2)
    {
        if (magnitude > 12800)
        {
            if (magnitude > 25600)
            {
                value = (uint32)magnitude << 12;
                scale = pair_sub(pair_high(value, 0x51EB851F) >> 14, value >> 31);
                scale = pair_add(scale, scale >> 1);
                if (scale > 4096)
                    scale = 4096;
                vehicle_set_impact_rumble(vehicle_motion[first].owner, 1024);
                vehicle_set_impact_rumble(vehicle_motion[second].owner, 1024);
                category = pair_add(pair_random_remainder(randPSX(), 0x66666667, 1, 5), 4);
            }
            else
            {
                scale = 4096;
                vehicle_set_impact_rumble(vehicle_motion[first].owner, 2048);
                vehicle_set_impact_rumble(vehicle_motion[second].owner, 2048);
                category = (randPSX() & 1) + 2;
            }
            pair_sound(first, category, scale);
            vehicle_emit_debris(first, 0);
            vehicle_emit_debris(second, 0);
        }
    }
    else
    {
        index = race_config.last_local_player < vehicle_motion[first].owner ? 1 : 0;
        if (race_config.last_local_player >= vehicle_motion[vehicles[index]].owner && magnitude > 12800)
        {
            if (magnitude > 25600)
            {
                value = (uint32)magnitude << 12;
                scale = pair_sub(pair_high(value, 0x51EB851F) >> 14, value >> 31);
                if (scale > 4096)
                    scale = 4096;
                vehicle_set_impact_rumble(vehicle_motion[vehicles[index]].owner, 1024);
                category = pair_add(pair_random_remainder(randPSX(), 0x66666667, 1, 5), 4);
            }
            else
            {
                scale = 4096;
                vehicle_set_impact_rumble(vehicle_motion[vehicles[index]].owner, 2048);
                category = (randPSX() & 1) + 2;
            }
            pair_sound(vehicles[index], category, scale);
            vehicle_emit_debris(vehicles[index], 0);
        }
    }
    pair_spin(first, magnitude, mass[0], pair_add(mass[0], mass[1]));
    pair_spin(second, magnitude, mass[1], pair_add(mass[0], mass[1]));
}
