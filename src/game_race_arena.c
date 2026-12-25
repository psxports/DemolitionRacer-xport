#include "draft_signatures.h"
#include "game_race_scene_packets.h"
#include <limits.h>

extern uint32 sub_80043450(uint32 x, uint32 z);
extern sint32 draft_agent3_missing_8004388C(uint32 angle);
extern sint32 draft_agent3_missing_800437EC(uint32 angle);
extern void game_8009AC50(uint32 car);
extern void game_8009ABC4(uint32 car);
extern uint32 camera_scale_matrices(void);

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

static uint32 arena_turn(uint32 object, uint32 x, uint32 z)
{
    uint32 angle = sub_80043450(x, z);
    uint32 relative = ((angle - arena_trunc8((uint32)vehicle_angles[(object - 0x80066D14u) / 952u][1]) + 2048) & 4095) - 2048;
    sint32 steering = (sint32)(relative << 8);
    if (steering > 131072)
        steering = 131072;
    else if (steering < -131072)
        steering = -131072;
    vehicle_drive[(object - 0x80066D14u) / 952u].steering_q8 = steering;
    return relative;
}

static void arena_stuck(AI_DRIVER *cache, uint32 object)
{
    if (cache->stuck_ticks > 0)
        cache->stuck_ticks = (sint16)(cache->stuck_ticks - 1);
    if (vehicle_motion[(object - 0x80066D14u) / 952u].rear_speed < 25600)
    {
        sint32 limit;
        if (vehicle_motion[(object - 0x80066D14u) / 952u].wall_hit)
            limit = 9;
        else if (vehicle_motion[(object - 0x80066D14u) / 952u].collision_partner >= 0)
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

static void arena_choose(AI_DRIVER *cache, uint32 object)
{
    uint32 owner = vehicle_motion[(object - 0x80066D14u) / 952u].owner, value, radius, angle, attempt, selected;
    value = vehicle_random(owner);
    cache->action_timer = (sint16)(value % 500 + 100);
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
    if (!arena_umod(value, (uint32)(sint32)cache->wander_divisor))
    {
        radius = vehicle_random(owner) % 10000;
        angle = vehicle_random(owner) & 4095;
        value = (uint32)draft_agent3_missing_8004388C(angle) * radius;
        cache->wander_x = (uint32)((sint32)value / 4096);
        value = (uint32)draft_agent3_missing_800437EC(angle) * radius;
        cache->wander_z = (uint32)((sint32)value / 4096);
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

static void arena_pursue(AI_DRIVER *cache, uint32 object)
{
    uint32 target = cache->target, other = 0x80066D14 + target * 952;
    uint32 x = arena_trunc8((uint32)vehicle_position[((other - 0x80066D14u) / 952u)][0] - (uint32)vehicle_position[((object - 0x80066D14u) / 952u)][0]);
    uint32 z = arena_trunc8((uint32)vehicle_position[((other - 0x80066D14u) / 952u)][2] - (uint32)vehicle_position[((object - 0x80066D14u) / 952u)][2]);
    uint32 vx = (uint32)((sint32)(r_u32(object + 112) - r_u32(other + 112)) >> 8);
    uint32 vz = (uint32)((sint32)(r_u32(object + 120) - r_u32(other + 120)) >> 8);
    uint32 closing = x * vx + z * vz, squared = x * x + z * z, time = 60, relative;
    if ((sint32)closing > 0)
    {
        time = arena_div(squared, closing);
        if ((sint32)time >= 61)
            time = 60;
    }
    x += time * (uint32)(r_s32(other + 112) >> 8);
    z += time * (uint32)(r_s32(other + 120) >> 8);
    relative = arena_turn(object, x, z);
    if (relative + 1023 < 2047)
    {
        vehicle_drive[(object - 0x80066D14u) / 952u].throttle = (sint16)(vehicle_motion[(object - 0x80066D14u) / 952u].front_grip_loss < 8000 ? (uint16)cache->throttle : 0);
        vehicle_drive[(object - 0x80066D14u) / 952u].braking = 0;
    }
    else if (vehicle_motion[(object - 0x80066D14u) / 952u].rear_speed < 25600)
    {
        vehicle_drive[(object - 0x80066D14u) / 952u].braking = 0;
        vehicle_drive[(object - 0x80066D14u) / 952u].throttle = (sint16)((uint16)cache->throttle);
    }
    else
    {
        uint32 throttle = (uint16)cache->throttle;
        vehicle_drive[(object - 0x80066D14u) / 952u].braking = 1;
        vehicle_drive[(object - 0x80066D14u) / 952u].throttle = (sint16)(0u - throttle);
    }
    arena_stuck(cache, object);
    cache->action_timer = (sint16)(cache->action_timer - 1);
    if (cache->action_timer <= 0)
        cache->action = 2;
    if (vehicle_motion[(object - 0x80066D14u) / 952u].collision_partner == (sint32)target)
    {
        cache->action = 3;
        cache->action_timer = 30;
        cache->stuck_ticks = 0;
    }
}

static void arena_wander(AI_DRIVER *cache, uint32 object)
{
    uint32 x = cache->wander_x - arena_trunc8((uint32)vehicle_position[((object - 0x80066D14u) / 952u)][0]);
    uint32 z = cache->wander_z - arena_trunc8((uint32)vehicle_position[((object - 0x80066D14u) / 952u)][2]);
    arena_turn(object, x, z);
    vehicle_drive[(object - 0x80066D14u) / 952u].throttle = (sint16)(vehicle_motion[(object - 0x80066D14u) / 952u].front_grip_loss < 8000 ? (uint16)cache->throttle : 0);
    vehicle_drive[(object - 0x80066D14u) / 952u].braking = 0;
    cache->action_timer = (sint16)(cache->action_timer - 1);
    if (cache->action_timer <= 0)
        cache->action = 2;
    arena_stuck(cache, object);
}

void game_800B8704(void)
{
    uint32 index;
    if (hud_start.released)
    {
        for (index = 0; (sint32)index < (sint32)race_config.vehicle_count; ++index)
        {
            uint32 object = 0x80066D14 + index * 952;
            AI_DRIVER *cache = &ai_drivers[index];
            if (!race_flow.control_kind[index])
                continue;
            switch (cache->action)
            {
                case 1:
                    arena_pursue(cache, object);
                    break;
                case 2:
                    arena_choose(cache, object);
                    break;
                case 3:
                    vehicle_drive[(object - 0x80066D14u) / 952u].steering_q8 = 0;
                    vehicle_drive[(object - 0x80066D14u) / 952u].braking = 0;
                    vehicle_drive[(object - 0x80066D14u) / 952u].gear = 0;
                    vehicle_drive[(object - 0x80066D14u) / 952u].throttle = (sint16)(0u - (uint16)cache->throttle);
                    cache->action_timer = (sint16)(cache->action_timer - 1);
                    if (cache->action_timer <= 0)
                    {
                        cache->action = 2;
                        vehicle_drive[(object - 0x80066D14u) / 952u].gear = 2;
                    }
                    break;
                case 4:
                    arena_wander(cache, object);
                    break;
            }
        }
        for (index = 0; (sint32)index < (sint32)race_config.vehicle_count; ++index)
            game_8009AC50(index);
    }
    else
        for (index = 0; (sint32)index < (sint32)race_config.vehicle_count; ++index)
            game_8009ABC4(index);
}

void collision_update_arena(void)
{
    FUNCTION_MARKER(0x8009545Cu, "GAME.BIN");
    uint32 index, other;
    for (index = 0; (sint32)index < (sint32)race_config.vehicle_count; ++index)
    {
        collision_set_bounds(index, vehicle_position[index], vehicle_bounds.radius);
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
    FUNCTION_MARKER(0x800B9518u, "GAME.BIN");
    uint32 count = circuit_stream.count, index, axis;
    sint32 translation[3];
    for (axis = 0; axis < 3; ++axis)
    {
        translation[axis] = geometry.view_rot.t[axis];
    }
    for (axis = 0; axis < 3; ++axis)
    {
        geometry.view_rot.t[axis] = (sint32)((uint32)(translation[axis] >> 2));
    }
    projection_state.coordinate_shift = 0;
    projection_state.ot_depth_shift = 0;
    camera_scale_matrices();
    for (axis = 0; axis < 5; ++axis)
    {
        xport_gte_write_control(axis, xport_load_le32((const uint8 *)&geometry.view_rot + 0u + axis * 4));
    }
    for (index = 0; (sint32)index < (sint32)count; ++index)
    {
        arena_draw_visible_model(circuit_stream.arena_models[index], 16384);
    }
    for (axis = 0; axis < 3; ++axis)
    {
        geometry.view_rot.t[axis] = (sint32)((uint32)translation[axis]);
    }
    projection_state.coordinate_shift = 2;
    projection_state.ot_depth_shift = 2;
    camera_scale_matrices();
}
