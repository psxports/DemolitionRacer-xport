#include "game.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static sint32 object_shift(uint32 value, uint32 shift)
{
    if ((sint32)value < 0)
        value += (1u << shift) - 1u;
    return (sint32)value >> shift;
}

static sint32 object_div(uint32 value, uint32 denominator)
{
    if (!denominator)
        xport_mips_break(7);
    if (value == 0x80000000 && denominator == 0xFFFFFFFF)
        xport_mips_break(6);
    return (sint32)value / (sint32)denominator;
}

void scene_resolve_wall(SCENE_OBJECT *entry)
{
    FUNCTION_MARKER(0x800AADF4, "GAME.BIN");
    uint32 section_index = entry->track.section;
    const TRACK_SECTION *section = track_section(section_index);
    uint32 count = section->lanes & 15, segment = entry->track.lane;
    const TRACK_VERTEX *first, *second;
    uint32 angle, magnitude, threshold, distance;
    sint32 c, s;
    VECTOR normal;
    if (segment >= 2 && (sint32)segment < (sint32)(count - 2))
        return;
    angle = (entry->angles.y >> 8) - track_heading(section_index) & 2047;
    if (angle >= 1024)
        angle = 2047 - angle;
    c = rcos((sint32)angle);
    s = rsin((sint32)angle);
    magnitude = c * (uint32)entry->corners[1].vx;
    section = track_section(section_index);
    if (segment < 2)
    {
        first = track_vertex(section->second_vertex);
        second = track_vertex(section->first_vertex);
    }
    else
    {
        uint32 type = section->type;
        first = track_vertex(section->first_vertex + count + track_edge_rules[type].outer_first_bias);
        second = track_vertex(section->second_vertex + count + track_edge_rules[type].outer_second_bias);
    }
    threshold = magnitude + s * (uint32)entry->corners[1].vz;
    normal.vx = (uint32)second->coord[2] - (uint32)first->coord[2];
    normal.vy = 0;
    normal.vz = (uint32)first->coord[0] - (uint32)second->coord[0];
    normal.pad = 0;
    vector_normalize(&normal, &normal);
    distance = ((entry->position.x >> 8) - first->coord[0] - section->origin[0]) * normal.vx;
    distance += ((entry->position.z >> 8) - first->coord[2] - section->origin[2]) * normal.vz;
    distance -= threshold;
    if ((sint32)distance < 0)
    {
        angle = race_atan2(second->coord[2] - first->coord[2], second->coord[0] - first->coord[0]);
        scene_wall_impulse(entry, entry->position.component, (sint32)angle, (sint32)(distance + 4095) >> 12);
        scene_integrate_object(entry);
    }
}

void scene_resolve_ground(SCENE_OBJECT *entry)
{
    uint32 section = entry->track.section, segment = entry->track.lane, index, mask = 0;
    sint32 lowest = 0;
    if (entry->velocity.y >= 0)
        return;
    for (index = 0; index < 8; ++index)
    {
        TRACK_LOCATION *state = track_samples.location + index;
        sint32 difference;
        state->section = (sint16)section;
        state->lane = (uint8)segment;
        const sint32 *position = entry->world_corners[index].component;
        track_find(state, position);
        track_height(state, position, &track_samples.height[index]);
        difference = (uint32)position[1] - (uint32)track_samples.height[index];
        if (difference < 0)
        {
            if (difference < lowest)
                lowest = difference;
            mask |= 1u << index;
        }
    }
    if (mask)
    {
        entry->position.y = (uint32)entry->position.y - (uint32)lowest;
        scene_integrate_object(entry);
        scene_ground_response(entry, mask);
    }
}

void effect_update_sprite(RACE_EFFECT *effect)
{
    FUNCTION_MARKER(0x800A9504, "GAME.BIN");
    const EFFECT_FRAME *frame = &effect->frames[effect->frame_index];
    uint32 component;
    for (component = 0; component < 3; ++component)
    {
        uint32 sum = effect->velocity.bits[component] + effect->acceleration.bits[component];
        effect->velocity.bits[component] = (uint16)sum;
        effect->position.bits[component] += (uint32)((sint32)(sum << 16) >> 12);
    }
    --effect->ticks;
    if (!effect->ticks)
    {
        effect->frame_index = frame->next;
        frame = &effect->frames[effect->frame_index];
        effect->ticks = frame->ticks;
        effect->dimensions_angle[0] = (uint16)(frame->width << 4);
        effect->dimensions_angle[1] = (uint16)(frame->height << 4);
        memcpy(effect->color, frame->color, 4);
        effect_prepare_packets(effect);
    }
    for (component = 0; component < 3; ++component)
    {
        effect->dimensions_angle[component] = (uint16)(effect->dimensions_angle[component] + frame->step[component]);
    }
    for (component = 0; component < 3; ++component)
    {
        effect->color[component] = (uint8)(effect->color[component] + frame->color_step[component]);
    }
}

void effect_draw_quad(const RACE_EFFECT *node)
{
    FUNCTION_MARKER(0x800A96C4, "GAME.BIN");
    SVECTOR inputs[4];
    uint32 component, index;
    POLY_FT4 *packet = &node->packets[frame_state.buffer_index];
    sint32 screen[3], depths[3], screen4, depth4, flags, area, area4, depth;
    uint32 center[3];
    for (component = 0; component < 3; ++component)
    {
        center[component] = node->position.bits[component] - geometry.view_rot.t[component];
    }
    for (index = 0; index < 4; ++index)
    {
        inputs[index].vx = (sint16)(center[0] + (index ? (uint16)node->detail.quad.offsets[index - 1][0] : 0u));
        inputs[index].vy = (sint16)(center[1] + (index ? (uint16)node->detail.quad.offsets[index - 1][1] : 0u));
        inputs[index].vz = (sint16)(center[2] + (index ? (uint16)node->detail.quad.offsets[index - 1][2] : 0u));
        inputs[index].pad = 0;
    }
    gte_project3_full_depth(inputs, screen, depths, &flags);
    if (flags & 0x01C66000)
        return;
    area = NormalClip(screen[0], screen[1], screen[2]);
    packet->p[0].xy.x = (sint16)screen[0];
    packet->p[0].xy.y = (sint16)((uint32)screen[0] >> 16);
    packet->p[1].xy.x = (sint16)screen[1];
    packet->p[1].xy.y = (sint16)((uint32)screen[1] >> 16);
    packet->p[2].xy.x = (sint16)screen[2];
    packet->p[2].xy.y = (sint16)((uint32)screen[2] >> 16);
    depth4 = gte_project_full_depth(&inputs[3], &screen4, &flags);
    if (flags & 0x01C66000)
        return;
    area4 = NormalClip(screen[1], screen[2], screen4);
    depth = AverageZ4(depths[0], depths[1], depths[2], depth4);
    if (area > 0 && area4 < 0)
        return;
    if (depth < 33 || depth >= (sint32)frame_state.ot_entries)
        return;
    setRGB0(packet, node->color[0], node->color[1], node->color[2]);
    packet->p[3].xy.x = (sint16)screen4;
    packet->p[3].xy.y = (sint16)((uint32)screen4 >> 16);
    hd_pose(node, center[0], center[1], center[2]);
    hd_face(packet, inputs, inputs + 3);
    AddPrim(frame_state.current->ot + depth, packet);
}

void effect_draw_sprite(const RACE_EFFECT *effect)
{
    FUNCTION_MARKER(0x800A9078, "GAME.BIN");
    POLY_FT4 *packet = &effect->packets[frame_state.buffer_index];
    uint32 values[3], squared = 0, i;
    SVECTOR position;
    sint32 screen, flags, depth, width, height, c, s, angle;
    sint32 horizontal_cos, horizontal_sin, vertical_cos, vertical_sin;
    uint32 x, y;
    for (i = 0; i < 3; ++i)
    {
        uint32 component = effect->position.bits[i];
        values[i] = object_shift(component, 8) - (uint32)geometry.view_rot.t[i];
        component = (sint32)values[i] >> 6;
        squared += component * component;
    }
    if ((sint32)squared > 0x100000)
        return;
    position.vx = (sint16)values[0];
    position.vy = (sint16)values[1];
    position.vz = (sint16)values[2];
    position.pad = 0;
    depth = gte_project_full_depth(&position, &screen, &flags) >> 2;
    if (flags & 0x01C66000)
        return;
    width = object_shift(object_shift((uint32)(sint16)effect->dimensions_angle[0], 4) * projection_state.scale, 12);
    height = object_shift(object_shift((uint32)(sint16)effect->dimensions_angle[1], 4) * projection_state.scale, 12);
    angle = (sint16)effect->dimensions_angle[2];
    if (depth < 33 || depth >= (sint32)frame_state.ot_entries)
        return;
    setRGB0(packet, effect->color[0], effect->color[1], effect->color[2]);
    width = object_div(width * projection_state.distance, depth);
    height = object_div(height * projection_state.distance, depth);
    c = rcos(angle);
    s = rsin(angle);
    horizontal_sin = object_shift(width * (uint32)s, 14);
    horizontal_cos = object_shift(width * (uint32)c, 14);
    vertical_sin = object_shift(height * (uint32)s, 14);
    vertical_cos = object_shift(height * (uint32)c, 14);
    x = (uint16)screen;
    y = (uint16)((uint32)screen >> 16);
    if (effect->kind == 1)
    {
        packet->p[0].xy.x = (sint16)(x - horizontal_cos + vertical_sin);
        packet->p[0].xy.y = (sint16)(y - horizontal_sin - vertical_cos);
        packet->p[1].xy.x = (sint16)(x + horizontal_cos + vertical_sin);
        packet->p[1].xy.y = (sint16)(y + horizontal_sin - vertical_cos);
        packet->p[2].xy.x = (sint16)(x - horizontal_cos - vertical_sin);
        packet->p[2].xy.y = (sint16)(y - horizontal_sin + vertical_cos);
        packet->p[3].xy.x = (sint16)(x + horizontal_cos - vertical_sin);
        packet->p[3].xy.y = (sint16)(y + horizontal_sin + vertical_cos);
    }
    else
    {
        packet->p[0].xy.x = (sint16)(x + vertical_sin * 2u - horizontal_cos);
        packet->p[0].xy.y = (sint16)(y - horizontal_sin - vertical_cos * 2u);
        packet->p[1].xy.x = (sint16)(x + horizontal_cos + vertical_sin * 2u);
        packet->p[1].xy.y = (sint16)(y + horizontal_sin - vertical_cos * 2u);
        packet->p[2].xy.x = (sint16)(x - horizontal_cos);
        packet->p[2].xy.y = (sint16)(y - horizontal_sin);
        packet->p[3].xy.x = (sint16)(x + horizontal_cos);
        packet->p[3].xy.y = (sint16)(y + horizontal_sin);
    }
    AddPrim(frame_state.current->ot + depth, packet);
}
