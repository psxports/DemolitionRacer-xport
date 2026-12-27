#include "game.h"
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>

static sint32 dc_add(sint32 a, sint32 b)
{
    return (sint32)((uint32)a + (uint32)b);
}

static sint32 dc_sub(sint32 a, sint32 b)
{
    return (sint32)((uint32)a - (uint32)b);
}

static sint32 dc_mul(sint32 a, sint32 b)
{
    return (sint32)((uint32)a * (uint32)b);
}

static sint32 dc_neg(sint32 a)
{
    return (sint32)(0u - a);
}

static sint32 dc_shift(sint32 a, uint32 n)
{
    return (sint32)(a + (a < 0 ? (1u << n) - 1u : 0u)) >> n;
}

static sint32 dc_product(sint32 a, sint32 b, uint32 n)
{
    return dc_shift(dc_mul(a, b), n);
}

static sint32 dc_div(sint32 a, sint32 b)
{
    if (!b)
        xport_mips_break(7);
    if (a == INT_MIN && b == -1)
        xport_mips_break(6);
    return a / b;
}

static sint32 dc_high(sint32 a, sint32 b)
{
    return (sint32)(((sint64)a * b) >> 32);
}

static sint32 dc_magic(sint32 a, uint32 shift)
{
    return dc_sub(dc_high(a, 0x0C907DA5) >> shift, a >> 31);
}

static sint32 dc_rpm_div(sint32 a)
{
    return dc_sub(dc_add(dc_high(a, (sint32)0xB60B60B7), a) >> 5, a >> 31);
}

void vehicle_shift_gears(uint32 vehicle)
{
    VEHICLE_DRIVE *drive = &vehicle_drive[vehicle];
    sint32 throttle = drive->throttle, gear;
    uint32 sound, value;
    if (throttle < 0)
    {
        drive->gear = 0;
        return;
    }
    gear = drive->gear;
    if (!gear && throttle <= 0)
        return;
    if (!gear)
        drive->gear = 2;
    if (gear < 8 && drive->spec->upshift[gear] < drive->rpm && vehicle_motion[vehicle].rear_speed > 0)
    {
        ++drive->gear;
        sound = 29;
    }
    else if (drive->rpm < (gear == 8 ? drive->spec->stiffness : drive->spec->downshift[gear]) && gear >= 3)
    {
        --drive->gear;
        sound = 30;
    }
    else
        return;
    if ((sint32)race_config.last_local_player < vehicle_motion[vehicle].owner)
        return;
    if ((randPSX() & 7u) != 0)
        return;
    value = randPSX();
    audio_play_sound(sound, -1, 4096, (sint32)(value - 400u * ((dc_high((sint32)value, 0x51EB851F) >> 7) - ((sint32)value >> 31)) + 3800u), vehicle_position[vehicle].component, NULL);
}

void vehicle_check_rollover(uint32 vehicle)
{
    FUNCTION_MARKER(0x80099F74, "GAME.BIN");
    uint32 x = vehicle_orientation[vehicle].euler.x + 2048 & 4095, z = vehicle_orientation[vehicle].euler.z + 2048 & 4095;
    SVECTOR delta, angles;
    MATRIX rotation, transpose;
    uint32 i, j;
    sint32 scale;
    if (x - 1195 < 1707 && z - 1116 < 1865)
        return;
    scale = race_clock.step;
    delta.vx = (sint16)(dc_sub(vehicle_angles[vehicle].x, dc_product(vehicle_angular_velocity[vehicle].x, scale, 8)) >> 8);
    delta.vy = (sint16)(dc_sub(vehicle_angles[vehicle].y, dc_product(vehicle_angular_velocity[vehicle].y, scale, 8)) >> 8);
    delta.vz = (sint16)(dc_sub(vehicle_angles[vehicle].z, dc_product(vehicle_angular_velocity[vehicle].z, scale, 8)) >> 8);
    driving_quaternion(&delta, &angles);
    driving_rotation(&angles, &rotation);
    for (i = 0; i < 3; ++i)
    {
        for (j = 0; j < 3; ++j)
        {
            transpose.m[i][j] = rotation.m[j][i];
        }
    }
    MulMatrix0(&vehicle_orientation[vehicle].transform, &transpose, &transpose);
    vehicle_expand_rotation(vehicle_orientation[vehicle].delta_q30, (const sint16 *)&transpose);
    vehicle_expand_rotation(vehicle_orientation[vehicle].rotation_q30, (const sint16 *)vehicle_orientation[vehicle].transform.m);
    vehicle_motion[vehicle].recovery_mode = 1;
    vehicle_motion[vehicle].recovery_ticks = 0;
    vehicle_sample_ground(vehicle);
}

void vehicle_update_free_wheels(uint32 vehicle)
{
    FUNCTION_MARKER(0x80097AA0, "GAME.BIN");
    uint32 angle;
    sint32 value, scale;
    vehicle_free_rev(&vehicle_drive[vehicle]);
    vehicle_update_suspension(vehicle, 0, 0);
    angle = dc_neg(vehicle_orientation[vehicle].euler.y);
    vehicle_drive[vehicle].wheelspin_mask = 0;
    vehicle_motion[vehicle].rear_grip_loss = 0;
    vehicle_motion[vehicle].front_grip_loss = 0;
    /* Original rotated local vector has no subsequent reader */
    rcos((sint32)angle);
    rsin((sint32)angle);
    value = vehicle_angular_velocity[vehicle].x;
    vehicle_angular_velocity[vehicle].x = ((uint32)dc_sub(value, dc_shift(value, 4)));
    value = vehicle_angular_velocity[vehicle].z;
    vehicle_angular_velocity[vehicle].z = ((uint32)dc_sub(value, dc_shift(value, 4)));
    scale = race_clock.step;
    vehicle_motion[vehicle].front_rotation = (uint16)(vehicle_motion[vehicle].front_rotation + dc_product(vehicle_motion[vehicle].front_speed >> 8, scale, 8));
    vehicle_motion[vehicle].rear_rotation = (uint16)(vehicle_motion[vehicle].rear_rotation + dc_product(vehicle_motion[vehicle].rear_speed >> 8, scale, 8));
}

static sint32 dc_brake(sint32 limit, sint32 speed)
{
    sint32 lower = dc_neg(limit), opposite = dc_neg(speed), result = limit;
    if (opposite < lower)
        lower = opposite;
    if (limit < lower)
        result = lower;
    return dc_shift(result, 1);
}

static sint32 dc_engine(VEHICLE_DRIVE *drive, sint32 speed, uint32 disabled_gear)
{
    sint32 rpm = drive->rpm, target, step = 200, velocity;
    uint32 gear = drive->gear;
    if (gear == disabled_gear)
        velocity = 0;
    else
        velocity = (uint32)dc_div(dc_rpm_div((sint32)((uint32)dc_sub(rpm, 400) << 12)), vehicle_gear_ratio(drive)) << 8;
    if (drive->throttle > 0 && gear == 2)
    {
        sint32 value = dc_shift(speed, 6);
        target = dc_sub(dc_add(drive->spec->max_rpm, value < 0 ? 0 : value), 1800);
    }
    else
    {
        if (drive->braking)
            step *= 2;
        step *= 2;
        target = 0;
    }
    if (target < rpm)
    {
        rpm = dc_sub(rpm, step);
        if (rpm < target)
            rpm = target;
    }
    else if (rpm < dc_sub(target, step * 4))
        rpm = dc_add(rpm, step);
    else
        rpm = dc_add(rpm, dc_shift(dc_sub(target, rpm), 2));
    drive->rpm = (sint16)rpm;
    return velocity;
}

static void dc_slip(uint32 vehicle, sint32 wheel_speed, sint32 command, sint32 coefficient, sint32 lateral, sint32 *limit, sint32 *longitudinal)
{
    sint32 difference, slip, scaled, norm, reduced;
    if (wheel_speed >= 0)
    {
        difference = dc_sub(command, wheel_speed);
        if (difference < 0)
            difference = dc_sub(wheel_speed, command);
    }
    else
        difference = command < 0 ? dc_neg(command) : command;
    slip = dc_shift(difference, 8);
    if (slip < 65)
        vehicle_drive[vehicle].wheelspin_mask = 0;
    vehicle_motion[vehicle].slip = (sint16)slip;
    scaled = dc_product(slip, coefficient, 8);
    reduced = dc_shift(lateral, 8);
    norm = dc_add((sint32)race_sqrt(dc_add(dc_product(reduced, lateral, 8), dc_mul(scaled, scaled))), 1);
    *limit = dc_div(dc_mul(*limit, reduced < 0 ? dc_neg(reduced) : reduced), norm);
    *longitudinal = dc_div(dc_mul(dc_shift(*longitudinal, 1), scaled), norm);
}

static sint32 dc_force_limit(sint32 limit, sint32 *lateral, sint32 longitudinal)
{
    sint32 a = dc_shift(*lateral, 4), b = dc_shift(longitudinal, 4);
    sint32 magnitude = race_sqrt(dc_add(dc_mul(a, a), dc_mul(b, b))) << 4;
    if (limit < magnitude)
    {
        sint32 ratio = dc_div((sint32)((uint32)limit << 8), magnitude);
        *lateral = dc_product(*lateral, ratio, 8);
        return dc_sub(magnitude, limit);
    }
    return 0;
}

void vehicle_apply_tire_forces(uint32 vehicle)
{
    FUNCTION_MARKER(0x80097EC4, "GAME.BIN");
    const DRIVE_SPEC *spec = vehicle_drive[vehicle].spec;
    uint32 surface[5], i, drive;
    sint32 timestep, drag, vx, vz, yawrate, yaw, steering, throttle, front, rear, axle_sum, inertia, height, slip_coefficient;
    sint32 cy, sy, ct, st, cs, ss, lateral, longitudinal, wheel_rear, wheel_front;
    sint32 front_weight, rear_weight, grip[4], force[4] = {0, 0, 0, 0};
    sint32 sum_rear, sum_front, denominator, coupling, front_lateral, rear_lateral, limit, loss_rear, loss_front;
    sint32 first, second, third, rotational_inertia, rotational_acceleration, world_x, world_z;
    for (i = 0; i < 5; ++i)
    {
        surface[i] = track_surface_type(i ? &vehicle_contacts[vehicle][i - 1] : &vehicle_track[vehicle]);
    }
    /* Original 16330 restores its stack and returns without side effects */
    vehicle_ground[vehicle].surface_type = (uint8)surface[0];
    drag = track_surfaces[surface[0]].drag * 256;
    drag = dc_add(drag, (vehicle_drive[vehicle].throttle < 32 || vehicle_drive[vehicle].gear < 2) ? spec->coast_drag : spec->drive_drag);
    timestep = race_clock.step;
    vx = vehicle_velocity[vehicle].x;
    vx = dc_add(vx, dc_product(dc_product(dc_shift(dc_neg(vx), 8), drag, 12), timestep, 8));
    vehicle_velocity[vehicle].x = ((uint32)vx);
    vz = vehicle_velocity[vehicle].z;
    vz = dc_add(vz, dc_product(dc_product(dc_shift(dc_neg(vz), 8), drag, 12), timestep, 8));
    vehicle_velocity[vehicle].z = ((uint32)vz);
    steering = dc_shift(vehicle_drive[vehicle].steering_q8, 8);
    yaw = vehicle_angles[vehicle].y >> 8;
    yawrate = vehicle_angular_velocity[vehicle].y;
    throttle = vehicle_drive[vehicle].throttle;
    first = vx >> 8;
    second = vz >> 8;
    vehicle_motion[vehicle].speed = (sint16)race_sqrt(dc_add(dc_mul(first, first), dc_mul(second, second)));
    front = spec->front_arm;
    rear = spec->rear_arm;
    axle_sum = dc_add(front, rear);
    inertia = spec->inertia;
    height = spec->traction;
    drive = spec->driven_axles;
    slip_coefficient = spec->slip_scale;
    cy = rcos(yaw);
    sy = rsin(yaw);
    ct = rcos(dc_add(yaw, steering));
    st = rsin(dc_add(yaw, steering));
    cs = rcos(steering);
    ss = rsin(steering);
    lateral = dc_shift(dc_sub(dc_mul(vx, cy), dc_mul(vz, sy)), 12);
    longitudinal = dc_shift(dc_add(dc_mul(vx, sy), dc_mul(vz, cy)), 12);
    first = spec->balance;
    second = vehicle_ground[vehicle].axle_travel;
    front_weight = dc_div(dc_mul(dc_div((sint32)((uint32)rear << 8), axle_sum), dc_sub(first, second)), (sint32)((uint32)first << 1));
    rear_weight = dc_div(dc_mul(dc_div((sint32)((uint32)front << 8), axle_sum), dc_add(first, second)), (sint32)((uint32)first << 1));
    if (front_weight < 56)
        front_weight = 56;
    if (front_weight > 80)
        front_weight = 80;
    if (rear_weight < 56)
        rear_weight = 56;
    if (rear_weight > 80)
        rear_weight = 80;
    for (i = 0; i < 4; ++i)
    {
        grip[i] = dc_product(i < 2 ? front_weight : rear_weight, track_surfaces[surface[i + 1]].grip, 8);
    }
    if (vehicle_drive[vehicle].handbrake)
    {
        grip[2] = dc_product(grip[2], spec->handbrake_grip, 8);
        grip[3] = dc_product(grip[3], spec->handbrake_grip, 8);
    }
    wheel_rear = dc_shift(dc_add(dc_mul(vx, sy), dc_mul(vz, cy)), 12);
    wheel_front = dc_sub(dc_shift(dc_add(dc_mul(vx, st), dc_mul(vz, ct)), 12), dc_magic(dc_mul(dc_mul(yawrate, front), ss), 17));
    if (vehicle_drive[vehicle].wheelspin_mask)
    {
        if (drive == 1)
        {
            vehicle_motion[vehicle].front_speed = wheel_front;
            first = dc_engine(&vehicle_drive[vehicle], wheel_rear, 1);
            vehicle_motion[vehicle].rear_speed = first;
        }
        else if (drive == 2)
        {
            first = dc_engine(&vehicle_drive[vehicle], wheel_front, 1);
            vehicle_motion[vehicle].front_speed = first;
            vehicle_motion[vehicle].rear_speed = wheel_rear;
        }
        else if (drive == 3)
        {
            first = dc_engine(&vehicle_drive[vehicle], dc_shift(dc_add(wheel_front, wheel_rear), 1), 1);
            vehicle_motion[vehicle].front_speed = first;
            vehicle_motion[vehicle].rear_speed = first;
        }
        if (vehicle_drive[vehicle].braking)
        {
            force[0] = force[1] = dc_brake(dc_product(spec->front_brake, throttle, 8), wheel_front);
        }
        else if (drive == 1)
        {
            first = vehicle_engine_torque(&vehicle_drive[vehicle]);
            force[2] = force[3] = dc_shift(first, 1);
        }
        else if (drive == 2)
        {
            first = vehicle_engine_torque(&vehicle_drive[vehicle]);
            force[0] = force[1] = dc_shift(first, 1);
        }
        else if (drive == 3)
        {
            first = vehicle_engine_torque(&vehicle_drive[vehicle]);
            for (i = 0; i < 4; ++i)
            {
                force[i] = dc_shift(first, 2);
            }
        }
    }
    else
    {
        vehicle_motion[vehicle].front_speed = wheel_front;
        vehicle_motion[vehicle].rear_speed = wheel_rear;
        if (vehicle_drive[vehicle].braking || !throttle)
        {
            if (!throttle)
                throttle = -32;
            vehicle_update_rpm(vehicle);
            first = dc_product(spec->front_brake, throttle, 8);
            second = dc_product(spec->rear_brake, throttle, 8);
            if (vehicle_drive[vehicle].handbrake)
                force[2] = dc_brake(second, dc_shift(wheel_rear, 1));
            else
            {
                force[0] = force[1] = dc_brake(first, dc_shift(wheel_front, 1));
                force[2] = force[3] = dc_brake(second, dc_shift(wheel_rear, 1));
            }
        }
        else
        {
            vehicle_shift_gears(vehicle);
            vehicle_update_rpm(vehicle);
            limit = (uint32)spec->speed_limit << ((vehicle_drive[vehicle].boost_flags & 1u) ? 9 : 8u);
            if (vehicle_motion[vehicle].rear_speed < limit)
            {
                first = vehicle_engine_torque(&vehicle_drive[vehicle]);
                if (drive == 1)
                    force[2] = force[3] = dc_shift(first, 1);
                else if (drive == 2)
                    force[0] = force[1] = dc_shift(first, 1);
                else if (drive == 3)
                    for (i = 0; i < 4; ++i)
                    {
                        force[i] = dc_shift(first, 2);
                    }
            }
        }
    }
    for (i = 0; i < 4; ++i)
    {
        force[i] = dc_product(force[i], track_surfaces[surface[i + 1]].grip, 8);
    }
    sum_front = dc_add(force[0], force[1]);
    sum_rear = dc_add(force[2], force[3]);
    first = dc_product(dc_product(dc_shift(dc_add(inertia, dc_mul(rear, rear)), 10), ss, 12), ss, 12);
    second = dc_product(dc_product(dc_shift(dc_mul(axle_sum, axle_sum), 10), cs, 12), cs, 12);
    denominator = dc_add(first, second);
    coupling = dc_shift(dc_sub(dc_mul(rear, front), inertia), 10);
    first = dc_product(dc_product(dc_product(coupling, sum_front, 12), ss, 12), ss, 12);
    second = dc_product(dc_product(dc_shift(inertia, 10), dc_sub(dc_magic(dc_mul(rear, yawrate), 5), lateral), 12), ss, 12);
    first = dc_add(first, second);
    second = dc_product(dc_product(coupling, dc_add(dc_add(dc_product(sum_front, cs, 12), sum_rear), longitudinal), 12), cs, 12);
    first = dc_mul(dc_add(first, second), ss);
    rotational_inertia = dc_mul(yawrate, dc_magic(inertia, 5));
    second = dc_product(dc_product(dc_shift(dc_sub(rotational_inertia, dc_mul(front, lateral)), 10), axle_sum, 12), cs, 12);
    second = dc_mul(second, cs);
    front_lateral = dc_div(dc_add(first, second), denominator);
    first = dc_product(dc_shift(dc_neg(dc_add(dc_mul(rear, lateral), rotational_inertia)), 10), axle_sum, 12);
    first = dc_mul(first, cs);
    second = dc_product(dc_shift(dc_add(dc_sub(dc_mul(dc_mul(rear, 2), front), inertia), dc_mul(front, front)), 10), sum_front, 12);
    second = dc_mul(second, cs);
    third = dc_mul(dc_shift(dc_add(inertia, dc_mul(rear, rear)), 10), dc_add(longitudinal, sum_rear));
    second = dc_mul(dc_shift(dc_add(second, third), 12), ss);
    rear_lateral = dc_div(dc_add(first, second), denominator);
    limit = dc_product(height, dc_add(grip[2], grip[3]), 8);
    vehicle_motion[vehicle].slip = 0;
    if (vehicle_drive[vehicle].wheelspin_mask & 1)
        dc_slip(vehicle, wheel_rear, vehicle_motion[vehicle].rear_speed, slip_coefficient, front_lateral, &limit, &sum_rear);
    loss_rear = dc_force_limit(limit, &front_lateral, sum_rear);
    vehicle_motion[vehicle].rear_grip_loss = loss_rear;
    limit = dc_product(height, dc_add(grip[0], grip[1]), 8);
    if (vehicle_drive[vehicle].wheelspin_mask & 2)
        dc_slip(vehicle, wheel_front, vehicle_motion[vehicle].front_speed, slip_coefficient, rear_lateral, &limit, &sum_front);
    loss_front = dc_force_limit(limit, &rear_lateral, sum_front);
    vehicle_motion[vehicle].front_grip_loss = loss_front;
    first = dc_mul(rear_lateral, dc_product(front, cs, 12));
    second = dc_mul(front_lateral, rear);
    third = dc_mul(dc_sub(dc_add(force[1], force[3]), dc_add(force[0], force[2])), 500);
    rotational_acceleration = dc_div(dc_add(dc_sub(first, second), third), dc_magic(inertia, 5));
    if (rotational_acceleration > 1400)
        rotational_acceleration = 1400;
    if (rotational_acceleration < -1400)
        rotational_acceleration = -1400;
    world_x = dc_add(dc_add(dc_product(front_lateral, cy, 12), dc_product(rear_lateral, ct, 12)), dc_add(dc_product(sum_rear, sy, 12), dc_product(sum_front, st, 12)));
    world_z = dc_add(dc_add(dc_product(dc_neg(front_lateral), sy, 12), dc_product(dc_neg(rear_lateral), st, 12)), dc_add(dc_product(sum_rear, cy, 12), dc_product(sum_front, ct, 12)));
    timestep = race_clock.step;
    vehicle_angular_velocity[vehicle].y = ((uint32)dc_add(vehicle_angular_velocity[vehicle].y, dc_product(rotational_acceleration, timestep, 8)));
    vehicle_velocity[vehicle].x = ((uint32)dc_add(vehicle_velocity[vehicle].x, dc_product(world_x, timestep, 8)));
    vehicle_velocity[vehicle].z = ((uint32)dc_add(vehicle_velocity[vehicle].z, dc_product(world_z, timestep, 8)));
    vehicle_motion[vehicle].front_rotation = (uint16)(vehicle_motion[vehicle].front_rotation + dc_product(vehicle_motion[vehicle].front_speed >> 8, timestep, 8));
    if (!vehicle_drive[vehicle].handbrake)
        vehicle_motion[vehicle].rear_rotation = (uint16)(vehicle_motion[vehicle].rear_rotation + dc_product(vehicle_motion[vehicle].rear_speed >> 8, timestep, 8));
    if (!steering)
    {
        first = vehicle_angular_velocity[vehicle].y;
        if (first < 0)
        {
            first = dc_add(first, 128);
            if (first > 0)
                first = 0;
        }
        else
        {
            first = dc_sub(first, 128);
            if (first < 0)
                first = 0;
        }
        vehicle_angular_velocity[vehicle].y = ((uint32)first);
    }
    if (loss_rear > 0)
    {
        first = vehicle_angular_velocity[vehicle].y;
        second = dc_product(dc_product(dc_shift(first, 6), ((sint32)race_clock.step), 8), loss_rear, 15);
        if (second > 512)
            second = 512;
        if (second < -512)
            second = -512;
        vehicle_angular_velocity[vehicle].y = ((uint32)dc_sub(first, second));
    }
    if ((uint32)vehicle_drive[vehicle].gear == 2)
    {
        first = dc_div(dc_rpm_div((sint32)((uint32)dc_sub(vehicle_drive[vehicle].rpm, 400) << 12)), spec->ratio[2]);
        first = dc_sub((sint32)((uint32)first << 8), wheel_rear);
        if (first > 76800 && vehicle_drive[vehicle].throttle >= 128)
            vehicle_drive[vehicle].wheelspin_mask = (uint8)spec->driven_axles;
    }
    if (vehicle_velocity[vehicle].x + 63u < 127 && vehicle_velocity[vehicle].z + 63u < 127 && vehicle_angular_velocity[vehicle].y + 31u < 63)
    {
        vehicle_velocity[vehicle].x = 0;
        vehicle_velocity[vehicle].z = 0;
        vehicle_angular_velocity[vehicle].y = 0;
    }
    vehicle_update_suspension(vehicle, world_x, world_z);
    vehicle_apply_contact_roll(vehicle);
}
