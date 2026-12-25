#include "draft_signatures.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define VIEW_GP 0x80064A10u

RACE_CAMERA race_camera[2];
CAMERA_INTRO camera_intro_state;
CAMERA_PRESET camera_presets[5];
extern sint32 draft_agent3_missing_800437EC(uint32 angle);
extern sint32 draft_agent3_missing_8004388C(uint32 angle);
extern uint32 camera_set_angles(const sint16 *angles);

static uint32 view_pending(uint32 target, uint32 object, uint32 port)
{
    draft_agent1_missing_diagnostic("Untranslated camera %08X: %08X %08X\n", target, object, port);
    abort();
}

static uint32 view_product256(uint32 left, uint32 right)
{
    return (uint32)((sint32)(left * right) / 256);
}

uint32 camera_onboard(uint32 object, uint32 port)
{
    if (port >= 2u)
        abort();
    sint16 angles[3];
    uint32 i, result;
    sint32 *camera = race_camera[port].pos;
    angles[0] = (sint16)((uint16)vehicle_orientation[(object - 0x80066D14u) / 952u].euler[0] + 2048u);
    angles[1] = (sint16)(race_camera[port].rear_angle + 2048u - (uint16)vehicle_orientation[(object - 0x80066D14u) / 952u].euler[1]);
    angles[2] = (sint16)(0u - (uint16)vehicle_orientation[(object - 0x80066D14u) / 952u].euler[2]);
    race_camera[port].yaw = (uint16)angles[1];
    for (i = 0u; i < 5u; ++i)
        xport_gte_write_control(i, xport_load_le32((const uint8 *)&geometry.camera_rot + 0u + i * 4u));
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

void camera_build_curve(CAMERA_CURVE *curve, const uint32 points[4][3])
{
    /* SLUS_009.69 cubic basis at 0x8005F2B8 */
    static const sint32 basis[4][4] = {
        {-1, 3, -3, 1},
        {2, -5, 4, -1},
        {-1, 0, 1, 0},
        {0, 2, 0, 0}
    };
    uint32 axis, row, point;
    sint32 relative[4][3];
    for (axis = 0u; axis < 3u; ++axis)
    {
        curve->origin[axis] = points[1][axis];
        for (point = 0u; point < 4u; ++point)
        {
            relative[point][axis] = (sint32)(points[point][axis] - points[1][axis]) >> 8;
        }
    }
    for (row = 0u; row < 4u; ++row)
    {
        for (axis = 0u; axis < 3u; ++axis)
        {
            uint32 sum = 0u;
            for (point = 0u; point < 4u; ++point)
            {
                sum += (uint32)basis[row][point] * (uint32)relative[point][axis];
            }
            curve->coeff[row][axis] = (uint32)((sint32)sum / 2);
        }
    }
}

void camera_evaluate_curve(const CAMERA_CURVE *curve, uint32 time, sint32 camera[3])
{
    uint32 square = (uint32)((sint32)(time * time) >> 12);
    uint32 cube = (uint32)((sint32)(square * time) >> 12);
    uint32 axis;
    for (axis = 0u; axis < 3u; ++axis)
    {
        uint32 sum = curve->coeff[0][axis] * cube + curve->coeff[1][axis] * square + curve->coeff[2][axis] * time;
        uint32 value = ((uint32)((sint32)sum >> 12) + curve->coeff[3][axis]) << 8;
        camera[axis] = (sint32)(value + curve->origin[axis]);
    }
}

static uint32 camera_intro(uint32 port)
{
    if (port >= 2u)
        abort();
    uint32 i;
    const sint32 *origin = vehicle_position[port];
    CAMERA_CURVE *curve = &race_camera[port].curve;
    uint32 intro_points[4][3];
    sint32 *camera = race_camera[port].pos;
    uint32 count = race_config.vehicle_count, index, time;
    sint32 target[3];
    for (i = 0u; i < 3u; ++i)
    {
        target[i] = (sint32)(uint32)origin[i];
    }
    for (i = 0u; i < 3u; ++i)
    {
        uint32 delta = i == 0u ? 180000u : 250000u;
        intro_points[3][i] = (uint32)origin[i] + delta;
        intro_points[2][i] = (uint32)origin[i] + delta;
    }
    index = (uint32)((sint32)count / 4) + (uint32)((sint32)count / 2);
    for (i = 0u; i < 3u; ++i)
    {
        intro_points[1][i] = (uint32)vehicle_position[index][i] + (i == 1u ? 250000u : 0u);
    }
    for (i = 0u; i < 3u; ++i)
    {
        intro_points[0][i] = (uint32)vehicle_position[count - 1u][i] + (i == 1u ? 250000u : 0u);
    }
    target[1] = (sint32)((uint32)target[1] + 50000u);
    camera_build_curve(curve, intro_points);
    time = camera_intro_state.time;
    camera_intro_state.previous_time = time;
    if ((sint32)time < 4096)
        camera_intro_state.time = time + camera_intro_state.step;
    camera_evaluate_curve(curve, time, camera);
    camera_set_pos(camera);
    return camera_look_at(target, race_camera[port].look_angle);
}

extern uint32 sub_80043450(uint32 x, uint32 z);

static uint32 view_div(uint32 numerator, uint32 denominator)
{
    if (!denominator || (denominator == 0xFFFFFFFFu && numerator == 0x80000000u))
    {
        draft_agent1_missing_diagnostic("Original camera division exception\n");
        abort();
    }
    return (uint32)((sint32)numerator / (sint32)denominator);
}

static uint32 camera_adjust_terrain(uint32 object, uint32 angle, uint32 port)
{
    if (port >= 2u)
        abort();
    /* Original local state fields are undefined; native initialization uses zero */
    TRACK_LOCATION states[3] = {{0}}, *state;
    sint32 positions[3][3] = {{0}}, height;
    sint16 angles[3], matrix[16];
    SVECTOR vertex = {0};
    VECTOR normal = {0};
    uint32 i, sine = (uint32)draft_agent3_missing_800437EC(angle), cosine = (uint32)draft_agent3_missing_8004388C(angle);
    const TRACK_SECTION *record;
    const TRACK_VERTEX *first = NULL, *second = NULL;
    uint32 vertical = race_camera[port].target_look_height, relative, length, boundary = 0u, correction = 0u, result;
    positions[0][0] = (sint32)((uint32)vehicle_position[((object - 0x80066D14u) / 952u)][0] + (cosine << 5));
    positions[0][2] = (sint32)((uint32)vehicle_position[((object - 0x80066D14u) / 952u)][2] + (sine << 5));
    positions[1][0] = (sint32)((uint32)vehicle_position[((object - 0x80066D14u) / 952u)][0] - (sine << 5));
    positions[1][2] = (sint32)((uint32)vehicle_position[((object - 0x80066D14u) / 952u)][2] + (cosine << 5));
    positions[2][0] = (sint32)((uint32)vehicle_position[((object - 0x80066D14u) / 952u)][0] + (sine << 5));
    positions[2][2] = (sint32)((uint32)vehicle_position[((object - 0x80066D14u) / 952u)][2] - (cosine << 5));
    for (i = 0u; i < 3u; ++i)
    {
        uint16 section = (uint16)vehicle_track[(((object) - 0x80066D14u) / 952u)].section;
        states[i].section = (sint16)section;
        states[i].lane = vehicle_track[(((object) - 0x80066D14u) / 952u)].lane;
        track_find(states + i, positions[i]);
        track_height(states + i, positions[i], &positions[i][1]);
    }
    angles[0] = (sint16)sub_80043450(0u - (uint32)((sint32)((uint32)positions[0][1] - (uint32)((sint32)((uint32)positions[1][1] + (uint32)positions[2][1]) / 2)) >> 8), 512u);
    angles[1] = (sint16)angle;
    angles[2] = (sint16)sub_80043450(0u - (uint32)((sint32)((uint32)positions[1][1] - (uint32)positions[2][1]) >> 8), 1024u);
    sub_8003C960(matrix, angles);
    relative = race_camera[port].rear_angle + (uint32)((sint32)race_camera[port].yaw_q8 >> 8) - (uint32)(sint32)vehicle_orientation[(object - 0x80066D14u) / 952u].euler[1];
    cosine = (uint32)draft_agent3_missing_8004388C(relative);
    vertex.vx = (sint16)((sint32)((uint32)((sint32)race_camera[port].target_distance / 256) * cosine) / 4096);
    vertex.vy = (sint16)((sint32)race_camera[port].target_height / 256);
    sine = (uint32)draft_agent3_missing_800437EC(relative);
    vertex.vz = (sint16)((sint32)((uint32)((sint32)(0u - race_camera[port].target_distance) / 256) * sine) / 4096);
    for (i = 0u; i < 5u; ++i)
    {
        uint32 word;
        memcpy(&word, (uint8 *)matrix + i * 4u, 4u);
        xport_gte_write_control(i, word);
    }
    xport_gte_write_data(0u, (uint32)(uint16)vertex.vx | ((uint32)(uint16)vertex.vy << 16));
    xport_gte_write_data(1u, (uint16)vertex.vz);
    xport_gte_execute(0x486012u);
    vertex.vx = (sint16)xport_gte_read_data(9u);
    vertex.vy = (sint16)xport_gte_read_data(10u);
    vertex.vz = (sint16)xport_gte_read_data(11u);
    positions[0][0] = (sint32)((uint32)vehicle_position[((object - 0x80066D14u) / 952u)][0] + ((uint32)(sint32)vertex.vx << 8));
    positions[0][2] = (sint32)((uint32)vehicle_position[((object - 0x80066D14u) / 952u)][2] + ((uint32)(sint32)vertex.vz << 8));
    state = &race_camera[port].track;
    track_find(state, positions[0]);
    {
        sint16 section;
        uint16 next;
        section = state->section;
        next = (uint16)track_map_section((uint32)(sint32)section);
        state->next_section = (sint16)next;
    }
    length = (uint32)((sint32)vertex.vx * vertex.vx) + (uint32)((sint32)vertex.vz * vertex.vz);
    if (!race_config.track_kind)
    {
        sint16 section, next;
        uint32 lanes;
        section = state->section;
        next = state->next_section;
        if (track_unmap_section((uint32)(sint32)(sint16)(uint16)vehicle_track[(((object) - 0x80066D14u) / 952u)].next_section) != 0xFFFFFFFFu && track_unmap_section((uint32)(sint32)next) != 0xFFFFFFFFu)
        {
            sint32 a = (sint16)(uint16)vehicle_track[(((object) - 0x80066D14u) / 952u)].next_section - (sint16)(uint16)vehicle_track[(((object) - 0x80066D14u) / 952u)].section, b = next - section;
            if (a < 0)
                a = -a;
            if (b < 0)
                b = -b;
            if ((a < 2) != (b < 2))
            {
                uint16 updated = (uint16)((uint16)next + (uint16)vehicle_track[(((object) - 0x80066D14u) / 952u)].section - (uint16)vehicle_track[(((object) - 0x80066D14u) / 952u)].next_section);
                state->section = (sint16)updated;
            }
        }
        track_height(state, positions[0], &height);
        result = (uint32)((sint32)((uint32)height - (uint32)vehicle_position[((object - 0x80066D14u) / 952u)][1]) / 256) + r_u32(VIEW_GP + 0x6FCu);
        if ((sint32)vertex.vy < (sint32)result)
            vertex.vy = (sint16)result;
        section = state->section;
        record = track_section((uint32)(sint32)section);
        lanes = record->lanes & 15u;
        if (!state->lane)
        {
            first = track_vertex(record->second_vertex);
            second = track_vertex(record->first_vertex);
        }
        else if ((sint32)state->lane >= (sint32)(lanes - 1u))
        {
            uint32 type = record->type;
            first = track_vertex((record->first_vertex + lanes + (uint32)(sint32)(sint8)track_edge_rules[type].outer_first_bias));
            second = track_vertex((record->second_vertex + lanes + (uint32)(sint32)(sint8)track_edge_rules[type].outer_second_bias));
        }
        if (first)
        {
            uint32 base_x, base_z;
            positions[0][0] >>= 8;
            positions[0][2] >>= 8;
            normal.vx = first->coord[2] - second->coord[2];
            normal.vz = second->coord[0] - first->coord[0];
            vector_normalize(&normal, &normal);
            base_x = (uint32)(sint32)first->coord[0] + record->origin[0];
            base_z = (uint32)(sint32)first->coord[2] + record->origin[2];
            boundary = (uint32)((sint32)(((uint32)positions[0][0] - base_x) * (uint32)normal.vx + ((uint32)positions[0][2] - base_z) * (uint32)normal.vz) >> 12) + r_u32(VIEW_GP + 0x6E0u);
        }
    }
    else
    {
        sint16 section;
        section = state->section;
        const TRACK_ARENA_SECTION *arena = track_world.arena_sections + (uint32)(sint32)section;
        normal.vx = (sint32)((uint32)arena[1].z - (uint32)arena[0].z);
        normal.vz = (sint32)((uint32)arena[0].x - (uint32)arena[1].x);
        vector_normalize(&normal, &normal);
        positions[0][0] >>= 8;
        positions[0][2] >>= 8;
        boundary = (uint32)((sint32)(((uint32)positions[0][0] - (uint32)arena[0].x) * (uint32)normal.vx + ((uint32)positions[0][2] - (uint32)arena[0].z) * (uint32)normal.vz) >> 12) + r_u32(VIEW_GP + 0x6E0u);
    }
    if ((sint32)boundary > 0)
    {
        uint32 dx = (uint32)positions[0][0] - (uint32)((sint32)(uint32)vehicle_position[((object - 0x80066D14u) / 952u)][0] >> 8), dz = (uint32)positions[0][2] - (uint32)((sint32)(uint32)vehicle_position[((object - 0x80066D14u) / 952u)][2] >> 8);
        uint32 projection = (uint32)((sint32)(dx * (uint32)normal.vx + dz * (uint32)normal.vz) >> 12), cross = dx * (uint32)normal.vz - dz * (uint32)normal.vx;
        uint32 distance = race_sqrt(dx * dx + dz * dz), a = view_div(projection * 255u, distance), b = view_div(boundary * 255u, distance);
        if ((sint32)a >= 257)
            a = 256u;
        correction = b << 2;
        if ((sint32)b >= 129)
        {
            correction = view_div(((b << 8) - b * a) << 9, (b << 8) - (a << 7));
            if ((sint32)a >= 129)
            {
                uint32 product, delta;
                a -= 128u;
                length -= (uint32)((sint32)length / 256) * a;
                product = race_camera[port].target_height * a;
                delta = (uint32)((sint32)product / 65536);
                vertex.vy = (sint16)((uint16)vertex.vy + delta);
                vertical = race_camera[port].target_look_height + (delta << 8);
            }
        }
        if ((sint32)cross > 0)
            correction = 0u - correction;
    }
    result = race_camera[port].yaw_bias;
    race_camera[port].yaw_bias = result + (uint32)((sint32)(correction - result) / 8);
    result = race_camera[port].height;
    race_camera[port].height = result + view_product256((uint32)((sint32)(((uint32)(sint32)vertex.vy << 8) - result) / 8), race_clock.step);
    result = sub_8003B674(length) << 8;
    relative = race_camera[port].distance;
    race_camera[port].distance = relative + view_product256((uint32)((sint32)(result - relative) / 8), race_clock.step);
    relative = race_camera[port].look_height;
    result = relative + view_product256((uint32)((sint32)(vertical - relative) / 8), race_clock.step);
    race_camera[port].look_height = result;
    return result;
}

uint32 camera_apply_preset(const sint16 angles[3], uint32 reset, uint32 player)
{
    if (player >= 2u)
        abort();
    const CAMERA_PRESET *record;
    uint32 value, result;
    if (race_camera[player].preset_idx >= 5u)
        abort();
    record = camera_presets + race_camera[player].preset_idx;
    race_camera[player].target_height = (uint32)(sint32)(sint16)record->height << 8;
    record = camera_presets + race_camera[player].preset_idx;
    race_camera[player].target_distance = (uint32)(sint32)(sint16)record->distance << 8;
    record = camera_presets + race_camera[player].preset_idx;
    race_camera[player].target_look_height = (uint32)(sint32)(sint16)record->look_height << 8;
    record = camera_presets + race_camera[player].preset_idx;
    value = ((uint32)(uint16)record->offset.vx | ((uint32)(uint16)record->offset.vy << 16));
    result = ((uint32)(uint16)record->offset.vz | ((uint32)(uint16)record->offset.pad << 16));
    race_camera[player].offset.vx = (sint16)(uint16)value;
    race_camera[player].offset.vy = (sint16)(uint16)(value >> 16);
    race_camera[player].offset.vz = (sint16)(uint16)result;
    race_camera[player].offset.pad = (sint16)(uint16)(result >> 16);
    if (reset || race_camera[player].onboard != (uint32)(sint32)(sint16)record->onboard)
    {
        race_camera[player].yaw_q8 = ((race_camera[player].heading_side << 11) + (uint32)(sint32)angles[1]) << 8;
        race_camera[player].height = race_camera[player].target_height;
        race_camera[player].distance = race_camera[player].target_distance;
        race_camera[player].look_height = race_camera[player].target_look_height;
    }
    value = race_config.last_local_player;
    race_camera[0].track = vehicle_track[0];
    race_camera[0].yaw_bias = 0u;
    if (value)
    {
        race_camera[1].track = vehicle_track[1];
        race_camera[1].yaw_bias = 0u;
    }
    record = camera_presets + race_camera[player].preset_idx;
    value = (uint32)(sint32)(sint16)record->onboard;
    result = race_config.camera_rate;
    race_camera[player].lateral_offset = 0u;
    race_camera[player].lateral_step = 0u;
    race_camera[player].rate = result;
    race_camera[player].onboard = value;
    return result;
}

uint32 camera_follow(uint32 object, uint32 update, uint32 port)
{
    if (port >= 2u)
        abort();
    uint32 rate = race_camera[port].rate, angle, sine, cosine;
    uint32 distance, result;
    uint32 *delta = race_camera[port].delta;
    sint32 *camera = race_camera[port].pos;
    sint32 target[3];
    if (vehicle_motion[(object - 0x80066D14u) / 952u].recovery_mode && vehicle_ground[(object - 0x80066D14u) / 952u].airborne_mask == 15u)
    {
        if ((sint32)rate >= 2)
            race_camera[port].rate = rate - 1u;
    }
    else
    {
        if ((sint32)rate < (sint32)race_config.camera_rate)
        {
            ++rate;
            race_camera[port].rate = rate;
        }
        if ((sint32)race_config.camera_rate < (sint32)rate)
            race_camera[port].rate = rate - 1u;
    }
    race_camera[port].heading_side = 0u;
    angle = race_camera[port].rear_angle + (uint32)((sint32)(0u - race_camera[port].yaw_q8) >> 8) + race_camera[port].yaw_bias;
    race_camera[port].yaw = (uint16)angle;
    sine = (uint32)draft_agent3_missing_800437EC(angle);
    cosine = (uint32)draft_agent3_missing_8004388C(angle);
    distance = race_camera[port].distance;
    delta[0] = view_product256((uint32)((sint32)distance / 16), cosine);
    delta[1] = race_camera[port].height;
    delta[2] = view_product256((uint32)((sint32)(0u - distance) / 16), sine);
    camera[0] = (sint32)((uint32)vehicle_position[((object - 0x80066D14u) / 952u)][0] + delta[0] + view_product256((uint32)((sint32)race_camera[port].lateral_offset >> 8), sine));
    camera[1] = (sint32)((uint32)vehicle_position[((object - 0x80066D14u) / 952u)][1] + delta[1]);
    camera[2] = (sint32)((uint32)vehicle_position[((object - 0x80066D14u) / 952u)][2] + delta[2] + view_product256((uint32)((sint32)race_camera[port].lateral_offset >> 8), cosine));
    /* TODO: Full terrain-camera 36B9C native-vector dependency */
    camera_adjust_terrain(object, (race_camera[port].heading_side << 11) + (uint32)((sint32)race_camera[port].yaw_q8 >> 8), port);
    if (update)
    {
        uint32 error = (((race_camera[port].heading_side << 11) + (uint32)(sint32)vehicle_orientation[(object - 0x80066D14u) / 952u].euler[1]) << 8) - race_camera[port].yaw_q8;
        uint32 magnitude, factor, product;
        error &= 0xFFFFFu;
        if (error > 0x7FFFFu)
            error -= 0x100000u;
        magnitude = (uint32)((sint32)error >> 11);
        if ((sint32)magnitude < 0)
            magnitude = 0u - magnitude;
        factor = magnitude + 5u;
        if ((sint32)factor < 15)
            factor = 15u;
        rate = race_camera[port].rate;
        if ((sint32)rate < (sint32)factor)
            factor = rate;
        product = error * factor;
        race_camera[port].yaw_q8 = race_camera[port].yaw_q8 + view_product256((uint32)((sint32)product >> 8), race_clock.step);
    }
    target[0] = (sint32)(uint32)vehicle_position[((object - 0x80066D14u) / 952u)][0];
    target[1] = (sint32)((uint32)vehicle_position[((object - 0x80066D14u) / 952u)][1] + race_camera[port].look_height);
    target[2] = (sint32)(uint32)vehicle_position[((object - 0x80066D14u) / 952u)][2];
    camera_set_pos(camera);
    camera_look_at(target, race_camera[port].look_angle);
    result = (uint32)(sint32)(sint16)(uint16)vehicle_track[(((object) - 0x80066D14u) / 952u)].section;
    race_camera[port].section_idx = result;
    return result;
}

uint32 camera_update(uint32 object, uint32 port)
{
    if (port >= 2u)
        abort();
    sint32 state = (sint32)r_u32(0x80064CB0u);
    if (state > 0)
    {
        if (state == 1)
            return camera_apply_preset(vehicle_orientation[port].euler, 1u, port);
        return camera_intro(port);
    }
    if (race_flow.replay_active || race_flow.attract_active)
    {
        camera_select_script(object, port);
        return camera_run_script(object, port);
    }
    if (cheats.flags[CHEAT_CAMERA])
    {
        if (pad_inputs[port].buttons & 2048u)
            race_camera[port].rear_angle = race_camera[port].rear_angle + 32u;
        if (pad_inputs[port].buttons & 1024u)
            race_camera[port].rear_angle = race_camera[port].rear_angle - 32u;
    }
    else
        race_camera[port].rear_angle = (pad_inputs[port].buttons & race_input.maps[port].rear_view_button) ? 2048u : 0u;
    if (pad_inputs[port].pressed & race_input.maps[port].camera_button)
    {
        uint32 next = race_camera[port].preset_idx + 1u;
        race_camera[port].preset_idx = (uint32)((sint32)next % 5);
        camera_apply_preset(vehicle_orientation[(object - 0x80066D14u) / 952u].euler, 0u, port);
    }
    if (race_camera[port].onboard)
        return camera_onboard(object, port);
    return camera_follow(object, 1u, port);
}
