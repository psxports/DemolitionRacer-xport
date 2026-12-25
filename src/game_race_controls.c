#include "draft_signatures.h"
#include <stdio.h>
#include <stdlib.h>

static uint32 controls_div(uint32 numerator, uint32 denominator)
{
    if (!denominator)
        xport_mips_break(7u);
    if (numerator == 0x80000000u && denominator == 0xFFFFFFFFu)
        xport_mips_break(6u);
    return (uint32)((sint32)numerator / (sint32)denominator);
}

void race_input_encode(uint32 port)
{
    FUNCTION_MARKER(0x8008FCA4u, "GAME.BIN");
    uint32 kind = pad_inputs[port].type;
    uint16 *output = race_input.commands + port;
    uint32 flags, delta, dead, bound, value, low, high;
    if (kind == 0x2000u || kind == 0x5000u || kind == 0x7000u)
    {
        delta = (uint32)(sint32)(sint16)race_input.maps[port].steering_center - pad_inputs[port].steering;
        dead = (uint32)(sint32)(sint16)race_input.maps[port].steering_deadzone;
        *output = 0x8000u;
        if ((sint32)delta < (sint32)(0u - dead))
        {
            delta += dead;
            bound = 0u - (uint32)(sint32)(sint16)race_input.maps[port].steering_extent;
            if ((sint32)delta < (sint32)bound)
                delta = bound;
        }
        else if ((sint32)dead < (sint32)delta)
        {
            delta -= dead;
            bound = (uint32)(sint32)(sint16)race_input.maps[port].steering_extent;
            if ((sint32)bound < (sint32)delta)
                delta = bound;
        }
        else
            delta = 0u;
        value = controls_div(delta * 15u, (uint32)(sint32)(sint16)race_input.maps[port].steering_extent);
        flags = *output | ((value + 16u) << 3);
        *output = (uint16)flags;
        value = (uint32)(sint32)(sint16)race_input.maps[port].brake_max - (uint32)(sint32)(sint16)race_input.maps[port].brake_min;
        value = (uint32)((sint32)(value + (value >> 31)) >> 1);
        if ((sint32)value < (sint32)pad_inputs[port].brake)
            *output = (uint16)(flags | 0x100u);
        else
        {
            value = pad_inputs[port].acceleration;
            low = (uint32)(sint32)(sint16)race_input.maps[port].acceleration_min;
            if ((sint32)value < (sint32)low)
                value = low;
            high = (uint32)(sint32)(sint16)race_input.maps[port].acceleration_max;
            if ((sint32)high < (sint32)value)
                value = high;
            value = controls_div((value - low) * 7u, high - low);
            *output = (uint16)(flags | (value << 9));
        }
    }
    else if (kind == 0x4000u)
    {
        *output = 0u;
        if (pad_inputs[port].buttons & race_input.maps[port].steer_positive_button)
            *output = 8u;
        if (pad_inputs[port].buttons & race_input.maps[port].steer_negative_button)
            *output |= 16u;
        if (pad_inputs[port].buttons & race_input.maps[port].acceleration_button)
            *output |= 32u;
        if (pad_inputs[port].buttons & race_input.maps[port].brake_button)
            *output |= 64u;
    }
    if (pad_inputs[port].buttons & race_input.maps[port].reverse_button)
        *output |= 0x1000u;
    if (pad_inputs[port].buttons & race_input.maps[port].horn_button)
        *output |= 0x6000u;
}

uint32 sub_80043450(uint32 x, uint32 z);

uint32 sub_8001CF78(uint32 player, const sint32 *position, const sint32 *velocity, uint32 flags)
{
    return audio_play_sound(41u, player + 6u, (flags != 0u) << 12, (sint32)(player * 400u + 3896u), position, velocity);
}

static uint32 controls_shift(uint32 value, uint32 bits)
{
    if ((sint32)value < 0)
        value += (1u << bits) - 1u;
    return (uint32)((sint32)value >> bits);
}

static uint32 controls_yaw_damping(uint32 player)
{
    uint32 coefficient = (uint32)(sint32)vehicle_drive[player].spec->yaw_damping;
    uint32 first = controls_shift((uint32)vehicle_motion[player].front_grip_loss * coefficient, 11u);
    uint32 second = controls_shift(coefficient * 1500u, 8u);
    if ((sint32)first < (sint32)second)
        second = first;
    return controls_shift(second * race_clock.step, 8u);
}

void race_input_apply(uint32 player, uint32 port)
{
    FUNCTION_MARKER(0x80090040u, "GAME.BIN");
    uint32 flags = race_input.commands[port];
    VEHICLE_DRIVE *inputs;
    uint32 steering_constant, turn_constant, speed, longitudinal, sensitivity, turn_limit;
    uint32 angle, product, positive, negative, acceleration, damping, steering, old_flags;
    if (race_flow.control_kind[player])
        return;
    inputs = &vehicle_drive[player];
    if (!race_flow.replay_active)
        replay_record(flags, player);
    else
        flags = replay_read(player);
    steering_constant = (uint32)(sint32)inputs->spec->steering_response;
    turn_constant = (uint32)(sint32)inputs->spec->turn_limit;
    speed = (uint32)(vehicle_motion[player].rear_speed >> 8);
    if ((sint32)speed < 0)
        speed = 0u - speed;
    longitudinal = (uint32)(vehicle_motion[player].rear_grip_loss >> 8);
    sensitivity = inputs->wheelspin_mask ? 0u : controls_div(speed << 6, longitudinal * longitudinal + 64u);
    sensitivity = controls_div((steering_constant * 3u) << 12, steering_constant + sensitivity);
    turn_limit = controls_div((turn_constant * 3u) << 15, turn_constant + (inputs->wheelspin_mask ? 0u : speed));
    angle = sub_80043450((uint32)(vehicle_velocity[player][0] >> 8), (uint32)(vehicle_velocity[player][2] >> 8));
    angle = ((angle - (uint32)((sint32)vehicle_angles[player][1] >> 8) + 2048u) & 4095u) - 2048u;
    product = (uint32)vehicle_motion[player].front_grip_loss;
    if ((sint32)product < 2048 && !inputs->braking && !inputs->handbrake)
        angle = controls_shift(angle * product, 11u);
    product = angle << 8;
    positive = (sint32)product < (sint32)turn_limit ? turn_limit : product;
    if ((sint32)positive > 98304)
        positive = 98304u;
    negative = (sint32)(0u - turn_limit) < (sint32)product ? 0u - turn_limit : product;
    if ((sint32)negative < -98304)
        negative = (uint32)-98304;
    acceleration = controls_shift(sensitivity * race_clock.step, 8u);
    if (flags & 0x8000u)
    {
        steering = ((flags & 248u) >> 3) - 16u;
        product = (sint32)steering > 0 ? steering * positive : (0u - steering) * negative;
        inputs->steering_q8 = (sint32)product / 15;
        if (vehicle_motion[player].rear_grip_loss > 0)
        {
            damping = controls_yaw_damping(player);
            if ((sint32)steering < -2 && (sint32)vehicle_angular_velocity[player][1] > 0)
                vehicle_angular_velocity[player][1] = (sint32)((uint32)vehicle_angular_velocity[player][1] - (damping));
            if ((sint32)steering >= 3 && (sint32)vehicle_angular_velocity[player][1] < 0)
                vehicle_angular_velocity[player][1] = (sint32)((uint32)vehicle_angular_velocity[player][1] + (damping));
        }
        if (flags & 0x1000u)
            goto reverse;
        inputs->handbrake = 0u;
        if (flags & 0x100u)
            goto brake;
        inputs->brake_latch = 1u;
        inputs->braking = 0u;
        product = ((flags & 0xE00u) >> 9) * (uint32)(sint32)(sint16)race_input.maps[port].throttle_scale;
        inputs->throttle = (sint16)((sint32)product / 7);
        goto sound;
    }
    if (flags & 16u)
    {
        product = (uint32)inputs->steering_q8;
        inputs->steering_q8 = (sint32)(product - ((sint32)product > 0 ? acceleration << 2 : acceleration));
        if (inputs->steering_q8 < (sint32)negative)
            inputs->steering_q8 = (sint32)(negative);
    }
    if (flags & 8u)
    {
        product = (uint32)inputs->steering_q8;
        inputs->steering_q8 = (sint32)(product + ((sint32)product < 0 ? acceleration << 2 : acceleration));
        if (inputs->steering_q8 > (sint32)positive)
            inputs->steering_q8 = (sint32)(positive);
    }
    if (!(flags & 24u))
    {
        if ((sint32)(sint16)inputs->steering_decay > 0)
            inputs->steering_decay -= 64u;
        product = (uint32)inputs->steering_q8;
        if ((sint32)product <= (sint32)(0u - (acceleration << 3)))
            inputs->steering_q8 = (sint32)(product + (acceleration << 3));
        else if ((sint32)product >= (sint32)(acceleration << 3))
            inputs->steering_q8 = (sint32)(product - (acceleration << 3));
        else
            inputs->steering_q8 = 0;
    }
    if (vehicle_motion[player].front_grip_loss > 0)
    {
        damping = controls_yaw_damping(player);
        if ((flags & 16u) && (sint32)vehicle_angular_velocity[player][1] > 0)
            vehicle_angular_velocity[player][1] = (sint32)((uint32)vehicle_angular_velocity[player][1] - (damping));
        if ((flags & 8u) && (sint32)vehicle_angular_velocity[player][1] < 0)
            vehicle_angular_velocity[player][1] = (sint32)((uint32)vehicle_angular_velocity[player][1] + (damping));
    }
    if (flags & 0x1000u)
    {
    reverse:
        inputs->throttle = (sint16)-256;
        inputs->handbrake = 1u;
        inputs->braking = 1u;
        goto sound;
    }
    inputs->handbrake = 0u;
    if (flags & 64u)
    {
    brake:
        if (inputs->brake_latch == 1u && (sint32)speed < 10 && !inputs->wheelspin_mask)
            inputs->brake_latch = 0u;
        inputs->throttle = (sint16)-256;
        inputs->braking = inputs->brake_latch;
    }
    else
    {
        inputs->brake_latch = 1u;
        inputs->braking = 0u;
        inputs->throttle = flags & 32u ? (sint16)race_input.maps[port].throttle_scale : 0;
    }
sound:
    old_flags = race_input.sound_flags[player];
    flags &= 0x6000u;
    if (flags != old_flags)
    {
        sub_8001CF78(player, vehicle_position[player], vehicle_velocity[player], flags);
        race_input.sound_flags[player] = flags;
    }
}

uint32 race_input_balance_throttle(void)
{
    sint32 first = (sint16)vehicle_track[0u].progress, second = (sint16)vehicle_track[1u].progress;
    sint32 limit = (sint32)race_input.balance_limit;
    sint32 difference = first < second ? (second - first) * 2 : (first - second) * 2;
    uint32 adjustment = (uint32)(difference < limit ? difference : limit), result;
    FUNCTION_MARKER(0x8009076Cu, "GAME.BIN");
    if (first < second)
    {
        race_input.maps[0].throttle_scale = adjustment + 256u;
        result = 256u - adjustment;
    }
    else
    {
        race_input.maps[0].throttle_scale = 256u - adjustment;
        result = adjustment + 256u;
    }
    race_input.maps[1].throttle_scale = result;
    return result;
}
