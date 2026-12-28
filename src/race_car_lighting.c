#include "game.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

POLY_FT4 vehicle_shadow_packets[2][16][2];

uint8 vehicle_light_zone[16];

typedef struct LEVEL_LIGHT_RECORD
{
    sint16 first_section, last_section, direction[3], reserved;
    uint8 scale[4], ambient[4];
    sint16 section_origin;
    uint16 point_height;
    uint8 kind, step, point_mode, falloff;
    uint8 trailing[4];
} LEVEL_LIGHT_RECORD;

typedef char LEVEL_LIGHT_RECORD_SIZE_CHECK[sizeof(LEVEL_LIGHT_RECORD) == 32 ? 1 : -1];

void level_init_lighting(const uint8 *metadata)
{
    FUNCTION_MARKER(0x8009DBB0, "GAME.BIN");
    /* the first two records overlap the route table */
    for (uint32 index = 0; index < 51; ++index)
    {
        LEVEL_LIGHT_RECORD record;
        LEVEL_LIGHT *light = &level_info.lighting[index];
        memcpy(&record, metadata + 168 + index * sizeof(record), sizeof(record));
        light->first_section = record.first_section;
        light->last_section = record.last_section;
        memcpy(light->direction.component, record.direction, sizeof(light->direction.component));
        memcpy(light->scale, record.scale, sizeof(light->scale));
        memcpy(light->ambient, record.ambient, sizeof(light->ambient));
        light->section_origin = record.section_origin;
        light->point_height = record.point_height;
        light->kind = record.kind;
        light->step = record.step;
        light->point_mode = record.point_mode;
        light->falloff = record.falloff;
    }
}

static uint32 light_div(uint32 a, uint32 b)
{
    XASSERT(b && (b != 0xFFFFFFFF || a != 0x80000000));
    return (uint32)((sint32)a / (sint32)b);
}

static uint32 light_normalize(sint16 vector[3])
{
    VECTOR input = {vector[0], vector[1], vector[2], 0};
    SVECTOR normal;
    uint32 sum = vector_normalize_short(&input, &normal);
    vector[0] = normal.vx;
    vector[1] = normal.vy;
    vector[2] = normal.vz;
    return sum;
}

static void light_transition(uint32 vehicle, const LEVEL_LIGHT *descriptor, uint32 extent, uint32 end)
{
    uint32 section = (end ? descriptor->last_section : descriptor->first_section);
    const TRACK_SECTION *record = track_section(section + (end ? 1 : 0));
    const TRACK_VERTEX *a = track_vertex(record->first_vertex), *b = track_vertex(record->second_vertex - 1);
    sint16 normal[3] = {(sint16)((uint16)a->coord[2] - (uint16)b->coord[2]), 0, (sint16)((uint16)b->coord[0] - (uint16)a->coord[0])};
    uint32 dot, weight, remainder, rgb[3], scales[3], i;
    const LEVEL_LIGHT *other = end ? descriptor + 1 : descriptor - 1;
    light_normalize(normal);
    dot = (uint32)(normal[0] * ((sint16)((uint32)(vehicle_position[vehicle].x / 256) - (uint16)b->coord[0] - record->origin[0]))) + (uint32)(normal[2] * ((sint16)((uint32)(vehicle_position[vehicle].z / 256) - (uint16)b->coord[2] - record->origin[2])));
    if (!end)
        dot = 0 - dot;
    weight = (sint32)dot / 4096;
    if ((sint32)weight < 0)
        weight = 0;
    if ((sint32)extent < (sint32)weight)
        weight = extent;
    remainder = extent - weight;
    for (i = 0; i < 3; ++i)
    {
        rgb[i] = light_div(descriptor->ambient[i] * weight + other->ambient[i] * remainder, extent);
        scales[i] = light_div(other->scale[i] * remainder, extent);
    }
    light_set_ambient(rgb[0], rgb[1], rgb[2]);
    light_set_vector(0, other->direction.component, scales[0], scales[1], scales[2]);
    light_set_vector(1, descriptor->direction.component, 0, 0, 0);
    light_set_vector(2, descriptor->direction.component, 0, 0, 0);
    light_apply_object(&vehicle_orientation[vehicle].transform);
}

static void light_transition_begin(uint32 vehicle, const LEVEL_LIGHT *descriptor, uint32 extent)
{
    FUNCTION_MARKER(0x8009DBD0, "GAME.BIN");
    light_transition(vehicle, descriptor, extent, 0);
}

static void light_transition_end(uint32 vehicle, const LEVEL_LIGHT *descriptor, uint32 extent)
{
    FUNCTION_MARKER(0x8009DF74, "GAME.BIN");
    light_transition(vehicle, descriptor, extent, 1);
}

static void light_point(uint32 vehicle, const LEVEL_LIGHT *descriptor, uint32 slot, const uint32 point[3])
{
    sint16 vector[3];
    uint32 i, sum, strength, scales[3];
    for (i = 0; i < 3; ++i)
    {
        vector[i] = (sint16)(point[i] - vehicle_position[vehicle].component[i] / 256 + (i == 1 ? descriptor->point_height : 0u));
    }
    sum = light_normalize(vector);
    strength = (sint32)(sum * descriptor->falloff) / 16384;
    strength = (sint32)strength > 4096 ? 0 : 4096 - strength;
    for (i = 0; i < 3; ++i)
    {
        scales[i] = (sint32)(descriptor->scale[i] * strength) / 4096;
    }
    light_set_vector(slot, vector, scales[0], scales[1], scales[2]);
}

void vehicle_apply_lighting(uint32 vehicle)
{
    FUNCTION_MARKER(0x8009E320, "GAME.BIN");
    const LEVEL_LIGHT *descriptor = level_info.lighting + 1 + vehicle_light_zone[vehicle];
    uint32 kind, i;
    sint32 section = vehicle_track[vehicle].section;
    while (section < descriptor->first_section)
    {
        --descriptor;
        vehicle_light_zone[vehicle] = (uint8)(vehicle_light_zone[vehicle] - 1);
    }
    while (descriptor->last_section < section)
    {
        ++descriptor;
        vehicle_light_zone[vehicle] = (uint8)(vehicle_light_zone[vehicle] + 1);
    }
    kind = descriptor->kind;
    if (kind == 0)
    {
        light_set_ambient(descriptor->ambient[0], descriptor->ambient[1], descriptor->ambient[2]);
        light_set_vector(0, descriptor->direction.component, descriptor->scale[0], descriptor->scale[1], descriptor->scale[2]);
        light_set_vector(1, descriptor->direction.component, 0, 0, 0);
        light_set_vector(2, descriptor->direction.component, 0, 0, 0);
    }
    else if (kind == 1 || kind == 2)
    {
        const TRACK_SECTION *record;
        uint32 step = descriptor->step, selected, lane, point[3];
        if (section - descriptor->first_section < 3)
        {
            light_transition_begin(vehicle, descriptor, 2048);
            return;
        }
        if (descriptor->last_section - section < 3)
        {
            light_transition_end(vehicle, descriptor, 2048);
            return;
        }
        selected = light_div(section - descriptor->section_origin + (step >> 1), step) * step + descriptor->section_origin;
        record = track_section(selected);
        if (kind == 1)
        {
            uint32 index = record->first_vertex, other = index + (record->lanes & 15);
            /* Original kind-one vertex loads are unsigned */
            for (i = 0; i < 3; ++i)
            {
                point[i] = (uint16)track_vertex(index)->coord[i] + record->origin[i];
            }
            light_point(vehicle, descriptor, 0, point);
            for (i = 0; i < 3; ++i)
            {
                point[i] = (uint16)track_vertex(other)->coord[i] + record->origin[i];
            }
            light_point(vehicle, descriptor, 1, point);
            light_set_ambient(descriptor->ambient[0], descriptor->ambient[1], descriptor->ambient[2]);
            light_set_vector(2, descriptor->direction.component, 0, 0, 0);
        }
        else
        {
            uint32 mode = descriptor->point_mode, points[3][3];
            XASSERT(mode <= 2);
            for (lane = 0; lane < 3; ++lane)
            {
                const TRACK_SECTION *r = track_section(selected + (lane - 1) * step);
                const TRACK_VERTEX *a = track_vertex(r->first_vertex), *b = track_vertex(r->second_vertex - 1);
                for (i = 0; i < 3; ++i)
                {
                    uint32 component = mode == 0 ? (uint32)a->coord[i] : mode == 1 ? (uint32)b->coord[i] : (uint32)((a->coord[i] + b->coord[i]) / 2);
                    points[lane][i] = component + r->origin[i];
                }
            }
            for (lane = 0; lane < 3; ++lane)
            {
                light_point(vehicle, descriptor, lane, points[lane]);
            }
            light_set_ambient(descriptor->ambient[0], descriptor->ambient[1], descriptor->ambient[2]);
        }
    }
    else if (kind == 3)
    {
        uint32 extent = descriptor->last_section - descriptor->first_section + 1;
        if (section - descriptor->first_section < (sint32)extent / 2)
            light_transition_begin(vehicle, descriptor, extent << 9);
        else
            light_transition_end(vehicle, descriptor, extent << 9);
        return;
    }
    else
        return;
    light_apply_object(&vehicle_orientation[vehicle].transform);
}

static void light_camera_translation(const sint32 position[3])
{
    uint32 i, high[3], low[3], product[3];
    SetRotMatrix(&geometry.view_rot);
    for (i = 0; i < 3; ++i)
    {
        uint32 value = position[i], magnitude = (sint32)value < 0 ? 0 - value : value;
        high[i] = (sint32)magnitude >> 15;
        low[i] = magnitude & 32767;
        if ((sint32)value < 0)
        {
            high[i] = 0 - high[i];
            low[i] = 0 - low[i];
        }
        xport_gte_write_data(9 + i, high[i]);
    }
    xport_gte_execute(0x41E012);
    for (i = 0; i < 3; ++i)
    {
        product[i] = xport_gte_read_data(25 + i);
    }
    for (i = 0; i < 3; ++i)
    {
        xport_gte_write_data(9 + i, low[i]);
    }
    xport_gte_execute(0x49E012);
    for (i = 0; i < 3; ++i)
    {
        geometry.object_view.t[i] = xport_gte_read_data(25 + i) + (product[i] << 3);
    }
    for (i = 0; i < 3; ++i)
    {
        xport_gte_write_control(5 + i, geometry.object_view.t[i]);
    }
}

static void light_vertex(uint32 index, const sint16 vertex[3])
{
    xport_gte_write_data(index * 2, ((uint16)vertex[0]) | (uint32)(uint16)vertex[1] << 16);
    xport_gte_write_data(index * 2 + 1, (uint16)vertex[2]);
}

static void light_project_quads(POLY_FT4 *packet, const sint16 points[6][3])
{
    uint32 pass;
    uint32 i;
    uint32 depth;
    for (pass = 0; pass < 2; ++pass, ++packet)
    {
        for (i = 0; i < 3; ++i)
        {
            light_vertex(i, points[pass * 2 + i]);
        }
        xport_gte_execute(0x280030);
        for (i = 0; i < 3; ++i)
        {
            packet->p[i].xy.xy = xport_gte_read_data(12 + i);
        }
        light_vertex(0, points[pass * 2 + 3]);
        xport_gte_execute(0x180001);
        packet->p[3].xy.xy = xport_gte_read_data(14);
        xport_gte_execute(0x168002E);
        depth = xport_gte_read_data(7);
        if ((sint32)depth > 0 && (sint32)depth < (sint32)frame_state.ot_entries)
        {
            AddPrim(frame_state.current->ot + depth, packet);
        }
    }
}

static void capture_shadow(uint32 player, const POLY_FT4 *packet, const sint16 points[6][3])
{
    hd_pose(&vehicle_shadow_packets[0][player], 0, 0, 0);
    for (uint32 part = 0; part < 2; ++part)
    {
        SVECTOR corners[4];
        for (uint32 i = 0; i < 4; ++i)
        {
            const sint16 *p = points[part * 2 + i];
            corners[i] = (SVECTOR){p[0], p[1], p[2], 0};
        }
        hd_car_quad(corners, packet + part, 0x808080, 1);
    }
}

static void draw_body_shadow(uint32 player, sint32 capture)
{
    FUNCTION_MARKER(0x8009F030, "GAME.BIN");
    POLY_FT4 *packet = vehicle_shadow_packets[frame_state.buffer_index][player];
    uint32 i, j;
    uint32 values[4][3], center[3];
    sint16 points[6][3];
    sint32 relative[3];
    for (i = 0; i < 4; ++i)
    {
        for (j = 0; j < 3; ++j)
        {
            values[i][j] = vehicle_ground[player].body_point[i].component[j] >> 8;
        }
    }
    for (j = 0; j < 3; ++j)
    {
        center[j] = (sint32)(values[0][j] + values[1][j] + values[2][j] + values[3][j]) >> 2;
        points[0][j] = (sint16)(values[0][j] - center[j]);
        points[1][j] = (sint16)(values[1][j] - center[j]);
        points[4][j] = (sint16)(values[2][j] - center[j]);
        points[5][j] = (sint16)(values[3][j] - center[j]);
        points[2][j] = (sint16)((points[0][j] + points[4][j]) / 2);
        points[3][j] = (sint16)((points[1][j] + points[5][j]) / 2);
        relative[j] = center[j] - geometry.view_rot.t[j];
    }
    light_camera_translation(relative);
    if (capture)
        capture_shadow(player, packet, points);
    else
        light_project_quads(packet, points);
}

static void draw_ground_shadow(uint32 player, sint32 capture)
{
    FUNCTION_MARKER(0x8009F500, "GAME.BIN");
    uint32 c = rcos((sint32)vehicle_orientation[player].euler.y);
    uint32 s = rsin((sint32)vehicle_orientation[player].euler.y);
    uint32 max_x = 0, max_z = 0, i, j;
    POLY_FT4 *packet = vehicle_shadow_packets[frame_state.buffer_index][vehicle_motion[player].owner];
    uint32 ax, az, bx, bz;
    sint16 points[6][3];
    sint32 relative[3];
    for (i = 0; i < 8; ++i)
    {
        uint32 x = (sint32)((uint32)vehicle_ground[player].body_point[i].x - (uint32)vehicle_position[player].x) >> 8;
        uint32 z = (sint32)((uint32)vehicle_ground[player].body_point[i].z - (uint32)vehicle_position[player].z) >> 8;
        uint32 a = (sint32)(x * c - z * s) >> 12, b = (sint32)(x * s + z * c) >> 12;
        if ((sint32)a < 0)
            a = 0 - a;
        if ((sint32)b < 0)
            b = 0 - b;
        if ((sint32)max_x < (sint32)a)
            max_x = a;
        if ((sint32)max_z < (sint32)b)
            max_z = b;
    }
    if (!vehicle_ground[player].normal.y)
        return;
    ax = max_x * c;
    az = max_x * s;
    bx = max_z * s;
    bz = max_z * c;
    points[0][0] = (sint16)((sint32)(ax + bx) >> 12);
    points[0][2] = (sint16)((sint32)(0 - az + bz) >> 12);
    points[1][0] = (sint16)((sint32)(0 - ax + bx) >> 12);
    points[1][2] = (sint16)((sint32)(az + bz) >> 12);
    points[4][0] = (sint16)((sint32)(ax - bx) >> 12);
    points[4][2] = (sint16)((sint32)(0 - az - bz) >> 12);
    points[5][0] = (sint16)((sint32)(0 - ax - bx) >> 12);
    points[5][2] = (sint16)((sint32)(az - bz) >> 12);
    for (i = 0; i < 6; ++i)
    {
        if (i != 2 && i != 3)
        {
            uint32 numerator = 0 - (points[i][0] * vehicle_ground[player].normal.x + points[i][2] * (uint32)vehicle_ground[player].normal.z);
            points[i][1] = (sint16)light_div(numerator, vehicle_ground[player].normal.y);
        }
    }
    for (j = 0; j < 3; ++j)
    {
        points[2][j] = (sint16)((points[0][j] + points[4][j]) / 2);
        points[3][j] = (sint16)((points[1][j] + points[5][j]) / 2);
    }
    relative[0] = (uint32)(vehicle_position[player].x >> 8) - (uint32)geometry.view_rot.t[0];
    relative[1] = (uint32)(vehicle_ground[player].surface_height >> 8) - (uint32)geometry.view_rot.t[1];
    relative[2] = (uint32)(vehicle_position[player].z >> 8) - (uint32)geometry.view_rot.t[2];
    light_camera_translation(relative);
    if (capture)
        capture_shadow(player, packet, points);
    else
        light_project_quads(packet, points);
}

void vehicle_draw_body_shadow(uint32 player)
{
    draw_body_shadow(player, 0);
}

void vehicle_draw_ground_shadow(uint32 player)
{
    draw_ground_shadow(player, 0);
}

void hd_shadow(uint32 player)
{
    if (vehicle_motion[player].recovery_mode)
        draw_ground_shadow(player, 1);
    else
        draw_body_shadow(player, 1);
}
