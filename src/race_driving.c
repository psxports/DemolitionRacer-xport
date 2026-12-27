#include "game.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void vehicle_expand_rotation(uint32 *output, const sint16 *input)
{
    uint32 i;
    for (i = 0; i < 9; ++i)
    {
        output[i] = (uint32)input[i] << 18;
    }
}

static void driving_matrix_narrow(sint16 *output, const uint32 *input)
{
    uint32 i;
    for (i = 0; i < 9; ++i)
    {
        output[i] = (sint16)((sint32)(input[i] + 0x20000) >> 18);
    }
}

static uint32 driving_product(uint32 a, uint32 b)
{
    uint64 product = (uint64)((sint64)(sint32)a * (sint64)(sint32)b);
    uint32 low = (uint32)product, high = (uint32)(product >> 32), rounded = low + 0x40000000;
    high += rounded < 0x40000000;
    return high << 2 | rounded >> 30;
}

static void driving_compose(const uint32 *a, const uint32 *b, uint32 *output)
{
    uint32 row, col;
    for (row = 0; row < 3; ++row)
    {
        for (col = 0; col < 3; ++col)
        {
            uint32 x = driving_product(a[row * 3], b[col]), y = driving_product(a[row * 3 + 1], b[3 + col]), z = driving_product(a[row * 3 + 2], b[6 + col]);
            output[row * 3 + col] = x + y + z;
        }
    }
}

static void driving_angles(const sint16 *matrix, sint16 *angles)
{
    uint32 value = matrix[3] * matrix[3] + matrix[4] * (uint32)matrix[4];
    uint32 root = integer_square_root(value), angle = race_atan2(-matrix[5], root);
    angles[0] = (sint16)angle;
    if ((angle & 0x7FF) != 1024)
    {
        angles[1] = (sint16)race_atan2(matrix[2], matrix[8]);
        angles[2] = (sint16)race_atan2(matrix[3], matrix[4]);
    }
    else
    {
        angles[1] = (sint16)race_atan2(-matrix[6], matrix[0]);
        angles[2] = 0;
    }
}

void vehicle_sync_airborne_rotation(uint32 vehicle)
{
    FUNCTION_MARKER(0x80096CA0, "GAME.BIN");
    sint16 matrix[9], angles[3];
    uint32 axis;
    driving_angles((const sint16 *)vehicle_orientation[vehicle].transform.m, vehicle_orientation[vehicle].euler.component);
    vehicle_quaternion_from_angles(vehicle_orientation[vehicle].euler.component, vehicle_orientation[vehicle].quaternion.component);
    driving_matrix_narrow(matrix, vehicle_orientation[vehicle].delta_q30);
    driving_angles(matrix, angles);
    for (axis = 0; axis < 3; ++axis)
    {
        vehicle_angular_velocity[vehicle].component[axis] = ((uint32)angles[axis]);
    }
    if ((race_clock.tick & 3) == 0)
    {
        rotation_matrix_from_angles((sint16 *)vehicle_orientation[vehicle].transform.m, vehicle_orientation[vehicle].euler.component);
        vehicle_expand_rotation(vehicle_orientation[vehicle].rotation_q30, (const sint16 *)vehicle_orientation[vehicle].transform.m);
        rotation_matrix_from_angles(matrix, angles);
        vehicle_expand_rotation(vehicle_orientation[vehicle].delta_q30, matrix);
    }
}

void vehicle_update_airborne(uint32 vehicle)
{
    FUNCTION_MARKER(0x80096E10, "GAME.BIN");
    uint32 old, value, temp[9], result, mode, axis;
    old = vehicle_velocity[vehicle].x;
    value = old - (sint32)old / 256;
    vehicle_velocity[vehicle].x = value;
    vehicle_position[vehicle].x += value;
    old = vehicle_velocity[vehicle].y;
    value = old - 3000 - (sint32)old / 256;
    vehicle_velocity[vehicle].y = value;
    vehicle_position[vehicle].y += value;
    old = vehicle_velocity[vehicle].z;
    value = old - (sint32)old / 256;
    vehicle_velocity[vehicle].z = value;
    vehicle_position[vehicle].z += value;
    driving_compose(vehicle_orientation[vehicle].delta_q30, vehicle_orientation[vehicle].rotation_q30, temp);
    memcpy(vehicle_orientation[vehicle].rotation_q30, temp, sizeof(temp));
    driving_matrix_narrow((sint16 *)vehicle_orientation[vehicle].transform.m, temp);
    track_find(&vehicle_track[vehicle], vehicle_position[vehicle].component);
    result = track_surface(&vehicle_track[vehicle], vehicle_position[vehicle].component, vehicle_ground[vehicle].normal.component, 0);
    vehicle_ground[vehicle].surface_height = result;
    for (axis = 0; axis < 3; ++axis)
    {
        vehicle_orientation[vehicle].transform.t[axis] = vehicle_position[vehicle].component[axis] >> 8;
    }
    result = vehicle_sample_ground(vehicle);
    if (result)
        vehicle_resolve_body_contacts(vehicle, result);
    if ((sint16)vehicle_motion[vehicle].recovery_ticks < 90)
        return;
    if (race_config.track_kind != 0)
    {
        vehicle_reset_motion(vehicle);
        return;
    }
    track_place((TRACK_LOCATION *)&vehicle_track[vehicle], vehicle_position[vehicle].component);
    value = track_heading((uint32)vehicle_track[vehicle].section) << 8;
    vehicle_angles[vehicle].y = value;
    mode = game_selection.mode;
    if (mode == 2)
    {
        if (vehicle_motion[vehicle].owner == 0)
            vehicle_angles[vehicle].y = value + 0x80000;
        if (vehicle_motion[vehicle].owner == 1 && game_selection.player_count == mode)
            vehicle_angles[vehicle].y += 0x80000u;
    }
    vehicle_reset_motion(vehicle);
    ai_project_car(vehicle_motion[vehicle].owner);
    if (race_flow.control_kind[vehicle_motion[vehicle].owner] == 0)
    {
        vehicle_ground[vehicle].airborne_mask = 15;
        vehicle_position[vehicle].y += 0x7D000u;
    }
}

const uint8 vehicle_corner_zone[4] = {2, 0, 6, 8};
const uint8 vehicle_landing_mask[16] = {1, 1, 1, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0};

const sint8 vehicle_contact_order[2][8] = {
    {0, 1, 2, 3, -1, 0, 0, 0},
    {0, 1, 2, 3, 4,  5, 6, 7},
};

void vehicle_resolve_track_contacts(uint32 player, VEHICLE_CONTACT_UPDATE callback, const sint8 *wheels)
{
    FUNCTION_MARKER(0x80091FDC, "GAME.BIN");
    uint32 index, alternate;
    const TRACK_LOCATION *contacts = vehicle_contacts[player];
    vehicle_motion[player].wall_hit = 0;
    alternate = race_config.track_kind;
    for (index = 0; index < 8; ++index)
    {
        sint32 wheel = wheels[index];
        const TRACK_SECTION *record = NULL;
        const TRACK_VERTEX *current = NULL, *other = NULL;
        uint32 hit;
        const sint32 *point;
        const TRACK_ARENA_SECTION *arena_current = NULL, *arena_other = NULL;
        VECTOR normal;
        sint32 ax, az, bx, bz;
        uint32 distance, record_offset_x = 0, record_offset_z = 0;
        if (wheel < 0)
            return;
        point = vehicle_ground[player].body_point[wheel].component;
        if (!alternate)
        {
            const TRACK_LOCATION *descriptor = contacts + (uint32)wheel;
            uint32 count;
            record = track_section((uint32)(descriptor->section));
            count = record->lanes & 15;
            if ((uint32)descriptor->lane == 0)
            {
                current = track_vertex(record->second_vertex);
                other = track_vertex(record->first_vertex);
                hit = 1;
            }
            else
            {
                uint32 shape, second;
                if ((sint32)descriptor->lane < (sint32)(count - 1))
                    continue;
                shape = record->type;
                second = record->second_vertex + count + track_edge_rules[shape].outer_second_bias;
                current = track_vertex(record->first_vertex + count + track_edge_rules[shape].outer_first_bias);
                other = track_vertex(second);
                hit = 2;
            }
            ax = current->coord[0];
            az = current->coord[2];
            bx = other->coord[0];
            bz = other->coord[2];
        }
        else
        {
            arena_other = track_world.arena_sections + (uint32)(contacts[(uint32)wheel].section);
            arena_current = arena_other + 1;
            hit = 1;
            ax = arena_current->x;
            az = arena_current->z;
            bx = arena_other->x;
            bz = arena_other->z;
        }
        normal.vx = (uint32)bz - (uint32)az;
        normal.vy = 0;
        normal.vz = (uint32)ax - (uint32)bx;
        normal.pad = 0;
        vector_normalize(&normal, &normal);
        if (!alternate)
        {
            ax = current->coord[0];
            az = current->coord[2];
            /* The original reloads translated geometry after normalization */
            record_offset_x = record->origin[0];
            record_offset_z = record->origin[2];
        }
        else
        {
            ax = arena_current->x;
            az = arena_current->z;
        }
        distance = ((point[0] >> 8) - (uint32)ax - record_offset_x) * normal.vx;
        distance += ((point[2] >> 8) - (uint32)az - record_offset_z) * normal.vz;
        if ((sint32)distance >= 0)
            continue;
        if (!alternate)
        {
            bz = other->coord[2];
            bx = other->coord[0];
        }
        else
        {
            bz = arena_other->z;
            bx = arena_other->x;
        }
        vehicle_resolve_wall_impact(player, point, race_atan2(bz - (uint32)az, bx - (uint32)ax), (sint32)(distance + 4095) >> 12, index & 3);
        callback(player);
        vehicle_motion[player].wall_hit = (uint8)hit;
    }
}

void driving_quaternion(const SVECTOR *angles, SVECTOR *quaternion)
{
    vehicle_quaternion_from_angles((const sint16 *)angles, (sint16 *)quaternion);
}

void driving_rotation(const SVECTOR *quaternion, MATRIX *matrix)
{
    race_quaternion_matrix((const sint16 *)quaternion, matrix);
}
