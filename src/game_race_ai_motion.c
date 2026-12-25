#include "draft_signatures.h"
#include <stdio.h>
#include <stdlib.h>

static uint32 ai_motion_step(uint32 value, uint32 timestep)
{
    sint32 product = (sint32)(value * timestep);
    if (product < 0)
        product = (sint32)((uint32)product + 255u);
    return (uint32)(product >> 8);
}

/* Full GAME original with car index distinct from object address */
void game_8009C35C(uint32 carindex)
{
    uint32 object = 0x80066D14u + carindex * 952u, index, count = 0u, action;
    sint32 threshold;
    if (vehicle_damage[carindex].flags & 1u)
        vehicle_drive[(object - 0x80066D14u) / 952u].throttle = 0u;
    ++vehicle_motion[(object - 0x80066D14u) / 952u].recovery_ticks;
    vehicle_motion[carindex].wall_hit = 0u;
    threshold = -(sint32)vehicle_drive[carindex].spec->travel_limit;
    for (index = 0u; index < 4u; ++index)
    {
        if (threshold >= vehicle_ground[(object - 0x80066D14u) / 952u].travel[index])
            ++count;
    }
    if (count)
        audio_play_sound((randPSX() & 1u) + 19u, ~0u, 4096u, 4096, vehicle_position[((object - 0x80066D14u) / 952u)], NULL);
    action = vehicle_motion[carindex].recovery_mode;
    if (action == 0u)
    {
        game_80099F74(object);
        if (vehicle_ground[(object - 0x80066D14u) / 952u].airborne_mask == 15u)
            game_80097AA0(object);
        else
            game_8009BA10(object);
        game_8009B348(object);
        vehicle_resolve_track_contacts(carindex, 0x8009A8E8u, vehicle_contact_order[0]);
    }
    else if (action == 1u)
    {
        game_80096CA0(object);
        vehicle_angles[(object - 0x80066D14u) / 952u][0] = (sint32)((uint32)(sint32)vehicle_orientation[(object - 0x80066D14u) / 952u].euler[0] << 8);
        vehicle_angles[(object - 0x80066D14u) / 952u][1] = (sint32)((uint32)(sint32)vehicle_orientation[(object - 0x80066D14u) / 952u].euler[1] << 8);
        vehicle_angles[(object - 0x80066D14u) / 952u][2] = (sint32)((uint32)(sint32)vehicle_orientation[(object - 0x80066D14u) / 952u].euler[2] << 8);
        vehicle_free_rev(&vehicle_drive[carindex]);
        game_80096E10(object);
        vehicle_resolve_track_contacts(carindex, 0x80096D84u, vehicle_contact_order[1]);
    }
}

void game_8009CE54(uint32 carindex)
{
    uint32 object = 0x80066D14u + carindex * 952u, timestep;
    if (vehicle_damage[carindex].flags & 1u)
        vehicle_drive[(object - 0x80066D14u) / 952u].throttle = 0u;
    vehicle_motion[carindex].wall_hit = 0u;
    game_8009C58C(object);
    timestep = race_clock.step;
    vehicle_angles[(object - 0x80066D14u) / 952u][1] = (sint32)((uint32)vehicle_angles[(object - 0x80066D14u) / 952u][1] + ai_motion_step((uint32)vehicle_angular_velocity[(object - 0x80066D14u) / 952u][1], timestep));
    vehicle_position[((object - 0x80066D14u) / 952u)][0] = (sint32)(uint32)((uint32)vehicle_position[((object - 0x80066D14u) / 952u)][0] + ai_motion_step((uint32)vehicle_velocity[((object - 0x80066D14u) / 952u)][0], timestep));
    vehicle_position[((object - 0x80066D14u) / 952u)][2] = (sint32)(uint32)((uint32)vehicle_position[((object - 0x80066D14u) / 952u)][2] + ai_motion_step((uint32)vehicle_velocity[((object - 0x80066D14u) / 952u)][2], timestep));
    vehicle_orientation[(object - 0x80066D14u) / 952u].euler[0] = 0;
    vehicle_orientation[(object - 0x80066D14u) / 952u].euler[2] = 0;
    vehicle_ground[(object - 0x80066D14u) / 952u].normal[0] = 0;
    vehicle_ground[(object - 0x80066D14u) / 952u].normal[2] = 0;
    vehicle_ground[(object - 0x80066D14u) / 952u].normal[1] = -4096;
    vehicle_orientation[(object - 0x80066D14u) / 952u].transform.t[1] = vehicle_position[((object - 0x80066D14u) / 952u)][1] >> 8;
    vehicle_orientation[(object - 0x80066D14u) / 952u].euler[1] = (sint16)((uint16)((sint32)vehicle_angles[(object - 0x80066D14u) / 952u][1] >> 8));
    vehicle_orientation[(object - 0x80066D14u) / 952u].transform.t[0] = vehicle_position[((object - 0x80066D14u) / 952u)][0] >> 8;
    vehicle_orientation[(object - 0x80066D14u) / 952u].transform.t[2] = vehicle_position[((object - 0x80066D14u) / 952u)][2] >> 8;
    track_find(&vehicle_track[(((object) - 0x80066D14u) / 952u)], vehicle_position[((object - 0x80066D14u) / 952u)]);
    sub_8003C960((sint16 *)vehicle_orientation[(object - 0x80066D14u) / 952u].transform.m, vehicle_orientation[(object - 0x80066D14u) / 952u].euler);
    game_8009141C(carindex);
}
