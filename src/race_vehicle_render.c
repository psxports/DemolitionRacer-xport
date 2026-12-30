#include "game.h"
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>

void vehicle_emit_surface_sprites(uint32 player, uint32 effect, uint32 mask)
{
    FUNCTION_MARKER(0x800AF8C4, "GAME.BIN");
    EFFECT_FRAME *frames = &race_effects.frames.surface[effect];
    uint32 i;
    SVECTOR velocity = {0}, acceleration = {0};
    sint32 components[3], component;
    mask &= vehicle_ground[player].airborne_mask ^ 15;
    for (i = 0; i < 3; ++i)
    {
        component = vehicle_velocity[player].component[i] >> 4;
        components[i] = (sint32)(component * 3u) / 4;
    }
    velocity.vx = (sint16)components[0];
    velocity.vy = (sint16)components[1];
    velocity.vz = (sint16)components[2];
    acceleration.vx = (sint16)(-velocity.vx / 32);
    acceleration.vy = (sint16)(-velocity.vy / 32);
    acceleration.vz = (sint16)(-velocity.vz / 32);
    velocity.vy = (sint16)((uint32)components[1] + (uint32)(frames->step[0] * 4));
    if (race_clock.tick & 3)
        return;
    for (i = 0; i < 4; ++i, mask >>= 1)
    {
        if (mask & 1)
        {
            const sint32 *source = vehicle_ground[player].wheel_point[i].component;
            VECTOR position = {0};
            position.vx = source[0];
            position.vy = source[1] + ((uint32)frames->width << 10);
            position.vz = source[2];
            effect_spawn_sprite(frames, &position, &velocity, &acceleration, 32);
        }
    }
}

static void vehicle_shake(uint32 player)
{
    sint32 scale = vehicle_motion[player].speed / 4;
    uint32 i;
    for (i = 0; i < 4; ++i)
    {
        sint32 offset = (sint32)(vehicle_random(vehicle_motion[player].owner) & 15) - 8;
        sint32 *velocity = &vehicle_ground[player].travel_velocity[i];
        *velocity = (uint32)*velocity + (uint32)scale * (uint32)offset;
    }
}

static void vehicle_axle_effects(uint32 player)
{
    if (vehicle_motion[player].front_grip_loss > 30720)
        vehicle_emit_surface_sprites(player, 2, 3);
    if (vehicle_motion[player].rear_grip_loss > 30720)
        vehicle_emit_surface_sprites(player, 2, 12);
}

static void vehicle_emit_rear_spray(uint32 player)
{
    FUNCTION_MARKER(0x80090F14, "GAME.BIN");
    if (vehicle_motion[player].rear_speed > 25600)
        vehicle_emit_surface_sprites(player, 7, 15);
}

typedef enum SURFACE_ACTION
{
    SURFACE_NONE,
    SURFACE_SHAKE_AXLES,
    SURFACE_AXLES,
    SURFACE_SHAKE_SPRAY,
    SURFACE_SPRAY_0,
    SURFACE_SPRAY_4,
    SURFACE_SPRAY_5,
    SURFACE_SPRAY_3,
    SURFACE_SPRAY_8,
    SURFACE_REAR_7,
    SURFACE_REAR_6,
} SURFACE_ACTION;

void vehicle_apply_surface_effect(uint32 player)
{
    FUNCTION_MARKER(0x80090C50, "GAME.BIN");
    static const SURFACE_ACTION actions[32] = {
        SURFACE_NONE, SURFACE_AXLES, SURFACE_SPRAY_8, SURFACE_SHAKE_AXLES, SURFACE_SPRAY_0, SURFACE_NONE, SURFACE_SPRAY_3, SURFACE_SHAKE_AXLES, SURFACE_SPRAY_4, SURFACE_SPRAY_5, SURFACE_SHAKE_AXLES, SURFACE_SHAKE_SPRAY, SURFACE_NONE, SURFACE_NONE, SURFACE_NONE, SURFACE_NONE, SURFACE_SHAKE_SPRAY, SURFACE_SPRAY_0, SURFACE_AXLES, SURFACE_SPRAY_8, SURFACE_AXLES, SURFACE_REAR_6, SURFACE_SHAKE_AXLES, SURFACE_SHAKE_AXLES, SURFACE_NONE, SURFACE_REAR_7, SURFACE_SPRAY_5, SURFACE_NONE, SURFACE_NONE, SURFACE_NONE, SURFACE_NONE, SURFACE_NONE,
    };
    uint32 surface = vehicle_ground[player].surface_type;
    if (vehicle_motion[player].recovery_mode)
        return;
    XASSERT(surface < 32);
    switch (actions[surface])
    {
        case SURFACE_NONE:
            return;
        case SURFACE_SHAKE_AXLES:
            vehicle_shake(player);
            vehicle_axle_effects(player);
            return;
        case SURFACE_AXLES:
            vehicle_axle_effects(player);
            return;
        case SURFACE_SHAKE_SPRAY:
            vehicle_shake(player);
            if (vehicle_motion[player].speed > 200)
                vehicle_emit_surface_sprites(player, 1, 15);
            return;
        case SURFACE_SPRAY_0:
            if (vehicle_motion[player].speed > 200)
                vehicle_emit_surface_sprites(player, 0, 15);
            return;
        case SURFACE_SPRAY_4:
            if (vehicle_motion[player].speed > 200)
                vehicle_emit_surface_sprites(player, 4, 15);
            return;
        case SURFACE_SPRAY_5:
            if (vehicle_motion[player].speed > 200)
                vehicle_emit_surface_sprites(player, 5, 15);
            return;
        case SURFACE_SPRAY_3:
            if (vehicle_motion[player].speed > 200)
                vehicle_emit_surface_sprites(player, 3, 15);
            return;
        case SURFACE_SPRAY_8:
            if (vehicle_motion[player].speed > 200)
                vehicle_emit_surface_sprites(player, 8, 15);
            return;
        case SURFACE_REAR_7:
            vehicle_emit_rear_spray(player);
            return;
        case SURFACE_REAR_6:
            if (vehicle_motion[player].rear_speed > 25600)
                vehicle_emit_surface_sprites(player, 6, 15);
            return;
    }
}

static sint32 vehicle_divide(sint32 numerator, sint32 denominator)
{
    XASSERT(denominator && !((numerator == INT_MIN && denominator == -1)));
    return numerator / denominator;
}

static sint32 vehicle_product(sint32 first, sint32 second)
{
    return (sint32)((uint32)first * (uint32)second);
}

void vehicle_update_rumble(uint32 player, uint32 port)
{
    FUNCTION_MARKER(0x80090858, "GAME.BIN");
    uint32 first = 0;
    sint32 second = 0;
    uint16 *timer_address = race_input.rumble_timer + port;
    uint32 vehicle = online_active() ? online_slot() : port;
    if (race_flow.standings[vehicle].finished)
    {
        pads_set_rumble(player, 0, 0);
        return;
    }
    if (vehicle_damage[vehicle].flags & 1)
    {
        sint32 timer = (sint16)*timer_address;
        if (timer >= 0)
        {
            ++timer;
            second = randPSX() & 255;
            first = randPSX() & 1;
            if (timer >= 6 && ~vehicle_ground[vehicle].airborne_mask & 15)
                timer = -1;
        }
        *timer_address = (uint16)timer;
    }
    else
    {
        uint32 *accumulator_address = race_input.rumble_accumulator + port;
        sint32 accumulator, combined;
        *timer_address = 0;
        combined = (uint32)vehicle_motion[vehicle].rear_speed + (uint32)vehicle_motion[vehicle].front_speed;
        if (vehicle_ground[vehicle].airborne_mask != 15 && combined > 0 && vehicle_drive[vehicle].throttle)
        {
            sint32 ratio = vehicle_divide(vehicle_product(vehicle_damage[vehicle].total, 70), vehicle_damage[vehicle].limit);
            sint32 scale;
            second = vehicle_product(ratio, combined >> 11) / 128;
            if (second >= 71)
                second = 70;
            scale = race_input.rumble_scale;
            if (scale)
                second = vehicle_product(scale, second) / 256;
            if ((sint32)race_input.rumble_limit && (sint32)race_input.rumble_limit < second)
                second = race_input.rumble_limit;
        }
        accumulator = *accumulator_address;
        if (accumulator)
        {
            sint32 ratio = vehicle_divide(vehicle_motion[vehicle].rear_speed, accumulator);
            first = ratio < 0 || ratio >= 256 ? 255 : (uint32)ratio;
            first |= 1;
        }
        if (!accumulator || accumulator >= 8193)
            *accumulator_address = 0;
        else
        {
            sint32 ratio = vehicle_divide((sint32)((uint32)vehicle_damage[vehicle].total << 9), vehicle_damage[vehicle].limit);
            *accumulator_address = accumulator + 1024u - ratio;
        }
    }
    pads_set_rumble(player, first, second);
}
