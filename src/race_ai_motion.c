#include "game.h"
#include <stdio.h>
#include <stdlib.h>

static uint32 ai_motion_step(uint32 value, uint32 timestep)
{
    sint32 product = value * timestep;
    if (product < 0)
        product += 255u;
    return product >> 8;
}

/* Full GAME original with car index distinct from object address */
void ai_update_suspended_vehicle(uint32 vehicle)
{
    FUNCTION_MARKER(0x8009C35C, "GAME.BIN");
    uint32 index, count = 0, action;
    sint32 threshold;
    if (vehicle_damage[vehicle].flags & 1)
        vehicle_drive[vehicle].throttle = 0;
    ++vehicle_motion[vehicle].recovery_ticks;
    vehicle_motion[vehicle].wall_hit = 0;
    threshold = -vehicle_drive[vehicle].spec->travel_limit;
    for (index = 0; index < 4; ++index)
    {
        if (threshold >= vehicle_ground[vehicle].travel[index])
            ++count;
    }
    if (count)
        audio_play_sound((randPSX() & 1) + 19, -1, 4096, 4096, vehicle_position[vehicle].component, NULL);
    action = vehicle_motion[vehicle].recovery_mode;
    if (action == 0)
    {
        vehicle_check_rollover(vehicle);
        if (vehicle_ground[vehicle].airborne_mask == 15)
            vehicle_update_free_wheels(vehicle);
        else
            ai_apply_tire_forces(vehicle);
        ai_update_wheel_heights(vehicle);
        vehicle_resolve_track_contacts(vehicle, vehicle_refresh_wheel_contacts, vehicle_contact_order[0]);
    }
    else if (action == 1)
    {
        vehicle_sync_airborne_rotation(vehicle);
        vehicle_angles[vehicle].x = (uint32)vehicle_orientation[vehicle].euler.x << 8;
        vehicle_angles[vehicle].y = (uint32)vehicle_orientation[vehicle].euler.y << 8;
        vehicle_angles[vehicle].z = (uint32)vehicle_orientation[vehicle].euler.z << 8;
        vehicle_free_rev(&vehicle_drive[vehicle]);
        vehicle_update_airborne(vehicle);
        vehicle_resolve_track_contacts(vehicle, vehicle_refresh_body_contacts, vehicle_contact_order[1]);
    }
}

void ai_update_planar_vehicle(uint32 vehicle)
{
    FUNCTION_MARKER(0x8009CE54, "GAME.BIN");
    uint32 timestep;
    if (vehicle_damage[vehicle].flags & 1)
        vehicle_drive[vehicle].throttle = 0;
    vehicle_motion[vehicle].wall_hit = 0;
    ai_apply_planar_forces(vehicle);
    timestep = race_clock.step;
    vehicle_angles[vehicle].y = vehicle_angles[vehicle].y + ai_motion_step(vehicle_angular_velocity[vehicle].y, timestep);
    vehicle_position[vehicle].x = vehicle_position[vehicle].x + ai_motion_step(vehicle_velocity[vehicle].x, timestep);
    vehicle_position[vehicle].z = vehicle_position[vehicle].z + ai_motion_step(vehicle_velocity[vehicle].z, timestep);
    vehicle_orientation[vehicle].euler.x = 0;
    vehicle_orientation[vehicle].euler.z = 0;
    vehicle_ground[vehicle].normal.x = 0;
    vehicle_ground[vehicle].normal.z = 0;
    vehicle_ground[vehicle].normal.y = -4096;
    vehicle_orientation[vehicle].transform.t[1] = vehicle_position[vehicle].y >> 8;
    vehicle_orientation[vehicle].euler.y = (sint16)(vehicle_angles[vehicle].y >> 8);
    vehicle_orientation[vehicle].transform.t[0] = vehicle_position[vehicle].x >> 8;
    vehicle_orientation[vehicle].transform.t[2] = vehicle_position[vehicle].z >> 8;
    track_find(&vehicle_track[vehicle], vehicle_position[vehicle].component);
    rotation_matrix_from_angles((sint16 *)vehicle_orientation[vehicle].transform.m, vehicle_orientation[vehicle].euler.component);
    ai_resolve_track_edges(vehicle);
}

void ai_apply_steering(AI_DRIVER *cache, sint32 strength)
{
    FUNCTION_MARKER(0x800B59F0, "GAME.BIN");
    uint32 vehicle = cache->car;
    uint32 speed = vehicle_motion[vehicle].front_grip_loss, amount = strength, value;
    sint32 angle = cache->steering_angle;
    if ((sint32)speed > 0)
    {
        uint32 scaled = (sint32)speed >> 4;
        if ((sint32)scaled >= 751)
            scaled = 750;
        value = scaled * race_clock.step;
        if ((sint32)value < 0)
            value += 255;
        scaled = (sint32)value >> 8;
        if (angle < -8)
        {
            value = vehicle_angular_velocity[vehicle].y;
            if ((sint32)value > 0)
                vehicle_angular_velocity[vehicle].y = value - scaled;
        }
        else if (angle >= 9)
        {
            value = vehicle_angular_velocity[vehicle].y;
            if ((sint32)value < 0)
                vehicle_angular_velocity[vehicle].y = value + scaled;
        }
    }
    if (angle < 0)
    {
        angle = -angle;
        amount = 0 - amount;
    }
    if (angle < 256)
    {
        value = amount * rsin(angle);
        if ((sint32)value < 0)
            value += 4095;
        vehicle_drive[vehicle].steering_q8 = (uint32)vehicle_drive[vehicle].steering_q8 + (uint32)((sint32)value >> 12);
    }
    else
        vehicle_drive[vehicle].steering_q8 += amount;
    value = vehicle_drive[vehicle].steering_q8;
    if ((sint32)value > 98304)
        vehicle_drive[vehicle].steering_q8 = 98304;
    else if ((sint32)value < -98304)
        vehicle_drive[vehicle].steering_q8 = -98304;
}
