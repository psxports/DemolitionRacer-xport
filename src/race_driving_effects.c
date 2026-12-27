#include "game.h"
#include <stdio.h>
#include <stdlib.h>

void vehicle_set_impact_rumble(uint32 owner, uint32 value)
{
    FUNCTION_MARKER(0x8009082C, "GAME.BIN");
    if ((sint32)owner < 2)
        race_input.rumble_accumulator[owner] = value;
}

static sint16 drive_effect_velocity(uint32 word)
{
    uint32 value = ((sint32)word >> 4) * 3u;
    if ((sint32)value < 0)
        value += 3;
    return (sint16)((sint32)value >> 2);
}

/* Original A86AC allocation used only by the AEDDC following effects */
static RACE_EFFECT *drive_effect_spawn_follow(EFFECT_FRAME *frames, const SVECTOR *velocity, const SVECTOR *scale, uint32 lifetime)
{
    FUNCTION_MARKER(0x800A86AC, "GAME.BIN");
    RACE_EFFECT *node = effect_acquire(6, (uint16)lifetime);
    if (!node)
        return NULL;
    effect_init_sprite(node, frames, velocity, scale);
    return node;
}

void vehicle_update_fire(uint32 player)
{
    FUNCTION_MARKER(0x800AEDDC, "GAME.BIN");
    uint32 index;
    if (!vehicle_appearance[player].effects_active)
    {
        for (index = 0; index < 5; ++index)
        {
            const SVECTOR zero = {0};
            RACE_EFFECT *effect = drive_effect_spawn_follow(race_effects.frames.fire, &zero, &zero, 0x7FFF);
            race_effects.following[player][index] = effect;
            if (effect)
                effect->frame_index = (uint8)(index & 3);
        }
        vehicle_appearance[player].effects_active = 1;
    }
    for (index = 0; index < 5; ++index)
    {
        RACE_EFFECT *node = race_effects.following[player][index];
        const SVECTOR *vertex;
        uint32 i;
        VECTOR projected;
        SVECTOR velocity = {0}, scale = {0};
        if (!node)
            continue;
        vertex = &vehicle_effect_mounts[race_config.primary_vehicle].fire[index];
        xport_gte_write_data(0, (uint16)vertex->vx | (uint32)(uint16)vertex->vy << 16);
        xport_gte_write_data(1, (uint16)vertex->vz);
        xport_gte_execute(0x480012);
        projected.vx = xport_gte_read_data(25);
        projected.vy = xport_gte_read_data(26);
        projected.vz = xport_gte_read_data(27);
        projected.pad = 0;
        node->position.bits[0] = (uint32)projected.vx << 8;
        node->position.bits[1] = (uint32)projected.vy << 8;
        node->position.bits[2] = (uint32)projected.vz << 8;
        if (randPSX() & 7)
            continue;
        /* Original jitter local is computed but is not passed to the allocator */
        (void)(randPSX() & 127u);
        (void)(randPSX() & 127u);
        velocity.vx = drive_effect_velocity(vehicle_velocity[player].x);
        velocity.vy = (sint16)((uint16)drive_effect_velocity(vehicle_velocity[player].y) + 800u);
        velocity.vz = drive_effect_velocity(vehicle_velocity[player].z);
        scale.vx = (sint16)(-velocity.vx / 32);
        scale.vz = (sint16)(-velocity.vz / 32);
        for (i = 0; i < 3; ++i)
        {
            uint32 word = node->position.bits[i];
            if (i == 0)
                projected.vx = word;
            else if (i == 1)
                projected.vy = word;
            else
                projected.vz = word;
        }
        effect_spawn_sprite(race_effects.frames.smoke, &projected, &velocity, &scale, 32);
    }
}
