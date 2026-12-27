#include "game.h"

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
    return df_shift(df_mul(a, b), 8);
}

void vehicle_update_suspension(uint32 vehicle, sint32 force_x, sint32 force_z)
{
    FUNCTION_MARKER(0x8009745C, "GAME.BIN");
    const DRIVE_SPEC *spec = vehicle_drive[vehicle].spec;
    sint32 stiffness = spec->stiffness;
    sint32 damping = spec->damping;
    sint32 coupling = spec->force_coupling;
    sint32 limit = spec->travel_limit;
    sint32 auxiliary = spec->clearance_gain;
    sint32 negative_limit = 0u - limit;
    sint32 velocity, position, projection, x, z, timestep;
    VEHICLE_GROUND *ground = &vehicle_ground[vehicle];
    uint32 index;
    for (index = 0; index < 4; ++index)
    {
        const sint32 *sample = ground->wheel_center[index].component;
        x = df_sub(sample[0], df_shift(vehicle_position[vehicle].x, 8));
        z = df_sub(sample[2], df_shift(vehicle_position[vehicle].z, 8));
        projection = df_shift(df_add(df_mul(force_x, x), df_mul(force_z, z)), 8);
        velocity = df_add(ground->travel_velocity[index], df_product(projection, coupling));
        velocity = df_add(velocity, df_product(ground->clearance[index], auxiliary));
        velocity = df_sub(velocity, df_add(df_product(ground->travel[index], stiffness), df_product(velocity, damping)));
        if (velocity + 15u < 31)
            velocity = 0;
        timestep = race_clock.step;
        ground->travel_velocity[index] = velocity;
        position = df_add(ground->travel[index], df_product(velocity, timestep));
        ground->travel[index] = position;
        if (position > limit)
        {
            ground->travel[index] = limit;
            ground->travel_velocity[index] = 0;
        }
        if (ground->travel[index] < negative_limit)
        {
            ground->travel[index] = negative_limit;
            ground->travel_velocity[index] = 0;
        }
    }
    x = df_shift(df_add(ground->wheel_center[0].x, ground->wheel_center[1].x), 1);
    x = df_sub(x, df_shift(vehicle_position[vehicle].x, 8));
    z = df_shift(df_add(ground->wheel_center[0].z, ground->wheel_center[1].z), 1);
    z = df_sub(z, df_shift(vehicle_position[vehicle].z, 8));
    projection = df_shift(df_add(df_mul(force_x, x), df_mul(force_z, z)), 8);
    velocity = df_add(ground->axle_velocity, df_product(projection, coupling));
    velocity = df_sub(velocity, df_add(df_product(ground->axle_travel, stiffness), df_product(velocity, damping)));
    timestep = race_clock.step;
    ground->axle_velocity = velocity;
    position = df_add(ground->axle_travel, df_product(velocity, timestep));
    ground->axle_travel = position;
    if (position > limit)
    {
        ground->axle_travel = limit;
        ground->axle_velocity = 0;
    }
    if (ground->axle_travel < negative_limit)
    {
        ground->axle_travel = negative_limit;
        ground->axle_velocity = 0;
    }
}
