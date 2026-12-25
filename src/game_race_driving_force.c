#include "draft_signatures.h"

static sint32 df_add(sint32 a, sint32 b)
{
    return (sint32)((uint32)a + (uint32)b);
}

static sint32 df_sub(sint32 a, sint32 b)
{
    return (sint32)((uint32)a - (uint32)b);
}

static sint32 df_mul(sint32 a, sint32 b)
{
    return (sint32)((uint32)a * (uint32)b);
}

static sint32 df_shift(sint32 value, uint32 shift)
{
    return df_add(value, value < 0 ? (sint32)((1u << shift) - 1u) : 0) >> shift;
}

static sint32 df_product(sint32 a, sint32 b)
{
    return df_shift(df_mul(a, b), 8u);
}

void vehicle_update_suspension(uint32 vehicle, sint32 force_x, sint32 force_z)
{
    FUNCTION_MARKER(0x8009745Cu, "GAME.BIN");
    const DRIVE_SPEC *spec = vehicle_drive[vehicle].spec;
    sint32 stiffness = spec->stiffness;
    sint32 damping = spec->damping;
    sint32 coupling = spec->force_coupling;
    sint32 limit = spec->travel_limit;
    sint32 auxiliary = spec->clearance_gain;
    sint32 negative_limit = (sint32)(0u - (uint32)limit);
    sint32 velocity, position, projection, x, z, timestep;
    VEHICLE_GROUND *ground = &vehicle_ground[vehicle];
    uint32 index;
    for (index = 0u; index < 4u; ++index)
    {
        const sint32 *sample = ground->wheel_center[index];
        x = df_sub(sample[0], df_shift(vehicle_position[vehicle][0], 8u));
        z = df_sub(sample[2], df_shift(vehicle_position[vehicle][2], 8u));
        projection = df_shift(df_add(df_mul(force_x, x), df_mul(force_z, z)), 8u);
        velocity = df_add(ground->travel_velocity[index], df_product(projection, coupling));
        velocity = df_add(velocity, df_product(ground->clearance[index], auxiliary));
        velocity = df_sub(velocity, df_add(df_product(ground->travel[index], stiffness), df_product(velocity, damping)));
        if ((uint32)velocity + 15u < 31u)
            velocity = 0;
        timestep = ((sint32)race_clock.step);
        ground->travel_velocity[index] = velocity;
        position = df_add(ground->travel[index], df_product(velocity, timestep));
        ground->travel[index] = position;
        if (position > limit)
        {
            ground->travel[index] = limit;
            ground->travel_velocity[index] = 0;
        }
        position = ground->travel[index];
        if (position < negative_limit)
        {
            ground->travel[index] = negative_limit;
            ground->travel_velocity[index] = 0;
        }
    }
    x = df_shift(df_add(ground->wheel_center[0][0], ground->wheel_center[1][0]), 1u);
    x = df_sub(x, df_shift(vehicle_position[vehicle][0], 8u));
    z = df_shift(df_add(ground->wheel_center[0][2], ground->wheel_center[1][2]), 1u);
    z = df_sub(z, df_shift(vehicle_position[vehicle][2], 8u));
    projection = df_shift(df_add(df_mul(force_x, x), df_mul(force_z, z)), 8u);
    velocity = df_add(ground->axle_velocity, df_product(projection, coupling));
    velocity = df_sub(velocity, df_add(df_product(ground->axle_travel, stiffness), df_product(velocity, damping)));
    timestep = ((sint32)race_clock.step);
    ground->axle_velocity = velocity;
    position = df_add(ground->axle_travel, df_product(velocity, timestep));
    ground->axle_travel = position;
    if (position > limit)
    {
        ground->axle_travel = limit;
        ground->axle_velocity = 0;
    }
    position = ground->axle_travel;
    if (position < negative_limit)
    {
        ground->axle_travel = negative_limit;
        ground->axle_velocity = 0;
    }
}
