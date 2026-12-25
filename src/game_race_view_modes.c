#include "draft_signatures.h"
#include <stdio.h>
#include <stdlib.h>

CAMERA_SCRIPTS camera_scripts;

uint32 camera_select_script(uint32 object, uint32 port)
{
    if (port >= 2u)
        abort();
    uint32 offset = port * 4u, old = race_camera[port].script_idx, index = 0u;
    const TRACK_VERTEX *vertex;
    uint32 count = camera_scripts.count, mode, result;
    const TRACK_SECTION *section;
    const CAMERA_SCRIPT *record;
    sint32 track = (sint16)(uint16)vehicle_track[(((object) - 0x80066D14u) / 952u)].section;
    while ((sint32)index < (sint32)count)
    {
        record = camera_scripts.row + index;
        if (track >= (sint32)record->first_section && track <= (sint32)record->last_section)
        {
            race_camera[port].script_idx = index;
            break;
        }
        ++index;
    }
    index = race_camera[port].script_idx;
    result = index * 16u;
    if (old == index)
        return result;
    record = camera_scripts.row + index;
    race_camera[port].path_vertex = record->vertex;
    race_camera[port].section_idx = record->section;
    section = track_section(record->section);
    vertex = track_vertex((section->first_vertex + record->vertex));
    race_camera[port].static_x = ((uint32)(sint32)vertex->coord[0] + section->origin[0]) << 8;
    race_camera[port].static_z = ((uint32)(sint32)vertex->coord[2] + section->origin[2]) << 8;
    race_camera[port].onboard = 0u;
    race_camera[port].static_height = record->height;
    mode = record->mode;
    race_camera[port].script_mode = mode;
    if (mode >= 11u)
        return mode * 4u;
    result = mode * 4u;
    switch (mode)
    {
        case 0u:
            race_camera[port].rear_angle = 0u;
            race_camera[port].zoom_factor = 20000u;
            result = 20000u;
            break;
        case 1u:
        case 2u:
            race_camera[port].rear_angle = 0u;
            race_camera[port].offset.vx = (sint16)((uint16)(mode == 1u ? 512 : -512));
            race_camera[port].offset.vy = (sint16)(196u);
            race_camera[port].offset.vz = (sint16)((uint16)-1024);
            result = (uint32)-1024;
            break;
        case 3u:
            race_camera[port].rear_angle = 0u;
            result = offset;
            break;
        case 4u:
        case 5u:
        case 9u:
        case 10u:
            result = record->height;
            race_camera[port].static_height = result;
            break;
        case 6u:
            race_camera[port].rear_angle = 0u;
            race_camera[port].zoom_factor = 20000u;
            race_camera[port].path_time = 0u;
            race_camera[port].path_step = record->step;
            result = record->pattern;
            race_camera[port].path_pattern = result;
            break;
        case 7u:
        case 8u:
            if (mode == 7u)
                race_camera[port].rear_angle = 0u;
            race_camera[port].offset.vx = (sint16)(0u);
            race_camera[port].offset.vy = (sint16)((uint16)-200);
            race_camera[port].offset.vz = (sint16)(0u);
            result = 1u;
            race_camera[port].onboard = result;
            break;
    }
    return result;
}

static uint32 mode_shift(uint32 word)
{
    if ((sint32)word < 0)
        word += 4095u;
    return (uint32)((sint32)word >> 12);
}

static void mode_static_position(uint32 port)
{
    if (port >= 2u)
        abort();
    sint32 *camera = race_camera[port].pos;
    const TRACK_SECTION *section = track_section(race_camera[port].section_idx);
    const TRACK_VERTEX *vertex = track_vertex((section->first_vertex + race_camera[port].static_vertex));
    camera[0] = (sint32)(race_camera[port].static_x);
    camera[1] = (sint32)((section->origin[1] + (uint32)(sint32)vertex->coord[1] + race_camera[port].static_height) << 8);
    camera[2] = (sint32)(race_camera[port].static_z);
}

static uint32 mode_look_zoom(uint32 object, uint32 port)
{
    if (port >= 2u)
        abort();
    sint32 target[3];
    uint32 i, sum = 0u, distance, product, result;
    sint32 *camera = race_camera[port].pos;
    for (i = 0u; i < 3u; ++i)
        target[i] = (sint32)(uint32)vehicle_position[((object - 0x80066D14u) / 952u)][i];
    camera_set_pos(camera);
    camera_look_at(target, race_camera[port].look_angle);
    for (i = 0u; i < 3u; ++i)
    {
        uint32 delta = (uint32)((sint32)((uint32)camera[i] - (uint32)target[i]) >> 10);
        sum += delta * delta;
    }
    distance = race_sqrt(sum) * 4u;
    product = distance * race_camera[port].zoom_factor;
    race_camera[port].zoom_distance = distance;
    result = mode_shift(product);
    race_camera[port].zoom = result;
    if ((sint32)result < 4096)
        result = 4096u;
    else if ((sint32)result > 20000)
        result = 20000u;
    race_camera[port].zoom = result;
    projection_state.scale = result;
    return result;
}

static uint32 camera_static_zoom(uint32 object, uint32 port)
{
    mode_static_position(port);
    return mode_look_zoom(object, port);
}

static uint32 camera_static_look(uint32 object, uint32 port)
{
    if (port >= 2u)
        abort();
    sint32 target[3];
    uint32 i;
    mode_static_position(port);
    for (i = 0u; i < 3u; ++i)
        target[i] = (sint32)(uint32)vehicle_position[((object - 0x80066D14u) / 952u)][i];
    target[1] = (sint32)((uint32)target[1] + race_camera[port].look_height);
    camera_set_pos(race_camera[port].pos);
    return camera_look_at(target, race_camera[port].look_angle);
}

static uint32 camera_attached(uint32 object, uint32 port)
{
    if (port >= 2u)
        abort();
    sint16 angles[3];
    uint32 i, result;
    sint32 *camera = race_camera[port].pos;
    angles[0] = (sint16)((uint16)vehicle_orientation[(object - 0x80066D14u) / 952u].euler[0] + 2048u);
    angles[1] = (sint16)(2048u - (uint16)vehicle_orientation[(object - 0x80066D14u) / 952u].euler[1]);
    angles[2] = (sint16)(0u - (uint16)vehicle_orientation[(object - 0x80066D14u) / 952u].euler[2]);
    camera_set_angles(angles);
    SetRotMatrix(&vehicle_orientation[(object - 0x80066D14u) / 952u].transform);
    xport_gte_write_data(0u, ((uint32)(uint16)race_camera[port].offset.vx | ((uint32)(uint16)race_camera[port].offset.vy << 16)));
    xport_gte_write_data(1u, ((uint32)(uint16)race_camera[port].offset.vz | ((uint32)(uint16)race_camera[port].offset.pad << 16)));
    xport_gte_execute(0x486012u);
    for (i = 0u; i < 3u; ++i)
        camera[i] = (sint32)(xport_gte_read_data(25u + i));
    for (i = 0u; i < 3u; ++i)
        camera[i] = (sint32)(((uint32)camera[i] << 8) + (uint32)vehicle_position[((object - 0x80066D14u) / 952u)][i]);
    camera_set_pos(camera);
    camera_set_angles(angles);
    result = (uint32)(sint32)(sint16)(uint16)vehicle_track[(((object) - 0x80066D14u) / 952u)].section;
    race_camera[port].section_idx = result;
    return result;
}

static uint32 camera_path(uint32 object, uint32 port, uint32 pattern)
{
    if (port >= 2u)
        abort();
    static const sint16 patterns[5][4][2] = {
        {{-1, 0}, {0, 0}, {40, 0}, {41, 0}},
        {{-1, 0}, {0, 0}, {40, 4}, {41, 4}},
        {{-1, 0}, {0, 0}, {40, -4}, {41, -4}},
        {{-1, 0}, {0, 0}, {10, 4}, {11, 4}},
        {{-1, 0}, {0, 0}, {10, 4}, {11, 4}},
    };
    uint32 points[4][3];
    uint32 time = race_camera[port].path_time, step = race_camera[port].path_step;
    const TRACK_SECTION *section;
    const TRACK_VERTEX *vertex;
    uint32 i;
    CAMERA_CURVE *curve = &race_camera[port].curve;
    sint32 *camera = race_camera[port].pos;
    if (pattern >= 5u)
    {
        draft_agent1_missing_diagnostic("Original camera pattern outside local table: %u\n", pattern);
        abort();
    }
    time = (sint32)time < (sint32)(4095u - step) ? time + step : 4095u;
    race_camera[port].path_time = time;
    for (i = 0u; i < 4u; ++i)
    {
        uint32 section_delta = (uint32)(sint32)patterns[pattern][i][0];
        uint32 vertex_delta = (uint32)(sint32)patterns[pattern][i][1];
        section = track_section((race_camera[port].section_idx + section_delta));
        vertex = track_vertex((section->first_vertex + race_camera[port].path_vertex + vertex_delta));
        points[i][0] = (((uint32)(sint32)vertex->coord[0] + section->origin[0]) << 8);
        points[i][2] = (((uint32)(sint32)vertex->coord[2] + section->origin[2]) << 8);
        points[i][1] = (((uint32)(sint32)vertex->coord[1] + section->origin[1] + race_camera[port].static_height) << 8);
    }
    camera_build_curve(curve, points);
    camera_evaluate_curve(curve, time, camera);
    return mode_look_zoom(object, port);
}

uint32 camera_run_script(uint32 object, uint32 port)
{
    if (port >= 2u)
        abort();
    uint32 mode = race_camera[port].script_mode, result;
    switch (mode)
    {
        case 0u:
            camera_static_zoom(object, port);
            break;
        case 1u:
        case 2u:
            projection_state.scale = 4096u;
            camera_attached(object, port);
            break;
        case 3u:
            projection_state.scale = 4096u;
            camera_static_look(object, port);
            break;
        case 4u:
        case 5u:
            projection_state.scale = 4096u;
            race_camera[port].rear_angle = race_camera[port].rear_angle + (mode == 4u ? 8u : (uint32)-8);
            camera_follow(object, 1u, port);
            break;
        case 6u:
            camera_path(object, port, race_camera[port].path_pattern);
            break;
        case 7u:
        case 8u:
            projection_state.scale = 4096u;
            if (mode == 8u)
                race_camera[port].rear_angle = 2048u;
            camera_onboard(object, port);
            break;
        case 9u:
        case 10u:
            projection_state.scale = 4096u;
            race_camera[port].rear_angle = mode == 9u ? 2048u : 0u;
            camera_follow(object, 1u, port);
            break;
    }
    result = projection_state.scale;
    if (race_camera[port].prev_scale != result)
    {
        projection_update_frustum();
        result = projection_state.scale;
    }
    race_camera[port].prev_scale = result;
    return result;
}

/* Full original MIPS and complete canonical pseudocode 800388AC */
uint32 camera_init_scripts(const uint8 *metadata)
{
    FUNCTION_MARKER(0x800388ACu, "SLUS_009.69");
    uint32 count = 0u, track, lateral, value, random;
    uint32 decode_index, sentinel;
    for (decode_index = 0u; decode_index < 50u; ++decode_index)
    {
        CAMERA_SCRIPT *decoded = camera_scripts.row + decode_index;
        const uint8 *source = metadata + 1800u + decode_index * 16u;
        decoded->mode = xport_load_le16(source);
        decoded->first_section = xport_load_le16(source + 2u);
        decoded->last_section = xport_load_le16(source + 4u);
        decoded->section = xport_load_le16(source + 6u);
        decoded->vertex = xport_load_le16(source + 8u);
        decoded->height = xport_load_le16(source + 10u);
        decoded->pattern = xport_load_le16(source + 12u);
        decoded->step = xport_load_le16(source + 14u);
    }
    for (sentinel = 0u; sentinel < 50u; ++sentinel)
    {
        if (camera_scripts.row[sentinel].mode == 0xFFFFu)
            break;
    }
    if (sentinel == 50u)
        abort();
    race_camera[0].script_idx = 0u;
    race_camera[1].script_idx = 0u;
    race_camera[0].prev_scale = 0xFFFFFFFFu;
    race_camera[1].prev_scale = 0xFFFFFFFFu;
    camera_scripts.count = 0u;
    if (camera_scripts.row[0].mode != 0xFFFFu)
    {
        do
        {
            count = camera_scripts.count + 1u;
            value = camera_scripts.row[count].mode;
            camera_scripts.count = count;
        } while (value != 0xFFFFu);
    }
    track = camera_scripts.row[0].section;
    lateral = camera_scripts.row[0].vertex;
    race_camera[1].path_vertex = lateral;
    race_camera[0].path_vertex = lateral;
    race_camera[1].section_idx = track;
    race_camera[0].section_idx = track;
    if (!race_config.track_kind)
    {
        const TRACK_SECTION *record = track_section(track);
        const TRACK_VERTEX *vertex = track_vertex((record->first_vertex + lateral));
        value = ((uint32)(sint32)vertex->coord[0] + record->origin[0]) << 8;
        race_camera[1].static_x = value;
        race_camera[0].static_x = value;
        value = ((uint32)(sint32)vertex->coord[2] + record->origin[2]) << 8;
        race_camera[1].static_z = value;
        race_camera[0].static_z = value;
    }
    value = camera_scripts.row[0].height;
    race_camera[1].script_mode = 0u;
    race_camera[0].script_mode = 0u;
    race_camera[1].static_height = value;
    race_camera[0].static_height = value;
    random = randPSX();
    race_camera[0].zoom_factor = (uint32)((int32_t)random % 10000) + 10000u;
    random = randPSX();
    race_camera[0].path_step = 8u;
    race_camera[1].path_step = 8u;
    race_camera[0].path_time = 0u;
    race_camera[1].path_time = 0u;
    count = camera_scripts.count;
    race_camera[1].zoom_factor = (uint32)((int32_t)random % 10000) + 10000u;
    if ((int32_t)count < 2 || (int32_t)race_config.level >= 24)
    {
        race_camera[0].script_mode = 4u;
        race_camera[1].script_mode = 4u;
    }
    return 4u;
}
