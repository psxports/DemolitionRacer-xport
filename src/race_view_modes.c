#include "game.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef char CAMERA_SCRIPT_SIZE_CHECK[sizeof(CAMERA_SCRIPT) == 16 ? 1 : -1];
CAMERA_SCRIPTS camera_scripts;

uint32 camera_select_script(uint32 vehicle, uint32 port)
{
    XASSERT(port < 2);
    uint32 offset = port * 4, old = race_camera[port].script_idx, index = 0;
    const TRACK_VERTEX *vertex;
    uint32 count = camera_scripts.count, mode, result;
    const TRACK_SECTION *section;
    const CAMERA_SCRIPT *record;
    sint32 track = vehicle_track[vehicle].section;
    while ((sint32)index < (sint32)count)
    {
        record = camera_scripts.row + index;
        if (track >= record->first_section && track <= record->last_section)
        {
            race_camera[port].script_idx = index;
            break;
        }
        ++index;
    }
    index = race_camera[port].script_idx;
    result = index * 16;
    if (old == index)
        return result;
    record = camera_scripts.row + index;
    race_camera[port].path_vertex = record->vertex;
    race_camera[port].section_idx = record->section;
    section = track_section(record->section);
    vertex = track_vertex(section->first_vertex + record->vertex);
    race_camera[port].static_x = (vertex->coord[0] + section->origin[0]) << 8;
    race_camera[port].static_z = (vertex->coord[2] + section->origin[2]) << 8;
    race_camera[port].onboard = 0;
    race_camera[port].static_height = record->height;
    mode = record->mode;
    race_camera[port].script_mode = mode;
    if (mode >= 11)
        return mode * 4;
    result = mode * 4;
    switch (mode)
    {
        case 0u:
            race_camera[port].rear_angle = 0;
            race_camera[port].zoom_factor = 20000;
            result = 20000;
            break;
        case 1u:
        case 2u:
            race_camera[port].rear_angle = 0;
            race_camera[port].offset.vx = (sint16)(mode == 1 ? 512 : -512);
            race_camera[port].offset.vy = (sint16)196;
            race_camera[port].offset.vz = (sint16)-1024;
            result = -1024;
            break;
        case 3u:
            race_camera[port].rear_angle = 0;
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
            race_camera[port].rear_angle = 0;
            race_camera[port].zoom_factor = 20000;
            race_camera[port].path_time = 0;
            race_camera[port].path_step = record->step;
            result = record->pattern;
            race_camera[port].path_pattern = result;
            break;
        case 7u:
        case 8u:
            if (mode == 7)
                race_camera[port].rear_angle = 0;
            race_camera[port].offset.vx = (sint16)0;
            race_camera[port].offset.vy = (sint16)-200;
            race_camera[port].offset.vz = (sint16)0;
            result = 1;
            race_camera[port].onboard = result;
            break;
    }
    return result;
}

static uint32 mode_shift(uint32 word)
{
    if ((sint32)word < 0)
        word += 4095;
    return (uint32)((sint32)word >> 12);
}

static void mode_static_position(uint32 port)
{
    XASSERT(port < 2);
    sint32 *camera = race_camera[port].pos.component;
    const TRACK_SECTION *section = track_section(race_camera[port].section_idx);
    const TRACK_VERTEX *vertex = track_vertex(section->first_vertex + race_camera[port].static_vertex);
    camera[0] = race_camera[port].static_x;
    camera[1] = (section->origin[1] + vertex->coord[1] + race_camera[port].static_height) << 8;
    camera[2] = race_camera[port].static_z;
}

static uint32 mode_look_zoom(uint32 vehicle, uint32 port)
{
    XASSERT(port < 2);
    sint32 target[3];
    uint32 i, sum = 0, distance, product, result;
    sint32 *camera = race_camera[port].pos.component;
    for (i = 0; i < 3; ++i)
    {
        target[i] = (uint32)vehicle_position[vehicle].component[i];
    }
    camera_set_pos(camera);
    camera_look_at(target, race_camera[port].look_angle);
    for (i = 0; i < 3; ++i)
    {
        uint32 delta = (sint32)((uint32)camera[i] - (uint32)target[i]) >> 10;
        sum += delta * delta;
    }
    distance = race_sqrt(sum) * 4;
    product = distance * race_camera[port].zoom_factor;
    race_camera[port].zoom_distance = distance;
    result = mode_shift(product);
    race_camera[port].zoom = result;
    if ((sint32)result < 4096)
        result = 4096;
    else if ((sint32)result > 20000)
        result = 20000;
    race_camera[port].zoom = result;
    projection_state.scale = result;
    return result;
}

static uint32 camera_static_zoom(uint32 vehicle, uint32 port)
{
    mode_static_position(port);
    return mode_look_zoom(vehicle, port);
}

static uint32 camera_static_look(uint32 vehicle, uint32 port)
{
    XASSERT(port < 2);
    sint32 target[3];
    uint32 i;
    mode_static_position(port);
    for (i = 0; i < 3; ++i)
    {
        target[i] = (uint32)vehicle_position[vehicle].component[i];
    }
    target[1] += race_camera[port].look_height;
    camera_set_pos(race_camera[port].pos.component);
    return camera_look_at(target, race_camera[port].look_angle);
}

static uint32 camera_attached(uint32 vehicle, uint32 port)
{
    XASSERT(port < 2);
    sint16 angles[3];
    uint32 i, result;
    sint32 *camera = race_camera[port].pos.component;
    angles[0] = (sint16)((uint16)vehicle_orientation[vehicle].euler.x + 2048u);
    angles[1] = (sint16)(2048u - (uint16)vehicle_orientation[vehicle].euler.y);
    angles[2] = (sint16)(0u - (uint16)vehicle_orientation[vehicle].euler.z);
    camera_set_angles(angles);
    SetRotMatrix(&vehicle_orientation[vehicle].transform);
    xport_gte_write_data(0, ((uint16)race_camera[port].offset.vx) | (uint32)(uint16)race_camera[port].offset.vy << 16);
    xport_gte_write_data(1, ((uint16)race_camera[port].offset.vz) | (uint32)(uint16)race_camera[port].offset.pad << 16);
    xport_gte_execute(0x486012);
    for (i = 0; i < 3; ++i)
    {
        camera[i] = xport_gte_read_data(25 + i);
    }
    for (i = 0; i < 3; ++i)
    {
        camera[i] = ((uint32)camera[i] << 8) + (uint32)vehicle_position[vehicle].component[i];
    }
    camera_set_pos(camera);
    camera_set_angles(angles);
    result = (sint32)vehicle_track[vehicle].section;
    race_camera[port].section_idx = result;
    return result;
}

static uint32 camera_path(uint32 vehicle, uint32 port, uint32 pattern)
{
    XASSERT(port < 2);
    static const sint16 patterns[5][4][2] = {
        {{-1, 0}, {0, 0}, {40, 0},  {41, 0} },
        {{-1, 0}, {0, 0}, {40, 4},  {41, 4} },
        {{-1, 0}, {0, 0}, {40, -4}, {41, -4}},
        {{-1, 0}, {0, 0}, {10, 4},  {11, 4} },
        {{-1, 0}, {0, 0}, {10, 4},  {11, 4} },
    };
    uint32 points[4][3];
    uint32 time = race_camera[port].path_time, step = race_camera[port].path_step;
    const TRACK_SECTION *section;
    const TRACK_VERTEX *vertex;
    uint32 i;
    CAMERA_CURVE *curve = &race_camera[port].curve;
    sint32 *camera = race_camera[port].pos.component;
    XASSERT(pattern < 5);
    time = (sint32)time < (sint32)(4095 - step) ? time + step : 4095;
    race_camera[port].path_time = time;
    for (i = 0; i < 4; ++i)
    {
        uint32 vertex_delta = patterns[pattern][i][1];
        section = track_section(race_camera[port].section_idx + patterns[pattern][i][0]);
        vertex = track_vertex(section->first_vertex + race_camera[port].path_vertex + vertex_delta);
        points[i][0] = (vertex->coord[0] + section->origin[0]) << 8;
        points[i][2] = (vertex->coord[2] + section->origin[2]) << 8;
        points[i][1] = (vertex->coord[1] + section->origin[1] + race_camera[port].static_height) << 8;
    }
    camera_build_curve(curve, points);
    camera_evaluate_curve(curve, time, camera);
    return mode_look_zoom(vehicle, port);
}

uint32 camera_run_script(uint32 vehicle, uint32 port)
{
    XASSERT(port < 2);
    uint32 mode = race_camera[port].script_mode, result;
    switch (mode)
    {
        case 0u:
            camera_static_zoom(vehicle, port);
            break;
        case 1u:
        case 2u:
            projection_state.scale = 4096;
            camera_attached(vehicle, port);
            break;
        case 3u:
            projection_state.scale = 4096;
            camera_static_look(vehicle, port);
            break;
        case 4u:
        case 5u:
            projection_state.scale = 4096;
            race_camera[port].rear_angle = race_camera[port].rear_angle + (mode == 4 ? 8 : (uint32)-8);
            camera_follow(vehicle, 1, port);
            break;
        case 6u:
            camera_path(vehicle, port, race_camera[port].path_pattern);
            break;
        case 7u:
        case 8u:
            projection_state.scale = 4096;
            if (mode == 8)
                race_camera[port].rear_angle = 2048;
            camera_onboard(vehicle, port);
            break;
        case 9u:
        case 10u:
            projection_state.scale = 4096;
            race_camera[port].rear_angle = mode == 9 ? 2048 : 0;
            camera_follow(vehicle, 1, port);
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
    FUNCTION_MARKER(0x800388AC, "SLUS_009.69");
    uint32 count = 0, track, lateral, value, random;
    uint32 sentinel;
    memcpy(camera_scripts.row, metadata + 1800, sizeof(camera_scripts.row));
    for (sentinel = 0; sentinel < 50; ++sentinel)
    {
        if (camera_scripts.row[sentinel].mode == 0xFFFF)
            break;
    }
    XASSERT(sentinel != 50);
    race_camera[0].script_idx = 0;
    race_camera[1].script_idx = 0;
    race_camera[0].prev_scale = 0xFFFFFFFF;
    race_camera[1].prev_scale = 0xFFFFFFFF;
    camera_scripts.count = 0;
    if (camera_scripts.row[0].mode != 0xFFFF)
    {
        do
        {
            count = camera_scripts.count + 1;
            value = camera_scripts.row[count].mode;
            camera_scripts.count = count;
        } while (value != 0xFFFF);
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
        const TRACK_VERTEX *vertex = track_vertex(record->first_vertex + lateral);
        value = (vertex->coord[0] + record->origin[0]) << 8;
        race_camera[1].static_x = value;
        race_camera[0].static_x = value;
        value = (vertex->coord[2] + record->origin[2]) << 8;
        race_camera[1].static_z = value;
        race_camera[0].static_z = value;
    }
    value = camera_scripts.row[0].height;
    race_camera[1].script_mode = 0;
    race_camera[0].script_mode = 0;
    race_camera[1].static_height = value;
    race_camera[0].static_height = value;
    random = randPSX();
    race_camera[0].zoom_factor = (sint32)random % 10000 + 10000u;
    random = randPSX();
    race_camera[0].path_step = 8;
    race_camera[1].path_step = 8;
    race_camera[0].path_time = 0;
    race_camera[1].path_time = 0;
    count = camera_scripts.count;
    race_camera[1].zoom_factor = (sint32)random % 10000 + 10000u;
    if ((sint32)count < 2 || (sint32)race_config.level >= 24)
    {
        race_camera[0].script_mode = 4;
        race_camera[1].script_mode = 4;
    }
    return 4;
}
