#include "draft_signatures.h"
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
extern uint32 game_800B5790(uint32);
extern uint32 sub_80043450(uint32, uint32);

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
    return (sint32)(0u - (uint32)a);
}

static sint32 act_shift(sint32 a, uint32 n)
{
    return act_add(a, a < 0 ? (sint32)((1u << n) - 1u) : 0) >> n;
}

static sint32 act_wrap(sint32 a)
{
    return (sint32)(((uint32)a + 2048u) & 4095u) - 2048;
}

static uint32 act_object(uint32 car)
{
    return 0x80066D14u + car * 952u;
}

static uint32 act_mod(uint32 value, uint32 divisor)
{
    if (!divisor)
        xport_mips_break(7u);
    return value % divisor;
}

static sint32 act_remainder(sint32 value, sint32 divisor)
{
    if (!divisor)
        xport_mips_break(7u);
    if (value == INT_MIN && divisor == -1)
        xport_mips_break(6u);
    return value % divisor;
}

static void act_target(sint32 segment, uint32 lane, VECTOR *position, sint32 offset)
{
    game_800B5F90(segment, lane, position, offset);
}

static void act_stuck(uint32 object, AI_DRIVER *ai)
{
    uint16 timer;
    if (vehicle_motion[(object - 0x80066D14u) / 952u].rear_speed >= 97)
        return;
    if (!vehicle_motion[(object - 0x80066D14u) / 952u].wall_hit && vehicle_motion[(object - 0x80066D14u) / 952u].collision_partner < 0)
        return;
    timer = (uint16)((uint16)ai->action_timer + 8u);
    ai->action_timer = (sint16)timer;
    if ((sint16)timer >= 25)
    {
        ai->action = 1u;
        ai->reverse = 1u;
        ai->action_timer = (sint16)(vehicle_motion[(object - 0x80066D14u) / 952u].wall_hit ? 4u : 90u);
    }
}

static void act_route(uint32 car, AI_DRIVER *ai)
{
    if (ai->obstacle == 255u)
        ai_center_offset(car);
    else
        ai_adjust_passing_offset(car);
}

static void act_heading(uint32 car, AI_DRIVER *ai, const VECTOR *position, uint32 mode)
{
    uint32 object = act_object(ai->car);
    sint32 x = act_sub(position->vx, vehicle_position[((object - 0x80066D14u) / 952u)][0]) >> 8;
    sint32 z = act_sub(position->vz, vehicle_position[((object - 0x80066D14u) / 952u)][2]) >> 8;
    sint32 angle = (sint32)sub_80043450((uint32)x, (uint32)z);
    angle = act_wrap(act_sub(angle, act_add(vehicle_angles[(object - 0x80066D14u) / 952u][1], vehicle_drive[(object - 0x80066D14u) / 952u].steering_q8) >> 8));
    ai->steering_angle = (sint16)angle;
    if (mode)
    {
        angle = ai->steering_angle;
        if (angle > 256)
            ai->steering_angle = 256u;
        if (ai->steering_angle < -256)
            ai->steering_angle = (sint16)-256;
    }
    ai_apply_throttle(car, (sint32)mode);
}

static void act_route_heading(uint32 car, AI_DRIVER *ai)
{
    VECTOR position;
    act_target(ai->target_section, ai_route_point(ai->route, (uint32)ai->target_sample)->lateral, &position, ai->offset);
    act_heading(car, ai, &position, 0u);
}

/* Full B6C50 action including both original timer decrements */
void ai_drive_start(uint32 car)
{
    FUNCTION_MARKER(0x800B6C50u, "GAME.BIN");
    AI_DRIVER *ai = &ai_drivers[car];
    uint32 object = act_object(car);
    sint32 timer = ai->action_timer;
    if (!timer)
        ai->action = 0u;
    else
        ai->action_timer = (sint16)(act_sub(timer, 1));
    timer = ai->action_timer;
    if (timer > 0)
        ai->action_timer = (sint16)(act_sub(timer, 1));
    act_stuck(object, ai);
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
    FUNCTION_MARKER(0x800B6294u, "GAME.BIN");
    uint32 object = act_object(car);
    AI_DRIVER *ai = &ai_drivers[car];
    sint32 wrapped, heading, timer, velocity, magnitude, throttle, steering;
    heading = act_sub(vehicle_angles[(object - 0x80066D14u) / 952u][1] >> 8, (sint32)game_800B5790((uint32)(sint16)vehicle_track[(((object) - 0x80066D14u) / 952u)].section));
    wrapped = (sint32)(((uint32)heading + 2048u) & 4095u);
    heading = wrapped - 2048;
    timer = ai->action_timer;
    if (!timer)
    {
        if (vehicle_motion[(object - 0x80066D14u) / 952u].wall_hit)
        {
            ai->action_timer = 4u;
            ai->reverse = (uint8)(ai->reverse ^ 1u);
        }
        if ((uint32)wrapped - 1749u < 599u)
            ai->action = 0u;
    }
    else
        ai->action_timer = (sint16)(act_sub(timer, 1));
    velocity = act_shift(vehicle_motion[(object - 0x80066D14u) / 952u].rear_speed, 6u);
    magnitude = velocity < 0 ? act_neg(velocity) : velocity;
    throttle = act_sub(256, magnitude);
    if (throttle < 0)
        throttle = 0;
    if (throttle > 256)
        throttle = 256;
    if (!ai->reverse)
    {
        vehicle_drive[(object - 0x80066D14u) / 952u].throttle = (sint16)(throttle);
        steering = (sint32)((uint32)act_neg(heading) << 7);
    }
    else
    {
        vehicle_drive[(object - 0x80066D14u) / 952u].throttle = (sint16)(act_neg(throttle));
        steering = (sint32)((uint32)heading << 7);
    }
    vehicle_drive[(object - 0x80066D14u) / 952u].braking = 0u;
    vehicle_drive[(object - 0x80066D14u) / 952u].brake_latch = 0u;
    if (steering > 98304)
        steering = 98304;
    if (steering < -98304)
        steering = -98304;
    vehicle_drive[(object - 0x80066D14u) / 952u].steering_q8 = steering;
    ai->steering_angle = 0u;
}

/* Full B6498 four-phase AI action selection */
void ai_drive_route(uint32 car)
{
    FUNCTION_MARKER(0x800B6498u, "GAME.BIN");
    AI_DRIVER *ai = &ai_drivers[car];
    uint32 object = act_object(car), phase, value, quotient;
    sint32 timer = ai->impact_timer;
    if (timer)
    {
        ai->impact_timer = (sint16)(act_sub(timer, 1));
        return;
    }
    if (vehicle_motion[(object - 0x80066D14u) / 952u].collision_partner >= 0 && vehicle_motion[(object - 0x80066D14u) / 952u].impact_strength >= 5u)
        ai->impact_timer = ai->impact_delay;
    timer = ai->action_timer;
    if (timer > 0)
        ai->action_timer = (sint16)(act_sub(timer, 1));
    act_stuck(object, ai);
    phase = (race_clock.tick + car) & 3u;
    switch (phase)
    {
        case 0u:
            value = vehicle_random(car);
            if (!act_mod(value, (uint32)ai->pursuit_divisor))
            {
                ai_select_target(ai);
                if (ai->target != car)
                    ai->action = 2u;
            }
            break;
        case 1u:
            ai_find_obstacle(ai);
            break;
        case 2u:
            value = vehicle_random(car);
            if (!act_mod(value, (uint32)ai->wander_divisor))
            {
                value = vehicle_random(car);
                quotient = (uint32)(((uint64)value * 0x10624DD3u) >> 32) >> 8;
                ai->offset = (sint16)(((uint16)ai->offset + value - quotient * 4000u + 0xF830u));
            }
            value = vehicle_random(car);
            quotient = (uint32)(((uint64)value * 0x1B4E81B5u) >> 32) >> 4;
            if (value == quotient * 150u)
                ai->penalty_timer = ai->penalty_duration;
            break;
        case 3u:
            value = vehicle_random(car);
            if (!act_mod(value, ai->player_divisor))
            {
                ai_select_target(ai);
                if (!race_flow.control_kind[ai->target])
                    ai->action = 2u;
            }
            break;
    }
    act_route(car, ai);
    act_route_heading(car, ai);
}

/* Full B68B0 pursuit action and bounded steering */
void ai_pursue_car(uint32 car)
{
    FUNCTION_MARKER(0x800B68B0u, "GAME.BIN");
    AI_DRIVER *ai = &ai_drivers[car];
    uint32 object = act_object(car), target;
    sint32 timer = ai->impact_timer, other, period, distance, remainder, x, z, angle, wrapped;
    VECTOR position;
    if (timer)
    {
        ai->impact_timer = (sint16)(act_sub(timer, 1));
        return;
    }
    other = vehicle_motion[(object - 0x80066D14u) / 952u].collision_partner;
    if (other >= 0 && other != (sint32)ai->target && vehicle_motion[(object - 0x80066D14u) / 952u].impact_strength >= 5u)
        ai->impact_timer = ai->impact_delay;
    timer = ai->action_timer;
    if (timer > 0)
        ai->action_timer = (sint16)(act_sub(timer, 1));
    act_stuck(object, ai);
    target = act_object(ai->target);
    period = (sint32)track_world.lap_period;
    distance = act_sub((sint16)vehicle_track[(((target) - 0x80066D14u) / 952u)].progress, (sint16)vehicle_track[(((object) - 0x80066D14u) / 952u)].progress);
    distance = act_add(distance, act_shift(act_add(act_add(period, period), period), 1u));
    remainder = act_sub(act_remainder(distance, period), act_shift(period, 1u));
    position.vx = vehicle_position[((target - 0x80066D14u) / 952u)][0];
    position.vy = vehicle_position[((target - 0x80066D14u) / 952u)][1];
    position.vz = vehicle_position[((target - 0x80066D14u) / 952u)][2];
    x = (sint16)act_shift(act_sub(position.vx, vehicle_position[((object - 0x80066D14u) / 952u)][0]), 8u);
    z = (sint16)act_shift(act_sub(position.vz, vehicle_position[((object - 0x80066D14u) / 952u)][2]), 8u);
    angle = (sint32)sub_80043450((uint32)z, (uint32)x);
    wrapped = act_wrap(act_sub(angle, act_shift(vehicle_angles[(object - 0x80066D14u) / 952u][1], 8u)));
    if ((uint32)remainder >= 11u || (wrapped < 0 ? act_neg(wrapped) : wrapped) > 512)
    {
        ai->action = 0u;
        return;
    }
    act_heading(car, ai, &position, 32u);
}
