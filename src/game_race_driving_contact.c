#include "draft_signatures.h"
#include <stdio.h>
#include <stdlib.h>
extern sint32 draft_agent3_missing_800437EC(uint32 angle);
extern sint32 draft_agent3_missing_8004388C(uint32 angle);

static uint32 contact_shift(uint32 value, uint32 shift)
{
    if ((sint32)value < 0)
        value += (1u << shift) - 1u;
    return (uint32)((sint32)value >> shift);
}

static uint32 contact_divide(uint32 numerator, uint32 denominator)
{
    if (!denominator)
    {
        draft_agent1_missing_diagnostic("GAME97C44 original DIV break7\n");
        abort();
    }
    if (numerator == 0x80000000u && denominator == 0xFFFFFFFFu)
    {
        draft_agent1_missing_diagnostic("GAME97C44 original DIV break6\n");
        abort();
    }
    return (uint32)((sint32)numerator / (sint32)denominator);
}

void vehicle_apply_contact_roll(uint32 vehicle)
{
    FUNCTION_MARKER(0x80097C44u, "GAME.BIN");
    const VEHICLE_GROUND *ground = &vehicle_ground[vehicle];
    uint32 mask = ground->airborne_mask, index, count = 0u, sum = 0u;
    uint32 value, cosine, sine, velocity, contact_height;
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
    for (index = 0u; index < 4u; ++index)
    {
        if (((mask >> index) & 1u) == 0u)
        {
            value = (uint32)(sint32)ground->rotated_mount[index][1];
            ++count;
            sum += value;
        }
    }
    value = contact_divide(sum, count);
    value *= (uint32)(sint32)ground->normal[1];
    contact_height = contact_shift(value, 12u);
    pointer = vehicle_velocity[vehicle];
    cosine = (uint32)draft_agent3_missing_800437EC((uint32)(sint32)vehicle_orientation[vehicle].euler[1]);
    sine = (uint32)draft_agent3_missing_8004388C((uint32)(sint32)vehicle_orientation[vehicle].euler[1]);
    velocity = (uint32)pointer[0];
    value = contact_shift(velocity, 8u) * cosine;
    velocity = (uint32)pointer[2];
    value -= contact_shift(velocity, 8u) * sine;
    value = contact_shift(value, 12u);
    bounded = (sint32)value;
    if (bounded < -512)
        bounded = -512;
    else if (bounded > 512)
        bounded = 512;
    value = (uint32)bounded * contact_height;
    value = contact_shift(value, 6u);
    velocity = (uint32)vehicle_angular_velocity[vehicle][2];
    vehicle_angular_velocity[vehicle][2] = (sint32)(velocity - value);
}
