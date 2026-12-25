#include "draft_signatures.h"
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
extern sint32 draft_agent3_missing_800437EC(uint32);
extern sint32 draft_agent3_missing_8004388C(uint32);
extern uint32 sub_8003B674(uint32);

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
    return (sint32)(0u - (uint32)a);
}

static sint32 dc_shift(sint32 a, uint32 n)
{
    return (sint32)((uint32)a + (a < 0 ? (1u << n) - 1u : 0u)) >> n;
}

static sint32 dc_product(sint32 a, sint32 b, uint32 n)
{
    return dc_shift(dc_mul(a, b), n);
}

static sint32 dc_div(sint32 a, sint32 b)
{
    if (!b)
        xport_mips_break(7u);
    if (a == INT_MIN && b == -1)
        xport_mips_break(6u);
    return a / b;
}

static sint32 dc_high(sint32 a, sint32 b)
{
    return (sint32)(((int64_t)a * b) >> 32);
}

static sint32 dc_magic(sint32 a, uint32 shift)
{
    return dc_sub(dc_high(a, 0x0C907DA5) >> shift, a >> 31);
}

static sint32 dc_rpm_div(sint32 a)
{
    return dc_sub(dc_add(dc_high(a, (sint32)0xB60B60B7u), a) >> 5, a >> 31);
}

void vehicle_shift_gears(uint32 vehicle)
{
    VEHICLE_DRIVE *drive = &vehicle_drive[vehicle];
    sint32 throttle = drive->throttle, rpm, gear;
    uint32 sound, value;
    if (throttle < 0)
    {
        drive->gear = 0u;
        return;
    }
    gear = drive->gear;
    if (!gear && throttle <= 0)
        return;
    rpm = drive->rpm;
    if (!gear)
        drive->gear = 2u;
    if (gear < 8 && drive->spec->upshift[gear] < rpm && vehicle_motion[vehicle].rear_speed > 0)
    {
        ++drive->gear;
        sound = 29u;
    }
    else if (rpm < (gear == 8 ? drive->spec->stiffness : drive->spec->downshift[gear]) && gear >= 3)
    {
        --drive->gear;
        sound = 30u;
    }
    else
        return;
    if ((sint32)race_config.last_local_player < (sint32)vehicle_motion[vehicle].owner)
        return;
    if ((randPSX() & 7u) != 0u)
        return;
    value = (uint32)randPSX();
    audio_play_sound(sound, 0xFFFFFFFFu, 4096u, (sint32)(value - 400u * (uint32)((dc_high((sint32)value, 0x51EB851F) >> 7) - ((sint32)value >> 31)) + 3800u), vehicle_position[vehicle], NULL);
}

void game_80099F74(uint32 object)
{
    uint32 x = (uint32)(vehicle_orientation[(object - 0x80066D14u) / 952u].euler[0] + 2048) & 4095u, z = (uint32)(vehicle_orientation[(object - 0x80066D14u) / 952u].euler[2] + 2048) & 4095u;
    SVECTOR delta, angles;
    MATRIX rotation, transpose;
    uint32 i, j;
    sint32 scale;
    if (x - 1195u < 1707u && z - 1116u < 1865u)
        return;
    scale = ((sint32)race_clock.step);
    delta.vx = (sint16)(dc_sub(vehicle_angles[(object - 0x80066D14u) / 952u][0], dc_product(vehicle_angular_velocity[(object - 0x80066D14u) / 952u][0], scale, 8u)) >> 8);
    delta.vy = (sint16)(dc_sub(vehicle_angles[(object - 0x80066D14u) / 952u][1], dc_product(vehicle_angular_velocity[(object - 0x80066D14u) / 952u][1], scale, 8u)) >> 8);
    delta.vz = (sint16)(dc_sub(vehicle_angles[(object - 0x80066D14u) / 952u][2], dc_product(vehicle_angular_velocity[(object - 0x80066D14u) / 952u][2], scale, 8u)) >> 8);
    dr_driving_quaternion(&delta, &angles);
    dr_driving_rotation(&angles, &rotation);
    for (i = 0; i < 3u; ++i)
    {
        for (j = 0; j < 3u; ++j)
        {
            transpose.m[i][j] = rotation.m[j][i];
        }
    }
    MulMatrix0(&vehicle_orientation[(object - 0x80066D14u) / 952u].transform, &transpose, &transpose);
    vehicle_expand_rotation(vehicle_orientation[(object - 0x80066D14u) / 952u].delta_q30, (const sint16 *)&transpose);
    vehicle_expand_rotation(vehicle_orientation[(object - 0x80066D14u) / 952u].rotation_q30, (const sint16 *)vehicle_orientation[(object - 0x80066D14u) / 952u].transform.m);
    vehicle_motion[(object - 0x80066D14u) / 952u].recovery_mode = 1u;
    vehicle_motion[(object - 0x80066D14u) / 952u].recovery_ticks = 0u;
    vehicle_sample_ground(object);
}

void game_80097AA0(uint32 object)
{
    uint32 angle;
    sint32 value, scale;
    vehicle_free_rev(&vehicle_drive[(object - 0x80066D14u) / 952u]);
    vehicle_update_suspension((object - 0x80066D14u) / 952u, 0, 0);
    angle = (uint32)dc_neg(vehicle_orientation[(object - 0x80066D14u) / 952u].euler[1]);
    vehicle_drive[(object - 0x80066D14u) / 952u].wheelspin_mask = 0u;
    vehicle_motion[(object - 0x80066D14u) / 952u].rear_grip_loss = 0;
    vehicle_motion[(object - 0x80066D14u) / 952u].front_grip_loss = 0;
    /* Original rotated local vector has no subsequent reader */
    (void)draft_agent3_missing_800437EC(angle);
    (void)draft_agent3_missing_8004388C(angle);
    value = vehicle_angular_velocity[(object - 0x80066D14u) / 952u][0];
    vehicle_angular_velocity[(object - 0x80066D14u) / 952u][0] = (sint32)((uint32)dc_sub(value, dc_shift(value, 4u)));
    value = vehicle_angular_velocity[(object - 0x80066D14u) / 952u][2];
    vehicle_angular_velocity[(object - 0x80066D14u) / 952u][2] = (sint32)((uint32)dc_sub(value, dc_shift(value, 4u)));
    scale = ((sint32)race_clock.step);
    vehicle_motion[(object - 0x80066D14u) / 952u].front_rotation = (uint16)(vehicle_motion[(object - 0x80066D14u) / 952u].front_rotation + dc_product(vehicle_motion[(object - 0x80066D14u) / 952u].front_speed >> 8, scale, 8u));
    vehicle_motion[(object - 0x80066D14u) / 952u].rear_rotation = (uint16)(vehicle_motion[(object - 0x80066D14u) / 952u].rear_rotation + dc_product(vehicle_motion[(object - 0x80066D14u) / 952u].rear_speed >> 8, scale, 8u));
}

static sint32 dc_brake(sint32 limit, sint32 speed)
{
    sint32 lower = dc_neg(limit), opposite = dc_neg(speed), result = limit;
    if (opposite < lower)
        lower = opposite;
    if (limit < lower)
        result = lower;
    return dc_shift(result, 1u);
}

static sint32 dc_engine(VEHICLE_DRIVE *drive, sint32 speed, uint32 disabled_gear)
{
    sint32 rpm = drive->rpm, target, step = 200, velocity;
    uint32 gear = drive->gear;
    if (gear == disabled_gear)
        velocity = 0;
    else
        velocity = (sint32)((uint32)dc_div(dc_rpm_div((sint32)((uint32)dc_sub(rpm, 400) << 12)), vehicle_gear_ratio(drive)) << 8);
    if (drive->throttle > 0 && gear == 2u)
    {
        sint32 value = dc_shift(speed, 6u);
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
        rpm = dc_add(rpm, dc_shift(dc_sub(target, rpm), 2u));
    drive->rpm = (sint16)rpm;
    return velocity;
}

static void dc_slip(uint32 object, sint32 wheel_speed, sint32 command, sint32 coefficient, sint32 lateral, sint32 *limit, sint32 *longitudinal)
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
    slip = dc_shift(difference, 8u);
    if (slip < 65)
        vehicle_drive[(object - 0x80066D14u) / 952u].wheelspin_mask = 0u;
    vehicle_motion[(object - 0x80066D14u) / 952u].slip = (sint16)slip;
    scaled = dc_product(slip, coefficient, 8u);
    reduced = dc_shift(lateral, 8u);
    norm = dc_add((sint32)race_sqrt((uint32)dc_add(dc_product(reduced, lateral, 8u), dc_mul(scaled, scaled))), 1);
    *limit = dc_div(dc_mul(*limit, reduced < 0 ? dc_neg(reduced) : reduced), norm);
    *longitudinal = dc_div(dc_mul(dc_shift(*longitudinal, 1u), scaled), norm);
}

static sint32 dc_force_limit(sint32 limit, sint32 *lateral, sint32 longitudinal)
{
    sint32 a = dc_shift(*lateral, 4u), b = dc_shift(longitudinal, 4u);
    sint32 magnitude = (sint32)(race_sqrt((uint32)dc_add(dc_mul(a, a), dc_mul(b, b))) << 4);
    if (limit < magnitude)
    {
        sint32 ratio = dc_div((sint32)((uint32)limit << 8), magnitude);
        *lateral = dc_product(*lateral, ratio, 8u);
        return dc_sub(magnitude, limit);
    }
    return 0;
}

void game_80097EC4(uint32 object)
{
    const DRIVE_SPEC *spec = vehicle_drive[(object - 0x80066D14u) / 952u].spec;
    uint32 surface[5], i, drive, gear;
    sint32 timestep, drag, vx, vz, yawrate, yaw, steering, throttle, front, rear, axle_sum, inertia, height, slip_coefficient;
    sint32 cy, sy, ct, st, cs, ss, lateral, longitudinal, wheel_rear, wheel_front;
    sint32 front_weight, rear_weight, grip[4], force[4] = {0, 0, 0, 0};
    sint32 sum_rear, sum_front, denominator, coupling, front_lateral, rear_lateral, limit, loss_rear, loss_front;
    sint32 first, second, third, fourth, rotational_inertia, rotational_acceleration, world_x, world_z;
    for (i = 0; i < 5u; ++i)
    {
        surface[i] = track_surface_type(i ? &vehicle_contacts[((object - 0x80066D14u) / 952u)][i - 1u] : &vehicle_track[((object - 0x80066D14u) / 952u)]);
    }
    /* Original 16330 restores its stack and returns without side effects */
    vehicle_ground[(object - 0x80066D14u) / 952u].surface_type = (uint8)surface[0];
    drag = track_surfaces[surface[0]].drag * 256;
    drag = dc_add(drag, (vehicle_drive[(object - 0x80066D14u) / 952u].throttle < 32 || vehicle_drive[(object - 0x80066D14u) / 952u].gear < 2u) ? spec->coast_drag : spec->drive_drag);
    timestep = ((sint32)race_clock.step);
    vx = vehicle_velocity[((object - 0x80066D14u) / 952u)][0];
    vx = dc_add(vx, dc_product(dc_product(dc_shift(dc_neg(vx), 8u), drag, 12u), timestep, 8u));
    vehicle_velocity[((object - 0x80066D14u) / 952u)][0] = (sint32)(uint32)((uint32)vx);
    vz = vehicle_velocity[((object - 0x80066D14u) / 952u)][2];
    vz = dc_add(vz, dc_product(dc_product(dc_shift(dc_neg(vz), 8u), drag, 12u), timestep, 8u));
    vehicle_velocity[((object - 0x80066D14u) / 952u)][2] = (sint32)(uint32)((uint32)vz);
    steering = dc_shift(vehicle_drive[(object - 0x80066D14u) / 952u].steering_q8, 8u);
    yaw = vehicle_angles[(object - 0x80066D14u) / 952u][1] >> 8;
    yawrate = vehicle_angular_velocity[(object - 0x80066D14u) / 952u][1];
    throttle = vehicle_drive[(object - 0x80066D14u) / 952u].throttle;
    first = vx >> 8;
    second = vz >> 8;
    vehicle_motion[(object - 0x80066D14u) / 952u].speed = (sint16)race_sqrt((uint32)dc_add(dc_mul(first, first), dc_mul(second, second)));
    front = spec->front_arm;
    rear = spec->rear_arm;
    axle_sum = dc_add(front, rear);
    inertia = spec->inertia;
    height = spec->traction;
    drive = (uint32)spec->driven_axles;
    slip_coefficient = spec->slip_scale;
    cy = draft_agent3_missing_800437EC((uint32)yaw);
    sy = draft_agent3_missing_8004388C((uint32)yaw);
    ct = draft_agent3_missing_800437EC((uint32)dc_add(yaw, steering));
    st = draft_agent3_missing_8004388C((uint32)dc_add(yaw, steering));
    cs = draft_agent3_missing_800437EC((uint32)steering);
    ss = draft_agent3_missing_8004388C((uint32)steering);
    lateral = dc_shift(dc_sub(dc_mul(vx, cy), dc_mul(vz, sy)), 12u);
    longitudinal = dc_shift(dc_add(dc_mul(vx, sy), dc_mul(vz, cy)), 12u);
    first = spec->balance;
    second = vehicle_ground[(object - 0x80066D14u) / 952u].axle_travel;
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
    for (i = 0; i < 4u; ++i)
    {
        grip[i] = dc_product(i < 2u ? front_weight : rear_weight, track_surfaces[surface[i + 1u]].grip, 8u);
    }
    if (vehicle_drive[(object - 0x80066D14u) / 952u].handbrake)
    {
        grip[2] = dc_product(grip[2], spec->handbrake_grip, 8u);
        grip[3] = dc_product(grip[3], spec->handbrake_grip, 8u);
    }
    wheel_rear = dc_shift(dc_add(dc_mul(vx, sy), dc_mul(vz, cy)), 12u);
    wheel_front = dc_sub(dc_shift(dc_add(dc_mul(vx, st), dc_mul(vz, ct)), 12u), dc_magic(dc_mul(dc_mul(yawrate, front), ss), 17u));
    if (vehicle_drive[(object - 0x80066D14u) / 952u].wheelspin_mask)
    {
        if (drive == 1u)
        {
            vehicle_motion[(object - 0x80066D14u) / 952u].front_speed = wheel_front;
            first = dc_engine(&vehicle_drive[(object - 0x80066D14u) / 952u], wheel_rear, 1u);
            vehicle_motion[(object - 0x80066D14u) / 952u].rear_speed = first;
        }
        else if (drive == 2u)
        {
            first = dc_engine(&vehicle_drive[(object - 0x80066D14u) / 952u], wheel_front, 1u);
            vehicle_motion[(object - 0x80066D14u) / 952u].front_speed = first;
            vehicle_motion[(object - 0x80066D14u) / 952u].rear_speed = wheel_rear;
        }
        else if (drive == 3u)
        {
            first = dc_engine(&vehicle_drive[(object - 0x80066D14u) / 952u], dc_shift(dc_add(wheel_front, wheel_rear), 1u), 1u);
            vehicle_motion[(object - 0x80066D14u) / 952u].front_speed = first;
            vehicle_motion[(object - 0x80066D14u) / 952u].rear_speed = first;
        }
        if (vehicle_drive[(object - 0x80066D14u) / 952u].braking)
        {
            force[0] = force[1] = dc_brake(dc_product(spec->front_brake, throttle, 8u), wheel_front);
        }
        else if (drive == 1u)
        {
            first = vehicle_engine_torque(&vehicle_drive[(object - 0x80066D14u) / 952u]);
            force[2] = force[3] = dc_shift(first, 1u);
        }
        else if (drive == 2u)
        {
            first = vehicle_engine_torque(&vehicle_drive[(object - 0x80066D14u) / 952u]);
            force[0] = force[1] = dc_shift(first, 1u);
        }
        else if (drive == 3u)
        {
            first = vehicle_engine_torque(&vehicle_drive[(object - 0x80066D14u) / 952u]);
            for (i = 0; i < 4u; ++i)
            {
                force[i] = dc_shift(first, 2u);
            }
        }
    }
    else
    {
        vehicle_motion[(object - 0x80066D14u) / 952u].front_speed = wheel_front;
        vehicle_motion[(object - 0x80066D14u) / 952u].rear_speed = wheel_rear;
        if (vehicle_drive[(object - 0x80066D14u) / 952u].braking || !throttle)
        {
            if (!throttle)
                throttle = -32;
            vehicle_update_rpm((object - 0x80066D14u) / 952u);
            first = dc_product(spec->front_brake, throttle, 8u);
            second = dc_product(spec->rear_brake, throttle, 8u);
            if (vehicle_drive[(object - 0x80066D14u) / 952u].handbrake)
                force[2] = dc_brake(second, dc_shift(wheel_rear, 1u));
            else
            {
                force[0] = force[1] = dc_brake(first, dc_shift(wheel_front, 1u));
                force[2] = force[3] = dc_brake(second, dc_shift(wheel_rear, 1u));
            }
        }
        else
        {
            vehicle_shift_gears((object - 0x80066D14u) / 952u);
            vehicle_update_rpm((object - 0x80066D14u) / 952u);
            limit = (sint32)((uint32)spec->speed_limit << ((vehicle_drive[(object - 0x80066D14u) / 952u].boost_flags & 1u) ? 9u : 8u));
            if (vehicle_motion[(object - 0x80066D14u) / 952u].rear_speed < limit)
            {
                first = vehicle_engine_torque(&vehicle_drive[(object - 0x80066D14u) / 952u]);
                if (drive == 1u)
                    force[2] = force[3] = dc_shift(first, 1u);
                else if (drive == 2u)
                    force[0] = force[1] = dc_shift(first, 1u);
                else if (drive == 3u)
                    for (i = 0; i < 4u; ++i)
                    {
                        force[i] = dc_shift(first, 2u);
                    }
            }
        }
    }
    for (i = 0; i < 4u; ++i)
    {
        force[i] = dc_product(force[i], track_surfaces[surface[i + 1u]].grip, 8u);
    }
    sum_front = dc_add(force[0], force[1]);
    sum_rear = dc_add(force[2], force[3]);
    first = dc_product(dc_product(dc_shift(dc_add(inertia, dc_mul(rear, rear)), 10u), ss, 12u), ss, 12u);
    second = dc_product(dc_product(dc_shift(dc_mul(axle_sum, axle_sum), 10u), cs, 12u), cs, 12u);
    denominator = dc_add(first, second);
    coupling = dc_shift(dc_sub(dc_mul(rear, front), inertia), 10u);
    first = dc_product(dc_product(dc_product(coupling, sum_front, 12u), ss, 12u), ss, 12u);
    second = dc_product(dc_product(dc_shift(inertia, 10u), dc_sub(dc_magic(dc_mul(rear, yawrate), 5u), lateral), 12u), ss, 12u);
    first = dc_add(first, second);
    second = dc_product(dc_product(coupling, dc_add(dc_add(dc_product(sum_front, cs, 12u), sum_rear), longitudinal), 12u), cs, 12u);
    first = dc_mul(dc_add(first, second), ss);
    rotational_inertia = dc_mul(yawrate, dc_magic(inertia, 5u));
    second = dc_product(dc_product(dc_shift(dc_sub(rotational_inertia, dc_mul(front, lateral)), 10u), axle_sum, 12u), cs, 12u);
    second = dc_mul(second, cs);
    front_lateral = dc_div(dc_add(first, second), denominator);
    first = dc_product(dc_shift(dc_neg(dc_add(dc_mul(rear, lateral), rotational_inertia)), 10u), axle_sum, 12u);
    first = dc_mul(first, cs);
    second = dc_product(dc_shift(dc_add(dc_sub(dc_mul(dc_mul(rear, 2), front), inertia), dc_mul(front, front)), 10u), sum_front, 12u);
    second = dc_mul(second, cs);
    third = dc_mul(dc_shift(dc_add(inertia, dc_mul(rear, rear)), 10u), dc_add(longitudinal, sum_rear));
    second = dc_mul(dc_shift(dc_add(second, third), 12u), ss);
    rear_lateral = dc_div(dc_add(first, second), denominator);
    limit = dc_product(height, dc_add(grip[2], grip[3]), 8u);
    vehicle_motion[(object - 0x80066D14u) / 952u].slip = 0;
    if (vehicle_drive[(object - 0x80066D14u) / 952u].wheelspin_mask & 1u)
        dc_slip(object, wheel_rear, vehicle_motion[(object - 0x80066D14u) / 952u].rear_speed, slip_coefficient, front_lateral, &limit, &sum_rear);
    loss_rear = dc_force_limit(limit, &front_lateral, sum_rear);
    vehicle_motion[(object - 0x80066D14u) / 952u].rear_grip_loss = loss_rear;
    limit = dc_product(height, dc_add(grip[0], grip[1]), 8u);
    if (vehicle_drive[(object - 0x80066D14u) / 952u].wheelspin_mask & 2u)
        dc_slip(object, wheel_front, vehicle_motion[(object - 0x80066D14u) / 952u].front_speed, slip_coefficient, rear_lateral, &limit, &sum_front);
    loss_front = dc_force_limit(limit, &rear_lateral, sum_front);
    vehicle_motion[(object - 0x80066D14u) / 952u].front_grip_loss = loss_front;
    first = dc_mul(rear_lateral, dc_product(front, cs, 12u));
    second = dc_mul(front_lateral, rear);
    third = dc_mul(dc_sub(dc_add(force[1], force[3]), dc_add(force[0], force[2])), 500);
    rotational_acceleration = dc_div(dc_add(dc_sub(first, second), third), dc_magic(inertia, 5u));
    if (rotational_acceleration > 1400)
        rotational_acceleration = 1400;
    if (rotational_acceleration < -1400)
        rotational_acceleration = -1400;
    world_x = dc_add(dc_add(dc_product(front_lateral, cy, 12u), dc_product(rear_lateral, ct, 12u)), dc_add(dc_product(sum_rear, sy, 12u), dc_product(sum_front, st, 12u)));
    world_z = dc_add(dc_add(dc_product(dc_neg(front_lateral), sy, 12u), dc_product(dc_neg(rear_lateral), st, 12u)), dc_add(dc_product(sum_rear, cy, 12u), dc_product(sum_front, ct, 12u)));
    timestep = ((sint32)race_clock.step);
    vehicle_angular_velocity[(object - 0x80066D14u) / 952u][1] = (sint32)((uint32)dc_add(vehicle_angular_velocity[(object - 0x80066D14u) / 952u][1], dc_product(rotational_acceleration, timestep, 8u)));
    vehicle_velocity[((object - 0x80066D14u) / 952u)][0] = (sint32)(uint32)((uint32)dc_add(vehicle_velocity[((object - 0x80066D14u) / 952u)][0], dc_product(world_x, timestep, 8u)));
    vehicle_velocity[((object - 0x80066D14u) / 952u)][2] = (sint32)(uint32)((uint32)dc_add(vehicle_velocity[((object - 0x80066D14u) / 952u)][2], dc_product(world_z, timestep, 8u)));
    vehicle_motion[(object - 0x80066D14u) / 952u].front_rotation = (uint16)(vehicle_motion[(object - 0x80066D14u) / 952u].front_rotation + dc_product(vehicle_motion[(object - 0x80066D14u) / 952u].front_speed >> 8, timestep, 8u));
    if (!vehicle_drive[(object - 0x80066D14u) / 952u].handbrake)
        vehicle_motion[(object - 0x80066D14u) / 952u].rear_rotation = (uint16)(vehicle_motion[(object - 0x80066D14u) / 952u].rear_rotation + dc_product(vehicle_motion[(object - 0x80066D14u) / 952u].rear_speed >> 8, timestep, 8u));
    if (!steering)
    {
        first = vehicle_angular_velocity[(object - 0x80066D14u) / 952u][1];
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
        vehicle_angular_velocity[(object - 0x80066D14u) / 952u][1] = (sint32)((uint32)first);
    }
    if (loss_rear > 0)
    {
        first = vehicle_angular_velocity[(object - 0x80066D14u) / 952u][1];
        second = dc_product(dc_product(dc_shift(first, 6u), ((sint32)race_clock.step), 8u), loss_rear, 15u);
        if (second > 512)
            second = 512;
        if (second < -512)
            second = -512;
        vehicle_angular_velocity[(object - 0x80066D14u) / 952u][1] = (sint32)((uint32)dc_sub(first, second));
    }
    gear = vehicle_drive[(object - 0x80066D14u) / 952u].gear;
    if (gear == 2u)
    {
        first = dc_div(dc_rpm_div((sint32)((uint32)dc_sub(vehicle_drive[(object - 0x80066D14u) / 952u].rpm, 400) << 12)), spec->ratio[2]);
        first = dc_sub((sint32)((uint32)first << 8), wheel_rear);
        if (first > 76800 && vehicle_drive[(object - 0x80066D14u) / 952u].throttle >= 128)
            vehicle_drive[(object - 0x80066D14u) / 952u].wheelspin_mask = (uint8)spec->driven_axles;
    }
    if ((uint32)vehicle_velocity[((object - 0x80066D14u) / 952u)][0] + 63u < 127u && (uint32)vehicle_velocity[((object - 0x80066D14u) / 952u)][2] + 63u < 127u && (uint32)vehicle_angular_velocity[(object - 0x80066D14u) / 952u][1] + 31u < 63u)
    {
        vehicle_velocity[((object - 0x80066D14u) / 952u)][0] = (sint32)(uint32)(0u);
        vehicle_velocity[((object - 0x80066D14u) / 952u)][2] = (sint32)(uint32)(0u);
        vehicle_angular_velocity[(object - 0x80066D14u) / 952u][1] = 0;
    }
    fourth = world_z;
    vehicle_update_suspension((object - 0x80066D14u) / 952u, world_x, fourth);
    vehicle_apply_contact_roll((object - 0x80066D14u) / 952u);
}
