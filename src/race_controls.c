#include "game.h"
#include <stdio.h>
#include <stdlib.h>

static uint32 controls_div(uint32 numerator, uint32 denominator)
{
    if (!denominator)
        xport_mips_break(7);
    if (numerator == 0x80000000 && denominator == 0xFFFFFFFF)
        xport_mips_break(6);
    return (uint32)((sint32)numerator / (sint32)denominator);
}

void race_input_encode(uint32 port)
{
    FUNCTION_MARKER(0x8008FCA4, "GAME.BIN");
    uint32 kind = pad_inputs[port].type;
    uint16 *output = race_input.commands + port;
    uint32 flags, delta, dead, bound, value, low, high;
    if (kind == 0x2000 || kind == 0x5000 || kind == 0x7000)
    {
        delta = ((sint16)race_input.maps[port].steering_center) - pad_inputs[port].steering;
        dead = (sint32)(sint16)race_input.maps[port].steering_deadzone;
        *output = 0x8000;
        if ((sint32)delta < (sint32)(0 - dead))
        {
            delta += dead;
            bound = 0u - ((sint16)race_input.maps[port].steering_extent);
            if ((sint32)delta < (sint32)bound)
                delta = bound;
        }
        else if ((sint32)dead < (sint32)delta)
        {
            delta -= dead;
            bound = (sint32)(sint16)race_input.maps[port].steering_extent;
            if ((sint32)bound < (sint32)delta)
                delta = bound;
        }
        else
            delta = 0;
        value = controls_div(delta * 15, (uint32)(sint16)race_input.maps[port].steering_extent);
        flags = *output | (value + 16) << 3;
        *output = (uint16)flags;
        value = (uint32)(sint16)race_input.maps[port].brake_max - (uint32)(sint16)race_input.maps[port].brake_min;
        value = (sint32)(value + (value >> 31)) >> 1;
        if ((sint32)value < (sint32)pad_inputs[port].brake)
            *output = (uint16)(flags | 0x100);
        else
        {
            value = pad_inputs[port].acceleration;
            low = (sint32)(sint16)race_input.maps[port].acceleration_min;
            if ((sint32)value < (sint32)low)
                value = low;
            high = (sint32)(sint16)race_input.maps[port].acceleration_max;
            if ((sint32)high < (sint32)value)
                value = high;
            value = controls_div((value - low) * 7, high - low);
            *output = (uint16)(flags | value << 9);
        }
    }
    else if (kind == 0x4000)
    {
        *output = 0;
        if (pad_inputs[port].buttons & race_input.maps[port].steer_positive_button)
            *output = 8;
        if (pad_inputs[port].buttons & race_input.maps[port].steer_negative_button)
            *output |= 16;
        if (pad_inputs[port].buttons & race_input.maps[port].acceleration_button)
            *output |= 32;
        if (pad_inputs[port].buttons & race_input.maps[port].brake_button)
            *output |= 64;
    }
    if (pad_inputs[port].buttons & race_input.maps[port].reverse_button)
        *output |= 0x1000;
    if (pad_inputs[port].buttons & race_input.maps[port].horn_button)
        *output |= 0x6000;
}

static uint32 controls_shift(uint32 value, uint32 bits)
{
    if ((sint32)value < 0)
        value += (1u << bits) - 1u;
    return (uint32)((sint32)value >> bits);
}

static uint32 controls_yaw_damping(uint32 player)
{
    uint32 coefficient = vehicle_drive[player].spec->yaw_damping;
    uint32 first = controls_shift(vehicle_motion[player].front_grip_loss * coefficient, 11);
    uint32 second = controls_shift(coefficient * 1500, 8);
    if ((sint32)first < (sint32)second)
        second = first;
    return controls_shift(second * race_clock.step, 8);
}

void race_input_apply(uint32 player, uint32 port)
{
    FUNCTION_MARKER(0x80090040, "GAME.BIN");
    uint32 flags = race_input.commands[port];
    VEHICLE_DRIVE *inputs;
    uint32 steering_constant, turn_constant, speed, longitudinal, sensitivity, turn_limit;
    uint32 angle, product, positive, negative, acceleration, damping, steering;
    if (race_flow.control_kind[player] && !online_driver(player))
        return;
    inputs = &vehicle_drive[player];
    if (!online_active())
    {
        if (!race_flow.replay_active)
            replay_record(flags, player);
        else
            flags = replay_read(player);
    }
    steering_constant = inputs->spec->steering_response;
    turn_constant = inputs->spec->turn_limit;
    speed = vehicle_motion[player].rear_speed >> 8;
    if ((sint32)speed < 0)
        speed = 0 - speed;
    longitudinal = vehicle_motion[player].rear_grip_loss >> 8;
    sensitivity = inputs->wheelspin_mask ? 0 : controls_div(speed << 6, longitudinal * longitudinal + 64);
    sensitivity = controls_div((steering_constant * 3) << 12, steering_constant + sensitivity);
    turn_limit = controls_div((turn_constant * 3) << 15, turn_constant + (inputs->wheelspin_mask ? 0 : speed));
    angle = race_atan2(vehicle_velocity[player].x >> 8, vehicle_velocity[player].z >> 8);
    angle = (angle - (vehicle_angles[player].y >> 8) + 2048 & 4095) - 2048;
    product = vehicle_motion[player].front_grip_loss;
    if ((sint32)product < 2048 && !inputs->braking && !inputs->handbrake)
        angle = controls_shift(angle * product, 11);
    product = angle << 8;
    positive = (sint32)product < (sint32)turn_limit ? turn_limit : product;
    if ((sint32)positive > 98304)
        positive = 98304;
    negative = (sint32)(0 - turn_limit) < (sint32)product ? 0 - turn_limit : product;
    if ((sint32)negative < -98304)
        negative = -98304;
    acceleration = controls_shift(sensitivity * race_clock.step, 8);
    if (flags & 0x8000)
    {
        steering = ((flags & 248) >> 3) - 16;
        inputs->steering_q8 = (sint32)((sint32)steering > 0 ? steering * positive : (0 - steering) * negative) / 15;
        if (vehicle_motion[player].rear_grip_loss > 0)
        {
            damping = controls_yaw_damping(player);
            if ((sint32)steering < -2 && vehicle_angular_velocity[player].y > 0)
                vehicle_angular_velocity[player].y -= damping;
            if ((sint32)steering >= 3 && vehicle_angular_velocity[player].y < 0)
                vehicle_angular_velocity[player].y += damping;
        }
        if (flags & 0x1000)
            goto reverse;
        inputs->handbrake = 0;
        if (flags & 0x100)
            goto brake;
        inputs->brake_latch = 1;
        inputs->braking = 0;
        inputs->throttle = (sint16)((sint32)(((flags & 0xE00) >> 9) * ((sint16)race_input.maps[port].throttle_scale)) / 7);
        goto sound;
    }
    if (flags & 16)
    {
        inputs->steering_q8 = (uint32)inputs->steering_q8 - (inputs->steering_q8 > 0 ? acceleration << 2 : acceleration);
        if (inputs->steering_q8 < (sint32)negative)
            inputs->steering_q8 = negative;
    }
    if (flags & 8)
    {
        inputs->steering_q8 = (uint32)inputs->steering_q8 + (inputs->steering_q8 < 0 ? acceleration << 2 : acceleration);
        if (inputs->steering_q8 > (sint32)positive)
            inputs->steering_q8 = positive;
    }
    if (!(flags & 24))
    {
        if (((sint16)inputs->steering_decay) > 0)
            inputs->steering_decay -= 64u;
        product = inputs->steering_q8;
        if ((sint32)product <= (sint32)(0 - (acceleration << 3)))
            inputs->steering_q8 = product + (acceleration << 3);
        else if ((sint32)product >= (sint32)(acceleration << 3))
            inputs->steering_q8 = product - (acceleration << 3);
        else
            inputs->steering_q8 = 0;
    }
    if (vehicle_motion[player].front_grip_loss > 0)
    {
        damping = controls_yaw_damping(player);
        if (flags & 16 && vehicle_angular_velocity[player].y > 0)
            vehicle_angular_velocity[player].y -= damping;
        if (flags & 8 && vehicle_angular_velocity[player].y < 0)
            vehicle_angular_velocity[player].y += damping;
    }
    if (flags & 0x1000)
    {
    reverse:
        inputs->throttle = (sint16)-256;
        inputs->handbrake = 1;
        inputs->braking = 1;
        goto sound;
    }
    inputs->handbrake = 0;
    if (flags & 64)
    {
    brake:
        if (inputs->brake_latch == 1 && (sint32)speed < 10 && !inputs->wheelspin_mask)
            inputs->brake_latch = 0;
        inputs->throttle = (sint16)-256;
        inputs->braking = inputs->brake_latch;
    }
    else
    {
        inputs->brake_latch = 1;
        inputs->braking = 0;
        inputs->throttle = flags & 32 ? (sint16)race_input.maps[port].throttle_scale : 0;
    }
sound:;
    if (online_active())
        return;
    flags &= 0x6000;
    if (flags != race_input.sound_flags[player])
    {
        audio_play_sound(41, player + 6, (flags != 0) << 12, (sint32)(player * 400 + 3896), vehicle_position[player].component, vehicle_velocity[player].component);
        race_input.sound_flags[player] = flags;
    }
}

uint32 race_input_balance_throttle(void)
{
    sint32 first = vehicle_track[0].progress, second = vehicle_track[1].progress;
    sint32 difference = first < second ? (second - first) * 2 : (first - second) * 2;
    uint32 adjustment = (difference < (sint32)race_input.balance_limit ? difference : (sint32)race_input.balance_limit), result;
    FUNCTION_MARKER(0x8009076C, "GAME.BIN");
    if (first < second)
    {
        race_input.maps[0].throttle_scale = adjustment + 256;
        result = 256 - adjustment;
    }
    else
    {
        race_input.maps[0].throttle_scale = 256 - adjustment;
        result = adjustment + 256;
    }
    race_input.maps[1].throttle_scale = result;
    return result;
}
