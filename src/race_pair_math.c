#include "game.h"
#include <stdlib.h>
#include <limits.h>

static sint32 pair_vertical_absolute(sint16 value)
{
    return value < 0 ? -value : (sint32)value;
}

static void pair_vertical_rotate(const sint16 quaternion[4], const sint16 *input, sint16 *output)
{
    sint16 conjugate[4];
    conjugate[0] = (sint16)(0u - (uint16)quaternion[0]);
    conjugate[1] = (sint16)(0u - (uint16)quaternion[1]);
    conjugate[2] = (sint16)(0u - (uint16)quaternion[2]);
    conjugate[3] = quaternion[3];
    output[0] = input[0];
    output[1] = input[1];
    output[2] = input[2];
    output[3] = 0;
    quaternion_multiply(conjugate, output, output);
    quaternion_multiply(output, quaternion, output);
}

uint32 vehicle_try_crush(uint32 upper, uint32 lower, const VECTOR *delta)
{
    FUNCTION_MARKER(0x80094DF0, "GAME.BIN");
    sint32 width = vehicle_collision_points[5].vx, length = vehicle_collision_points[5].vz;
    sint16 input[4], rotated[4];
    width += width >> 1;
    length += length >> 1;
    if ((vehicle_damage[upper].flags & 1u) != 0 || (vehicle_damage[lower].flags & 1u) != 0 || vehicle_velocity[upper].y >= -32766)
        return 0;
    input[0] = (sint16)delta->vx;
    input[1] = 0;
    input[2] = (sint16)delta->vz;
    input[3] = 0;
    pair_vertical_rotate(vehicle_orientation[upper].quaternion.component, input, rotated);
    if (width < pair_vertical_absolute(rotated[0]) || length < pair_vertical_absolute(rotated[2]))
        return 0;
    pair_vertical_rotate(vehicle_orientation[lower].quaternion.component, input, rotated);
    if (width < pair_vertical_absolute(rotated[0]) || length < pair_vertical_absolute(rotated[2]))
        return 0;
    vehicle_destroy(vehicle_motion[lower].owner, lower);
    race_score_event(vehicle_motion[upper].owner, 12);
    return 1;
}

static uint32 pair_leading(sint32 value)
{
    uint32 bits = value, leading = 0;
    if (value < 0)
        bits = ~bits;
    if (!bits)
        return 32;
    while (!(bits & 0x80000000))
    {
        ++leading;
        bits <<= 1;
    }
    return leading;
}

static sint32 pair_checked_add(sint32 first, sint32 second)
{
    sint64 sum = (sint64)first + second;
    XASSERT(sum <= INT_MAX && sum >= INT_MIN);
    return (sint32)sum;
}

/* Original 366D4 excludes the X square on its negative-scale branch */
uint32 pair_squared_distance(const VECTOR *vector)
{
    sint32 values[3] = {vector->vx, vector->vy, vector->vz};
    uint32 leading = pair_leading(values[0]), index;
    sint32 scale, squares[3];
    for (index = 1; index < 3; ++index)
    {
        uint32 candidate = pair_leading(values[index]);
        if (candidate < leading)
            leading = candidate;
    }
    scale = (sint32)leading - 17;
    for (index = 0; index < 3; ++index)
    {
        sint32 value = scale < 0 ? values[index] >> (-scale & 31u) : values[index];
        value = (sint16)value;
        squares[index] = (value * value) >> 12;
    }
    if (scale < 0)
    {
        pair_checked_add(squares[0], squares[1]);
        return pair_checked_add(squares[1], squares[2]);
    }
    return pair_checked_add(pair_checked_add(squares[0], squares[1]), squares[2]);
}
