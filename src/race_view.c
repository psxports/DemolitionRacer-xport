#include "game.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

RACE_CAMERA race_camera[2];
CAMERA_INTRO camera_intro_state;
CAMERA_PRESET camera_presets[5];

static uint32 view_product256(uint32 left, uint32 right)
{
    return (uint32)((sint32)(left * right) / 256);
}

uint32 camera_onboard(uint32 vehicle, uint32 port)
{
    XASSERT(port < 2);
    sint16 angles[3];
    uint32 i, result;
    sint32 *camera = race_camera[port].pos.component;
    angles[0] = (sint16)((uint16)vehicle_orientation[vehicle].euler.x + 2048u);
    angles[1] = (sint16)(race_camera[port].rear_angle + 2048 - (uint16)vehicle_orientation[vehicle].euler.y);
    angles[2] = (sint16)(0u - (uint16)vehicle_orientation[vehicle].euler.z);
    race_camera[port].yaw = angles[1];
    SetRotMatrix(&geometry.camera_rot);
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

void camera_build_curve(CAMERA_CURVE *curve, const uint32 points[4][3])
{
    /* SLUS_009.69 cubic basis at 0x8005F2B8 */
    static const sint32 basis[4][4] = {
        {-1, 3,  -3, 1 },
        {2,  -5, 4,  -1},
        {-1, 0,  1,  0 },
        {0,  2,  0,  0 },
    };
    uint32 axis, row, point;
    sint32 relative[4][3];
    for (axis = 0; axis < 3; ++axis)
    {
        curve->origin.bits[axis] = points[1][axis];
        for (point = 0; point < 4; ++point)
        {
            relative[point][axis] = (sint32)(points[point][axis] - points[1][axis]) >> 8;
        }
    }
    for (row = 0; row < 4; ++row)
    {
        for (axis = 0; axis < 3; ++axis)
        {
            uint32 sum = 0;
            for (point = 0; point < 4; ++point)
            {
                sum += basis[row][point] * (uint32)relative[point][axis];
            }
            curve->coeff[row][axis] = (sint32)sum / 2;
        }
    }
}

void camera_evaluate_curve(const CAMERA_CURVE *curve, uint32 time, sint32 camera[3])
{
    uint32 square = (sint32)(time * time) >> 12;
    uint32 axis;
    for (axis = 0; axis < 3; ++axis)
    {
        uint32 value = (((sint32)(curve->coeff[0][axis] * ((sint32)(square * time) >> 12) + curve->coeff[1][axis] * square + curve->coeff[2][axis] * time) >> 12) + curve->coeff[3][axis]) << 8;
        camera[axis] = value + curve->origin.bits[axis];
    }
}

static uint32 camera_intro(uint32 vehicle, uint32 port)
{
    XASSERT(port < 2);
    uint32 i;
    const sint32 *origin = vehicle_position[vehicle].component;
    CAMERA_CURVE *curve = &race_camera[port].curve;
    uint32 intro_points[4][3];
    sint32 *camera = race_camera[port].pos.component;
    uint32 count = race_config.vehicle_count, index, time;
    sint32 target[3];
    for (i = 0; i < 3; ++i)
    {
        target[i] = (uint32)origin[i];
    }
    for (i = 0; i < 3; ++i)
    {
        uint32 delta = i == 0 ? 180000 : 250000;
        intro_points[3][i] = origin[i] + delta;
        intro_points[2][i] = origin[i] + delta;
    }
    index = (uint32)((sint32)count / 4) + (uint32)((sint32)count / 2);
    for (i = 0; i < 3; ++i)
    {
        intro_points[1][i] = vehicle_position[index].component[i] + (i == 1 ? 250000 : 0u);
    }
    for (i = 0; i < 3; ++i)
    {
        intro_points[0][i] = vehicle_position[count - 1].component[i] + (i == 1 ? 250000 : 0u);
    }
    target[1] += 50000u;
    camera_build_curve(curve, intro_points);
    time = camera_intro_state.time;
    camera_intro_state.previous_time = time;
    if ((sint32)time < 4096)
        camera_intro_state.time = time + camera_intro_state.step;
    camera_evaluate_curve(curve, time, camera);
    camera_set_pos(camera);
    return camera_look_at(target, race_camera[port].look_angle);
}

static uint32 view_div(uint32 numerator, uint32 denominator)
{
    XASSERT(denominator && (denominator != 0xFFFFFFFF || numerator != 0x80000000));
    return (uint32)((sint32)numerator / (sint32)denominator);
}

static uint32 camera_adjust_terrain(uint32 vehicle, uint32 angle, uint32 port)
{
    const uint32 boundary_margin = 300, ground_clearance = 100;
    XASSERT(port < 2);
    /* Original local state fields are undefined; native initialization uses zero */
    TRACK_LOCATION states[3] =
        {
            {0},
        },
                   *state;
    sint32 positions[3][3] =
        {
            {0},
        },
           height;
    sint16 angles[3], matrix[16];
    SVECTOR vertex = {0};
    VECTOR normal = {0};
    uint32 i, c = rcos((sint32)angle), s = rsin((sint32)angle);
    const TRACK_SECTION *record;
    const TRACK_VERTEX *first = NULL, *second = NULL;
    uint32 vertical = race_camera[port].target_look_height, relative, length, boundary = 0, correction = 0, result;
    positions[0][0] = vehicle_position[vehicle].x + (s << 5);
    positions[0][2] = vehicle_position[vehicle].z + (c << 5);
    positions[1][0] = vehicle_position[vehicle].x - (c << 5);
    positions[1][2] = vehicle_position[vehicle].z + (s << 5);
    positions[2][0] = vehicle_position[vehicle].x + (c << 5);
    positions[2][2] = vehicle_position[vehicle].z - (s << 5);
    for (i = 0; i < 3; ++i)
    {
        uint16 section = vehicle_track[vehicle].section;
        states[i].section = (sint16)section;
        states[i].lane = vehicle_track[vehicle].lane;
        track_find(states + i, positions[i]);
        track_height(states + i, positions[i], &positions[i][1]);
    }
    angles[0] = (sint16)race_atan2(0u - ((sint32)((uint32)positions[0][1] - (uint32)((sint32)((uint32)positions[1][1] + (uint32)positions[2][1]) / 2)) >> 8), 512);
    angles[1] = (sint16)angle;
    angles[2] = (sint16)race_atan2(0u - ((sint32)((uint32)positions[1][1] - (uint32)positions[2][1]) >> 8), 1024);
    rotation_matrix_from_angles(matrix, angles);
    relative = race_camera[port].rear_angle + ((sint32)race_camera[port].yaw_q8 >> 8) - (uint32)vehicle_orientation[vehicle].euler.y;
    s = rsin((sint32)relative);
    vertex.vx = (sint16)((sint32)((sint32)race_camera[port].target_distance / 256 * s) / 4096);
    vertex.vy = (sint16)((sint32)race_camera[port].target_height / 256);
    c = rcos((sint32)relative);
    vertex.vz = (sint16)((sint32)((sint32)(0 - race_camera[port].target_distance) / 256 * c) / 4096);
    for (i = 0; i < 5; ++i)
    {
        uint32 word;
        memcpy(&word, (uint8 *)matrix + i * 4, 4);
        xport_gte_write_control(i, word);
    }
    xport_gte_write_data(0, ((uint16)vertex.vx) | (uint32)(uint16)vertex.vy << 16);
    xport_gte_write_data(1, (uint16)vertex.vz);
    xport_gte_execute(0x486012);
    vertex.vx = (sint16)xport_gte_read_data(9);
    vertex.vy = (sint16)xport_gte_read_data(10);
    vertex.vz = (sint16)xport_gte_read_data(11);
    positions[0][0] = (uint32)vehicle_position[vehicle].x + ((uint32)vertex.vx << 8);
    positions[0][2] = (uint32)vehicle_position[vehicle].z + ((uint32)vertex.vz << 8);
    state = &race_camera[port].track;
    track_find(state, positions[0]);
    {
        state->next_section = (sint16)track_map_section(state->section);
    }
    length = vertex.vx * vertex.vx + (uint32)(vertex.vz * vertex.vz);
    if (!race_config.track_kind)
    {
        sint16 section, next;
        uint32 lanes;
        section = state->section;
        next = state->next_section;
        if (track_unmap_section((uint32)vehicle_track[vehicle].next_section) != -1 && track_unmap_section(next) != -1)
        {
            sint32 a = vehicle_track[vehicle].next_section - vehicle_track[vehicle].section, b = next - section;
            if (a < 0)
                a = -a;
            if (b < 0)
                b = -b;
            if (a < 2 != b < 2)
            {
                state->section = (sint16)((uint16)next + (uint16)vehicle_track[vehicle].section - (uint16)vehicle_track[vehicle].next_section);
            }
        }
        track_height(state, positions[0], &height);
        result = (sint32)((uint32)height - (uint32)vehicle_position[vehicle].y) / 256 + ground_clearance;
        if (vertex.vy < (sint32)result)
            vertex.vy = (sint16)result;
        record = track_section(state->section);
        lanes = record->lanes & 15;
        if (!state->lane)
        {
            first = track_vertex(record->second_vertex);
            second = track_vertex(record->first_vertex);
        }
        else if (state->lane >= (sint32)(lanes - 1))
        {
            uint32 type = record->type;
            first = track_vertex(record->first_vertex + lanes + track_edge_rules[type].outer_first_bias);
            second = track_vertex(record->second_vertex + lanes + track_edge_rules[type].outer_second_bias);
        }
        if (first)
        {
            positions[0][0] >>= 8;
            positions[0][2] >>= 8;
            normal.vx = first->coord[2] - second->coord[2];
            normal.vz = second->coord[0] - first->coord[0];
            vector_normalize(&normal, &normal);
            boundary = ((sint32)((positions[0][0] - (first->coord[0] + record->origin[0])) * normal.vx + (positions[0][2] - (first->coord[2] + record->origin[2])) * normal.vz) >> 12) + boundary_margin;
        }
    }
    else
    {
        const TRACK_ARENA_SECTION *arena = track_world.arena_sections + (uint32)state->section;
        normal.vx = (uint32)arena[1].z - (uint32)arena[0].z;
        normal.vz = (uint32)arena[0].x - (uint32)arena[1].x;
        vector_normalize(&normal, &normal);
        positions[0][0] >>= 8;
        positions[0][2] >>= 8;
        boundary = ((sint32)(((uint32)positions[0][0] - (uint32)arena[0].x) * (uint32)normal.vx + ((uint32)positions[0][2] - (uint32)arena[0].z) * (uint32)normal.vz) >> 12) + boundary_margin;
    }
    if ((sint32)boundary > 0)
    {
        uint32 dx = (uint32)positions[0][0] - (uint32)(vehicle_position[vehicle].x >> 8), dz = (uint32)positions[0][2] - (uint32)(vehicle_position[vehicle].z >> 8);
        uint32 projection = (sint32)(dx * normal.vx + dz * normal.vz) >> 12, cross = dx * normal.vz - dz * normal.vx;
        uint32 distance = race_sqrt(dx * dx + dz * dz), a = view_div(projection * 255, distance), b = view_div(boundary * 255, distance);
        if ((sint32)a >= 257)
            a = 256;
        correction = b << 2;
        if ((sint32)b >= 129)
        {
            correction = view_div(((b << 8) - b * a) << 9, (b << 8) - (a << 7));
            if ((sint32)a >= 129)
            {
                uint32 delta;
                a -= 128;
                length -= (sint32)length / 256 * a;
                delta = (sint32)(race_camera[port].target_height * a) / 65536;
                vertex.vy = (sint16)((uint16)vertex.vy + delta);
                vertical = race_camera[port].target_look_height + (delta << 8);
            }
        }
        if ((sint32)cross > 0)
            correction = 0 - correction;
    }
    result = race_camera[port].yaw_bias;
    race_camera[port].yaw_bias = result + (sint32)(correction - result) / 8;
    result = race_camera[port].height;
    race_camera[port].height = result + view_product256((uint32)((sint32)(((uint32)vertex.vy << 8) - result) / 8), race_clock.step);
    result = integer_square_root(length) << 8;
    relative = race_camera[port].distance;
    race_camera[port].distance = relative + view_product256((uint32)((sint32)(result - relative) / 8), race_clock.step);
    relative = race_camera[port].look_height;
    result = relative + view_product256((uint32)((sint32)(vertical - relative) / 8), race_clock.step);
    race_camera[port].look_height = result;
    return result;
}

uint32 camera_apply_preset(const sint16 angles[3], uint32 reset, uint32 player)
{
    hd_reset_motion();
    XASSERT(player < 2);
    const CAMERA_PRESET *record;
    uint32 value, result;
    XASSERT(race_camera[player].preset_idx < 5);
    record = camera_presets + race_camera[player].preset_idx;
    race_camera[player].target_height = (uint32)(sint16)record->height << 8;
    record = camera_presets + race_camera[player].preset_idx;
    race_camera[player].target_distance = (uint32)(sint16)record->distance << 8;
    record = camera_presets + race_camera[player].preset_idx;
    race_camera[player].target_look_height = (uint32)(sint16)record->look_height << 8;
    record = camera_presets + race_camera[player].preset_idx;
    value = ((uint16)record->offset.vx) | (uint32)(uint16)record->offset.vy << 16;
    result = ((uint16)record->offset.vz) | (uint32)(uint16)record->offset.pad << 16;
    race_camera[player].offset.vx = (sint16)value;
    race_camera[player].offset.vy = (sint16)(value >> 16);
    race_camera[player].offset.vz = (sint16)result;
    race_camera[player].offset.pad = (sint16)(result >> 16);
    if (reset || race_camera[player].onboard != (uint32)(sint16)record->onboard)
    {
        race_camera[player].yaw_q8 = ((race_camera[player].heading_side << 11) + angles[1]) << 8;
        race_camera[player].height = race_camera[player].target_height;
        race_camera[player].distance = race_camera[player].target_distance;
        race_camera[player].look_height = race_camera[player].target_look_height;
    }
    value = race_config.last_local_player;
    race_camera[0].track = vehicle_track[0];
    race_camera[0].yaw_bias = 0;
    if (value)
    {
        race_camera[1].track = vehicle_track[1];
        race_camera[1].yaw_bias = 0;
    }
    record = camera_presets + race_camera[player].preset_idx;
    value = (sint32)(sint16)record->onboard;
    result = race_config.camera_rate;
    race_camera[player].lateral_offset = 0;
    race_camera[player].lateral_step = 0;
    race_camera[player].rate = result;
    race_camera[player].onboard = value;
    return result;
}

uint32 camera_follow(uint32 vehicle, uint32 update, uint32 port)
{
    XASSERT(port < 2);
    uint32 rate = race_camera[port].rate, angle, c, s;
    uint32 distance, result;
    uint32 *delta = race_camera[port].delta.bits;
    sint32 *camera = race_camera[port].pos.component;
    sint32 target[3];
    if (vehicle_motion[vehicle].recovery_mode && vehicle_ground[vehicle].airborne_mask == 15)
    {
        if ((sint32)rate >= 2)
            race_camera[port].rate = rate - 1;
    }
    else
    {
        if ((sint32)rate < (sint32)race_config.camera_rate)
        {
            ++rate;
            race_camera[port].rate = rate;
        }
        if ((sint32)race_config.camera_rate < (sint32)rate)
            race_camera[port].rate = rate - 1;
    }
    race_camera[port].heading_side = 0;
    angle = race_camera[port].rear_angle + ((sint32)(0 - race_camera[port].yaw_q8) >> 8) + race_camera[port].yaw_bias;
    race_camera[port].yaw = (uint16)angle;
    c = rcos((sint32)angle);
    s = rsin((sint32)angle);
    distance = race_camera[port].distance;
    delta[0] = view_product256((uint32)((sint32)distance / 16), s);
    delta[1] = race_camera[port].height;
    delta[2] = view_product256((uint32)((sint32)(0 - distance) / 16), c);
    camera[0] = vehicle_position[vehicle].x + delta[0] + view_product256((uint32)((sint32)race_camera[port].lateral_offset >> 8), c);
    camera[1] = vehicle_position[vehicle].y + delta[1];
    camera[2] = vehicle_position[vehicle].z + delta[2] + view_product256((uint32)((sint32)race_camera[port].lateral_offset >> 8), s);
    /* TODO: Full terrain-camera 36B9C native-vector dependency */
    camera_adjust_terrain(vehicle, (race_camera[port].heading_side << 11) + ((sint32)race_camera[port].yaw_q8 >> 8), port);
    if (update)
    {
        uint32 error = (((race_camera[port].heading_side << 11) + vehicle_orientation[vehicle].euler.y) << 8) - race_camera[port].yaw_q8;
        uint32 magnitude, factor, product;
        error &= 0xFFFFF;
        if (error > 0x7FFFF)
            error -= 0x100000;
        magnitude = (sint32)error >> 11;
        if ((sint32)magnitude < 0)
            magnitude = 0 - magnitude;
        factor = magnitude + 5;
        if ((sint32)factor < 15)
            factor = 15;
        rate = race_camera[port].rate;
        if ((sint32)rate < (sint32)factor)
            factor = rate;
        product = error * factor;
        race_camera[port].yaw_q8 = race_camera[port].yaw_q8 + view_product256((uint32)((sint32)product >> 8), race_clock.step);
    }
    target[0] = (uint32)vehicle_position[vehicle].x;
    target[1] = vehicle_position[vehicle].y + race_camera[port].look_height;
    target[2] = (uint32)vehicle_position[vehicle].z;
    camera_set_pos(camera);
    camera_look_at(target, race_camera[port].look_angle);
    result = (sint32)vehicle_track[vehicle].section;
    race_camera[port].section_idx = result;
    return result;
}

uint32 camera_update(uint32 vehicle, uint32 port)
{
    XASSERT(port < 2);
    if ((sint32)race_flow.intro_ticks > 0)
    {
        if ((sint32)race_flow.intro_ticks == 1)
            return camera_apply_preset(vehicle_orientation[vehicle].euler.component, 1, port);
        return camera_intro(vehicle, port);
    }
    if (race_flow.replay_active || race_flow.attract_active)
    {
        camera_select_script(vehicle, port);
        return camera_run_script(vehicle, port);
    }
    if (cheats.flags[CHEAT_CAMERA])
    {
        if (pad_inputs[port].buttons & 2048)
            race_camera[port].rear_angle += 32;
        if (pad_inputs[port].buttons & 1024)
            race_camera[port].rear_angle -= 32;
    }
    else
        race_camera[port].rear_angle = (pad_inputs[port].buttons & race_input.maps[port].rear_view_button) ? 2048 : 0;
    if (pad_inputs[port].pressed & race_input.maps[port].camera_button)
    {
        uint32 next = race_camera[port].preset_idx + 1;
        race_camera[port].preset_idx = (sint32)next % 5;
        camera_apply_preset(vehicle_orientation[vehicle].euler.component, 0, port);
    }
    if (race_camera[port].onboard)
        return camera_onboard(vehicle, port);
    return camera_follow(vehicle, 1, port);
}
