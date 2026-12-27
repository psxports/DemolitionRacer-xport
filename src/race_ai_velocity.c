#include "game.h"
#include <limits.h>

static sint32 av_add(sint32 a, sint32 b)
{
    return (sint32)((uint32)a + (uint32)b);
}

static sint32 av_sub(sint32 a, sint32 b)
{
    return (sint32)((uint32)a - (uint32)b);
}

static sint32 av_mul(sint32 a, sint32 b)
{
    return (sint32)((uint32)a * (uint32)b);
}

static sint32 av_neg(sint32 a)
{
    return (sint32)(0u - a);
}

static sint32 av_shift(sint32 a, uint32 n)
{
    return av_add(a, a < 0 ? (sint32)((1u << n) - 1u) : 0) >> n;
}

static sint32 av_prod(sint32 a, sint32 b, uint32 n)
{
    return av_shift(av_mul(a, b), n);
}

static sint32 av_div(sint32 a, sint32 b)
{
    if (!b)
        xport_mips_break(7);
    if (a == INT_MIN && b == -1)
        xport_mips_break(6);
    return a / b;
}

static sint32 av_magic(sint32 a, sint32 factor, uint32 n)
{
    return av_sub((sint32)(((sint64)a * factor) >> 32) >> n, a >> 31);
}

static sint32 av_clamp(sint32 a, sint32 limit)
{
    if (a > limit)
        return limit;
    if (a < -limit)
        return -limit;
    return a;
}

static void av_angular(uint32 vehicle, uint32 axis, sint16 previous, sint32 inverse)
{
    sint32 delta = (sint32)(av_sub(vehicle_orientation[vehicle].euler.component[axis], previous) + 2048u & 4095) - 2048;
    vehicle_angular_velocity[vehicle].component[axis] = ((uint32)delta);
    vehicle_angular_velocity[vehicle].component[axis] = ((uint32)av_mul(delta, inverse));
    vehicle_angular_velocity[vehicle].component[axis] = ((uint32)av_clamp(vehicle_angular_velocity[vehicle].component[axis], 6000));
}

/* Full sixteen-entry original contact orientation switch */
void ai_update_wheel_heights(uint32 vehicle)
{
    FUNCTION_MARKER(0x8009B348, "GAME.BIN");
    uint32 timestep = race_clock.step, mask, index, count = 0;
    sint16 previous_x = vehicle_orientation[vehicle].euler.x, previous_z = vehicle_orientation[vehicle].euler.z;
    sint32 sum = 0, output[3], inverse, height;
    vehicle_ground[vehicle].surface_height = vehicle_position[vehicle].y;
    vehicle_velocity[vehicle].y = (uint32)vehicle_velocity[vehicle].y - (uint32)av_shift((sint32)(timestep * 3000), 8);
    vehicle_angles[vehicle].x = (uint32)vehicle_angles[vehicle].x + (uint32)av_prod(vehicle_angular_velocity[vehicle].x, (sint32)timestep, 8);
    vehicle_angles[vehicle].y = (uint32)vehicle_angles[vehicle].y + (uint32)av_prod(vehicle_angular_velocity[vehicle].y, (sint32)timestep, 8);
    vehicle_angles[vehicle].z = (uint32)vehicle_angles[vehicle].z + (uint32)av_prod(vehicle_angular_velocity[vehicle].z, (sint32)timestep, 8);
    vehicle_position[vehicle].y = (uint32)vehicle_position[vehicle].y + (uint32)av_prod(vehicle_velocity[vehicle].y, (sint32)timestep, 8);
    vehicle_position[vehicle].x = (uint32)vehicle_position[vehicle].x + (uint32)av_prod(vehicle_velocity[vehicle].x, (sint32)timestep, 8);
    vehicle_position[vehicle].z = (uint32)vehicle_position[vehicle].z + (uint32)av_prod(vehicle_velocity[vehicle].z, (sint32)timestep, 8);
    for (index = 0; index < 3; ++index)
    {
        vehicle_orientation[vehicle].euler.component[index] = (sint16)(vehicle_angles[vehicle].component[index] >> 8);
        vehicle_orientation[vehicle].transform.t[index] = vehicle_position[vehicle].component[index] >> 8;
    }
    track_find(&vehicle_track[vehicle], vehicle_position[vehicle].component);
    track_normal(&vehicle_track[vehicle], vehicle_position[vehicle].component, vehicle_ground[vehicle].normal.component);
    vehicle_sample_wheels(vehicle);
    mask = vehicle_ground[vehicle].airborne_mask;
    switch (mask)
    {
        case 0:
        case 1:
        case 2:
        case 4:
        case 6:
        case 8:
        case 9:
            vehicle_align_pitch_roll(vehicle_orientation[vehicle].euler.component, &vehicle_ground[vehicle]);
            mask = vehicle_ground[vehicle].airborne_mask;
            if (mask == vehicle_ground[vehicle].previous_airborne_mask)
            {
                inverse = av_div(65536, (sint32)timestep);
                av_angular(vehicle, 0, previous_x, inverse);
                av_angular(vehicle, 2, previous_z, inverse);
            }
            vehicle_angles[vehicle].x = (uint32)vehicle_orientation[vehicle].euler.x << 8;
            vehicle_angles[vehicle].z = (uint32)vehicle_orientation[vehicle].euler.z << 8;
            break;
        case 3:
        case 12:
            vehicle_align_roll(vehicle_orientation[vehicle].euler.component, &vehicle_ground[vehicle]);
            mask = vehicle_ground[vehicle].airborne_mask;
            if (mask == vehicle_ground[vehicle].previous_airborne_mask)
                av_angular(vehicle, 2, previous_z, av_div(65536, (sint32)timestep));
            vehicle_angles[vehicle].z = (uint32)vehicle_orientation[vehicle].euler.z << 8;
            break;
        case 5:
        case 10:
            vehicle_align_pitch(vehicle_orientation[vehicle].euler.component, &vehicle_ground[vehicle]);
            mask = vehicle_ground[vehicle].airborne_mask;
            if (mask == vehicle_ground[vehicle].previous_airborne_mask)
                av_angular(vehicle, 0, previous_x, av_div(65536, (sint32)timestep));
            vehicle_angles[vehicle].x = (uint32)vehicle_orientation[vehicle].euler.x << 8;
            break;
        default:
            break;
    }
    rotation_matrix_from_angles((sint16 *)vehicle_orientation[vehicle].transform.m, vehicle_orientation[vehicle].euler.component);
    SetRotMatrix(&vehicle_orientation[vehicle].transform);
    for (index = 0; index < 4; ++index)
    {
        SVECTOR *vertex = &vehicle_ground[vehicle].wheel_mount[index];
        sint16 *destination = vehicle_ground[vehicle].rotated_mount[index].component;
        if (mask & 1u << index)
            continue;
        height = wheel_contact_offset;
        vertex->vy = (sint16)(((uint16)wheel_geometry.mount[index].vy) - av_shift(vehicle_ground[vehicle].travel[index], 8) - (uint32)height);
        xport_gte_write_data(0, ((uint16)vertex->vx) | (uint32)(uint16)vertex->vy << 16);
        xport_gte_write_data(1, ((uint16)vertex->vz) | (uint32)(uint16)vertex->pad << 16);
        xport_gte_execute(0x00486012);
        output[0] = xport_gte_read_data(9);
        output[1] = xport_gte_read_data(10);
        output[2] = xport_gte_read_data(11);
        destination[0] = (sint16)output[0];
        destination[1] = (sint16)output[1];
        destination[2] = (sint16)output[2];
        vertex->vy = (sint16)((uint16)vertex->vy + (uint32)wheel_contact_offset);
        sum = av_add(sum, av_sub(vehicle_ground[vehicle].wheel_point[index].y, (sint32)((uint32)destination[1] << 8)));
        ++count;
    }
    if (count)
    {
        sint32 average = av_div(sum, (sint32)count);
        vehicle_position[vehicle].y = ((uint32)average);
        if (vehicle_landing_mask[mask] && !(vehicle_ground[vehicle].previous_airborne_mask & (mask ^ 15)))
            vehicle_velocity[vehicle].y = ((uint32)av_div((sint32)((uint32)av_sub(av_sub(average, vehicle_ground[vehicle].surface_height), 3000) << 8), ((sint32)race_clock.step)));
    }
    vehicle_apply_suspension(vehicle);
}

/* Full original planar AI tyre forces and engine update */
void ai_apply_tire_forces(uint32 vehicle)
{
    FUNCTION_MARKER(0x8009BA10, "GAME.BIN");
    const DRIVE_SPEC *spec = vehicle_drive[vehicle].spec;
    uint32 timestep;
    sint32 vx, vz, yaw, steering, angle, cos_a, sin_a, cos_b, sin_b, cos_s, sin_s;
    sint32 lateral, forward, alternate, left_limit, right_limit, throttle, traction, engine = 0;
    sint32 inertia, first, second, third, denominator, force_left, force_right, loss_left = 0, loss_right = 0;
    sint32 world_x, world_z, torque, base_a, base_b, part_a, part_b, part_c, part_d, value, limit, magnitude;
    vehicle_ground[vehicle].surface_type = (uint8)track_surface_type(&vehicle_track[vehicle]);
    vehicle_velocity[vehicle].x = (uint32)vehicle_velocity[vehicle].x - (uint32)av_shift((sint32)((uint32)vehicle_ground[vehicle].normal.x * 1500), 12);
    vehicle_velocity[vehicle].z = (uint32)vehicle_velocity[vehicle].z - (uint32)av_shift((sint32)((uint32)vehicle_ground[vehicle].normal.z * 1500), 12);
    throttle = vehicle_drive[vehicle].throttle;
    if (!throttle)
    {
        sint32 drag = av_shift((sint32)(race_clock.step * 6000), 8);
        value = vehicle_velocity[vehicle].x;
        vehicle_velocity[vehicle].x = ((uint32)av_add(value, av_prod(av_shift(av_neg(value), 8), drag, 12)));
        value = vehicle_velocity[vehicle].z;
        vehicle_velocity[vehicle].z = ((uint32)av_add(value, av_prod(av_shift(av_neg(value), 8), drag, 12)));
    }
    angle = vehicle_angles[vehicle].y >> 8;
    steering = av_shift(vehicle_drive[vehicle].steering_q8, 8);
    vx = vehicle_velocity[vehicle].x;
    vz = vehicle_velocity[vehicle].z;
    yaw = vehicle_angular_velocity[vehicle].y;
    traction = spec->traction;
    vehicle_motion[vehicle].speed = (sint16)race_sqrt(av_add(av_mul(vx >> 8, vx >> 8), av_mul(vz >> 8, vz >> 8)));
    cos_a = rcos(angle);
    sin_a = rsin(angle);
    angle = av_add(angle, steering);
    cos_b = rcos(angle);
    sin_b = rsin(angle);
    cos_s = rcos(steering);
    sin_s = rsin(steering);
    lateral = av_shift(av_sub(av_mul(vx, cos_a), av_mul(vz, sin_a)), 12);
    forward = av_shift(av_add(av_mul(vx, sin_a), av_mul(vz, cos_a)), 12);
    left_limit = av_shift(av_sub(16384, vehicle_ground[vehicle].axle_travel), 7);
    right_limit = av_shift(av_add(vehicle_ground[vehicle].axle_travel, 16384), 7);
    alternate = av_sub(av_shift(av_add(av_mul(vx, sin_b), av_mul(vz, cos_b)), 12), av_magic(av_mul(yaw, av_mul(sin_s, 320)), 0x0C907DA5, 17));
    vehicle_motion[vehicle].rear_speed = forward;
    vehicle_motion[vehicle].front_speed = alternate;
    if (throttle && forward <= (sint32)((uint32)spec->speed_limit << 8))
    {
        vehicle_shift_gears(vehicle);
        vehicle_update_rpm(vehicle);
        engine = vehicle_engine_torque(&vehicle_drive[vehicle]);
    }
    inertia = av_add(av_prod(av_shift(av_mul(sin_s, 260), 12), sin_s, 12), av_prod(av_shift(av_mul(cos_s, 400), 12), cos_s, 12));
    first = av_sub(av_magic(av_mul(yaw, 320), 0x0C907DA5, 5), lateral);
    second = av_prod(av_shift(av_mul(first, 160), 12), sin_s, 12);
    third = av_prod(av_shift(av_neg(av_mul(av_add(engine, forward), 60)), 12), cos_s, 12);
    base_a = av_mul(yaw, 251);
    base_b = av_mul(lateral, 320);
    value = av_prod(av_shift(av_mul(av_shift(av_sub(base_a, base_b), 10), 640), 12), cos_s, 12);
    force_left = av_div(av_add(av_mul(av_add(second, third), sin_s), av_mul(value, cos_s)), inertia);
    value = av_mul(av_shift(av_mul(av_shift(av_neg(av_add(base_b, base_a)), 10), 640), 12), cos_s);
    force_right = av_div(av_add(value, av_mul(av_shift(av_mul(av_add(engine, forward), 260), 12), sin_s)), inertia);
    limit = av_prod(traction, right_limit, 8);
    magnitude = force_left < 0 ? av_neg(force_left) : force_left;
    if (limit < magnitude)
    {
        loss_left = av_sub(magnitude, limit);
        force_left = av_prod(force_left, av_div((sint32)((uint32)limit << 8), magnitude), 8);
    }
    limit = av_prod(traction, left_limit, 8);
    magnitude = force_right < 0 ? av_neg(force_right) : force_right;
    if (limit < magnitude)
    {
        loss_right = av_sub(magnitude, limit);
        force_right = av_prod(force_right, av_div((sint32)((uint32)limit << 8), magnitude), 8);
    }
    vehicle_motion[vehicle].rear_grip_loss = loss_left;
    vehicle_motion[vehicle].front_grip_loss = loss_right;
    part_a = av_prod(force_left, cos_a, 12);
    part_b = av_prod(av_neg(force_left), sin_a, 12);
    part_c = av_prod(force_right, cos_b, 12);
    part_d = av_prod(av_neg(force_right), sin_b, 12);
    value = av_sub(av_mul(force_right, av_shift(av_mul(cos_s, 320), 12)), av_mul(force_left, 320));
    torque = av_clamp(av_sub(av_add((sint32)(((sint64)value * (sint32)0x828CBFBF) >> 32), value) >> 7, value >> 31), 1400);
    world_x = av_add(av_add(part_a, part_c), av_prod(engine, sin_a, 12));
    world_z = av_add(av_add(part_b, part_d), av_prod(engine, cos_a, 12));
    timestep = race_clock.step;
    vehicle_angular_velocity[vehicle].y = (uint32)vehicle_angular_velocity[vehicle].y + (uint32)av_prod(torque, (sint32)timestep, 8);
    vehicle_velocity[vehicle].x = (uint32)vehicle_velocity[vehicle].x + (uint32)av_prod(world_x, (sint32)timestep, 8);
    vehicle_velocity[vehicle].z = (uint32)vehicle_velocity[vehicle].z + (uint32)av_prod(world_z, (sint32)timestep, 8);
    vehicle_motion[vehicle].front_rotation = (uint16)(vehicle_motion[vehicle].front_rotation + av_prod(vehicle_motion[vehicle].front_speed >> 8, (sint32)timestep, 8));
    vehicle_motion[vehicle].rear_rotation = (uint16)(vehicle_motion[vehicle].rear_rotation + av_prod(vehicle_motion[vehicle].rear_speed >> 8, (sint32)timestep, 8));
    if (loss_left > 0)
    {
        value = vehicle_angular_velocity[vehicle].y;
        denominator = av_prod(av_prod(av_shift(value, 6), (sint32)timestep, 8), loss_left, 15);
        vehicle_angular_velocity[vehicle].y = ((uint32)av_sub(value, av_clamp(denominator, 512)));
    }
    vehicle_update_suspension(vehicle, world_x, world_z);
}
