#include "draft_signatures.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern void sub_8001E500(uint32 channel);

VEHICLE_DESTRUCTION vehicle_destruction;

static void vehicle_start_destruction(uint32 player)
{
    FUNCTION_MARKER(0x800AE8FCu, "GAME.BIN");
    const SVECTOR *origin = &vehicle_effect_mounts[race_config.primary_vehicle].fire[0];
    VECTOR position = {0, 0, 0, 0};
    SVECTOR rotation = {0, 210, 0, 0}, scale = {0};
    rotation.vx = (sint16)((sint32)(uint32)vehicle_velocity[player][0] >> 4);
    rotation.vz = (sint16)((sint32)(uint32)vehicle_velocity[player][2] >> 4);
    position.vx = (sint32)(((uint32)vehicle_orientation[player].transform.t[0] + (uint32)(sint32)origin->vx) << 8);
    position.vy = (sint32)(((uint32)vehicle_orientation[player].transform.t[1] + (uint32)(sint32)origin->vy) << 8);
    position.vz = (sint32)(((uint32)vehicle_orientation[player].transform.t[2] + (uint32)(sint32)origin->vz) << 8);
    vehicle_velocity[player][1] = (sint32)(uint32)((uint32)vehicle_velocity[player][1] + 36000u);
    vehicle_angular_velocity[player][0] = (sint32)((uint32)vehicle_angular_velocity[player][0] - 25000u);
    vehicle_emit_debris(player, 1u);
    effect_spawn_sprite(race_effects.frames.explosion, &position, &rotation, &scale, 24u);
    rotation.vy = (sint16)((uint16)rotation.vy + 500u);
    effect_spawn_sprite(race_effects.frames.blast_smoke, &position, &rotation, &scale, 24u);
    race_effects.damage_stage[player] = 1;
    race_effects.damage_deadline[player] = race_clock.tick + (race_config.last_local_player ? 3u : 7u);
}

uint32 vehicle_destroy(uint32 player, uint32 object)
{
    FUNCTION_MARKER(0x800302F8u, "SLUS_009.69");
    uint32 previous = vehicle_motion[(object - 0x80066D14u) / 952u].mass, count = vehicle_destruction.count, limit, threshold, flags, i, result;
    threshold = (uint16)vehicle_damage[(object - 0x80066D14u) / 952u].limit;
    vehicle_motion[(object - 0x80066D14u) / 952u].mass = (uint8)(previous * 2u);
    limit = race_clock.elapsed;
    flags = vehicle_damage[(object - 0x80066D14u) / 952u].flags;
    vehicle_damage[(object - 0x80066D14u) / 952u].total = (sint16)threshold;
    vehicle_damage[(object - 0x80066D14u) / 952u].flags = (uint8)(flags | 1u);
    race_flow.standings[(object - 0x80066D14u) / 952u].finish_ticks = (uint16)limit;
    audio_play_sound(18u, 0xFFFFFFFFu, 6144u, (sint32)((uint32)randPSX() & 255u) + 3996, vehicle_position[((object - 0x80066D14u) / 952u)], NULL);
    vehicle_start_destruction(player);
    for (i = 0; i < 13u; ++i)
    {
        vehicle_damage[(object - 0x80066D14u) / 952u].region[i] = 1024;
        vehicle_update_damage_region(player, object, i, 1024);
    }
    result = 0xFFFFFFFFu;
    if ((sint32)race_config.last_local_player < (sint32)player && vehicle_destruction.sound_player == -1)
    {
        uint32 divisor;
        result = vehicle_random(player);
        divisor = (uint32)((sint32)(race_config.vehicle_count - count) >> 1);
        if (!divisor)
        {
            draft_agent1_missing_diagnostic("MIPS BREAK 7 in 800302F8\n");
            abort();
        }
        if (result % divisor == 0u)
        {
            uint32 channel;
            vehicle_destruction.sound_player = (sint8)player;
            channel = audio_play_sound(33u, 0xFFFFFFFFu, 4096u, 4096, vehicle_position[((object - 0x80066D14u) / 952u)], NULL);
            if (channel != 0xFFFFFFFFu)
                sub_8001E500(channel);
            /* The seven-word original 1E500 sets its result to one */
            result = 1u;
        }
    }
    vehicle_destruction.count = (uint8)(count + 1u);
    return result;
}
