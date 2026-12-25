#include "draft_signatures.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define R32(a) (*(uint32 *)psx_addr((a), 4u))
#define R16(a) (*(uint16 *)psx_addr((a), 2u))
#define R8(a) (*(uint8 *)psx_addr((a), 1u))
extern uint32 sub_80043450(uint32 z, uint32 x);
extern uint32 game_800B5790(uint32 track);
extern uint32 game_8009A114(uint32 object);
extern uint32 ai_project_car(uint32 order);

void vehicle_expand_rotation(uint32 *output, const sint16 *input)
{
    uint32 i;
    for (i = 0u; i < 9u; ++i)
    {
        output[i] = (uint32)(sint32)input[i] << 18;
    }
}

static void driving_matrix_narrow(sint16 *output, const uint32 *input)
{
    uint32 i;
    for (i = 0u; i < 9u; ++i)
    {
        output[i] = (sint16)((sint32)(input[i] + 0x20000u) >> 18);
    }
}

static uint32 driving_product(uint32 a, uint32 b)
{
    uint64 product = (uint64)((sint64)(sint32)a * (sint64)(sint32)b);
    uint32 low = (uint32)product, high = (uint32)(product >> 32), rounded = low + 0x40000000u;
    high += (rounded < 0x40000000u);
    return (high << 2) | (rounded >> 30);
}

static void driving_compose(const uint32 *a, const uint32 *b, uint32 *output)
{
    uint32 row, col;
    for (row = 0u; row < 3u; ++row)
    {
        for (col = 0u; col < 3u; ++col)
        {
            uint32 x = driving_product(a[row * 3u], b[col]), y = driving_product(a[row * 3u + 1u], b[3u + col]), z = driving_product(a[row * 3u + 2u], b[6u + col]);
            output[row * 3u + col] = x + y + z;
        }
    }
}

static void driving_angles(const sint16 *matrix, sint16 *angles)
{
    uint32 value = (uint32)(sint32)matrix[3] * (uint32)(sint32)matrix[3] + (uint32)(sint32)matrix[4] * (uint32)(sint32)matrix[4];
    uint32 root = sub_8003B674(value), angle = sub_80043450(0u - (uint32)(sint32)matrix[5], root);
    angles[0] = (sint16)angle;
    if ((angle & 0x7FFu) != 1024u)
    {
        angles[1] = (sint16)sub_80043450((uint32)(sint32)matrix[2], (uint32)(sint32)matrix[8]);
        angles[2] = (sint16)sub_80043450((uint32)(sint32)matrix[3], (uint32)(sint32)matrix[4]);
    }
    else
    {
        angles[1] = (sint16)sub_80043450(0u - (uint32)(sint32)matrix[6], (uint32)(sint32)matrix[0]);
        angles[2] = 0;
    }
}

static uint32 driving_pending(uint32 target, uint32 a, uint32 b, uint32 c, uint32 d, uint32 e)
{
    draft_agent1_missing_diagnostic("TODO GAME driving %08X(%08X,%08X,%08X,%08X,%08X)\n", target, a, b, c, d, e);
    abort();
    return 0u;
}

void game_80096CA0(uint32 object)
{
    sint16 matrix[9], angles[3];
    uint32 axis;
    driving_angles((const sint16 *)vehicle_orientation[(object - 0x80066D14u) / 952u].transform.m, vehicle_orientation[(object - 0x80066D14u) / 952u].euler);
    vehicle_quaternion_from_angles(vehicle_orientation[(object - 0x80066D14u) / 952u].euler, vehicle_orientation[(object - 0x80066D14u) / 952u].quaternion);
    driving_matrix_narrow(matrix, vehicle_orientation[(object - 0x80066D14u) / 952u].delta_q30);
    driving_angles(matrix, angles);
    for (axis = 0u; axis < 3u; ++axis)
    {
        vehicle_angular_velocity[(object - 0x80066D14u) / 952u][axis] = (sint32)((uint32)(sint32)angles[axis]);
    }
    if ((race_clock.tick & 3u) == 0u)
    {
        sub_8003C960((sint16 *)vehicle_orientation[(object - 0x80066D14u) / 952u].transform.m, vehicle_orientation[(object - 0x80066D14u) / 952u].euler);
        vehicle_expand_rotation(vehicle_orientation[(object - 0x80066D14u) / 952u].rotation_q30, (const sint16 *)vehicle_orientation[(object - 0x80066D14u) / 952u].transform.m);
        sub_8003C960(matrix, angles);
        vehicle_expand_rotation(vehicle_orientation[(object - 0x80066D14u) / 952u].delta_q30, matrix);
    }
}

void game_80096E10(uint32 object)
{
    uint32 old, value, temp[9], result, mode, axis;
    old = (uint32)vehicle_velocity[((object - 0x80066D14u) / 952u)][0];
    value = old - (uint32)((sint32)old / 256);
    vehicle_velocity[((object - 0x80066D14u) / 952u)][0] = (sint32)(uint32)(value);
    vehicle_position[((object - 0x80066D14u) / 952u)][0] = (sint32)((uint32)vehicle_position[((object - 0x80066D14u) / 952u)][0] + (value));
    old = (uint32)vehicle_velocity[((object - 0x80066D14u) / 952u)][1];
    value = old - 3000u - (uint32)((sint32)old / 256);
    vehicle_velocity[((object - 0x80066D14u) / 952u)][1] = (sint32)(uint32)(value);
    vehicle_position[((object - 0x80066D14u) / 952u)][1] = (sint32)((uint32)vehicle_position[((object - 0x80066D14u) / 952u)][1] + (value));
    old = (uint32)vehicle_velocity[((object - 0x80066D14u) / 952u)][2];
    value = old - (uint32)((sint32)old / 256);
    vehicle_velocity[((object - 0x80066D14u) / 952u)][2] = (sint32)(uint32)(value);
    vehicle_position[((object - 0x80066D14u) / 952u)][2] = (sint32)((uint32)vehicle_position[((object - 0x80066D14u) / 952u)][2] + (value));
    driving_compose(vehicle_orientation[(object - 0x80066D14u) / 952u].delta_q30, vehicle_orientation[(object - 0x80066D14u) / 952u].rotation_q30, temp);
    memcpy(vehicle_orientation[(object - 0x80066D14u) / 952u].rotation_q30, temp, sizeof(temp));
    driving_matrix_narrow((sint16 *)vehicle_orientation[(object - 0x80066D14u) / 952u].transform.m, temp);
    track_find(&vehicle_track[(((object) - 0x80066D14u) / 952u)], vehicle_position[((object - 0x80066D14u) / 952u)]);
    result = track_surface(&vehicle_track[(((object) - 0x80066D14u) / 952u)], vehicle_position[((object - 0x80066D14u) / 952u)], vehicle_ground[(object - 0x80066D14u) / 952u].normal, 0u);
    R32(object + 824u) = result;
    for (axis = 0u; axis < 3u; ++axis)
    {
        vehicle_orientation[(object - 0x80066D14u) / 952u].transform.t[axis] = vehicle_position[((object - 0x80066D14u) / 952u)][axis] >> 8;
    }
    result = vehicle_sample_ground(object);
    if (result)
        game_800964B0(object, result);
    if ((sint16)vehicle_motion[(object - 0x80066D14u) / 952u].recovery_ticks < 90)
        return;
    if (race_config.track_kind != 0u)
    {
        game_8009A114(object);
        return;
    }
    track_place((TRACK_LOCATION *)&vehicle_track[(((object) - 0x80066D14u) / 952u)], vehicle_position[((object - 0x80066D14u) / 952u)]);
    value = game_800B5790((uint32)(sint32)(sint16)(uint16)vehicle_track[(((object) - 0x80066D14u) / 952u)].section) << 8;
    vehicle_angles[(object - 0x80066D14u) / 952u][1] = (sint32)(value);
    mode = game_selection.mode;
    if (mode == 2u)
    {
        if (vehicle_motion[(object - 0x80066D14u) / 952u].owner == 0u)
            vehicle_angles[(object - 0x80066D14u) / 952u][1] = (sint32)(value + 0x80000u);
        if (vehicle_motion[(object - 0x80066D14u) / 952u].owner == 1u && game_selection.player_count == mode)
            vehicle_angles[(object - 0x80066D14u) / 952u][1] = (sint32)((uint32)vehicle_angles[(object - 0x80066D14u) / 952u][1] + (0x80000u));
    }
    game_8009A114(object);
    ai_project_car(vehicle_motion[(object - 0x80066D14u) / 952u].owner);
    if (race_flow.control_kind[vehicle_motion[(object - 0x80066D14u) / 952u].owner] == 0u)
    {
        vehicle_ground[(object - 0x80066D14u) / 952u].airborne_mask = 15u;
        vehicle_position[((object - 0x80066D14u) / 952u)][1] = (sint32)((uint32)vehicle_position[((object - 0x80066D14u) / 952u)][1] + (0x7D000u));
    }
}

static void driving_callback(uint32 target, uint32 object)
{
    switch (target)
    {
        case 0x8009A8E8u:
            game_8009A8E8(object);
            return;
        case 0x80096D84u:
            game_80096D84(object);
            return;
        default:
            driving_pending(target, object, 0u, 0u, 0u, 0u);
            return;
    }
}

const sint8 vehicle_contact_order[2][8] = {
    {0, 1, 2, 3, -1, 0, 0, 0},
    {0, 1, 2, 3, 4, 5, 6, 7}
};

void vehicle_resolve_track_contacts(uint32 player, uint32 callback, const sint8 *wheels)
{
    FUNCTION_MARKER(0x80091FDCu, "GAME.BIN");
    uint32 object = 0x80066D14u + player * 952u, index, alternate;
    const TRACK_LOCATION *contacts = vehicle_contacts[player];
    vehicle_motion[player].wall_hit = 0u;
    alternate = race_config.track_kind;
    for (index = 0u; index < 8u; ++index)
    {
        sint32 wheel = wheels[index];
        const TRACK_SECTION *record;
        const TRACK_VERTEX *current, *other;
        uint32 hit;
        const sint32 *point;
        const TRACK_ARENA_SECTION *arena_current = NULL, *arena_other = NULL;
        VECTOR normal;
        sint32 ax, az, bx, bz;
        uint32 distance, angle, record_offset_x = 0u, record_offset_z = 0u;
        if (wheel < 0)
            return;
        point = vehicle_ground[player].body_point[wheel];
        if (!alternate)
        {
            const TRACK_LOCATION *descriptor = contacts + (uint32)wheel;
            sint32 segment = (sint16)(uint16)descriptor->section;
            uint32 count, progress;
            record = track_section((uint32)segment);
            count = record->lanes & 15u;
            progress = descriptor->lane;
            if (progress == 0u)
            {
                current = track_vertex(record->second_vertex);
                other = track_vertex(record->first_vertex);
                hit = 1u;
            }
            else
            {
                uint32 shape, first, second;
                if ((sint32)progress < (sint32)(count - 1u))
                    continue;
                shape = record->type;
                first = record->first_vertex + count + (uint32)(sint32)track_edge_rules[shape].outer_first_bias;
                second = record->second_vertex + count + (uint32)(sint32)track_edge_rules[shape].outer_second_bias;
                current = track_vertex(first);
                other = track_vertex(second);
                hit = 2u;
            }
            ax = current->coord[0];
            az = current->coord[2];
            bx = other->coord[0];
            bz = other->coord[2];
        }
        else
        {
            sint32 segment = (sint16)(uint16)contacts[(uint32)wheel].section;
            arena_other = track_world.arena_sections + (uint32)segment;
            arena_current = arena_other + 1;
            hit = 1u;
            ax = arena_current->x;
            az = arena_current->z;
            bx = arena_other->x;
            bz = arena_other->z;
        }
        normal.vx = (sint32)((uint32)bz - (uint32)az);
        normal.vy = 0;
        normal.vz = (sint32)((uint32)ax - (uint32)bx);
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
        distance = ((uint32)(point[0] >> 8) - (uint32)ax - record_offset_x) * (uint32)normal.vx;
        distance += ((uint32)(point[2] >> 8) - (uint32)az - record_offset_z) * (uint32)normal.vz;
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
        angle = sub_80043450((uint32)bz - (uint32)az, (uint32)bx - (uint32)ax);
        vehicle_resolve_wall_impact(object, point, angle, (sint32)(distance + 4095u) >> 12, index & 3u);
        driving_callback(callback, object);
        vehicle_motion[player].wall_hit = (uint8)hit;
    }
}
