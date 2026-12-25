#include "draft_signatures.h"
#include <limits.h>
extern void game_80097080(uint32);
extern void game_80099A78(uint32);
extern sint32 draft_agent3_missing_800437EC(uint32);
extern sint32 draft_agent3_missing_8004388C(uint32);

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
    return (sint32)(0u - (uint32)a);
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
        xport_mips_break(7u);
    if (a == INT_MIN && b == -1)
        xport_mips_break(6u);
    return a / b;
}

static sint32 av_magic(sint32 a, sint32 factor, uint32 n)
{
    return av_sub((sint32)(((int64_t)a * factor) >> 32) >> n, a >> 31);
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
    sint32 delta = (sint32)(((uint32)av_sub(vehicle_orientation[vehicle].euler[axis], previous) + 2048u) & 4095u) - 2048;
    vehicle_angular_velocity[vehicle][axis] = (sint32)((uint32)delta);
    vehicle_angular_velocity[vehicle][axis] = (sint32)((uint32)av_mul(delta, inverse));
    vehicle_angular_velocity[vehicle][axis] = (sint32)((uint32)av_clamp(vehicle_angular_velocity[vehicle][axis], 6000));
}

/* Full sixteen-entry original contact orientation switch */
void game_8009B348(uint32 object)
{
    uint32 timestep = race_clock.step, mask, index, count = 0u;
    sint16 previous_x = vehicle_orientation[(object - 0x80066D14u) / 952u].euler[0], previous_z = vehicle_orientation[(object - 0x80066D14u) / 952u].euler[2];
    sint32 sum = 0, output[3], inverse, height;
    w_u32(object + 824u, (uint32)vehicle_position[((object - 0x80066D14u) / 952u)][1]);
    vehicle_velocity[((object - 0x80066D14u) / 952u)][1] = (sint32)(uint32)((uint32)vehicle_velocity[((object - 0x80066D14u) / 952u)][1] - (uint32)av_shift((sint32)(timestep * 3000u), 8u));
    vehicle_angles[(object - 0x80066D14u) / 952u][0] = (sint32)((uint32)vehicle_angles[(object - 0x80066D14u) / 952u][0] + (uint32)av_prod(vehicle_angular_velocity[(object - 0x80066D14u) / 952u][0], (sint32)timestep, 8u));
    vehicle_angles[(object - 0x80066D14u) / 952u][1] = (sint32)((uint32)vehicle_angles[(object - 0x80066D14u) / 952u][1] + (uint32)av_prod(vehicle_angular_velocity[(object - 0x80066D14u) / 952u][1], (sint32)timestep, 8u));
    vehicle_angles[(object - 0x80066D14u) / 952u][2] = (sint32)((uint32)vehicle_angles[(object - 0x80066D14u) / 952u][2] + (uint32)av_prod(vehicle_angular_velocity[(object - 0x80066D14u) / 952u][2], (sint32)timestep, 8u));
    vehicle_position[((object - 0x80066D14u) / 952u)][1] = (sint32)(uint32)((uint32)vehicle_position[((object - 0x80066D14u) / 952u)][1] + (uint32)av_prod(vehicle_velocity[((object - 0x80066D14u) / 952u)][1], (sint32)timestep, 8u));
    vehicle_position[((object - 0x80066D14u) / 952u)][0] = (sint32)(uint32)((uint32)vehicle_position[((object - 0x80066D14u) / 952u)][0] + (uint32)av_prod(vehicle_velocity[((object - 0x80066D14u) / 952u)][0], (sint32)timestep, 8u));
    vehicle_position[((object - 0x80066D14u) / 952u)][2] = (sint32)(uint32)((uint32)vehicle_position[((object - 0x80066D14u) / 952u)][2] + (uint32)av_prod(vehicle_velocity[((object - 0x80066D14u) / 952u)][2], (sint32)timestep, 8u));
    for (index = 0u; index < 3u; ++index)
    {
        vehicle_orientation[(object - 0x80066D14u) / 952u].euler[index] = (sint16)((uint16)(vehicle_angles[(object - 0x80066D14u) / 952u][index] >> 8));
        vehicle_orientation[(object - 0x80066D14u) / 952u].transform.t[index] = vehicle_position[((object - 0x80066D14u) / 952u)][index] >> 8;
    }
    track_find(&vehicle_track[(((object) - 0x80066D14u) / 952u)], vehicle_position[((object - 0x80066D14u) / 952u)]);
    track_normal(&vehicle_track[(((object) - 0x80066D14u) / 952u)], vehicle_position[((object - 0x80066D14u) / 952u)], vehicle_ground[(object - 0x80066D14u) / 952u].normal);
    game_80097080(object);
    mask = vehicle_ground[(object - 0x80066D14u) / 952u].airborne_mask;
    switch (mask)
    {
        case 0:
        case 1:
        case 2:
        case 4:
        case 6:
        case 8:
        case 9:
            vehicle_align_pitch_roll(vehicle_orientation[(object - 0x80066D14u) / 952u].euler, &vehicle_ground[(object - 0x80066D14u) / 952u]);
            mask = vehicle_ground[(object - 0x80066D14u) / 952u].airborne_mask;
            if (mask == vehicle_ground[(object - 0x80066D14u) / 952u].previous_airborne_mask)
            {
                inverse = av_div(65536, (sint32)timestep);
                av_angular((object - 0x80066D14u) / 952u, 0u, previous_x, inverse);
                av_angular((object - 0x80066D14u) / 952u, 2u, previous_z, inverse);
            }
            vehicle_angles[(object - 0x80066D14u) / 952u][0] = (sint32)((uint32)vehicle_orientation[(object - 0x80066D14u) / 952u].euler[0] << 8);
            vehicle_angles[(object - 0x80066D14u) / 952u][2] = (sint32)((uint32)vehicle_orientation[(object - 0x80066D14u) / 952u].euler[2] << 8);
            break;
        case 3:
        case 12:
            vehicle_align_roll(vehicle_orientation[(object - 0x80066D14u) / 952u].euler, &vehicle_ground[(object - 0x80066D14u) / 952u]);
            mask = vehicle_ground[(object - 0x80066D14u) / 952u].airborne_mask;
            if (mask == vehicle_ground[(object - 0x80066D14u) / 952u].previous_airborne_mask)
                av_angular((object - 0x80066D14u) / 952u, 2u, previous_z, av_div(65536, (sint32)timestep));
            vehicle_angles[(object - 0x80066D14u) / 952u][2] = (sint32)((uint32)vehicle_orientation[(object - 0x80066D14u) / 952u].euler[2] << 8);
            break;
        case 5:
        case 10:
            vehicle_align_pitch(vehicle_orientation[(object - 0x80066D14u) / 952u].euler, &vehicle_ground[(object - 0x80066D14u) / 952u]);
            mask = vehicle_ground[(object - 0x80066D14u) / 952u].airborne_mask;
            if (mask == vehicle_ground[(object - 0x80066D14u) / 952u].previous_airborne_mask)
                av_angular((object - 0x80066D14u) / 952u, 0u, previous_x, av_div(65536, (sint32)timestep));
            vehicle_angles[(object - 0x80066D14u) / 952u][0] = (sint32)((uint32)vehicle_orientation[(object - 0x80066D14u) / 952u].euler[0] << 8);
            break;
        default:
            break;
    }
    sub_8003C960((sint16 *)vehicle_orientation[(object - 0x80066D14u) / 952u].transform.m, vehicle_orientation[(object - 0x80066D14u) / 952u].euler);
    SetRotMatrix(&vehicle_orientation[(object - 0x80066D14u) / 952u].transform);
    for (index = 0u; index < 4u; ++index)
    {
        SVECTOR *vertex = &vehicle_ground[(object - 0x80066D14u) / 952u].wheel_mount[index];
        sint16 *destination = vehicle_ground[(object - 0x80066D14u) / 952u].rotated_mount[index];
        if (mask & (1u << index))
            continue;
        height = wheel_contact_offset;
        vertex->vy = (sint16)(((uint16)wheel_geometry.mount[index].vy) - av_shift(vehicle_ground[(object - 0x80066D14u) / 952u].travel[index], 8u) - (uint32)height);
        xport_gte_write_data(0u, ((uint32)(uint16)vertex->vx | ((uint32)(uint16)vertex->vy << 16)));
        xport_gte_write_data(1u, ((uint32)(uint16)vertex->vz | ((uint32)(uint16)vertex->pad << 16)));
        xport_gte_execute(0x00486012u);
        output[0] = (sint32)xport_gte_read_data(9u);
        output[1] = (sint32)xport_gte_read_data(10u);
        output[2] = (sint32)xport_gte_read_data(11u);
        destination[0] = (sint16)output[0];
        destination[1] = (sint16)output[1];
        destination[2] = (sint16)output[2];
        vertex->vy = (sint16)((uint16)vertex->vy + (uint32)wheel_contact_offset);
        sum = av_add(sum, av_sub(vehicle_ground[(object - 0x80066D14u) / 952u].wheel_point[index][1], (sint32)((uint32)destination[1] << 8)));
        ++count;
    }
    if (count)
    {
        sint32 average = av_div(sum, (sint32)count);
        vehicle_position[((object - 0x80066D14u) / 952u)][1] = (sint32)(uint32)((uint32)average);
        if (r_u8(0x800BE9A0u + mask) && !(vehicle_ground[(object - 0x80066D14u) / 952u].previous_airborne_mask & (mask ^ 15u)))
            vehicle_velocity[((object - 0x80066D14u) / 952u)][1] = (sint32)(uint32)((uint32)av_div((sint32)((uint32)av_sub(av_sub(average, r_s32(object + 824u)), 3000) << 8), ((sint32)race_clock.step)));
    }
    game_80099A78(object);
}

/* Full original planar AI tyre forces and engine update */
void game_8009BA10(uint32 object)
{
    const DRIVE_SPEC *spec = vehicle_drive[(object - 0x80066D14u) / 952u].spec;
    uint32 timestep;
    sint32 vx, vz, yaw, steering, angle, sin_a, cos_a, sin_b, cos_b, sin_s, cos_s;
    sint32 lateral, forward, alternate, left_limit, right_limit, throttle, traction, engine = 0;
    sint32 inertia, first, second, third, denominator, force_left, force_right, loss_left = 0, loss_right = 0;
    sint32 world_x, world_z, torque, base_a, base_b, part_a, part_b, part_c, part_d, value, limit, magnitude;
    vehicle_ground[(object - 0x80066D14u) / 952u].surface_type = (uint8)track_surface_type(&vehicle_track[(object - 0x80066D14u) / 952u]);
    vehicle_velocity[((object - 0x80066D14u) / 952u)][0] = (sint32)(uint32)((uint32)vehicle_velocity[((object - 0x80066D14u) / 952u)][0] - (uint32)av_shift((sint32)((uint32)vehicle_ground[(object - 0x80066D14u) / 952u].normal[0] * 1500u), 12u));
    vehicle_velocity[((object - 0x80066D14u) / 952u)][2] = (sint32)(uint32)((uint32)vehicle_velocity[((object - 0x80066D14u) / 952u)][2] - (uint32)av_shift((sint32)((uint32)vehicle_ground[(object - 0x80066D14u) / 952u].normal[2] * 1500u), 12u));
    throttle = vehicle_drive[(object - 0x80066D14u) / 952u].throttle;
    if (!throttle)
    {
        sint32 drag = av_shift((sint32)(race_clock.step * 6000u), 8u);
        value = vehicle_velocity[((object - 0x80066D14u) / 952u)][0];
        vehicle_velocity[((object - 0x80066D14u) / 952u)][0] = (sint32)(uint32)((uint32)av_add(value, av_prod(av_shift(av_neg(value), 8u), drag, 12u)));
        value = vehicle_velocity[((object - 0x80066D14u) / 952u)][2];
        vehicle_velocity[((object - 0x80066D14u) / 952u)][2] = (sint32)(uint32)((uint32)av_add(value, av_prod(av_shift(av_neg(value), 8u), drag, 12u)));
    }
    angle = vehicle_angles[(object - 0x80066D14u) / 952u][1] >> 8;
    steering = av_shift(vehicle_drive[(object - 0x80066D14u) / 952u].steering_q8, 8u);
    vx = vehicle_velocity[((object - 0x80066D14u) / 952u)][0];
    vz = vehicle_velocity[((object - 0x80066D14u) / 952u)][2];
    yaw = vehicle_angular_velocity[(object - 0x80066D14u) / 952u][1];
    traction = spec->traction;
    vehicle_motion[(object - 0x80066D14u) / 952u].speed = (sint16)race_sqrt((uint32)av_add(av_mul(vx >> 8, vx >> 8), av_mul(vz >> 8, vz >> 8)));
    sin_a = draft_agent3_missing_800437EC((uint32)angle);
    cos_a = draft_agent3_missing_8004388C((uint32)angle);
    angle = av_add(angle, steering);
    sin_b = draft_agent3_missing_800437EC((uint32)angle);
    cos_b = draft_agent3_missing_8004388C((uint32)angle);
    sin_s = draft_agent3_missing_800437EC((uint32)steering);
    cos_s = draft_agent3_missing_8004388C((uint32)steering);
    lateral = av_shift(av_sub(av_mul(vx, sin_a), av_mul(vz, cos_a)), 12u);
    forward = av_shift(av_add(av_mul(vx, cos_a), av_mul(vz, sin_a)), 12u);
    left_limit = av_shift(av_sub(16384, vehicle_ground[(object - 0x80066D14u) / 952u].axle_travel), 7u);
    right_limit = av_shift(av_add(vehicle_ground[(object - 0x80066D14u) / 952u].axle_travel, 16384), 7u);
    alternate = av_sub(av_shift(av_add(av_mul(vx, cos_b), av_mul(vz, sin_b)), 12u), av_magic(av_mul(yaw, av_mul(cos_s, 320)), 0x0C907DA5, 17u));
    vehicle_motion[(object - 0x80066D14u) / 952u].rear_speed = forward;
    vehicle_motion[(object - 0x80066D14u) / 952u].front_speed = alternate;
    if (throttle && forward <= (sint32)((uint32)spec->speed_limit << 8))
    {
        vehicle_shift_gears((object - 0x80066D14u) / 952u);
        vehicle_update_rpm((object - 0x80066D14u) / 952u);
        engine = vehicle_engine_torque(&vehicle_drive[(object - 0x80066D14u) / 952u]);
    }
    inertia = av_add(av_prod(av_shift(av_mul(cos_s, 260), 12u), cos_s, 12u), av_prod(av_shift(av_mul(sin_s, 400), 12u), sin_s, 12u));
    first = av_sub(av_magic(av_mul(yaw, 320), 0x0C907DA5, 5u), lateral);
    second = av_prod(av_shift(av_mul(first, 160), 12u), cos_s, 12u);
    third = av_prod(av_shift(av_neg(av_mul(av_add(engine, forward), 60)), 12u), sin_s, 12u);
    base_a = av_mul(yaw, 251);
    base_b = av_mul(lateral, 320);
    value = av_prod(av_shift(av_mul(av_shift(av_sub(base_a, base_b), 10u), 640), 12u), sin_s, 12u);
    force_left = av_div(av_add(av_mul(av_add(second, third), cos_s), av_mul(value, sin_s)), inertia);
    value = av_mul(av_shift(av_mul(av_shift(av_neg(av_add(base_b, base_a)), 10u), 640), 12u), sin_s);
    force_right = av_div(av_add(value, av_mul(av_shift(av_mul(av_add(engine, forward), 260), 12u), cos_s)), inertia);
    limit = av_prod(traction, right_limit, 8u);
    magnitude = force_left < 0 ? av_neg(force_left) : force_left;
    if (limit < magnitude)
    {
        loss_left = av_sub(magnitude, limit);
        force_left = av_prod(force_left, av_div((sint32)((uint32)limit << 8), magnitude), 8u);
    }
    limit = av_prod(traction, left_limit, 8u);
    magnitude = force_right < 0 ? av_neg(force_right) : force_right;
    if (limit < magnitude)
    {
        loss_right = av_sub(magnitude, limit);
        force_right = av_prod(force_right, av_div((sint32)((uint32)limit << 8), magnitude), 8u);
    }
    vehicle_motion[(object - 0x80066D14u) / 952u].rear_grip_loss = loss_left;
    vehicle_motion[(object - 0x80066D14u) / 952u].front_grip_loss = loss_right;
    part_a = av_prod(force_left, sin_a, 12u);
    part_b = av_prod(av_neg(force_left), cos_a, 12u);
    part_c = av_prod(force_right, sin_b, 12u);
    part_d = av_prod(av_neg(force_right), cos_b, 12u);
    value = av_sub(av_mul(force_right, av_shift(av_mul(sin_s, 320), 12u)), av_mul(force_left, 320));
    torque = av_clamp(av_sub(av_add((sint32)(((int64_t)value * (sint32)0x828CBFBFu) >> 32), value) >> 7, value >> 31), 1400);
    world_x = av_add(av_add(part_a, part_c), av_prod(engine, cos_a, 12u));
    world_z = av_add(av_add(part_b, part_d), av_prod(engine, sin_a, 12u));
    timestep = race_clock.step;
    vehicle_angular_velocity[(object - 0x80066D14u) / 952u][1] = (sint32)((uint32)vehicle_angular_velocity[(object - 0x80066D14u) / 952u][1] + (uint32)av_prod(torque, (sint32)timestep, 8u));
    vehicle_velocity[((object - 0x80066D14u) / 952u)][0] = (sint32)(uint32)((uint32)vehicle_velocity[((object - 0x80066D14u) / 952u)][0] + (uint32)av_prod(world_x, (sint32)timestep, 8u));
    vehicle_velocity[((object - 0x80066D14u) / 952u)][2] = (sint32)(uint32)((uint32)vehicle_velocity[((object - 0x80066D14u) / 952u)][2] + (uint32)av_prod(world_z, (sint32)timestep, 8u));
    vehicle_motion[(object - 0x80066D14u) / 952u].front_rotation = (uint16)(vehicle_motion[(object - 0x80066D14u) / 952u].front_rotation + av_prod(vehicle_motion[(object - 0x80066D14u) / 952u].front_speed >> 8, (sint32)timestep, 8u));
    vehicle_motion[(object - 0x80066D14u) / 952u].rear_rotation = (uint16)(vehicle_motion[(object - 0x80066D14u) / 952u].rear_rotation + av_prod(vehicle_motion[(object - 0x80066D14u) / 952u].rear_speed >> 8, (sint32)timestep, 8u));
    if (loss_left > 0)
    {
        value = vehicle_angular_velocity[(object - 0x80066D14u) / 952u][1];
        denominator = av_prod(av_prod(av_shift(value, 6u), (sint32)timestep, 8u), loss_left, 15u);
        vehicle_angular_velocity[(object - 0x80066D14u) / 952u][1] = (sint32)((uint32)av_sub(value, av_clamp(denominator, 512)));
    }
    vehicle_update_suspension((object - 0x80066D14u) / 952u, world_x, world_z);
}
