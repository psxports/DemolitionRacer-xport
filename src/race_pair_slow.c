#include <limits.h>
#include <stdlib.h>
#include <string.h>

#include "game.h"

static sint32 slow_sub(sint32 a, sint32 b)
{
    return (sint32)((uint32)a - (uint32)b);
}

static sint32 slow_mul(sint32 a, sint32 b)
{
    return (sint32)((uint32)a * (uint32)b);
}

static sint32 slow_div(sint32 a, sint32 b)
{
    XASSERT(b && !((a == INT_MIN && b == -1)));
    return a / b;
}

static sint16 slow_up(uint32 vehicle, SVECTOR *orientation)
{
    MATRIX matrix = {0};
    SVECTOR result = {0};
    memcpy(matrix.m, vehicle_orientation[vehicle].transform.m, sizeof(matrix.m));
    ApplyMatrixSV(&matrix, orientation, &result);
    return result.vy;
}

void vehicle_resolve_vertical_contact(uint32 first_car, uint32 second_car)
{
    FUNCTION_MARKER(0x80095054, "GAME.BIN");
    uint32 lower = first_car;
    uint32 upper = second_car;
    uint32 temporary, i;
    VECTOR delta = {0};
    SVECTOR orientation = {0, 4096, 0, 0}, normal = {0};
    sint32 upright, radius, limit, ratio, scale, approach;
    sint32 components[3], impulses[3];
    upright = slow_sub(vehicle_position[upper].y, vehicle_position[lower].y) >> 8;
    delta.vy = upright;
    if (upright < 0)
    {
        temporary = lower;
        lower = upper;
        upper = temporary;
        delta.vy = 0u - upright;
    }
    delta.vx = slow_sub(vehicle_position[upper].x, vehicle_position[lower].x) >> 8;
    delta.vz = slow_sub(vehicle_position[upper].z, vehicle_position[lower].z) >> 8;
    radius = (uint32)vehicle_bounds.radius << 1;
    limit = (sint32)(slow_mul(radius, radius) * 9u) >> 4;
    if ((sint32)(pair_squared_distance(&delta) << 12) >= limit)
        return;
    upright = slow_up(upper, &orientation);
    if (upright > 0)
    {
        sint32 other_up = slow_up(lower, &orientation);
        if (other_up < upright)
            upright = other_up;
        if (upright > 0)
        {
            ratio = slow_div((sint32)((uint32)vehicle_collision_points[5].vy << 12), vehicle_collision_points[5].vz);
            if (ratio < 0)
                ratio = 0u - ratio;
            if (ratio < 4096)
            {
                uint32 root = race_sqrt_q12(slow_sub(4096, slow_mul(upright, upright) >> 12));
                scale = (uint32)ratio + (uint32)(slow_mul((sint32)root, slow_sub(4096, ratio)) >> 12);
                if (scale < 1024)
                    scale = 1024;
                delta.vy = slow_div((sint32)((uint32)delta.vy << 12), scale);
                if ((sint32)(pair_squared_distance(&delta) << 12) >= limit)
                    return;
            }
        }
    }
    vector_normalize_short(&delta, &normal);
    components[0] = normal.vx;
    components[1] = normal.vy;
    components[2] = normal.vz;
    approach = 0;
    for (i = 0; i < 3; ++i)
    {
        sint32 velocity = (sint16)(slow_sub(vehicle_velocity[upper].component[i], vehicle_velocity[lower].component[i]) >> 8);
        approach = (uint32)approach + (uint32)slow_mul(components[i], velocity);
    }
    approach >>= 12;
    if (approach >= 0)
        return;
    if (upright >= 4001 && normal.vy >= 2897)
        vehicle_try_crush(upper, lower, &delta);
    for (i = 0; i < 3; ++i)
    {
        sint32 product = slow_mul(components[i], approach);
        // Preserve the original one-bit negative correction before shifting
        impulses[i] = (sint32)((uint32)product + ((uint32)product >> 31)) >> 5;
    }
    for (i = 0; i < 3; ++i)
    {
        vehicle_velocity[lower].component[i] = (uint32)vehicle_velocity[lower].component[i] + (uint32)impulses[i];
    }
    for (i = 0; i < 3; ++i)
    {
        vehicle_velocity[upper].component[i] = (uint32)vehicle_velocity[upper].component[i] - (uint32)impulses[i];
    }
}
