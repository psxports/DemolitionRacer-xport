#include "game.h"
#include "race_scene_packets.h"
#include <limits.h>

static uint32 arena_umod(uint32 value, uint32 divisor)
{
    if (!divisor)
        xport_mips_break(7);
    return value % divisor;
}

static uint32 arena_div(uint32 value, uint32 divisor)
{
    if (!divisor)
        xport_mips_break(7);
    if (value == 0x80000000 && divisor == 0xFFFFFFFF)
        xport_mips_break(6);
    return (uint32)((sint32)value / (sint32)divisor);
}

static uint32 arena_trunc8(uint32 value)
{
    return (uint32)((sint32)value / 256);
}

static uint32 arena_turn(uint32 vehicle, uint32 x, uint32 z)
{
    uint32 angle = race_atan2(x, z);
    uint32 relative = (angle - arena_trunc8(vehicle_angles[vehicle].y) + 2048 & 4095) - 2048;
    sint32 steering = relative << 8;
    if (steering > 131072)
        steering = 131072;
    else if (steering < -131072)
        steering = -131072;
    vehicle_drive[vehicle].steering_q8 = steering;
    return relative;
}

static void arena_stuck(AI_DRIVER *cache, uint32 vehicle)
{
    if (cache->stuck_ticks > 0)
        cache->stuck_ticks = (sint16)(cache->stuck_ticks - 1);
    if (vehicle_motion[vehicle].rear_speed < 25600)
    {
        sint32 limit;
        if (vehicle_motion[vehicle].wall_hit)
            limit = 9;
        else if (vehicle_motion[vehicle].collision_partner >= 0)
            limit = 61;
        else
            return;
        cache->stuck_ticks = (sint16)(cache->stuck_ticks + 8);
        if (cache->stuck_ticks >= limit)
        {
            cache->action = 3;
            cache->action_timer = 30;
            cache->stuck_ticks = 0;
        }
    }
}

static void arena_choose(AI_DRIVER *cache, uint32 vehicle)
{
    uint32 owner = vehicle_motion[vehicle].owner, value, radius, angle, attempt, selected;
    cache->action_timer = (sint16)(vehicle_random(owner) % 500 + 100);
    value = vehicle_random(owner);
    if (!arena_umod(value, cache->player_divisor))
    {
        if (!race_config.split_active)
            cache->target = 0;
        else
            cache->target = (uint8)(vehicle_random(owner) & 1);
        cache->action = 1;
        return;
    }
    value = vehicle_random(owner);
    if (!arena_umod(value, cache->wander_divisor))
    {
        radius = vehicle_random(owner) % 10000;
        angle = vehicle_random(owner) & 4095;
        value = rsin((sint32)angle) * radius;
        cache->wander_x = (sint32)value / 4096;
        value = rcos((sint32)angle) * radius;
        cache->wander_z = (sint32)value / 4096;
        cache->action = 4;
        cache->action_timer = 100;
        return;
    }
    for (attempt = 0;; ++attempt)
    {
        selected = arena_umod(vehicle_random(owner), race_config.vehicle_count);
        if (attempt >= 4)
            break;
        if (selected == owner)
            continue;
        if (!(vehicle_damage[selected].flags & 1))
            break;
    }
    cache->target = (uint8)selected;
    cache->action = 1;
}

static void arena_pursue(AI_DRIVER *cache, uint32 vehicle)
{
    uint32 target = cache->target;
    uint32 x = arena_trunc8(vehicle_position[target].x - (uint32)vehicle_position[vehicle].x);
    uint32 z = arena_trunc8(vehicle_position[target].z - (uint32)vehicle_position[vehicle].z);
    uint32 vx = (sint32)((uint32)vehicle_velocity[vehicle].x - (uint32)vehicle_velocity[target].x) >> 8;
    uint32 vz = (sint32)((uint32)vehicle_velocity[vehicle].z - (uint32)vehicle_velocity[target].z) >> 8;
    uint32 closing = x * vx + z * vz, squared = x * x + z * z, time = 60;
    if ((sint32)closing > 0)
    {
        time = arena_div(squared, closing);
        if ((sint32)time >= 61)
            time = 60;
    }
    x += time * (vehicle_velocity[target].x >> 8);
    z += time * (vehicle_velocity[target].z >> 8);
    if (arena_turn(vehicle, x, z) + 1023 < 2047)
    {
        vehicle_drive[vehicle].throttle = (sint16)(vehicle_motion[vehicle].front_grip_loss < 8000 ? (uint16)cache->throttle : 0);
        vehicle_drive[vehicle].braking = 0;
    }
    else if (vehicle_motion[vehicle].rear_speed < 25600)
    {
        vehicle_drive[vehicle].braking = 0;
        vehicle_drive[vehicle].throttle = cache->throttle;
    }
    else
    {
        uint32 throttle = (uint16)cache->throttle;
        vehicle_drive[vehicle].braking = 1;
        vehicle_drive[vehicle].throttle = (sint16)(0 - throttle);
    }
    arena_stuck(cache, vehicle);
    cache->action_timer = (sint16)(cache->action_timer - 1);
    if (cache->action_timer <= 0)
        cache->action = 2;
    if (vehicle_motion[vehicle].collision_partner == (sint32)target)
    {
        cache->action = 3;
        cache->action_timer = 30;
        cache->stuck_ticks = 0;
    }
}

static void arena_wander(AI_DRIVER *cache, uint32 vehicle)
{
    uint32 x = cache->wander_x - arena_trunc8(vehicle_position[vehicle].x);
    uint32 z = cache->wander_z - arena_trunc8(vehicle_position[vehicle].z);
    arena_turn(vehicle, x, z);
    vehicle_drive[vehicle].throttle = (sint16)(vehicle_motion[vehicle].front_grip_loss < 8000 ? (uint16)cache->throttle : 0);
    vehicle_drive[vehicle].braking = 0;
    cache->action_timer = (sint16)(cache->action_timer - 1);
    if (cache->action_timer <= 0)
        cache->action = 2;
    arena_stuck(cache, vehicle);
}

void arena_update_drivers(void)
{
    FUNCTION_MARKER(0x800B8704, "GAME.BIN");
    uint32 index;
    if (hud_start.released)
    {
        for (index = 0; (sint32)index < (sint32)race_config.vehicle_count; ++index)
        {
            AI_DRIVER *cache = &ai_drivers[index];
            if (!race_flow.control_kind[index] || online_driver(index))
                continue;
            switch (cache->action)
            {
                case 1:
                    arena_pursue(cache, index);
                    break;
                case 2:
                    arena_choose(cache, index);
                    break;
                case 3:
                    vehicle_drive[index].steering_q8 = 0;
                    vehicle_drive[index].braking = 0;
                    vehicle_drive[index].gear = 0;
                    vehicle_drive[index].throttle = (sint16)(0u - (uint16)cache->throttle);
                    cache->action_timer = (sint16)(cache->action_timer - 1);
                    if (cache->action_timer <= 0)
                    {
                        cache->action = 2;
                        vehicle_drive[index].gear = 2;
                    }
                    break;
                case 4:
                    arena_wander(cache, index);
                    break;
            }
        }
        for (index = 0; (sint32)index < (sint32)race_config.vehicle_count; ++index)
        {
            vehicle_update_full_physics(index);
        }
    }
    else
        for (index = 0; (sint32)index < (sint32)race_config.vehicle_count; ++index)
        {
            vehicle_rev_at_start(index);
        }
}

void collision_update_arena(void)
{
    FUNCTION_MARKER(0x8009545C, "GAME.BIN");
    uint32 index, other;
    for (index = 0; (sint32)index < (sint32)race_config.vehicle_count; ++index)
    {
        collision_set_bounds(index, vehicle_position[index].component, vehicle_bounds.radius);
        vehicle_motion[index].collision_partner = -1;
        if (vehicle_motion[index].impact.tracking_spin)
            vehicle_update_spin_score(index);
    }
    for (index = 0; (sint32)index < (sint32)(race_config.vehicle_count - 1); ++index)
    {
        for (other = index + 1; (sint32)other < (sint32)race_config.vehicle_count; ++other)
        {
            collision_vehicle_pair(index, other);
        }
    }
}

void arena_draw_models(void)
{
    FUNCTION_MARKER(0x800B9518, "GAME.BIN");
    uint32 count = circuit_stream.count, index, axis;
    sint32 translation[3];
    for (axis = 0; axis < 3; ++axis)
    {
        translation[axis] = geometry.view_rot.t[axis];
    }
    for (axis = 0; axis < 3; ++axis)
    {
        geometry.view_rot.t[axis] = ((uint32)(translation[axis] >> 2));
    }
    projection_state.coordinate_shift = 0;
    projection_state.ot_depth_shift = 0;
    camera_scale_matrices();
    SetRotMatrix(&geometry.view_rot);
    hd_world_begin();
    hd_world_section(0, -1, NULL, count);
    for (index = 0; (sint32)index < (sint32)count; ++index)
    {
        arena_draw_visible_model(circuit_stream.arena_models[index], 16384);
    }
    hd_world_end();
    for (axis = 0; axis < 3; ++axis)
    {
        geometry.view_rot.t[axis] = ((uint32)translation[axis]);
    }
    projection_state.coordinate_shift = 2;
    projection_state.ot_depth_shift = 2;
    camera_scale_matrices();
}
