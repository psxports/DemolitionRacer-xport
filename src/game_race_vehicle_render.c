#include "draft_signatures.h"
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>


void vehicle_emit_surface_sprites(uint32 object, uint32 effect, uint32 mask)
{
    FUNCTION_MARKER(0x800AF8C4u, "GAME.BIN");
    EFFECT_FRAME *frames = &race_effects.frames.surface[effect];
    uint32 i;
    SVECTOR velocity = {0}, acceleration = {0};
    sint32 components[3], component;
    mask &= vehicle_ground[(object - 0x80066D14u) / 952u].airborne_mask ^ 15u;
    for (i = 0; i < 3; ++i)
    {
        component = (sint32)(uint32)vehicle_velocity[((object - 0x80066D14u) / 952u)][i] >> 4;
        components[i] = (sint32)((uint32)component * 3u) / 4;
    }
    velocity.vx = (sint16)components[0];
    velocity.vy = (sint16)components[1];
    velocity.vz = (sint16)components[2];
    acceleration.vx = (sint16)(-(sint32)velocity.vx / 32);
    acceleration.vy = (sint16)(-(sint32)velocity.vy / 32);
    acceleration.vz = (sint16)(-(sint32)velocity.vz / 32);
    velocity.vy = (sint16)((uint32)components[1] + (uint32)((sint32)frames->step[0] * 4));
    if (race_clock.tick & 3u)
        return;
    for (i = 0; i < 4; ++i, mask >>= 1)
    {
        if (mask & 1u)
        {
            const sint32 *source = vehicle_ground[(object - 0x80066D14u) / 952u].wheel_point[i];
            VECTOR position = {0};
            position.vx = source[0];
            position.vy = (sint32)((uint32)source[1] + ((uint32)frames->width << 10));
            position.vz = source[2];
            effect_spawn_sprite(frames, &position, &velocity, &acceleration, 32u);
        }
    }
}

static void vehicle_shake(uint32 object)
{
    sint32 scale = vehicle_motion[(object - 0x80066D14u) / 952u].speed / 4;
    uint32 i;
    for (i = 0; i < 4; ++i)
    {
        sint32 offset = (sint32)(vehicle_random(vehicle_motion[(object - 0x80066D14u) / 952u].owner) & 15u) - 8;
        sint32 *velocity = &vehicle_ground[(object - 0x80066D14u) / 952u].travel_velocity[i];
        *velocity = (sint32)((uint32)*velocity + (uint32)scale * (uint32)offset);
    }
}

static void vehicle_axle_effects(uint32 object)
{
    if (vehicle_motion[(object - 0x80066D14u) / 952u].front_grip_loss > 30720)
        vehicle_emit_surface_sprites(object, 2u, 3u);
    if (vehicle_motion[(object - 0x80066D14u) / 952u].rear_grip_loss > 30720)
        vehicle_emit_surface_sprites(object, 2u, 12u);
}

void game_80090F14(uint32 object)
{
    if (vehicle_motion[(object - 0x80066D14u) / 952u].rear_speed > 25600)
        vehicle_emit_surface_sprites(object, 7u, 15u);
}

void game_80090C50(uint32 object, uint32 view)
{
    uint32 target;
    if (vehicle_motion[(object - 0x80066D14u) / 952u].recovery_mode)
        return;
    target = r_u32(0x800BE8E0u + view * 4u);
    switch (target)
    {
        /* These original callbacks consist of JR RA and NOP */
        case 0x80090C90u:
        case 0x80090ED8u:
            return;
        case 0x80090C98u:
        case 0x80090F7Cu:
            vehicle_shake(object);
            vehicle_axle_effects(object);
            return;
        case 0x80090E78u:
        case 0x8009108C:
            vehicle_axle_effects(object);
            return;
        case 0x80090B60u:
            vehicle_shake(object);
            if (vehicle_motion[(object - 0x80066D14u) / 952u].speed > 200)
                vehicle_emit_surface_sprites(object, 1u, 15u);
            return;
        case 0x80090DA8u:
            if (vehicle_motion[(object - 0x80066D14u) / 952u].speed > 200)
                vehicle_emit_surface_sprites(object, 0u, 15u);
            return;
        case 0x80090DDCu:
            if (vehicle_motion[(object - 0x80066D14u) / 952u].speed > 200)
                vehicle_emit_surface_sprites(object, 4u, 15u);
            return;
        case 0x80090E10u:
            if (vehicle_motion[(object - 0x80066D14u) / 952u].speed > 200)
                vehicle_emit_surface_sprites(object, 5u, 15u);
            return;
        case 0x80090E44u:
            if (vehicle_motion[(object - 0x80066D14u) / 952u].speed > 200)
                vehicle_emit_surface_sprites(object, 3u, 15u);
            return;
        case 0x80090EE0u:
            if (vehicle_motion[(object - 0x80066D14u) / 952u].speed > 200)
                vehicle_emit_surface_sprites(object, 8u, 15u);
            return;
        case 0x80090F14u:
            game_80090F14(object);
            return;
        case 0x80090F48:
            if (vehicle_motion[(object - 0x80066D14u) / 952u].rear_speed > 25600)
                vehicle_emit_surface_sprites(object, 6, 15);
            return;
        default:
            draft_agent1_missing_diagnostic("Unsupported vehicle callback %08X object=%08X view=%u\n", target, object, view);
            abort();
    }
}

extern uint32 pads_set_rumble(uint32 player, uint32 first, uint32 second);

static sint32 vehicle_divide(sint32 numerator, sint32 denominator)
{
    if (!denominator || (numerator == INT_MIN && denominator == -1))
        abort();
    return numerator / denominator;
}

static sint32 vehicle_product(sint32 first, sint32 second)
{
    return (sint32)((uint32)first * (uint32)second);
}

void game_80090858(uint32 player, uint32 port)
{
    uint32 first = 0u;
    sint32 second = 0;
    uint16 *timer_address = race_input.rumble_timer + port;
    if (race_flow.standings[port].finished)
    {
        pads_set_rumble(player, 0u, 0u);
        return;
    }
    if (vehicle_damage[port].flags & 1u)
    {
        sint32 timer = (sint16)*timer_address;
        if (timer >= 0)
        {
            ++timer;
            second = randPSX() & 255u;
            first = randPSX() & 1u;
            if (timer >= 6 && ((~vehicle_ground[port].airborne_mask) & 15u))
                timer = -1;
        }
        *timer_address = (uint16)timer;
    }
    else
    {
        uint32 *accumulator_address = race_input.rumble_accumulator + port;
        sint32 accumulator, combined;
        *timer_address = 0u;
        combined = (sint32)((uint32)vehicle_motion[port].rear_speed + (uint32)vehicle_motion[port].front_speed);
        if (vehicle_ground[port].airborne_mask != 15u && combined > 0 && vehicle_drive[port].throttle)
        {
            sint32 ratio = vehicle_divide(vehicle_product(vehicle_damage[port].total, 70), vehicle_damage[port].limit);
            sint32 scale, limit;
            second = vehicle_product(ratio, combined >> 11) / 128;
            if (second >= 71)
                second = 70;
            scale = (sint32)race_input.rumble_scale;
            if (scale)
                second = vehicle_product(scale, second) / 256;
            limit = (sint32)race_input.rumble_limit;
            if (limit && limit < second)
                second = limit;
        }
        accumulator = (sint32)*accumulator_address;
        if (accumulator)
        {
            sint32 ratio = vehicle_divide(vehicle_motion[port].rear_speed, accumulator);
            first = ratio < 0 || ratio >= 256 ? 255u : (uint32)ratio;
            first |= 1u;
        }
        if (!accumulator || accumulator >= 8193)
            *accumulator_address = 0u;
        else
        {
            sint32 ratio = vehicle_divide((sint32)((uint32)(sint32)vehicle_damage[port].total << 9), vehicle_damage[port].limit);
            *accumulator_address = (uint32)accumulator + 1024u - (uint32)ratio;
        }
    }
    pads_set_rumble(player, first, (uint32)second);
}
