#include "game.h"
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>

static sint32 act_add(sint32 a, sint32 b)
{
    return (sint32)((uint32)a + (uint32)b);
}

static sint32 act_sub(sint32 a, sint32 b)
{
    return (sint32)((uint32)a - (uint32)b);
}

static sint32 act_neg(sint32 a)
{
    return (sint32)(0u - a);
}

static sint32 act_shift(sint32 a, uint32 n)
{
    return act_add(a, a < 0 ? (sint32)((1u << n) - 1u) : 0) >> n;
}

static sint32 act_wrap(sint32 a)
{
    return (sint32)(a + 2048u & 4095) - 2048;
}

static uint32 act_mod(uint32 value, uint32 divisor)
{
    if (!divisor)
        xport_mips_break(7);
    return value % divisor;
}

static sint32 act_remainder(sint32 value, sint32 divisor)
{
    if (!divisor)
        xport_mips_break(7);
    if (value == INT_MIN && divisor == -1)
        xport_mips_break(6);
    return value % divisor;
}

static void act_target(sint32 segment, uint32 lane, VECTOR *position, sint32 offset)
{
    ai_lane_position(segment, lane, position, offset);
}

static void act_stuck(uint32 vehicle, AI_DRIVER *ai)
{
    uint16 timer;
    if (vehicle_motion[vehicle].rear_speed >= 97)
        return;
    if (!vehicle_motion[vehicle].wall_hit && vehicle_motion[vehicle].collision_partner < 0)
        return;
    timer = (uint16)(ai->action_timer + 8);
    ai->action_timer = (sint16)timer;
    if ((sint16)timer >= 25)
    {
        ai->action = 1;
        ai->reverse = 1;
        ai->action_timer = (sint16)(vehicle_motion[vehicle].wall_hit ? 4 : 90);
    }
}

static void act_route(uint32 car, AI_DRIVER *ai)
{
    if (ai->obstacle == 255)
        ai_center_offset(car);
    else
        ai_adjust_passing_offset(car);
}

static void act_heading(uint32 car, AI_DRIVER *ai, const VECTOR *position, uint32 mode)
{
    uint32 vehicle = ai->car;
    sint32 x = act_sub(position->vx, vehicle_position[vehicle].x) >> 8;
    sint32 z = act_sub(position->vz, vehicle_position[vehicle].z) >> 8;
    sint32 angle = race_atan2(x, z);
    angle = act_wrap(act_sub(angle, act_add(vehicle_angles[vehicle].y, vehicle_drive[vehicle].steering_q8) >> 8));
    ai->steering_angle = (sint16)angle;
    if (mode)
    {
        if (ai->steering_angle > 256)
            ai->steering_angle = 256;
        if (ai->steering_angle < -256)
            ai->steering_angle = (sint16)-256;
    }
    ai_apply_throttle(car, (sint32)mode);
}

static void act_route_heading(uint32 car, AI_DRIVER *ai)
{
    VECTOR position;
    act_target(ai->target_section, ai_route_point(ai->route, ai->target_sample)->lateral, &position, ai->offset);
    act_heading(car, ai, &position, 0);
}

/* Full B6C50 action including both original timer decrements */
void ai_drive_start(uint32 car)
{
    FUNCTION_MARKER(0x800B6C50, "GAME.BIN");
    AI_DRIVER *ai = &ai_drivers[car];
    sint32 timer = ai->action_timer;
    if (!timer)
        ai->action = 0;
    else
        ai->action_timer = (sint16)act_sub(timer, 1);
    timer = ai->action_timer;
    if (timer > 0)
        ai->action_timer = (sint16)act_sub(timer, 1);
    act_stuck(car, ai);
    if (ai->action_timer < 150)
    {
        ai_find_obstacle(ai);
        act_route(car, ai);
    }
    else
        ai_find_obstacle(ai);
    act_route_heading(car, ai);
}

/* Full B6294 reverse heading action */
void ai_recover_heading(uint32 car)
{
    FUNCTION_MARKER(0x800B6294, "GAME.BIN");
    AI_DRIVER *ai = &ai_drivers[car];
    sint32 wrapped, heading, timer, velocity, magnitude, throttle, steering;
    wrapped = act_sub(vehicle_angles[car].y >> 8, (sint32)track_heading(vehicle_track[car].section)) + 2048u & 4095;
    heading = wrapped - 2048;
    timer = ai->action_timer;
    if (!timer)
    {
        if (vehicle_motion[car].wall_hit)
        {
            ai->action_timer = 4;
            ai->reverse = (uint8)(ai->reverse ^ 1);
        }
        if (wrapped - 1749u < 599)
            ai->action = 0;
    }
    else
        ai->action_timer = (sint16)act_sub(timer, 1);
    velocity = act_shift(vehicle_motion[car].rear_speed, 6);
    magnitude = velocity < 0 ? act_neg(velocity) : velocity;
    throttle = act_sub(256, magnitude);
    if (throttle < 0)
        throttle = 0;
    if (throttle > 256)
        throttle = 256;
    if (!ai->reverse)
    {
        vehicle_drive[car].throttle = (sint16)throttle;
        steering = (uint32)act_neg(heading) << 7;
    }
    else
    {
        vehicle_drive[car].throttle = (sint16)act_neg(throttle);
        steering = (uint32)heading << 7;
    }
    vehicle_drive[car].braking = 0;
    vehicle_drive[car].brake_latch = 0;
    if (steering > 98304)
        steering = 98304;
    if (steering < -98304)
        steering = -98304;
    vehicle_drive[car].steering_q8 = steering;
    ai->steering_angle = 0;
}

/* Full B6498 four-phase AI action selection */
void ai_drive_route(uint32 car)
{
    FUNCTION_MARKER(0x800B6498, "GAME.BIN");
    AI_DRIVER *ai = &ai_drivers[car];
    uint32 phase, value;
    sint32 timer = ai->impact_timer;
    if (timer)
    {
        ai->impact_timer = (sint16)act_sub(timer, 1);
        return;
    }
    if (vehicle_motion[car].collision_partner >= 0 && vehicle_motion[car].impact_strength >= 5)
        ai->impact_timer = ai->impact_delay;
    timer = ai->action_timer;
    if (timer > 0)
        ai->action_timer = (sint16)act_sub(timer, 1);
    act_stuck(car, ai);
    phase = race_clock.tick + car & 3;
    switch (phase)
    {
        case 0u:
            value = vehicle_random(car);
            if (!act_mod(value, ai->pursuit_divisor))
            {
                ai_select_target(ai);
                if (ai->target != car)
                    ai->action = 2;
            }
            break;
        case 1u:
            ai_find_obstacle(ai);
            break;
        case 2u:
            value = vehicle_random(car);
            if (!act_mod(value, ai->wander_divisor))
            {
                value = vehicle_random(car);
                ai->offset = (sint16)((uint16)ai->offset + value - ((uint32)(((uint64)value * 0x10624DD3) >> 32) >> 8) * 4000 + 0xF830);
            }
            value = vehicle_random(car);
            if (value == ((uint32)(((uint64)value * 0x1B4E81B5) >> 32) >> 4) * 150)
                ai->penalty_timer = ai->penalty_duration;
            break;
        case 3u:
            value = vehicle_random(car);
            if (!act_mod(value, ai->player_divisor))
            {
                ai_select_target(ai);
                if (!race_flow.control_kind[ai->target])
                    ai->action = 2;
            }
            break;
    }
    act_route(car, ai);
    act_route_heading(car, ai);
}

/* Full B68B0 pursuit action and bounded steering */
void ai_pursue_car(uint32 car)
{
    FUNCTION_MARKER(0x800B68B0, "GAME.BIN");
    AI_DRIVER *ai = &ai_drivers[car];
    uint32 target;
    sint32 timer = ai->impact_timer, other, period, distance, remainder, x, z, angle, wrapped;
    VECTOR position;
    if (timer)
    {
        ai->impact_timer = (sint16)act_sub(timer, 1);
        return;
    }
    other = vehicle_motion[car].collision_partner;
    if (other >= 0 && other != ai->target && vehicle_motion[car].impact_strength >= 5)
        ai->impact_timer = ai->impact_delay;
    timer = ai->action_timer;
    if (timer > 0)
        ai->action_timer = (sint16)act_sub(timer, 1);
    act_stuck(car, ai);
    target = ai->target;
    period = track_world.lap_period;
    distance = act_sub(vehicle_track[target].progress, vehicle_track[car].progress);
    distance = act_add(distance, act_shift(act_add(act_add(period, period), period), 1));
    remainder = act_sub(act_remainder(distance, period), act_shift(period, 1));
    position.vx = vehicle_position[target].x;
    position.vy = vehicle_position[target].y;
    position.vz = vehicle_position[target].z;
    x = (sint16)act_shift(act_sub(position.vx, vehicle_position[car].x), 8);
    z = (sint16)act_shift(act_sub(position.vz, vehicle_position[car].z), 8);
    angle = race_atan2(z, x);
    wrapped = act_wrap(act_sub(angle, act_shift(vehicle_angles[car].y, 8)));
    if ((uint32)remainder >= 11 || (wrapped < 0 ? act_neg(wrapped) : wrapped) > 512)
    {
        ai->action = 0;
        return;
    }
    act_heading(car, ai, &position, 32);
}
