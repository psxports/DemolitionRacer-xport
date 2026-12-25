#include "draft_signatures.h"
#include <string.h>

uint32 vehicle_random(uint32 vehicle)
{
    FUNCTION_MARKER(0x8001B884u, "SLUS_009.69");
    uint32 seed = vehicle_motion[vehicle].random_seed * 0x01DF5E0Du + 1u;
    vehicle_motion[vehicle].random_seed = seed;
    return (seed << 24) | (seed >> 8);
}

static sint32 pair_effect_shift(sint32 value, uint32 shift)
{
    return (sint32)((uint32)value + (value < 0 ? (1u << shift) - 1u : 0u)) >> shift;
}

/* Full original thirteen-entry effect position switch */
void vehicle_emit_debris(uint32 player, uint32 force)
{
    FUNCTION_MARKER(0x800AF468u, "GAME.BIN");
    static const sint32 vertical[5] = {3400, 3000, 3200, 2800, 2900};
    static const sint32 scale_y[3] = {-180, -195, -170};
    static const sint32 scale_xz[3] = {35, 25, 50};
    sint32 count, index, intensity;
    uint32 mode, elapsed;
    const sint32 *position_address;
    VECTOR position;
    SVECTOR rotation = {0}, scale = {0};
    /* Original velocity shift is arithmetic before multiplication */
    scale.vx = (sint16)pair_effect_shift((sint32)((uint32)((sint32)(uint32)vehicle_velocity[player][0] >> 4) * 7u), 3u);
    scale.vz = (sint16)pair_effect_shift((sint32)((uint32)((sint32)(uint32)vehicle_velocity[player][2] >> 4) * 7u), 3u);
    rotation = scale;
    elapsed = race_clock.tick - race_effects.last_collision_tick;
    if (elapsed < 10u)
        return;
    race_effects.last_collision_tick = race_clock.tick;
    force &= 255u;
    if (vehicle_motion[player].impact_strength < 24u && !force)
        return;
    mode = vehicle_motion[player].impact.classification;
    switch (mode)
    {
        case 0:
        case 11:
            position_address = vehicle_ground[player].wheel_point[0];
            break;
        case 2:
        case 3:
            position_address = vehicle_ground[player].wheel_point[1];
            break;
        case 8:
        case 9:
            position_address = vehicle_ground[player].wheel_point[2];
            break;
        case 5:
        case 6:
            position_address = vehicle_ground[player].wheel_point[3];
            break;
        default:
            position_address = vehicle_position[player];
            break;
    }
    position.vx = position_address[0];
    position.vy = position_address[1];
    position.vz = position_address[2];
    intensity = (sint32)(vehicle_motion[player].impact_strength * 100u) / 255;
    if (force)
    {
        intensity = 100;
        position.vx = (sint32)(uint32)vehicle_position[player][0];
        position.vy = (sint32)(uint32)vehicle_position[player][1];
        position.vz = (sint32)(uint32)vehicle_position[player][2];
    }
    count = intensity * 6 / 100 + 4;
    for (index = 0; index < count; ++index)
    {
        rotation.vy = (sint16)vertical[randPSX() % 5u];
        scale.vy = (sint16)scale_y[randPSX() % 3u];
        scale.vx = (sint16)scale_xz[randPSX() % 3u];
        scale.vz = (sint16)scale_xz[randPSX() % 3u];
        if (randPSX() & 1u)
            scale.vx = (sint16)(0u - (uint32)(uint16)scale.vx);
        if (randPSX() & 1u)
            scale.vz = (sint16)(0u - (uint32)(uint16)scale.vz);
        EFFECT_FRAME *debris = race_effects.debris[randPSX() % 4u];
        effect_spawn_sprite(debris, &position, &rotation, &scale, 100u);
    }
}
