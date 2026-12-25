#include "draft_signatures.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define R32(a) (*(uint32 *)psx_addr((a), 4u))
#define R16(a) (*(uint16 *)psx_addr((a), 2u))
#define R8(a) (*(uint8 *)psx_addr((a), 1u))

static const char damage_texture_names[4][8] = {"Hicar", "Hicar2", "Hicar3", "Hicar4"};

VEHICLE_DAMAGE_MATERIALS vehicle_damage_materials;
VEHICLE_BOUNDS vehicle_bounds;
SVECTOR vehicle_collision_points[VEHICLE_COLLISION_POINT_COUNT];
static uint32 vehicle_init_damage(const VEHICLE_ASSET *asset);
static void vehicle_load_damage_pages(void);
void game_80097080(uint32 object);
void game_80099A78(uint32 object);
extern sint32 draft_agent3_missing_800437EC(uint32 angle);
extern sint32 draft_agent3_missing_8004388C(uint32 angle);
void sub_80035458(const sint16 *first, const sint16 *second, sint16 *output);

static uint32 motion_pending(uint32 target, uint32 first, uint32 second, uint32 third, uint32 count)
{
    /* TODO: Translate the full GAME or SLUS callee before replacing this boundary */
    draft_agent1_missing_diagnostic("Untranslated GAME motion %08X (%u arguments): %08X %08X %08X\n", target, count, first, second, third);
    abort();
}

static uint32 motion_product8(uint32 left, uint32 right)
{
    uint32 product = left * right;
    if ((sint32)product < 0)
        product += 255u;
    return (uint32)((sint32)product >> 8);
}

static uint32 motion_divide(uint32 numerator, uint32 denominator)
{
    if (denominator == 0u)
        xport_mips_break(7u);
    if (numerator == 0x80000000u && denominator == 0xFFFFFFFFu)
        xport_mips_break(6u);
    return (uint32)((sint32)numerator / (sint32)denominator);
}

static void motion_velocity(sint16 angle, sint16 previous, sint32 *velocity, uint32 scale)
{
    uint32 delta = (uint32)(sint32)angle - (uint32)(sint32)previous;
    delta = ((delta + 2048u) & 4095u) - 2048u;
    *velocity = (sint32)delta;
    *velocity = (sint32)(delta * scale);
    if (*velocity > 6000)
        *velocity = 6000;
    if (*velocity < -6000)
        *velocity = -6000;
}

void game_8009A200(uint32 object)
{
    uint32 time, gravity, kind, scale, index, sum = 0u, contacts = 0u, average;
    sint16 previous_pitch, previous_roll;
    R32(object + 824u) = (uint32)vehicle_position[((object - 0x80066D14u) / 952u)][1];
    time = race_clock.step;
    previous_pitch = vehicle_orientation[(object - 0x80066D14u) / 952u].euler[0];
    previous_roll = vehicle_orientation[(object - 0x80066D14u) / 952u].euler[2];
    gravity = time * 3000u;
    if ((sint32)gravity < 0)
        gravity += 255u;
    vehicle_velocity[((object - 0x80066D14u) / 952u)][1] = (sint32)((uint32)vehicle_velocity[((object - 0x80066D14u) / 952u)][1] - ((uint32)((sint32)gravity >> 8)));
    vehicle_angles[(object - 0x80066D14u) / 952u][0] = (sint32)((uint32)vehicle_angles[(object - 0x80066D14u) / 952u][0] + (motion_product8((uint32)vehicle_angular_velocity[(object - 0x80066D14u) / 952u][0], time)));
    vehicle_angles[(object - 0x80066D14u) / 952u][1] = (sint32)((uint32)vehicle_angles[(object - 0x80066D14u) / 952u][1] + (motion_product8((uint32)vehicle_angular_velocity[(object - 0x80066D14u) / 952u][1], time)));
    vehicle_angles[(object - 0x80066D14u) / 952u][2] = (sint32)((uint32)vehicle_angles[(object - 0x80066D14u) / 952u][2] + (motion_product8((uint32)vehicle_angular_velocity[(object - 0x80066D14u) / 952u][2], time)));
    vehicle_position[((object - 0x80066D14u) / 952u)][1] = (sint32)((uint32)vehicle_position[((object - 0x80066D14u) / 952u)][1] + (motion_product8((uint32)vehicle_velocity[((object - 0x80066D14u) / 952u)][1], time)));
    vehicle_position[((object - 0x80066D14u) / 952u)][0] = (sint32)((uint32)vehicle_position[((object - 0x80066D14u) / 952u)][0] + (motion_product8((uint32)vehicle_velocity[((object - 0x80066D14u) / 952u)][0], time)));
    vehicle_position[((object - 0x80066D14u) / 952u)][2] = (sint32)((uint32)vehicle_position[((object - 0x80066D14u) / 952u)][2] + (motion_product8((uint32)vehicle_velocity[((object - 0x80066D14u) / 952u)][2], time)));
    vehicle_orientation[(object - 0x80066D14u) / 952u].euler[2] = (sint16)((uint16)((sint32)vehicle_angles[(object - 0x80066D14u) / 952u][2] >> 8));
    vehicle_orientation[(object - 0x80066D14u) / 952u].transform.t[0] = vehicle_position[((object - 0x80066D14u) / 952u)][0] >> 8;
    vehicle_orientation[(object - 0x80066D14u) / 952u].transform.t[1] = vehicle_position[((object - 0x80066D14u) / 952u)][1] >> 8;
    vehicle_orientation[(object - 0x80066D14u) / 952u].euler[0] = (sint16)((uint16)((sint32)vehicle_angles[(object - 0x80066D14u) / 952u][0] >> 8));
    vehicle_orientation[(object - 0x80066D14u) / 952u].euler[1] = (sint16)((uint16)((sint32)vehicle_angles[(object - 0x80066D14u) / 952u][1] >> 8));
    vehicle_orientation[(object - 0x80066D14u) / 952u].transform.t[2] = vehicle_position[((object - 0x80066D14u) / 952u)][2] >> 8;
    sub_8003C960((sint16 *)vehicle_orientation[(object - 0x80066D14u) / 952u].transform.m, vehicle_orientation[(object - 0x80066D14u) / 952u].euler);
    track_find(&vehicle_track[(((object) - 0x80066D14u) / 952u)], vehicle_position[((object - 0x80066D14u) / 952u)]);
    track_normal(&vehicle_track[(((object) - 0x80066D14u) / 952u)], vehicle_position[((object - 0x80066D14u) / 952u)], vehicle_ground[(object - 0x80066D14u) / 952u].normal);
    game_80097080(object);
    kind = vehicle_ground[(object - 0x80066D14u) / 952u].airborne_mask;
    switch (kind)
    {
        case 0u:
        case 1u:
        case 2u:
        case 4u:
        case 6u:
        case 8u:
        case 9u:
            vehicle_align_pitch_roll(vehicle_orientation[(object - 0x80066D14u) / 952u].euler, &vehicle_ground[(object - 0x80066D14u) / 952u]);
            if (vehicle_ground[(object - 0x80066D14u) / 952u].airborne_mask == vehicle_ground[(object - 0x80066D14u) / 952u].previous_airborne_mask)
            {
                scale = motion_divide(65536u, race_clock.step);
                motion_velocity(vehicle_orientation[(object - 0x80066D14u) / 952u].euler[0], previous_pitch, &vehicle_angular_velocity[(object - 0x80066D14u) / 952u][0], scale);
                motion_velocity(vehicle_orientation[(object - 0x80066D14u) / 952u].euler[2], previous_roll, &vehicle_angular_velocity[(object - 0x80066D14u) / 952u][2], scale);
            }
            vehicle_angles[(object - 0x80066D14u) / 952u][0] = (sint32)((uint32)(sint32)vehicle_orientation[(object - 0x80066D14u) / 952u].euler[0] << 8);
            vehicle_angles[(object - 0x80066D14u) / 952u][2] = (sint32)((uint32)(sint32)vehicle_orientation[(object - 0x80066D14u) / 952u].euler[2] << 8);
            break;
        case 3u:
        case 12u:
            vehicle_align_roll(vehicle_orientation[(object - 0x80066D14u) / 952u].euler, &vehicle_ground[(object - 0x80066D14u) / 952u]);
            if (vehicle_ground[(object - 0x80066D14u) / 952u].airborne_mask == vehicle_ground[(object - 0x80066D14u) / 952u].previous_airborne_mask)
            {
                scale = motion_divide(65536u, race_clock.step);
                motion_velocity(vehicle_orientation[(object - 0x80066D14u) / 952u].euler[2], previous_roll, &vehicle_angular_velocity[(object - 0x80066D14u) / 952u][2], scale);
            }
            vehicle_angles[(object - 0x80066D14u) / 952u][2] = (sint32)((uint32)(sint32)vehicle_orientation[(object - 0x80066D14u) / 952u].euler[2] << 8);
            break;
        case 5u:
        case 10u:
            vehicle_align_pitch(vehicle_orientation[(object - 0x80066D14u) / 952u].euler, &vehicle_ground[(object - 0x80066D14u) / 952u]);
            if (vehicle_ground[(object - 0x80066D14u) / 952u].airborne_mask == vehicle_ground[(object - 0x80066D14u) / 952u].previous_airborne_mask)
            {
                scale = motion_divide(65536u, race_clock.step);
                motion_velocity(vehicle_orientation[(object - 0x80066D14u) / 952u].euler[0], previous_pitch, &vehicle_angular_velocity[(object - 0x80066D14u) / 952u][0], scale);
            }
            vehicle_angles[(object - 0x80066D14u) / 952u][0] = (sint32)((uint32)(sint32)vehicle_orientation[(object - 0x80066D14u) / 952u].euler[0] << 8);
            break;
        default:
            break;
    }
    sub_8003C960((sint16 *)vehicle_orientation[(object - 0x80066D14u) / 952u].transform.m, vehicle_orientation[(object - 0x80066D14u) / 952u].euler);
    vehicle_quaternion_from_angles(vehicle_orientation[(object - 0x80066D14u) / 952u].euler, vehicle_orientation[(object - 0x80066D14u) / 952u].quaternion);
    SetRotMatrix(&vehicle_orientation[(object - 0x80066D14u) / 952u].transform);
    for (index = 0u; index < 4u; ++index)
    {
        if (((vehicle_ground[(object - 0x80066D14u) / 952u].airborne_mask >> index) & 1u) == 0u)
        {
            uint32 suspension = (uint32)vehicle_ground[(object - 0x80066D14u) / 952u].travel[index];
            SVECTOR *vector = &vehicle_ground[(object - 0x80066D14u) / 952u].wheel_mount[index];
            sint16 *output = vehicle_ground[(object - 0x80066D14u) / 952u].rotated_mount[index];
            uint32 height = ((uint16)wheel_geometry.mount[index].vy);
            if ((sint32)suspension < 0)
                suspension += 255u;
            height -= (uint32)((sint32)suspension >> 8);
            height -= (uint32)wheel_contact_offset;
            vector->vy = (sint16)height;
            xport_gte_write_data(0u, ((uint32)(uint16)vector->vx | ((uint32)(uint16)vector->vy << 16)));
            xport_gte_write_data(1u, ((uint32)(uint16)vector->vz | ((uint32)(uint16)vector->pad << 16)));
            xport_gte_mvmva(0x486012u);
            output[0] = (sint16)xport_gte_read_data(9u);
            output[1] = (sint16)xport_gte_read_data(10u);
            output[2] = (sint16)xport_gte_read_data(11u);
            vector->vy = (sint16)((uint16)vector->vy + (uint32)wheel_contact_offset);
            ++contacts;
            sum += (uint32)vehicle_ground[(object - 0x80066D14u) / 952u].wheel_point[index][1] - ((uint32)(sint32)output[1] << 8);
        }
    }
    if ((sint32)contacts > 0)
    {
        average = motion_divide(sum, contacts);
        kind = vehicle_ground[(object - 0x80066D14u) / 952u].airborne_mask;
        vehicle_position[((object - 0x80066D14u) / 952u)][1] = (sint32)(uint32)(average);
        if (R8(0x800BE990u + kind) != 0u && (vehicle_ground[(object - 0x80066D14u) / 952u].previous_airborne_mask & (kind ^ 15u)) == 0u)
        {
            uint32 numerator = (average - R32(object + 824u) - 3000u) << 8;
            vehicle_velocity[((object - 0x80066D14u) / 952u)][1] = (sint32)(uint32)(motion_divide(numerator, race_clock.step));
        }
    }
    game_80099A78(object);
}

static uint32 motion_shift(uint32 value, uint32 bits)
{
    if ((sint32)value < 0)
        value += (1u << bits) - 1u;
    return (uint32)((sint32)value >> bits);
}

static void motion_transform(const SVECTOR *source, sint32 destination[3], uint32 command, uint32 shift)
{
    uint32 component;
    xport_gte_write_data(0u, (uint32)(uint16)source->vx | ((uint32)(uint16)source->vy << 16));
    xport_gte_write_data(1u, (uint32)(uint16)source->vz | ((uint32)(uint16)source->pad << 16));
    xport_gte_mvmva(command);
    for (component = 0u; component < 3u; ++component)
    {
        destination[component] = (sint32)(xport_gte_read_data(25u + component) << shift);
    }
}

void game_80097080(uint32 object)
{
    VEHICLE_GROUND *samples = &vehicle_ground[(object - 0x80066D14u) / 952u];
    uint32 index, mask = 0u;
    TRACK_LOCATION *contacts = vehicle_contacts[((object - 0x80066D14u) / 952u)];
    uint16 track = (uint16)vehicle_track[(((object) - 0x80066D14u) / 952u)].section;
    uint8 sector = vehicle_track[(((object) - 0x80066D14u) / 952u)].lane;
    uint32 offset = motion_shift((uint32)(sint32)wheel_geometry.radius * 181u, 8u);
    SetTransMatrix(&vehicle_orientation[(object - 0x80066D14u) / 952u].transform);
    SetRotMatrix(&vehicle_orientation[(object - 0x80066D14u) / 952u].transform);
    vehicle_ground[(object - 0x80066D14u) / 952u].previous_airborne_mask = vehicle_ground[(object - 0x80066D14u) / 952u].airborne_mask;
    for (index = 0u; index < 4u; ++index)
    {
        sint32 *position = samples->wheel_point[index];
        SVECTOR *vector = &vehicle_ground[(object - 0x80066D14u) / 952u].wheel_mount[index];
        TRACK_LOCATION *context = contacts + 4u + index;
        uint32 previous[3], component, height, ground, suspension, magnitude;
        memcpy(previous, position, sizeof(previous));
        context->section = (sint16)track;
        context->lane = sector;
        height = ((uint16)wheel_geometry.mount[index].vy);
        height -= motion_shift((uint32)vehicle_ground[(object - 0x80066D14u) / 952u].travel[index], 8u);
        vector->vy = (sint16)(height - offset);
        motion_transform(vector, position, 0x480012u, 0u);
        vector->vy = (sint16)((uint16)vector->vy + offset);
        motion_transform(vector, samples->wheel_center[index], 0x480012u, 0u);
        for (component = 0u; component < 3u; ++component)
        {
            position[component] = (sint32)((uint32)position[component] << 8);
        }
        track_find(context, position);
        ground = track_surface(context, position, samples->wheel_normal[index], 0u);
        suspension = (uint32)position[1] - ground + 3000u;
        samples->clearance[index] = (sint32)suspension;
        for (component = 0u; component < 3u; ++component)
        {
            samples->wheel_motion[index][component] = (sint16)motion_shift((uint32)position[component] - previous[component], 8u);
        }
        magnitude = (sint32)suspension < 0 ? 0u - suspension : suspension;
        if ((sint32)magnitude < 512)
            samples->clearance[index] = 0;
        if (samples->clearance[index] >= 2049)
        {
            mask |= 1u << index;
            samples->clearance[index] = 12000;
        }
        else
            position[1] = (sint32)ground;
    }
    vehicle_ground[(object - 0x80066D14u) / 952u].airborne_mask = (uint8)mask;
    for (index = 0u; index < 4u; ++index)
    {
        TRACK_LOCATION *context = contacts + index;
        sint32 *position = samples->body_point[index];
        context->section = (sint16)track;
        context->lane = sector;
        motion_transform(vehicle_collision_points + index, position, 0x480012u, 8u);
        track_find(context, position);
        track_height(context, position, &position[1]);
    }
}

void vehicle_quaternion_from_angles(const sint16 *angles, sint16 *output)
{
    FUNCTION_MARKER(0x8009D5F0u, "GAME.BIN");
    sint32 x = angles[0] >> 1;
    sint32 y = angles[1] >> 1;
    sint32 z = angles[2] >> 1;
    uint32 cx = (uint32)draft_agent3_missing_800437EC((uint32)x), sx = 0u - (uint32)draft_agent3_missing_8004388C((uint32)x);
    uint32 cy = (uint32)draft_agent3_missing_800437EC((uint32)y), sy = 0u - (uint32)draft_agent3_missing_8004388C((uint32)y);
    uint32 cz = (uint32)draft_agent3_missing_800437EC((uint32)z), sz = 0u - (uint32)draft_agent3_missing_8004388C((uint32)z);
    sint16 quaternion[4];
    quaternion[3] = (sint16)((sint32)(cx * cz) >> 12);
    quaternion[0] = (sint16)((sint32)(sx * cz) >> 12);
    quaternion[1] = (sint16)((sint32)(sx * sz) >> 12);
    quaternion[2] = (sint16)((sint32)(cx * sz) >> 12);
    output[3] = (sint16)cy;
    output[0] = 0;
    output[1] = (sint16)sy;
    output[2] = 0;
    sub_80035458(output, quaternion, output);
    output[3] = (sint16)(0u - (uint32)(uint16)output[3]);
}

static uint32 quaternion_subtract(uint32 first, uint32 second)
{
    sint64 result = (sint64)(sint32)first - (sint64)(sint32)second;
    if (result < (-2147483647LL - 1LL) || result > 2147483647LL)
    {
        draft_agent1_missing_diagnostic("Original quaternion signed SUB overflow\n");
        abort();
    }
    return (uint32)result;
}

void sub_80035458(const sint16 *first, const sint16 *second, sint16 *output)
{
    sint16 aw = first[3], bw = second[3];
    sint16 bx = second[0], by = second[1], bz = second[2];
    sint16 ax = first[0], ay = first[1], az = first[2];
    uint32 scalar = (uint32)((sint32)aw * bw);
    uint32 vector[3];
    SVECTOR gpl_input = {0};
    VECTOR gpl_output;
    xport_gte_write_data(9u, (uint32)(sint32)ax);
    xport_gte_write_data(10u, (uint32)(sint32)ay);
    xport_gte_write_data(11u, (uint32)(sint32)az);
    xport_gte_write_control(0u, (uint32)(sint32)bx);
    xport_gte_write_control(2u, (uint32)(sint32)by);
    xport_gte_write_control(4u, (uint32)(sint32)bz);
    xport_gte_execute(0x178000Cu);
    xport_gte_write_data(8u, (uint32)(sint32)bw);
    xport_gte_write_data(9u, (uint32)(sint32)ax);
    xport_gte_write_data(10u, (uint32)(sint32)ay);
    xport_gte_write_data(11u, (uint32)(sint32)az);
    scalar = quaternion_subtract(scalar, (uint32)((sint32)ax * bx));
    gpl_input.vx = ax;
    gpl_input.vy = ay;
    gpl_input.vz = az;
    gte_gpl12(&gpl_input, bw, &gpl_output);
    xport_gte_write_data(8u, (uint32)(sint32)aw);
    xport_gte_write_data(9u, (uint32)(sint32)bx);
    xport_gte_write_data(10u, (uint32)(sint32)by);
    xport_gte_write_data(11u, (uint32)(sint32)bz);
    scalar = quaternion_subtract(scalar, (uint32)((sint32)ay * by));
    gpl_input.vx = bx;
    gpl_input.vy = by;
    gpl_input.vz = bz;
    gte_gpl12(&gpl_input, aw, &gpl_output);
    vector[0] = xport_gte_read_data(25u);
    vector[1] = xport_gte_read_data(26u);
    vector[2] = xport_gte_read_data(27u);
    scalar = quaternion_subtract(scalar, (uint32)((sint32)az * bz));
    output[0] = (sint16)vector[0];
    output[1] = (sint16)vector[1];
    output[2] = (sint16)vector[2];
    output[3] = (sint16)((sint32)scalar >> 12);
}

void game_80099A78(uint32 object)
{
    uint32 kind = vehicle_ground[(object - 0x80066D14u) / 952u].airborne_mask, previous = vehicle_ground[(object - 0x80066D14u) / 952u].previous_airborne_mask;
    uint32 index, torque_x = 0u, torque_z = 0u, impact_x = 0u, impact_z = 0u;
    uint32 impulse = 0u, count = 0u, impacts = 0u, time, scale, component;
    MATRIX transpose;
    if (kind == 15u)
        return;
    TransposeMatrix(&vehicle_orientation[(object - 0x80066D14u) / 952u].transform, &transpose);
    SetRotMatrix(&transpose);
    for (index = 0u; index < 4u; ++index)
    {
        if (((kind >> index) & 1u) == 0u)
        {
            const sint16 *contact = vehicle_ground[(object - 0x80066D14u) / 952u].wheel_normal[index];
            SVECTOR *vector = &vehicle_ground[(object - 0x80066D14u) / 952u].wheel_mount[index];
            const sint16 *movement = vehicle_ground[(object - 0x80066D14u) / 952u].wheel_motion[index];
            uint32 x = (uint32)(sint32)vector->vx;
            uint32 z = (uint32)(sint32)vector->vz;
            uint32 transformed[3], force, dot, rate;
            xport_gte_write_data(0u, ((uint32)(uint16)contact[0] | ((uint32)(uint16)contact[1] << 16)));
            xport_gte_write_data(1u, ((uint32)(uint16)contact[2] | ((uint32)(uint16)contact[3] << 16)));
            xport_gte_mvmva(0x486012u);
            for (component = 0u; component < 3u; ++component)
                transformed[component] = (uint32)(sint32)(sint16)xport_gte_read_data(9u + component);
            force = motion_shift(transformed[1] * 3000u, 12u);
            torque_x += force * z;
            torque_z -= force * x;
            ++count;
            if (((previous >> index) & 1u) != 0u)
            {
                dot = (uint32)(sint32)movement[0] * (uint32)(sint32)contact[0];
                dot += (uint32)(sint32)movement[1] * (uint32)(sint32)contact[1];
                dot += (uint32)(sint32)movement[2] * (uint32)(sint32)contact[2];
                if ((sint32)dot < 0)
                    dot += 4095u;
                rate = (uint32)((sint32)dot >> 12);
                ++impacts;
                impulse += (uint32)((sint32)(rate + (dot >> 31)) >> 1);
                impact_x -= (rate * z) << 8;
                impact_z += (rate * x) << 8;
            }
        }
    }
    torque_x = motion_divide(torque_x, count);
    torque_z = motion_divide(torque_z, count);
    if ((sint32)impacts > 0)
    {
        impact_x = motion_divide(impact_x, impacts);
        impulse = motion_divide(impulse, impacts);
        impact_z = motion_divide(impact_z, impacts);
    }
    time = race_clock.step;
    scale = motion_divide(307200u, time);
    impact_x = motion_divide(torque_x + impact_x, scale);
    scale = motion_divide(140800u, time);
    impact_z = motion_divide(torque_z + impact_z, scale);
    vehicle_angular_velocity[(object - 0x80066D14u) / 952u][0] = (sint32)((uint32)vehicle_angular_velocity[(object - 0x80066D14u) / 952u][0] + (impact_x));
    vehicle_velocity[((object - 0x80066D14u) / 952u)][1] = (sint32)((uint32)vehicle_velocity[((object - 0x80066D14u) / 952u)][1] + (impulse + 3000u));
    vehicle_angular_velocity[(object - 0x80066D14u) / 952u][2] = (sint32)((uint32)vehicle_angular_velocity[(object - 0x80066D14u) / 952u][2] + (impact_z));
    if ((sint32)impacts > 0 && previous < 16u)
    {
        switch (previous)
        {
            case 0u:
            case 1u:
            case 2u:
            case 4u:
            case 6u:
            case 8u:
            case 9u:
                if ((sint32)vehicle_angular_velocity[(object - 0x80066D14u) / 952u][0] > 4000)
                    vehicle_angular_velocity[(object - 0x80066D14u) / 952u][0] = (sint32)(4000u);
                if ((sint32)vehicle_angular_velocity[(object - 0x80066D14u) / 952u][0] < -4000)
                    vehicle_angular_velocity[(object - 0x80066D14u) / 952u][0] = (sint32)((uint32)-4000);
                if ((sint32)vehicle_angular_velocity[(object - 0x80066D14u) / 952u][2] > 4000)
                    vehicle_angular_velocity[(object - 0x80066D14u) / 952u][2] = (sint32)(4000u);
                if ((sint32)vehicle_angular_velocity[(object - 0x80066D14u) / 952u][2] < -4000)
                    vehicle_angular_velocity[(object - 0x80066D14u) / 952u][2] = (sint32)((uint32)-4000);
                break;
            case 3u:
            case 12u:
                if ((sint32)vehicle_angular_velocity[(object - 0x80066D14u) / 952u][0] > 4000)
                    vehicle_angular_velocity[(object - 0x80066D14u) / 952u][0] = (sint32)(4000u);
                if ((sint32)vehicle_angular_velocity[(object - 0x80066D14u) / 952u][0] < -4000)
                    vehicle_angular_velocity[(object - 0x80066D14u) / 952u][0] = (sint32)((uint32)-4000);
                break;
            case 5u:
            case 10u:
                if ((sint32)vehicle_angular_velocity[(object - 0x80066D14u) / 952u][2] > 4000)
                    vehicle_angular_velocity[(object - 0x80066D14u) / 952u][2] = (sint32)(4000u);
                if ((sint32)vehicle_angular_velocity[(object - 0x80066D14u) / 952u][2] < -4000)
                    vehicle_angular_velocity[(object - 0x80066D14u) / 952u][2] = (sint32)((uint32)-4000);
                break;
            default:
                break;
        }
    }
}

DRIVE_SPEC local_drive_spec, opponent_drive_spec;

static void read_drive_spec(DRIVE_SPEC *spec, const uint8 *data)
{
    uint32 i;
    for (i = 0u; i < 16u; ++i)
    {
        spec->torque[i] = (sint16)xport_load_le16(data + i * 2u);
    }
    for (i = 0u; i < 8u; ++i)
    {
        spec->ratio[i] = (sint16)xport_load_le16(data + 46u + i * 2u);
        spec->upshift[i] = (sint16)xport_load_le16(data + 62u + i * 2u);
        spec->downshift[i] = (sint16)xport_load_le16(data + 78u + i * 2u);
    }
    spec->inertia = (sint32)xport_load_le32(data + 32u);
    spec->balance = (sint32)xport_load_le32(data + 36u);
    spec->front_arm = (sint16)xport_load_le16(data + 40u);
    spec->rear_arm = (sint16)xport_load_le16(data + 42u);
    spec->traction = (sint16)xport_load_le16(data + 44u);
    spec->stiffness = (sint16)xport_load_le16(data + 94u);
    spec->damping = (sint16)xport_load_le16(data + 96u);
    spec->force_coupling = (sint16)xport_load_le16(data + 98u);
    spec->travel_limit = (sint16)xport_load_le16(data + 100u);
    spec->clearance_gain = (sint16)xport_load_le16(data + 102u);
    spec->torque_scale = (sint16)xport_load_le16(data + 104u);
    spec->drive_drag = (sint16)xport_load_le16(data + 106u);
    spec->coast_drag = (sint16)xport_load_le16(data + 108u);
    spec->front_brake = (sint16)xport_load_le16(data + 110u);
    spec->rear_brake = (sint16)xport_load_le16(data + 112u);
    spec->max_rpm = (sint16)xport_load_le16(data + 114u);
    spec->speed_limit = (sint16)xport_load_le16(data + 116u);
    spec->driven_axles = (sint16)xport_load_le16(data + 118u);
    spec->yaw_damping = (sint16)xport_load_le16(data + 120u);
    spec->handbrake_grip = (sint16)xport_load_le16(data + 122u);
    spec->slip_scale = (sint16)xport_load_le16(data + 124u);
    spec->steering_response = (sint16)xport_load_le16(data + 126u);
    spec->turn_limit = (sint16)xport_load_le16(data + 128u);
}

void vehicle_read_directory(VEHICLE_ASSET *asset, uint8 *data, uint32 bytes, int race)
{
    uint32 count, header, metadata, end, i;
    uint32 models = race ? 5u : 1u;
    if (bytes < 4u)
        abort();
    count = xport_load_le32(data);
    if (count < (race ? 41u : 14u) || count > (bytes - 4u) / 4u)
        abort();
    header = (count + 1u) * 4u;
    metadata = xport_load_le32(data + 56u);
    end = bytes;
    for (i = 1u; i <= count; ++i)
    {
        uint32 offset = xport_load_le32(data + i * 4u);
        if (offset > metadata && offset < end)
            end = offset;
    }
    if (metadata < header || metadata > end || end - metadata < (race ? 488u : 222u))
    {
        xport_message_error("Demolition Racer: vehicle data", "Invalid vehicle metadata span");
        abort();
    }
    memset(asset, 0, sizeof(*asset));
    asset->metadata = data + metadata;
    asset->metadata_bytes = end - metadata;
    for (i = 0u; i < models; ++i)
    {
        uint32 start = xport_load_le32(data + 4u + i * 4u);
        uint32 limit = xport_load_le32(data + 8u + i * 4u);
        if (start < header || limit < start || limit > bytes)
            abort();
        asset->models[i].data = data + start;
        asset->models[i].bytes = limit - start;
        asset->textures[i] = texture_tim_entry(data, bytes, 6u + i);
    }
    asset->hub = texture_tim_entry(data, bytes, 12u);
    if (race)
    {
        for (i = 0u; i < 27u; ++i)
        {
            uint32 offset = xport_load_le32(data + 60u + i * 4u);
            if (offset < header || offset > bytes)
                abort();
            asset->deformation[i] = data + offset;
        }
    }
}

static MODEL_MESH vehicle_copy_model(MODEL_MESH source)
{
    MODEL_MESH copy;
    uint32 allocation = resource_heap_alloc_guest(source.bytes);
    if (!allocation)
        abort();
    copy.data = psx_addr(allocation, source.bytes);
    copy.bytes = source.bytes;
    memcpy(copy.data, source.data, source.bytes);
    return copy;
}

uint32 vehicle_load_models(void)
{
    FUNCTION_MARKER(0x80019F70u, "SLUS_009.69");
    static const char *const paths[UNLOCK_VEHICLE_COUNT] = {
        "CARS\\DDCAR1.RNC",
        "CARS\\DDCAR2.RNC",
        "CARS\\DDCAR3.RNC",
        "CARS\\DDCAR4.RNC",
        "CARS\\DDCAR5.RNC",
        "CARS\\DDCAR6.RNC",
        "CARS\\DDCAR7.RNC",
        "CARS\\DDCAR8.RNC"
    };
    static uint8 packed_vehicle[0x20000];
    RNC_RECORD record;
    uint32 result;
    VEHICLE_ASSET asset;
    uint8 *data;
    uint32 index, slot, bytes;
    MODEL_MESH local[2], simple[16];
    uint32 decoded_bytes;
    const TEXTURE_RECORD *palette, *chassis, *slot_tex;
    TEXTURE_RECORD *textures[5];
    uint32 player_count, pool_count, human_count, ai_count, human_index, ai_index, extra_offset;
    sint32 x, y, palette_x, palette_y;
    int extra_a, extra_b;
    const char *path;
    if (resource_heap.search >= RESOURCE_UNIT_LIMIT)
        abort();
    if (race_config.primary_vehicle >= UNLOCK_VEHICLE_COUNT)
        abort();
    path = paths[race_config.primary_vehicle];
    data_file_aligned_size(path, 1u);
    draft_agent1_missing_diagnostic("LOADING %s\n", path);
    bytes = data_file_read(path, packed_vehicle, sizeof(packed_vehicle));
    record = rnc_record(packed_vehicle, bytes);
    decoded_bytes = record.decoded_bytes;
    if (decoded_bytes < 60u || decoded_bytes > 0x40000u ||
        decoded_bytes > (resource_heap.blocks[resource_heap.search].units - 1u) * 16u)
    {
        xport_message_error("Demolition Racer: vehicle data", "Invalid decoded vehicle data size");
        abort();
    }
    data = malloc(decoded_bytes);
    if (!data)
        abort();
    rnc_unpack(&record, data, decoded_bytes);
    vehicle_read_directory(&asset, data, decoded_bytes, 1);
    palette = texture_lookup("carclut");
    textures[0] = texture_lookup(damage_texture_names[0]);
    palette_x = (sint16)palette->x;
    x = (sint16)textures[0]->x;
    y = (sint16)textures[0]->y;
    textures[0]->clut_x = (uint16)palette_x;
    palette_y = (sint16)palette->y;
    textures[0]->clut_y = (uint16)palette_y;
    textures[0]->clut = GetClut(palette_x, palette_y);
    texture_upload_tim(asset.textures[0], (uint32)x, (uint32)y, (uint32)palette_x, (uint32)palette_y, 1u);
    textures[1] = texture_lookup(damage_texture_names[1]);
    texture_upload_tim(asset.textures[1], (uint32)(sint32)(sint16)textures[1]->x, (uint32)(sint32)(sint16)textures[1]->y, 0u, 0u, 0u);
    textures[2] = texture_lookup(damage_texture_names[2]);
    texture_upload_tim(asset.textures[2], (uint32)(sint32)(sint16)textures[2]->x, (uint32)(sint32)(sint16)textures[2]->y, 0u, 0u, 0u);
    textures[3] = texture_lookup(damage_texture_names[3]);
    texture_upload_tim(asset.textures[3], (uint32)(sint32)(sint16)textures[3]->x, (uint32)(sint32)(sint16)textures[3]->y, 0u, 0u, 0u);
    textures[4] = texture_lookup("Locar");
    palette_x = (sint16)palette->x;
    x = (sint16)textures[4]->x;
    y = (sint16)textures[4]->y;
    textures[4]->clut_x = (uint16)palette_x;
    palette_y = (sint16)palette->y;
    textures[4]->clut_y = (uint16)palette_y;
    textures[4]->clut = GetClut(palette_x, palette_y);
    texture_upload_tim(asset.textures[4], (uint32)x, (uint32)y, 0u, 0u, 0u);
    slot_tex = texture_lookup("stanhub");
    texture_upload_tim(asset.hub, (uint32)(sint32)(sint16)slot_tex->x, (uint32)(sint32)(sint16)slot_tex->y, (uint32)(sint32)(sint16)slot_tex->clut_x, (uint32)(sint32)(sint16)slot_tex->clut_y, 1u);
    DrawSync(0);
    for (index = 0u; index < 5u; ++index)
    {
        textures[index]->w = 128u;
        textures[index]->h = 0u;
    }
    chassis = texture_lookup("Chassis");
    vehicle_read_geometry(asset.metadata, asset.metadata_bytes);
    read_drive_spec(&local_drive_spec, asset.metadata + 224u);
    read_drive_spec(&opponent_drive_spec, asset.metadata + 356u);
    if (race_config.track_kind == 1u)
        slot = 568u;
    else if (race_config.last_local_player == 0u || race_config.split_vertical != 0u)
        slot = 488u;
    else
        slot = 648u;
    if (slot > asset.metadata_bytes || 80u > asset.metadata_bytes - slot)
    {
        xport_message_error("Demolition Racer: vehicle data", "Vehicle camera presets are truncated");
        abort();
    }
    if (sizeof(CAMERA_PRESET) != 16u)
        abort();
    memcpy(camera_presets, asset.metadata + slot, 80u);
    extra_b = (sint16)((uint16)car_part_specs[1].depth) > 0;
    extra_a = (sint16)((uint16)car_part_specs[0].depth) > 0;
    vehicle_prepare_model(asset.models[0], chassis, textures[0]);
    vehicle_prepare_model(asset.models[1], chassis, textures[0]);
    vehicle_prepare_model(asset.models[2], chassis, textures[4]);
    if (extra_a)
    {
        vehicle_prepare_model(asset.models[3], chassis, textures[1]);
    }
    if (extra_b)
    {
        vehicle_prepare_model(asset.models[4], chassis, textures[1]);
    }
    player_count = race_config.vehicle_count;
    human_count = 0u;
    ai_count = 0u;
    for (index = 0u; (sint32)index < (sint32)player_count; ++index)
    {
        uint32 kind = race_flow.control_kind[index];
        if (kind < 2u)
            ++human_count;
        else if (kind == 2u)
            ++ai_count;
    }
    pool_count = race_config.vehicle_count - human_count;
    if ((sint32)pool_count >= 6)
        pool_count = 5u;
    else if ((sint32)pool_count <= 0)
        pool_count = 1u;
    if (human_count > 2u || ai_count > 16u || player_count > 16u)
        abort();
    vehicle_detail_pool.count = pool_count;
    memset(vehicle_detail_pool.panels, 0, sizeof(vehicle_detail_pool.panels));
    for (index = 0u; index < human_count; ++index)
    {
        local[index] = vehicle_copy_model(asset.models[0]);
    }
    for (index = 0u; index < pool_count; ++index)
    {
        vehicle_detail_pool.detailed[index] = vehicle_copy_model(asset.models[1]);
        vehicle_detail_pool.occupant[index] = 255u;
    }
    for (index = 0u; index < ai_count; ++index)
    {
        simple[index] = vehicle_copy_model(asset.models[2]);
    }
    for (index = 0u; index < pool_count + human_count; ++index)
    {
        if (extra_a)
            vehicle_detail_pool.panels[0][index] = vehicle_copy_model(asset.models[3]);
        if (extra_b)
            vehicle_detail_pool.panels[1][index] = vehicle_copy_model(asset.models[4]);
    }
    ai_index = 0u;
    human_index = 0u;
    extra_offset = pool_count;
    for (index = 0u; index < player_count; ++index)
    {
        VEHICLE_MODELS *models = &vehicle_models[index];
        uint32 kind;
        vehicle_update_bounds(asset.models[0]);
        kind = race_flow.control_kind[index];
        if (kind < 2u)
        {
            models->base = local[human_index++];
            models->current = models->base;
            models->panel[0] = vehicle_detail_pool.panels[0][extra_offset];
            models->panel[1] = vehicle_detail_pool.panels[1][extra_offset];
            if (extra_b)
                ++extra_offset;
        }
        else if (kind == 2u)
        {
            models->base = simple[ai_index++];
            models->current = models->base;
        }
    }
    result = vehicle_init_damage(&asset);
    free(data);
    return result;
}

uint32 vehicle_update_bounds(MODEL_MESH model)
{
    FUNCTION_MARKER(0x800172A4u, "SLUS_009.69");
    sint32 maximum_x = 0, maximum_y = 0, maximum_z = 0;
    const MODEL_HEADER *header = (const MODEL_HEADER *)model.data;
    const SVECTOR *vertices = (const SVECTOR *)(model.data + header->vertices_offset);
    sint32 count = (sint16)header->vertex_count, index, value, difference, vertical;
    uint32 width, depth, radius;
    for (index = 0; index < count; ++index)
    {
        value = vertices[index].vx;
        if (maximum_x < value)
            maximum_x = value;
        if (maximum_x < -value)
            maximum_x = -value;
        value = vertices[index].vy;
        if (maximum_y < value)
            maximum_y = value;
        if (maximum_y < -value)
            maximum_y = -value;
        value = vertices[index].vz;
        if (maximum_z < value)
            maximum_z = value;
        if (maximum_z < -value)
            maximum_z = -value;
    }
    difference = wheel_geometry.half_width - wheel_geometry.mount[0].vx;
    if (maximum_x < difference)
        maximum_x = difference;
    width = (uint32)maximum_x + 20u;
    depth = (uint32)maximum_z - 20u;
    vehicle_collision_points[4].vx = (sint16)((uint16)(0u - width));
    vehicle_collision_points[4].vy = (sint16)((uint16)maximum_y);
    vehicle_collision_points[4].vz = (sint16)((uint16)depth);
    vehicle_collision_points[5].vx = (sint16)((uint16)width);
    vehicle_collision_points[5].vy = (sint16)((uint16)maximum_y);
    vehicle_collision_points[5].vz = (sint16)((uint16)depth);
    vehicle_collision_points[6].vx = (sint16)((uint16)(0u - width));
    vehicle_collision_points[6].vy = (sint16)((uint16)maximum_y);
    vehicle_collision_points[6].vz = (sint16)((uint16)(0u - depth));
    vehicle_collision_points[7].vx = (sint16)((uint16)width);
    vehicle_collision_points[7].vy = (sint16)((uint16)maximum_y);
    vehicle_collision_points[7].vz = (sint16)((uint16)(0u - depth));
    vertical = wheel_geometry.radius * 181 / 256;
    vertical -= wheel_geometry.mount[0].vy;
    vehicle_collision_points[0].vx = (sint16)((uint16)(0u - width));
    vehicle_collision_points[0].vz = (sint16)((uint16)depth);
    vehicle_collision_points[1].vx = (sint16)((uint16)width);
    vehicle_collision_points[1].vz = (sint16)((uint16)depth);
    vehicle_collision_points[2].vx = (sint16)((uint16)(0u - width));
    vehicle_collision_points[2].vz = (sint16)((uint16)(0u - depth));
    vehicle_collision_points[3].vx = (sint16)((uint16)width);
    vehicle_collision_points[3].vz = (sint16)((uint16)(0u - depth));
    vehicle_collision_points[0].vy = (sint16)((uint16)(0u - (uint32)vertical));
    vehicle_collision_points[1].vy = (sint16)((uint16)(0u - (uint32)vertical));
    vehicle_collision_points[2].vy = (sint16)((uint16)(0u - (uint32)vertical));
    vehicle_collision_points[3].vy = (sint16)((uint16)(0u - (uint32)vertical));
    vehicle_bounds.lower_height = (sint16)(uint16)vertical;
    radius = sub_8003B674(width * width + (uint32)vertical * (uint32)vertical + depth * depth);
    vehicle_bounds.radius = (sint16)(uint16)radius;
    return radius;
}

static uint32 vehicle_init_damage(const VEHICLE_ASSET *asset)
{
    FUNCTION_MARKER(0x8002F934u, "SLUS_009.69");
    uint32 index;
    const uint32 gp = 0x80064A10u;
    R8(gp + 2521u) = 0u;
    R8(gp + 2520u) = 0u;
    R8(gp + 2525u) = 0u;
    R8(gp + 2524u) = 0u;
    R8(gp + 2529u) = 0u;
    R8(gp + 2528u) = 0u;
    R8(gp + 2533u) = 0u;
    R8(gp + 2532u) = 0u;
    vehicle_destruction.count = 0u;
    vehicle_destruction.sound_player = -1;
    debris_serial = 0u;
    vehicle_load_damage_pages();
    {
        uint32 count = race_config.vehicle_count, pool = vehicle_detail_pool.count;
        for (index = 0u; (sint32)index < (sint32)count; ++index)
        {
            vehicle_damage[index].displayed = 0;
            if ((sint32)index < (sint32)pool)
                vehicle_detail_pool.previous[index] = NULL;
        }
    }
    vehicle_build_deformation(asset, 0u, vehicle_models[0].current);
    vehicle_build_deformation(asset, 1u, vehicle_detail_pool.detailed[0]);
    return vehicle_reset_damage(65535u);
}

static void vehicle_load_damage_pages(void)
{
    FUNCTION_MARKER(0x8002FCE0u, "SLUS_009.69");
    uint32 index;
    const TEXTURE_RECORD *texture;
    /* These immutable strings equal the original formatter results Hicar through Hicar4 */
    for (index = 0u; index < 4u; ++index)
    {
        texture = texture_lookup(damage_texture_names[index]);
        vehicle_damage_materials.page[index] = texture->tpage;
    }
    texture = texture_lookup("Locar");
    vehicle_damage_materials.page[DAMAGE_LOW_DETAIL_PAGE] = texture->tpage;
    texture = texture_lookup("Chassis");
    vehicle_damage_materials.chassis = texture->tpage;
}

uint32 vehicle_reset_damage(uint32 mask)
{
    FUNCTION_MARKER(0x8002FDA4u, "SLUS_009.69");
    uint32 index;
    for (index = 0u; (sint32)index < (sint32)race_config.vehicle_count; ++index)
    {
        if (((1u << (index & 31u)) & mask) != 0u)
        {
            uint32 value, offset;
            vehicle_damage[index].flags = 0u;
            vehicle_damage[index].light_mask = 255u;
            vehicle_damage[index].total = 0;
            if ((sint32)race_config.last_local_player < (sint32)index)
            {
                value = level_info.health[race_config.primary_vehicle].opponent * race_roster[index].health_scale;
                if ((sint32)value < 0)
                    value += 127u;
                value >>= 7;
            }
            else
                value = level_info.health[race_config.primary_vehicle].local;
            vehicle_damage[index].limit = (sint16)value;
            for (offset = 0u; offset < 13u; ++offset)
            {
                vehicle_damage[index].region[12u - offset] = 0;
            }
            for (offset = 0u; offset < 13u; ++offset)
            {
                vehicle_damage[index].stage[12u - offset] = 0;
            }
            vehicle_damage[index].panels[0].angle = car_part_specs[0].min_angle;
            vehicle_damage[index].panels[1].angle = car_part_specs[1].min_angle;
        }
    }
    vehicle_destruction.count = 0u;
    vehicle_destruction.sound_player = -1;
    return 0xFFFFFFFFu;
}
