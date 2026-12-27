#include "game.h"
#include <string.h>

uint32 vehicle_random(uint32 vehicle)
{
    FUNCTION_MARKER(0x8001B884, "SLUS_009.69");
    uint32 seed = vehicle_motion[vehicle].random_seed * 0x01DF5E0D + 1;
    vehicle_motion[vehicle].random_seed = seed;
    return seed << 24 | seed >> 8;
}

static sint32 pair_effect_shift(sint32 value, uint32 shift)
{
    return (sint32)(value + (value < 0 ? (1u << shift) - 1u : 0u)) >> shift;
}

/* Full original thirteen-entry effect position switch */
void vehicle_emit_debris(uint32 player, uint32 force)
{
    FUNCTION_MARKER(0x800AF468, "GAME.BIN");
    static const sint32 vertical[5] = {3400, 3000, 3200, 2800, 2900};
    static const sint32 scale_y[3] = {-180, -195, -170};
    static const sint32 scale_xz[3] = {35, 25, 50};
    sint32 count, index, intensity;
    uint32 mode;
    const sint32 *position_address;
    VECTOR position;
    SVECTOR rotation = {0}, scale = {0};
    /* Original velocity shift is arithmetic before multiplication */
    scale.vx = (sint16)pair_effect_shift((sint32)((vehicle_velocity[player].x >> 4) * 7u), 3);
    scale.vz = (sint16)pair_effect_shift((sint32)((vehicle_velocity[player].z >> 4) * 7u), 3);
    rotation = scale;
    if (race_clock.tick - race_effects.last_collision_tick < 10)
        return;
    race_effects.last_collision_tick = race_clock.tick;
    force &= 255;
    if (vehicle_motion[player].impact_strength < 24 && !force)
        return;
    mode = vehicle_motion[player].impact.classification;
    switch (mode)
    {
        case 0:
        case 11:
            position_address = vehicle_ground[player].wheel_point[0].component;
            break;
        case 2:
        case 3:
            position_address = vehicle_ground[player].wheel_point[1].component;
            break;
        case 8:
        case 9:
            position_address = vehicle_ground[player].wheel_point[2].component;
            break;
        case 5:
        case 6:
            position_address = vehicle_ground[player].wheel_point[3].component;
            break;
        default:
            position_address = vehicle_position[player].component;
            break;
    }
    position.vx = position_address[0];
    position.vy = position_address[1];
    position.vz = position_address[2];
    intensity = vehicle_motion[player].impact_strength * 100 / 255;
    if (force)
    {
        intensity = 100;
        position.vx = (uint32)vehicle_position[player].x;
        position.vy = (uint32)vehicle_position[player].y;
        position.vz = (uint32)vehicle_position[player].z;
    }
    count = intensity * 6 / 100 + 4;
    for (index = 0; index < count; ++index)
    {
        rotation.vy = (sint16)vertical[randPSX() % 5u];
        scale.vy = (sint16)scale_y[randPSX() % 3u];
        scale.vx = (sint16)scale_xz[randPSX() % 3u];
        scale.vz = (sint16)scale_xz[randPSX() % 3u];
        if (randPSX() & 1)
            scale.vx = (sint16)(0 - (uint32)(uint16)scale.vx);
        if (randPSX() & 1)
            scale.vz = (sint16)(0 - (uint32)(uint16)scale.vz);
        EFFECT_FRAME *debris = race_effects.debris[randPSX() % 4u];
        effect_spawn_sprite(debris, &position, &rotation, &scale, 100);
    }
}

void vehicle_update_spin_score(uint32 slot)
{
    VEHICLE_IMPACT *impact = &vehicle_motion[slot].impact;
    uint32 missing = ~vehicle_ground[slot].airborne_mask;
    sint32 delta = (sint32)((uint32)vehicle_angles[slot].y - (uint32)impact->yaw) >> 8;
    uint32 torque_x = vehicle_motion[slot].rear_grip_loss, torque_z = vehicle_motion[slot].front_grip_loss;
    sint32 category;
    if ((missing & 5) != 0 && (missing & 10) != 0 && (torque_z + 1000 < 2001 || torque_x + 1000 < 2001))
    {
        uint32 previous = impact->spin_category;
        if (previous != 0)
        {
            if ((sint32)previous >= 5)
                previous -= 4;
            race_score_event(impact->opponent, previous - 1);
        }
        impact->tracking_spin = 0;
        return;
    }
    if (delta > 1024)
    {
        if (delta < 3073)
            category = delta < 2049 ? 5 : 6;
        else
            category = delta < 4097 ? 7 : 8;
    }
    else if (delta < -1024)
    {
        if (delta < -3072)
            category = delta < -4096 ? 4 : 3;
        else
            category = delta < -2048 ? 2 : 1;
    }
    else
        category = 0;
    impact->spin_category = category;
}
