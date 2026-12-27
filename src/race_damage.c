#include "game.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

VEHICLE_DESTRUCTION vehicle_destruction;

static void vehicle_start_destruction(uint32 player)
{
    FUNCTION_MARKER(0x800AE8FC, "GAME.BIN");
    const SVECTOR *origin = &vehicle_effect_mounts[race_config.primary_vehicle].fire[0];
    VECTOR position = {0, 0, 0, 0};
    SVECTOR rotation = {0, 210, 0, 0}, scale = {0};
    rotation.vx = (sint16)(vehicle_velocity[player].x >> 4);
    rotation.vz = (sint16)(vehicle_velocity[player].z >> 4);
    position.vx = ((uint32)vehicle_orientation[player].transform.t[0] + (uint32)origin->vx) << 8;
    position.vy = ((uint32)vehicle_orientation[player].transform.t[1] + (uint32)origin->vy) << 8;
    position.vz = ((uint32)vehicle_orientation[player].transform.t[2] + (uint32)origin->vz) << 8;
    vehicle_velocity[player].y += 36000u;
    vehicle_angular_velocity[player].x -= 25000u;
    vehicle_emit_debris(player, 1);
    effect_spawn_sprite(race_effects.frames.explosion, &position, &rotation, &scale, 24);
    rotation.vy = (sint16)((uint16)rotation.vy + 500u);
    effect_spawn_sprite(race_effects.frames.blast_smoke, &position, &rotation, &scale, 24);
    race_effects.damage_stage[player] = 1;
    race_effects.damage_deadline[player] = race_clock.tick + (race_config.last_local_player ? 3 : 7);
}

void vehicle_destroy(uint32 player, uint32 vehicle)
{
    FUNCTION_MARKER(0x800302F8, "SLUS_009.69");
    uint32 previous = vehicle_motion[vehicle].mass, count = vehicle_destruction.count, limit, threshold, flags, i;
    threshold = (uint16)vehicle_damage[vehicle].limit;
    vehicle_motion[vehicle].mass = (uint8)(previous * 2);
    limit = race_clock.elapsed;
    flags = vehicle_damage[vehicle].flags;
    vehicle_damage[vehicle].total = (sint16)threshold;
    vehicle_damage[vehicle].flags = (uint8)(flags | 1);
    race_flow.standings[vehicle].finish_ticks = (uint16)limit;
    audio_play_sound(18, -1, 6144, (randPSX() & 255) + 3996, vehicle_position[vehicle].component, NULL);
    vehicle_start_destruction(player);
    for (i = 0; i < 13; ++i)
    {
        vehicle_damage[vehicle].region[i] = 1024;
        vehicle_update_damage_region(player, vehicle, i, 1024);
    }
    if ((sint32)race_config.last_local_player < (sint32)player && vehicle_destruction.sound_player == -1)
    {
        uint32 divisor;
        uint32 random_value = vehicle_random(player);
        divisor = (sint32)(race_config.vehicle_count - count) >> 1;
        XASSERT(divisor);
        if (random_value % divisor == 0u)
        {
            sint32 channel;
            vehicle_destruction.sound_player = (sint8)player;
            channel = audio_play_sound(33, -1, 4096, 4096, vehicle_position[vehicle].component, NULL);
            if (channel != -1)
                sound_voices[channel].locked = 1;
        }
    }
    vehicle_destruction.count = (uint8)(count + 1);
}

static sint32 parts_add(sint32 a, sint32 b)
{
    return (sint32)((uint32)a + (uint32)b);
}

static sint32 parts_angle(sint32 damage, sint32 start)
{
    sint32 product = (damage - 768u) * (682u - start);
    sint32 scaled = parts_add(((sint32)(((sint64)product * (sint32)0x80808081) >> 32)), product) >> 7;
    return parts_add(parts_add(scaled, -(product >> 31)), start);
}

static sint32 parts_damage(VEHICLE_DAMAGE *state, sint32 damage, uint32 side, uint32 started, uint32 completed)
{
    VEHICLE_PANEL *panel = &state->panels[side];
    const CAR_PART_SPEC *spec = &car_part_specs[side];
    sint32 result = spec->depth, angle;
    uint32 flags;
    if (!result)
        return result;
    flags = state->flags;
    result = flags & started;
    if (flags & completed)
        return result;
    if (!result)
    {
        state->flags = (uint8)(flags | started);
        panel->velocity = 0;
        panel->angle = spec->min_angle;
    }
    if (damage >= 1024)
    {
        flags = state->flags;
        panel->limit = 682;
        result = flags | completed;
        state->flags = (uint8)result;
        return result;
    }
    /* Preserve the wrapped signed multiply-high division sequence */
    angle = panel->limit;
    result = parts_angle(damage, spec->min_angle);
    if (angle < result)
        panel->limit = (sint16)result;
    return result;
}

sint32 damage_region_12_panel(VEHICLE_DAMAGE *state, sint32 damage)
{
    FUNCTION_MARKER(0x80033790, "SLUS_009.69");
    return parts_damage(state, damage, 0, 4, 8);
}

sint32 damage_region_11_panel(VEHICLE_DAMAGE *state, sint32 damage)
{
    FUNCTION_MARKER(0x80033854, "SLUS_009.69");
    return parts_damage(state, damage, 1, 16, 32);
}
