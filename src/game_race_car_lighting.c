#include "draft_signatures.h"
#include <stdlib.h>
#include <stdio.h>
#define L32(a) r_u32(a)

uint8 vehicle_light_zone[16];

void level_init_lighting(const uint8 *metadata)
{
    FUNCTION_MARKER(0x8009DBB0u, "GAME.BIN");
    uint32 index, axis;
    for (index = 0u; index < 51u; ++index)
    {
        const uint8 *source = metadata + 168u + index * 32u;
        LEVEL_LIGHT *light = level_info.lighting + index;
        light->first_section = (sint16)xport_load_le16(source);
        light->last_section = (sint16)xport_load_le16(source + 2u);
        for (axis = 0u; axis < 3u; ++axis)
        {
            light->direction[axis] = (sint16)xport_load_le16(source + 4u + axis * 2u);
            light->scale[axis] = source[12u + axis];
            light->ambient[axis] = source[16u + axis];
        }
        light->section_origin = (sint16)xport_load_le16(source + 20u);
        light->point_height = xport_load_le16(source + 22u);
        light->kind = source[24u];
        light->step = source[25u];
        light->point_mode = source[26u];
        light->falloff = source[27u];
    }
}

static uint32 light_div(uint32 a, uint32 b)
{
    if (!b || (b == 0xFFFFFFFFu && a == 0x80000000u))
    {
        draft_agent1_missing_diagnostic("Original lighting division exception\n");
        abort();
    }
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

static void light_transition(uint32 object, const LEVEL_LIGHT *descriptor, uint32 extent, uint32 end)
{
    uint32 section = (uint32)(sint32)(end ? descriptor->last_section : descriptor->first_section);
    const TRACK_SECTION *record = track_section(section + (end ? 1u : 0u));
    const TRACK_VERTEX *a = track_vertex(record->first_vertex), *b = track_vertex((record->second_vertex - 1u));
    sint16 normal[3] = {(sint16)((uint16)a->coord[2] - (uint16)b->coord[2]), 0, (sint16)((uint16)b->coord[0] - (uint16)a->coord[0])};
    sint16 dx, dz;
    uint32 dot, weight, remainder, rgb[3], scales[3], i;
    const LEVEL_LIGHT *other = end ? descriptor + 1 : descriptor - 1;
    light_normalize(normal);
    dx = (sint16)((uint32)((sint32)(uint32)vehicle_position[((object - 0x80066D14u) / 952u)][0] / 256) - (uint16)b->coord[0] - record->origin[0]);
    dz = (sint16)((uint32)((sint32)(uint32)vehicle_position[((object - 0x80066D14u) / 952u)][2] / 256) - (uint16)b->coord[2] - record->origin[2]);
    dot = (uint32)((sint32)normal[0] * dx) + (uint32)((sint32)normal[2] * dz);
    if (!end)
        dot = 0u - dot;
    weight = (uint32)((sint32)dot / 4096);
    if ((sint32)weight < 0)
        weight = 0u;
    if ((sint32)extent < (sint32)weight)
        weight = extent;
    remainder = extent - weight;
    for (i = 0u; i < 3u; ++i)
    {
        rgb[i] = light_div(descriptor->ambient[i] * weight + other->ambient[i] * remainder, extent);
        scales[i] = light_div(other->scale[i] * remainder, extent);
    }
    sub_8003C0B4(rgb[0], rgb[1], rgb[2]);
    light_set_vector(0u, other->direction, scales[0], scales[1], scales[2]);
    light_set_vector(1u, descriptor->direction, 0u, 0u, 0u);
    light_set_vector(2u, descriptor->direction, 0u, 0u, 0u);
    light_apply_object(&vehicle_orientation[(object - 0x80066D14u) / 952u].transform);
}

static void light_transition_begin(uint32 object, const LEVEL_LIGHT *descriptor, uint32 extent)
{
    FUNCTION_MARKER(0x8009DBD0u, "GAME.BIN");
    light_transition(object, descriptor, extent, 0u);
}

static void light_transition_end(uint32 object, const LEVEL_LIGHT *descriptor, uint32 extent)
{
    FUNCTION_MARKER(0x8009DF74u, "GAME.BIN");
    light_transition(object, descriptor, extent, 1u);
}

static void light_point(uint32 object, const LEVEL_LIGHT *descriptor, uint32 slot, const uint32 point[3])
{
    sint16 vector[3];
    uint32 i, sum, strength, scales[3];
    for (i = 0u; i < 3u; ++i)
        vector[i] = (sint16)(point[i] - (uint32)((sint32)(uint32)vehicle_position[((object - 0x80066D14u) / 952u)][i] / 256) + (i == 1u ? descriptor->point_height : 0u));
    sum = light_normalize(vector);
    strength = (uint32)((sint32)(sum * descriptor->falloff) / 16384);
    strength = (sint32)strength > 4096 ? 0u : 4096u - strength;
    for (i = 0u; i < 3u; ++i)
        scales[i] = (uint32)((sint32)(descriptor->scale[i] * strength) / 4096);
    light_set_vector(slot, vector, scales[0], scales[1], scales[2]);
}

void vehicle_apply_lighting(uint32 vehicle)
{
    FUNCTION_MARKER(0x8009E320u, "GAME.BIN");
    uint32 object = 0x80066D14u + vehicle * 952u;
    const LEVEL_LIGHT *descriptor = level_info.lighting + 1 + vehicle_light_zone[vehicle];
    uint32 kind, i;
    sint32 section = (sint16)vehicle_track[(((object) - 0x80066D14u) / 952u)].section;
    while (section < descriptor->first_section)
    {
        --descriptor;
        vehicle_light_zone[vehicle] = (uint8)(vehicle_light_zone[vehicle] - 1u);
    }
    while (descriptor->last_section < section)
    {
        ++descriptor;
        vehicle_light_zone[vehicle] = (uint8)(vehicle_light_zone[vehicle] + 1u);
    }
    kind = descriptor->kind;
    if (kind == 0u)
    {
        sub_8003C0B4(descriptor->ambient[0], descriptor->ambient[1], descriptor->ambient[2]);
        light_set_vector(0u, descriptor->direction, descriptor->scale[0], descriptor->scale[1], descriptor->scale[2]);
        light_set_vector(1u, descriptor->direction, 0u, 0u, 0u);
        light_set_vector(2u, descriptor->direction, 0u, 0u, 0u);
    }
    else if (kind == 1u || kind == 2u)
    {
        const TRACK_SECTION *record;
        uint32 step = descriptor->step, selected, lane, point[3];
        if (section - descriptor->first_section < 3)
        {
            light_transition_begin(object, descriptor, 2048u);
            return;
        }
        if (descriptor->last_section - section < 3)
        {
            light_transition_end(object, descriptor, 2048u);
            return;
        }
        selected = light_div((uint32)(section - descriptor->section_origin) + (step >> 1), step) * step + (uint32)(sint32)descriptor->section_origin;
        record = track_section(selected);
        if (kind == 1u)
        {
            uint32 index = record->first_vertex, other = index + (record->lanes & 15u);
            /* Original kind-one vertex loads are unsigned */
            for (i = 0u; i < 3u; ++i)
            {
                point[i] = (uint16)track_vertex(index)->coord[i] + record->origin[i];
            }
            light_point(object, descriptor, 0u, point);
            for (i = 0u; i < 3u; ++i)
            {
                point[i] = (uint16)track_vertex(other)->coord[i] + record->origin[i];
            }
            light_point(object, descriptor, 1u, point);
            sub_8003C0B4(descriptor->ambient[0], descriptor->ambient[1], descriptor->ambient[2]);
            light_set_vector(2u, descriptor->direction, 0u, 0u, 0u);
        }
        else
        {
            uint32 mode = descriptor->point_mode, points[3][3];
            if (mode > 2u)
            {
                draft_agent1_missing_diagnostic("Original lighting selects undefined local points: %u\n", mode);
                abort();
            }
            for (lane = 0u; lane < 3u; ++lane)
            {
                const TRACK_SECTION *r = track_section((selected + (lane - 1u) * step));
                const TRACK_VERTEX *a = track_vertex(r->first_vertex), *b = track_vertex((r->second_vertex - 1u));
                for (i = 0u; i < 3u; ++i)
                {
                    uint32 component = mode == 0u ? (uint32)(sint32)a->coord[i] : mode == 1u ? (uint32)(sint32)b->coord[i] : (uint32)((a->coord[i] + b->coord[i]) / 2);
                    points[lane][i] = component + r->origin[i];
                }
            }
            for (lane = 0u; lane < 3u; ++lane)
            {
                light_point(object, descriptor, lane, points[lane]);
            }
            sub_8003C0B4(descriptor->ambient[0], descriptor->ambient[1], descriptor->ambient[2]);
        }
    }
    else if (kind == 3u)
    {
        uint32 extent = (uint32)(descriptor->last_section - descriptor->first_section + 1);
        if (section - descriptor->first_section < (sint32)extent / 2)
            light_transition_begin(object, descriptor, extent << 9);
        else
            light_transition_end(object, descriptor, extent << 9);
        return;
    }
    else
        return;
    light_apply_object(&vehicle_orientation[(object - 0x80066D14u) / 952u].transform);
}

extern sint32 draft_agent3_missing_800437EC(uint32 angle);
extern sint32 draft_agent3_missing_8004388C(uint32 angle);

static void light_camera_translation(const sint32 position[3])
{
    uint32 i, high[3], low[3], product[3];
    for (i = 0u; i < 5u; ++i)
        xport_gte_write_control(i, xport_load_le32((const uint8 *)&geometry.view_rot + 0u + i * 4u));
    for (i = 0u; i < 3u; ++i)
    {
        uint32 value = (uint32)position[i], magnitude = (sint32)value < 0 ? 0u - value : value;
        high[i] = (uint32)((sint32)magnitude >> 15);
        low[i] = magnitude & 32767u;
        if ((sint32)value < 0)
        {
            high[i] = 0u - high[i];
            low[i] = 0u - low[i];
        }
        xport_gte_write_data(9u + i, high[i]);
    }
    xport_gte_execute(0x41E012u);
    for (i = 0u; i < 3u; ++i)
        product[i] = xport_gte_read_data(25u + i);
    for (i = 0u; i < 3u; ++i)
        xport_gte_write_data(9u + i, low[i]);
    xport_gte_execute(0x49E012u);
    for (i = 0u; i < 3u; ++i)
        geometry.object_view.t[i] = (sint32)(xport_gte_read_data(25u + i) + (product[i] << 3));
    for (i = 0u; i < 3u; ++i)
        xport_gte_write_control(5u + i, (uint32)geometry.object_view.t[i]);
}

static void light_vertex(uint32 index, const sint16 vertex[3])
{
    xport_gte_write_data(index * 2u, (uint32)(uint16)vertex[0] | ((uint32)(uint16)vertex[1] << 16));
    xport_gte_write_data(index * 2u + 1u, (uint16)vertex[2]);
}

static void light_project_quads(uint32 packet, const sint16 points[6][3])
{
    uint32 pass;
    uint32 i;
    uint32 depth;
    uint8 *ot;
    for (pass = 0u; pass < 2u; ++pass, packet += 40u)
    {
        for (i = 0u; i < 3u; ++i)
            light_vertex(i, points[pass * 2u + i]);
        xport_gte_execute(0x280030u);
        for (i = 0u; i < 3u; ++i)
            w_u32(packet + 8u + i * 8u, xport_gte_read_data(12u + i));
        light_vertex(0u, points[pass * 2u + 3u]);
        xport_gte_execute(0x180001u);
        w_u32(packet + 32u, xport_gte_read_data(14u));
        xport_gte_execute(0x168002Eu);
        depth = xport_gte_read_data(7u);
        if ((sint32)depth > 0 && (sint32)depth < (sint32)frame_state.ot_entries)
        {
            ot = (uint8 *)((uintptr_t)((uint8 *)frame_state.current->ot) + (intptr_t)(sint32)(uint32)(depth * 4u));
            w_u32(packet, (L32(packet) & 0xFF000000u) | (xport_load_le32(ot) & 0xFFFFFFu));
            xport_store_le32(ot, (xport_load_le32(ot) & 0xFF000000u) | (packet & 0xFFFFFFu));
        }
    }
}

void game_8009F030(uint32 player)
{
    uint32 packet = L32(0x800C0A18u + frame_state.buffer_index * 4u) + player * 80u, i, j;
    uint32 values[4][3], center[3];
    sint16 points[6][3];
    sint32 relative[3];
    for (i = 0u; i < 4u; ++i)
    {
        for (j = 0u; j < 3u; ++j)
        {
            values[i][j] = (uint32)(vehicle_ground[player].body_point[i][j] >> 8);
        }
    }
    for (j = 0u; j < 3u; ++j)
    {
        center[j] = (uint32)((sint32)(values[0][j] + values[1][j] + values[2][j] + values[3][j]) >> 2);
        points[0][j] = (sint16)(values[0][j] - center[j]);
        points[1][j] = (sint16)(values[1][j] - center[j]);
        points[4][j] = (sint16)(values[2][j] - center[j]);
        points[5][j] = (sint16)(values[3][j] - center[j]);
        points[2][j] = (sint16)((points[0][j] + points[4][j]) / 2);
        points[3][j] = (sint16)((points[1][j] + points[5][j]) / 2);
        relative[j] = (sint32)(center[j] - (uint32)geometry.view_rot.t[j]);
    }
    light_camera_translation(relative);
    light_project_quads(packet, points);
}

void game_8009F500(uint32 object)
{
    uint32 sine = (uint32)draft_agent3_missing_800437EC((uint32)(sint32)vehicle_orientation[(object - 0x80066D14u) / 952u].euler[1]);
    uint32 cosine = (uint32)draft_agent3_missing_8004388C((uint32)(sint32)vehicle_orientation[(object - 0x80066D14u) / 952u].euler[1]);
    uint32 max_x = 0u, max_z = 0u, i, j, packet = L32(0x800C0A18u + frame_state.buffer_index * 4u) + vehicle_motion[(object - 0x80066D14u) / 952u].owner * 80u;
    uint32 ax, az, bx, bz;
    sint16 points[6][3];
    sint32 relative[3];
    for (i = 0u; i < 8u; ++i)
    {
        uint32 x = (uint32)((sint32)((uint32)vehicle_ground[(object - 0x80066D14u) / 952u].body_point[i][0] - (uint32)vehicle_position[((object - 0x80066D14u) / 952u)][0]) >> 8);
        uint32 z = (uint32)((sint32)((uint32)vehicle_ground[(object - 0x80066D14u) / 952u].body_point[i][2] - (uint32)vehicle_position[((object - 0x80066D14u) / 952u)][2]) >> 8);
        uint32 a = (uint32)((sint32)(x * sine - z * cosine) >> 12), b = (uint32)((sint32)(x * cosine + z * sine) >> 12);
        if ((sint32)a < 0)
            a = 0u - a;
        if ((sint32)b < 0)
            b = 0u - b;
        if ((sint32)max_x < (sint32)a)
            max_x = a;
        if ((sint32)max_z < (sint32)b)
            max_z = b;
    }
    if (!vehicle_ground[(object - 0x80066D14u) / 952u].normal[1])
        return;
    ax = max_x * sine;
    az = max_x * cosine;
    bx = max_z * cosine;
    bz = max_z * sine;
    points[0][0] = (sint16)((sint32)(ax + bx) >> 12);
    points[0][2] = (sint16)((sint32)((0u - az) + bz) >> 12);
    points[1][0] = (sint16)((sint32)((0u - ax) + bx) >> 12);
    points[1][2] = (sint16)((sint32)(az + bz) >> 12);
    points[4][0] = (sint16)((sint32)(ax - bx) >> 12);
    points[4][2] = (sint16)((sint32)((0u - az) - bz) >> 12);
    points[5][0] = (sint16)((sint32)((0u - ax) - bx) >> 12);
    points[5][2] = (sint16)((sint32)(az - bz) >> 12);
    for (i = 0u; i < 6u; ++i)
        if (i != 2u && i != 3u)
        {
            uint32 numerator = 0u - ((uint32)(sint32)points[i][0] * (uint32)(sint32)vehicle_ground[(object - 0x80066D14u) / 952u].normal[0] + (uint32)(sint32)points[i][2] * (uint32)(sint32)vehicle_ground[(object - 0x80066D14u) / 952u].normal[2]);
            points[i][1] = (sint16)light_div(numerator, (uint32)(sint32)vehicle_ground[(object - 0x80066D14u) / 952u].normal[1]);
        }
    for (j = 0u; j < 3u; ++j)
    {
        points[2][j] = (sint16)((points[0][j] + points[4][j]) / 2);
        points[3][j] = (sint16)((points[1][j] + points[5][j]) / 2);
    }
    relative[0] = (sint32)((uint32)((sint32)(uint32)vehicle_position[((object - 0x80066D14u) / 952u)][0] >> 8) - (uint32)geometry.view_rot.t[0]);
    relative[1] = (sint32)((uint32)((sint32)L32(object + 824u) >> 8) - (uint32)geometry.view_rot.t[1]);
    relative[2] = (sint32)((uint32)((sint32)(uint32)vehicle_position[((object - 0x80066D14u) / 952u)][2] >> 8) - (uint32)geometry.view_rot.t[2]);
    light_camera_translation(relative);
    light_project_quads(packet, points);
}
