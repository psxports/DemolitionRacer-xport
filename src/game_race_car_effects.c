#include "draft_signatures.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
uint32 sub_80043450(uint32 x, uint32 z);

/* TODO Identify input effect origins two and three */
SVECTOR vehicle_effect_origins[VEHICLE_EFFECT_ORIGIN_COUNT];

static void car_effect_pending(uint32 target, uint32 first, uint32 second, uint32 third)
{
    /* TODO: Translate this complete original effect callee when reached */
    draft_agent1_missing_diagnostic("Untranslated car effect %08X(%08X,%08X,%08X)\n", target, first, second, third);
    abort();
}

static uint32 car_effect_facing(uint32 player)
{
    uint32 object = 0x80066D14u + player * 952u;
    uint32 x = (uint32)vehicle_position[((object - 0x80066D14u) / 952u)][0] - (uint32)race_camera[0].pos[0], z = (uint32)vehicle_position[((object - 0x80066D14u) / 952u)][2] - (uint32)race_camera[0].pos[2];
    uint32 rotation = (uint32)vehicle_angles[(object - 0x80066D14u) / 952u][1], magnitude = rotation, heading, delta;
    sint32 remainder;
    if ((sint32)rotation < 0)
        magnitude = 0u - rotation;
    magnitude = (uint32)((sint32)magnitude >> 8);
    remainder = (sint32)magnitude % 4096;
    if ((sint32)rotation > 0)
        remainder = (sint32)(4096u - (uint32)remainder);
    if ((sint32)z > 0)
    {
        if ((sint32)x > 0)
            heading = sub_80043450(z, x);
        else
            heading = 2048u - sub_80043450(z, 0u - x);
    }
    else
    {
        if ((sint32)x < 0)
            heading = sub_80043450(0u - z, 0u - x) + 2048u;
        else
            heading = 4096u - sub_80043450(0u - z, x);
    }
    delta = heading - (uint32)remainder;
    if (remainder < 2048)
        return delta < 2049u;
    return !(delta + 2047u < 2047u);
}

void vehicle_update_lights(uint32 player)
{
    FUNCTION_MARKER(0x800AFC88u, "GAME.BIN");
    uint32 flags = vehicle_damage[player].light_mask;
    RACE_EFFECT *first = race_effects.lights[player][0], *second = race_effects.lights[player][1];
    if (!car_effect_facing(player))
        return;
    if (vehicle_drive[player].braking)
    {
        vehicle_upload_lights(player, flags & 48u);
        if (flags & 16u)
        {
            first->color[0] = 55u;
            first->color[1] = 55u;
            first->color[2] = 55u;
        }
        if (flags & 32u)
        {
            second->color[0] = 55u;
            second->color[1] = 55u;
            second->color[2] = 55u;
        }
    }
    else
    {
        vehicle_upload_lights(player, 0u);
        first->color[0] = 0u;
        first->color[1] = 0u;
        first->color[2] = 0u;
        second->color[0] = 0u;
        second->color[1] = 0u;
        second->color[2] = 0u;
    }
    vehicle_upload_lights(player, vehicle_drive[player].brake_latch ? 0u : flags & 3u);
}

void vehicle_position_lights(uint32 player)
{
    FUNCTION_MARKER(0x800AFE28u, "GAME.BIN");
    uint32 i;
    SVECTOR positions[2];
    for (i = 0u; i < 2u; ++i)
    {
        positions[i].vx = vehicle_effect_origins[i].vx;
        positions[i].vy = vehicle_effect_origins[i].vy;
        positions[i].vz = vehicle_effect_origins[i].vz;
        positions[i].pad = 0;
    }
    if (race_flow.control_kind[player] != 2u)
    {
        const uint8 *data = vehicle_models[player].current.data;
        const MODEL_HEADER *header = (const MODEL_HEADER *)data;
        const uint8 *vertices = data + header->vertices_offset;
        for (i = 0u; i < 2u; ++i)
        {
            const uint8 *vertex = vertices + vehicle_effect_mounts[race_config.primary_vehicle].light_offset[i];
            positions[i].vx = (sint16)((uint16)positions[i].vx + xport_load_le16(vertex + 0u) - race_effects.light_origin[i][0]);
            positions[i].vy = (sint16)((uint16)positions[i].vy + xport_load_le16(vertex + 2u) - race_effects.light_origin[i][1]);
            positions[i].vz = (sint16)((uint16)positions[i].vz + xport_load_le16(vertex + 4u) - race_effects.light_origin[i][2]);
        }
    }
    for (i = 0u; i < 2u; ++i)
    {
        VECTOR output;
        gte_transform_raw(&positions[i], &output);
        race_effects.lights[player][i]->position[0] = (uint32)output.vx << 8;
        race_effects.lights[player][i]->position[1] = (uint32)output.vy << 8;
        race_effects.lights[player][i]->position[2] = (uint32)output.vz << 8;
    }
    race_effects.lights[player][0]->flags &= 127u;
    race_effects.lights[player][1]->flags &= 127u;
}

static sint16 car_effect_velocity(const sint32 velocity[3], uint32 axis, uint32 random, uint32 mask, sint32 bias)
{
    uint32 value = (uint32)(velocity[axis] >> 4) * 7u;
    if ((sint32)value < 0)
        value += 7u;
    return (sint16)((uint32)((sint32)value >> 3) + (random & mask) + (uint32)bias);
}

void vehicle_emit_damage_effects(uint32 player)
{
    FUNCTION_MARKER(0x800AF0BCu, "GAME.BIN");
    uint32 time, random;
    VECTOR position;
    SVECTOR velocity, scale = {0};
    if ((vehicle_damage[player].flags & 3u) != 2u)
        return;
    ++vehicle_damage[player].effect_ticks;
    gte_transform_raw(&vehicle_effect_mounts[race_config.primary_vehicle].smoke, &position);
    position.vx = (sint32)((uint32)position.vx << 8);
    position.vy = (sint32)((uint32)position.vy << 8);
    position.vz = (sint32)((uint32)position.vz << 8);
    if ((sint16)vehicle_damage[player].effect_ticks >= 451)
    {
        if (randPSX() & 15u)
            return;
        position.vx = (sint32)((uint32)position.vx - 8192u + (uint32)((sint32)randPSX() % 16384));
        position.vz = (sint32)((uint32)position.vz - 8192u + (uint32)((sint32)randPSX() % 16384));
        random = randPSX();
        velocity.vx = car_effect_velocity(vehicle_velocity[player], 0u, random, 511u, -256);
        velocity.vy = (sint16)(((sint32)(uint32)vehicle_velocity[player][1] >> 5) + 800);
        random = randPSX();
        velocity.vz = car_effect_velocity(vehicle_velocity[player], 2u, random, 511u, -256);
        velocity.pad = 0;
        effect_spawn_sprite(race_effects.frames.smoke, &position, &velocity, &scale, 32u);
        return;
    }
    time = race_clock.tick;
    if (time / 3u * 3u == time - 1u)
    {
        velocity.vx = car_effect_velocity(vehicle_velocity[player], 0u, 0u, 0u, 0);
        velocity.vy = (sint16)(((sint32)(uint32)vehicle_velocity[player][1] >> 5) + 800);
        velocity.vz = car_effect_velocity(vehicle_velocity[player], 2u, 0u, 0u, 0);
        velocity.pad = 0;
        effect_spawn_sprite(race_effects.frames.burn, &position, &velocity, &scale, 12u);
    }
    time = race_clock.tick;
    if (time / 3u * 3u != time)
        return;
    random = randPSX();
    velocity.vx = car_effect_velocity(vehicle_velocity[player], 0u, random, 127u, -64);
    velocity.vy = (sint16)(((sint32)(uint32)vehicle_velocity[player][1] >> 5) + 800);
    random = randPSX();
    velocity.vz = car_effect_velocity(vehicle_velocity[player], 2u, random, 127u, -64);
    velocity.pad = 0;
    effect_spawn_sprite(race_effects.frames.heavy_smoke, &position, &velocity, &scale, 32u);
}

void vehicle_emit_destruction(uint32 player)
{
    FUNCTION_MARKER(0x800AEC08u, "GAME.BIN");
    sint32 state = race_effects.damage_stage[player];
    const SVECTOR *origin;
    VECTOR position;
    SVECTOR velocity = {0}, scale = {0};
    if (state >= 3)
    {
        vehicle_update_fire(player);
        return;
    }
    if (race_effects.damage_deadline[player] != race_clock.tick + (race_config.last_local_player ? 3u : 7u))
        return;
    velocity.vx = (sint16)((sint32)(uint32)vehicle_velocity[player][0] >> 4);
    velocity.vy = 210;
    velocity.vz = (sint16)((sint32)(uint32)vehicle_velocity[player][2] >> 4);
    origin = &vehicle_effect_mounts[race_config.primary_vehicle].fire[state];
    position.vx = (sint32)(((uint32)vehicle_orientation[player].transform.t[0] + (uint32)(sint32)origin->vx) << 8);
    position.vy = (sint32)(((uint32)vehicle_orientation[player].transform.t[1] + (uint32)(sint32)origin->vy) << 8);
    position.vz = (sint32)(((uint32)vehicle_orientation[player].transform.t[2] + (uint32)(sint32)origin->vz) << 8);
    position.pad = 0;
    effect_spawn_sprite(race_effects.frames.explosion, &position, &velocity, &scale, 24u);
}

void game_800B24B4(uint32 object)
{
    sint32 strength = vehicle_motion[(object - 0x80066D14u) / 952u].front_grip_loss, other = vehicle_motion[(object - 0x80066D14u) / 952u].rear_grip_loss, type;
    uint32 classification = 0u;
    if (strength < other)
        strength = other;
    if (vehicle_drive[(object - 0x80066D14u) / 952u].wheelspin_mask)
        strength = 32767;
    if (vehicle_motion[(object - 0x80066D14u) / 952u].recovery_mode == 1u || vehicle_ground[(object - 0x80066D14u) / 952u].airborne_mask == 15u)
        strength = 0;
    if (strength)
        classification = track_surface_type((const TRACK_LOCATION *)&vehicle_track[(((object) - 0x80066D14u) / 952u)]);
    sub_8001D070(classification, (uint32)strength, vehicle_motion[(object - 0x80066D14u) / 952u].owner);
    vehicle_update_front_trails((object - 0x80066D14u) / 952u, (uint32)vehicle_motion[(object - 0x80066D14u) / 952u].front_grip_loss);
    vehicle_update_rear_trails((object - 0x80066D14u) / 952u, (uint32)vehicle_motion[(object - 0x80066D14u) / 952u].rear_grip_loss);
    type = vehicle_drive[(object - 0x80066D14u) / 952u].spec->driven_axles;
    if (type == 2 || type == 3)
        vehicle_front_wheelspin(object, vehicle_drive[(object - 0x80066D14u) / 952u].wheelspin_mask);
    if (type == 1 || type == 3)
        vehicle_rear_wheelspin(object, vehicle_drive[(object - 0x80066D14u) / 952u].wheelspin_mask);
}
