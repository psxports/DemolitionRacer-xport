#include "draft_signatures.h"
#include <stdio.h>
#include <stdlib.h>

void game_8009082C(uint32 owner, uint32 value)
{
    if ((sint32)owner < 2)
    {
        race_input.rumble_accumulator[owner] = value;
        w_u32(0x800BFFB8u + owner * 4u, value);
    }
}

static sint16 drive_effect_velocity(uint32 word)
{
    uint32 value = (uint32)((sint32)word >> 4) * 3u;
    if ((sint32)value < 0)
        value += 3u;
    return (sint16)((sint32)value >> 2);
}

/* Original A86AC allocation used only by the AEDDC following effects */
static RACE_EFFECT *drive_effect_spawn_follow(EFFECT_FRAME *frames, const SVECTOR *velocity, const SVECTOR *scale, uint32 lifetime)
{
    FUNCTION_MARKER(0x800A86ACu, "GAME.BIN");
    RACE_EFFECT *node = effect_acquire(6u, (uint16)lifetime);
    if (!node)
        return NULL;
    effect_init_sprite(node, frames, velocity, scale);
    return node;
}

void vehicle_update_fire(uint32 player)
{
    FUNCTION_MARKER(0x800AEDDCu, "GAME.BIN");
    uint32 index;
    if (!vehicle_appearance[player].effects_active)
    {
        for (index = 0; index < 5; ++index)
        {
            const SVECTOR zero = {0};
            RACE_EFFECT *effect = drive_effect_spawn_follow(race_effects.frames.fire, &zero, &zero, 0x7FFFu);
            race_effects.following[player][index] = effect;
            if (effect)
                effect->frame_index = (uint8)(index & 3u);
        }
        vehicle_appearance[player].effects_active = 1u;
    }
    for (index = 0u; index < 5u; ++index)
    {
        RACE_EFFECT *node = race_effects.following[player][index];
        const SVECTOR *vertex;
        uint32 i;
        VECTOR projected;
        SVECTOR velocity = {0}, scale = {0};
        if (!node)
            continue;
        vertex = &vehicle_effect_mounts[race_config.primary_vehicle].fire[index];
        xport_gte_write_data(0u, (uint16)vertex->vx | ((uint32)(uint16)vertex->vy << 16));
        xport_gte_write_data(1u, (uint16)vertex->vz);
        xport_gte_execute(0x480012u);
        projected.vx = (sint32)xport_gte_read_data(25u);
        projected.vy = (sint32)xport_gte_read_data(26u);
        projected.vz = (sint32)xport_gte_read_data(27u);
        projected.pad = 0;
        node->position[0] = (uint32)projected.vx << 8;
        node->position[1] = (uint32)projected.vy << 8;
        node->position[2] = (uint32)projected.vz << 8;
        if ((uint32)randPSX() & 7u)
            continue;
        /* Original jitter local is computed but is not passed to the allocator */
        (void)((uint32)randPSX() & 127u);
        (void)((uint32)randPSX() & 127u);
        velocity.vx = drive_effect_velocity((uint32)vehicle_velocity[player][0]);
        velocity.vy = (sint16)((uint16)drive_effect_velocity((uint32)vehicle_velocity[player][1]) + 800u);
        velocity.vz = drive_effect_velocity((uint32)vehicle_velocity[player][2]);
        scale.vx = (sint16)(-(sint32)velocity.vx / 32);
        scale.vz = (sint16)(-(sint32)velocity.vz / 32);
        for (i = 0u; i < 3u; ++i)
        {
            uint32 word = node->position[i];
            if (i == 0u)
                projected.vx = (sint32)word;
            else if (i == 1u)
                projected.vy = (sint32)word;
            else
                projected.vz = (sint32)word;
        }
        effect_spawn_sprite(race_effects.frames.smoke, &projected, &velocity, &scale, 32u);
    }
}
