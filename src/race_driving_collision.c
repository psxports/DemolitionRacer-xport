#include "game.h"
#include <stdio.h>
#include <stdlib.h>

static uint32 collision_shift(uint32 value, uint32 shift)
{
    if ((sint32)value < 0)
        value += (1u << shift) - 1u;
    return (uint32)((sint32)value >> shift);
}

static uint32 collision_scale(uint32 value)
{
    return (uint32)(((sint32)((uint64)((sint64)(sint32)value * 0x0C907DA5LL) >> 32)) >> 5) - (uint32)((sint32)value >> 31);
}

static uint32 collision_divide(uint32 a, uint32 b)
{
    XASSERT(b);
    XASSERT(a != 0x80000000 || b != 0xFFFFFFFF);
    return (uint32)((sint32)a / (sint32)b);
}

void vehicle_resolve_wall_impact(uint32 player, const sint32 position[3], uint32 angle, sint32 penetration, uint32 wheel)
{
    FUNCTION_MARKER(0x80091A6C, "GAME.BIN");
    uint32 c = rcos((sint32)angle), s = rsin((sint32)angle);
    uint32 depth = penetration - 4u, dx = collision_shift((0 - depth) * s, 4), dz = collision_shift(depth * c, 4);
    uint32 vx = vehicle_velocity[player].x, vz = vehicle_velocity[player].z, angular;
    uint32 longitudinal_raw, along, across, lever, approach, mass, owner, impulse, spin, normal_velocity, tangent, value;
    uint32 px = vehicle_position[player].x, pz = vehicle_position[player].z;
    angular = vehicle_angular_velocity[player].y;
    vehicle_position[player].x = px + dx;
    pz += dz;
    vehicle_position[player].z = pz;
    longitudinal_raw = vx * c + vz * s;
    if ((sint32)longitudinal_raw < 0)
        longitudinal_raw += 4095;
    along = (sint32)longitudinal_raw >> 12;
    across = collision_shift(vz * c - vx * s, 12);
    value = ((sint32)((uint32)vehicle_position[player].x - (uint32)position[0]) >> 8) * c;
    value += ((sint32)(pz - position[2]) >> 8) * s;
    lever = collision_shift(value, 12);
    approach = across + lever * collision_scale(angular);
    if ((sint32)approach < 0)
        return;
    mass = WALL_COLLISION_MASS;
    owner = vehicle_motion[player].owner;
    value = collision_shift(mass, 8);
    value = (value * 17) << 8;
    value = 0 - collision_shift(value, 12);
    impulse = collision_divide(value * approach, collision_shift(mass + lever * lever, 8));
    spin = collision_divide(impulse * lever, collision_scale(mass));
    normal_velocity = across + impulse;
    spin += angular;
    if ((sint32)along > 0)
    {
        value = approach * 2 + ((sint32)longitudinal_raw >> 18) + 2048u;
        value = collision_shift(value * 3 * 128, 11);
        tangent = along - value;
        if ((sint32)tangent < 0)
            tangent = 0;
    }
    else
    {
        value = approach * 2 - (collision_shift(along, 6) - 2048);
        tangent = along + collision_shift(value * 3 * 128, 11);
        if ((sint32)tangent > 0)
            tangent = 0;
    }
    value = tangent * c - normal_velocity * s;
    vehicle_angular_velocity[player].y = spin;
    vehicle_velocity[player].x = collision_shift(value, 12);
    vehicle_velocity[player].z = collision_shift(normal_velocity * c + tangent * s, 12);
    if ((sint32)across > 1280)
    {
        if ((sint32)race_config.last_local_player >= (sint32)owner)
        {
            VECTOR local;
            local.vx = (wheel & 1) ? -300 : 300;
            local.vy = 0;
            local.vz = (wheel & 2) ? 300 : -300;
            local.pad = 0;
            if ((sint32)across > 51200)
            {
                uint32 volume = collision_shift(across, 2), sound;
                if ((sint32)volume > 4096)
                    volume = 4096;
                sound = randPSX() % 3 + 11;
                audio_play_collision(sound, -1, (sint32)volume, 4096, &local);
            }
            else
            {
                uint32 strength = across;
                if ((sint32)strength > 4096)
                    strength = 4096;
                audio_raise_collision_gain((sint32)strength, &local);
            }
        }
        else if ((sint32)across > 12800)
        {
            uint32 volume = ((sint32)across + (sint32)(across >> 31)) >> 1, sound;
            if ((sint32)volume > 4096)
                volume = 4096;
            sound = randPSX() % 3 + 11;
            audio_play_sound(sound, -1, volume, 4096, vehicle_position[player].component, NULL);
        }
    }
    value = along;
    if ((sint32)value < 0)
        value = 0 - value;
    if ((sint32)value >= 12801 || (sint32)across >= 12801)
    {
        uint32 current_owner = vehicle_motion[player].owner;
        if ((sint32)race_config.last_local_player >= (sint32)current_owner)
            vehicle_set_impact_rumble(current_owner, 2048);
    }
    if (vehicle_motion[player].impact.tracking_spin != 0 && vehicle_motion[player].impact.wall_scored == 0)
    {
        uint32 owner_index = vehicle_motion[player].impact.opponent;
        vehicle_motion[player].impact.wall_scored = 1;
        race_score_event(owner_index, 4);
    }
    if ((sint32)impulse < 0)
        impulse = 0 - impulse;
    if ((sint32)impulse > 0)
        vehicle_apply_damage(owner, vehicle_corner_zone[wheel], (sint32)impulse >> 10);
}
