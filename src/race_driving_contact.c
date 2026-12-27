#include "game.h"
#include <stdio.h>
#include <stdlib.h>

static uint32 contact_shift(uint32 value, uint32 shift)
{
    if ((sint32)value < 0)
        value += (1u << shift) - 1u;
    return (uint32)((sint32)value >> shift);
}

static uint32 contact_divide(uint32 numerator, uint32 denominator)
{
    XASSERT(denominator);
    XASSERT(numerator != 0x80000000 || denominator != 0xFFFFFFFF);
    return (uint32)((sint32)numerator / (sint32)denominator);
}

void vehicle_apply_contact_roll(uint32 vehicle)
{
    FUNCTION_MARKER(0x80097C44, "GAME.BIN");
    const VEHICLE_GROUND *ground = &vehicle_ground[vehicle];
    uint32 mask = ground->airborne_mask, index, count = 0, sum = 0;
    uint32 value, c, s, velocity, contact_height;
    const sint32 *pointer;
    sint32 bounded;
    switch (mask)
    {
        case 0u:
        case 1u:
        case 2u:
        case 4u:
        case 6u:
        case 8u:
        case 9u:
        case 15u:
            return;
        default:
            break;
    }
    for (index = 0; index < 4; ++index)
    {
        if ((mask >> index & 1u) == 0u)
        {
            value = ground->rotated_mount[index].y;
            ++count;
            sum += value;
        }
    }
    value = contact_divide(sum, count);
    value *= ground->normal.y;
    contact_height = contact_shift(value, 12);
    pointer = vehicle_velocity[vehicle].component;
    c = rcos((sint32)vehicle_orientation[vehicle].euler.y);
    s = rsin((sint32)vehicle_orientation[vehicle].euler.y);
    value = contact_shift(pointer[0], 8) * c;
    value -= contact_shift(pointer[2], 8) * s;
    value = contact_shift(value, 12);
    bounded = value;
    if (bounded < -512)
        bounded = -512;
    else if (bounded > 512)
        bounded = 512;
    value = bounded * contact_height;
    value = contact_shift(value, 6);
    velocity = vehicle_angular_velocity[vehicle].z;
    vehicle_angular_velocity[vehicle].z = velocity - value;
}
