#include "game.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* TODO Identify input effect origins two and three */
SVECTOR vehicle_effect_origins[VEHICLE_EFFECT_ORIGIN_COUNT];

static uint32 car_effect_facing(uint32 player)
{
    uint32 x = vehicle_position[player].x - (uint32)race_camera[0].pos.x, z = vehicle_position[player].z - (uint32)race_camera[0].pos.z;
    uint32 rotation = vehicle_angles[player].y, magnitude = rotation, heading, delta;
    sint32 remainder;
    if ((sint32)rotation < 0)
        magnitude = 0 - rotation;
    magnitude = (sint32)magnitude >> 8;
    remainder = (sint32)magnitude % 4096;
    if ((sint32)rotation > 0)
        remainder = 4096u - remainder;
    if ((sint32)z > 0)
    {
        if ((sint32)x > 0)
            heading = race_atan2(z, x);
        else
            heading = 2048 - race_atan2(z, 0 - x);
    }
    else
    {
        if ((sint32)x < 0)
            heading = race_atan2(0 - z, 0 - x) + 2048;
        else
            heading = 4096 - race_atan2(0 - z, x);
    }
    delta = heading - remainder;
    if (remainder < 2048)
        return delta < 2049;
    return !(delta + 2047 < 2047);
}

void vehicle_update_lights(uint32 player)
{
    FUNCTION_MARKER(0x800AFC88, "GAME.BIN");
    uint32 flags = vehicle_damage[player].light_mask;
    RACE_EFFECT *first = race_effects.lights[player][0], *second = race_effects.lights[player][1];
    if (!car_effect_facing(player))
        return;
    if (vehicle_drive[player].braking)
    {
        vehicle_upload_lights(player, flags & 48);
        if (flags & 16)
        {
            first->color[0] = 55;
            first->color[1] = 55;
            first->color[2] = 55;
        }
        if (flags & 32)
        {
            second->color[0] = 55;
            second->color[1] = 55;
            second->color[2] = 55;
        }
    }
    else
    {
        vehicle_upload_lights(player, 0);
        first->color[0] = 0;
        first->color[1] = 0;
        first->color[2] = 0;
        second->color[0] = 0;
        second->color[1] = 0;
        second->color[2] = 0;
    }
    vehicle_upload_lights(player, vehicle_drive[player].brake_latch ? 0 : flags & 3);
}

void vehicle_position_lights(uint32 player)
{
    FUNCTION_MARKER(0x800AFE28, "GAME.BIN");
    uint32 i;
    SVECTOR positions[2];
    for (i = 0; i < 2; ++i)
    {
        positions[i].vx = vehicle_effect_origins[i].vx;
        positions[i].vy = vehicle_effect_origins[i].vy;
        positions[i].vz = vehicle_effect_origins[i].vz;
        positions[i].pad = 0;
    }
    if (race_flow.control_kind[player] != 2)
    {
        const uint8 *data = vehicle_models[player].current.data;
        const MODEL_HEADER *header = (const MODEL_HEADER *)data;
        const SVECTOR *vertices = (const SVECTOR *)(data + header->vertices_offset);
        const VEHICLE_EFFECT_MOUNTS *mounts = &vehicle_effect_mounts[race_config.primary_vehicle];
        for (i = 0; i < 2; ++i)
        {
            XASSERT(mounts->light_vertex[i] < header->vertex_count);
            const SVECTOR *vertex = &vertices[mounts->light_vertex[i]];
            const SVECTOR *origin = &race_effects.light_origin[i];
            positions[i].vx = (sint16)((uint16)positions[i].vx + (uint16)vertex->vx - (uint16)origin->vx);
            positions[i].vy = (sint16)((uint16)positions[i].vy + (uint16)vertex->vy - (uint16)origin->vy);
            positions[i].vz = (sint16)((uint16)positions[i].vz + (uint16)vertex->vz - (uint16)origin->vz);
        }
    }
    for (i = 0; i < 2; ++i)
    {
        VECTOR output;
        gte_transform_raw(&positions[i], &output);
        race_effects.lights[player][i]->position.bits[0] = (uint32)output.vx << 8;
        race_effects.lights[player][i]->position.bits[1] = (uint32)output.vy << 8;
        race_effects.lights[player][i]->position.bits[2] = (uint32)output.vz << 8;
    }
    race_effects.lights[player][0]->flags &= 127;
    race_effects.lights[player][1]->flags &= 127;
}

static sint16 car_effect_velocity(const sint32 velocity[3], uint32 axis, uint32 random, uint32 mask, sint32 bias)
{
    uint32 value = (velocity[axis] >> 4) * 7;
    if ((sint32)value < 0)
        value += 7;
    return (sint16)(((sint32)value >> 3) + (random & mask) + (uint32)bias);
}

void vehicle_emit_damage_effects(uint32 player)
{
    FUNCTION_MARKER(0x800AF0BC, "GAME.BIN");
    uint32 random;
    VECTOR position;
    SVECTOR velocity, scale = {0};
    if ((vehicle_damage[player].flags & 3u) != 2)
        return;
    ++vehicle_damage[player].effect_ticks;
    gte_transform_raw(&vehicle_effect_mounts[race_config.primary_vehicle].smoke, &position);
    position.vx = (uint32)position.vx << 8;
    position.vy = (uint32)position.vy << 8;
    position.vz = (uint32)position.vz << 8;
    if ((sint16)vehicle_damage[player].effect_ticks >= 451)
    {
        if (randPSX() & 15)
            return;
        position.vx = position.vx - 8192u + randPSX() % 16384;
        position.vz = position.vz - 8192u + randPSX() % 16384;
        random = randPSX();
        velocity.vx = car_effect_velocity(vehicle_velocity[player].component, 0, random, 511, -256);
        velocity.vy = (sint16)((vehicle_velocity[player].y >> 5) + 800);
        random = randPSX();
        velocity.vz = car_effect_velocity(vehicle_velocity[player].component, 2, random, 511, -256);
        velocity.pad = 0;
        effect_spawn_sprite(race_effects.frames.smoke, &position, &velocity, &scale, 32);
        return;
    }
    if (race_clock.tick / 3 * 3 == race_clock.tick - 1)
    {
        velocity.vx = car_effect_velocity(vehicle_velocity[player].component, 0, 0, 0, 0);
        velocity.vy = (sint16)((vehicle_velocity[player].y >> 5) + 800);
        velocity.vz = car_effect_velocity(vehicle_velocity[player].component, 2, 0, 0, 0);
        velocity.pad = 0;
        effect_spawn_sprite(race_effects.frames.burn, &position, &velocity, &scale, 12);
    }
    if (race_clock.tick / 3 * 3 != race_clock.tick)
        return;
    random = randPSX();
    velocity.vx = car_effect_velocity(vehicle_velocity[player].component, 0, random, 127, -64);
    velocity.vy = (sint16)((vehicle_velocity[player].y >> 5) + 800);
    random = randPSX();
    velocity.vz = car_effect_velocity(vehicle_velocity[player].component, 2, random, 127, -64);
    velocity.pad = 0;
    effect_spawn_sprite(race_effects.frames.heavy_smoke, &position, &velocity, &scale, 32);
}

void vehicle_emit_destruction(uint32 player)
{
    FUNCTION_MARKER(0x800AEC08, "GAME.BIN");
    sint32 state = race_effects.damage_stage[player];
    const SVECTOR *origin;
    VECTOR position;
    SVECTOR velocity = {0}, scale = {0};
    if (state >= 3)
    {
        vehicle_update_fire(player);
        return;
    }
    if (race_effects.damage_deadline[player] != race_clock.tick + (race_config.last_local_player ? 3 : 7))
        return;
    velocity.vx = (sint16)(vehicle_velocity[player].x >> 4);
    velocity.vy = 210;
    velocity.vz = (sint16)(vehicle_velocity[player].z >> 4);
    origin = &vehicle_effect_mounts[race_config.primary_vehicle].fire[state];
    position.vx = ((uint32)vehicle_orientation[player].transform.t[0] + (uint32)origin->vx) << 8;
    position.vy = ((uint32)vehicle_orientation[player].transform.t[1] + (uint32)origin->vy) << 8;
    position.vz = ((uint32)vehicle_orientation[player].transform.t[2] + (uint32)origin->vz) << 8;
    position.pad = 0;
    effect_spawn_sprite(race_effects.frames.explosion, &position, &velocity, &scale, 24);
}

void vehicle_update_tire_effects(uint32 vehicle)
{
    FUNCTION_MARKER(0x800B24B4, "GAME.BIN");
    sint32 strength = vehicle_motion[vehicle].front_grip_loss, other = vehicle_motion[vehicle].rear_grip_loss, type;
    uint32 classification = 0;
    if (strength < other)
        strength = other;
    if (vehicle_drive[vehicle].wheelspin_mask)
        strength = 32767;
    if (vehicle_motion[vehicle].recovery_mode == 1 || vehicle_ground[vehicle].airborne_mask == 15)
        strength = 0;
    if (strength)
        classification = track_surface_type(&vehicle_track[vehicle]);
    audio_update_tire_sound(classification, strength, vehicle_motion[vehicle].owner);
    vehicle_update_front_trails(vehicle, vehicle_motion[vehicle].front_grip_loss);
    vehicle_update_rear_trails(vehicle, vehicle_motion[vehicle].rear_grip_loss);
    type = vehicle_drive[vehicle].spec->driven_axles;
    if (type == 2 || type == 3)
        vehicle_front_wheelspin(vehicle, vehicle_drive[vehicle].wheelspin_mask);
    if (type == 1 || type == 3)
        vehicle_rear_wheelspin(vehicle, vehicle_drive[vehicle].wheelspin_mask);
}
