#include "draft_signatures.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define R32(a) (*(uint32 *)psx_addr((a), 4u))
#define R16(a) (*(uint16 *)psx_addr((a), 2u))
#define R8(a) (*(uint8 *)psx_addr((a), 1u))
extern uint32 game_800B5790(uint32 track);
extern uint32 sub_80043450(uint32 x, uint32 z);
extern sint32 draft_agent3_missing_800437EC(uint32 angle);
extern sint32 draft_agent3_missing_8004388C(uint32 angle);

static sint32 object_shift(uint32 value, uint32 shift)
{
    if ((sint32)value < 0)
        value += (1u << shift) - 1u;
    return (sint32)value >> shift;
}

static sint32 object_div(uint32 value, uint32 denominator)
{
    if (!denominator)
        xport_mips_break(7u);
    if (value == 0x80000000u && denominator == 0xFFFFFFFFu)
        xport_mips_break(6u);
    return (sint32)value / (sint32)denominator;
}

void scene_resolve_wall(SCENE_OBJECT *entry)
{
    FUNCTION_MARKER(0x800AADF4u, "GAME.BIN");
    uint32 section_index = (uint32)(sint32)entry->track.section;
    const TRACK_SECTION *section = track_section(section_index);
    uint32 count = section->lanes & 15u, segment = entry->track.lane;
    const TRACK_VERTEX *first, *second;
    uint32 angle, magnitude, threshold, value, distance;
    sint32 cosine, sine;
    VECTOR normal;
    if (segment >= 2u && (sint32)segment < (sint32)(count - 2u))
        return;
    angle = (((uint32)(entry->angles[1] >> 8) - game_800B5790(section_index)) & 2047u);
    if (angle >= 1024u)
        angle = 2047u - angle;
    cosine = draft_agent3_missing_800437EC(angle);
    sine = draft_agent3_missing_8004388C(angle);
    magnitude = (uint32)cosine * (uint32)(sint32)entry->corners[1].vx;
    section = track_section(section_index);
    if (segment < 2u)
    {
        first = track_vertex(section->second_vertex);
        second = track_vertex(section->first_vertex);
    }
    else
    {
        uint32 type = section->type;
        first = track_vertex((section->first_vertex + count + (uint32)(sint32)track_edge_rules[type].outer_first_bias));
        second = track_vertex((section->second_vertex + count + (uint32)(sint32)track_edge_rules[type].outer_second_bias));
    }
    threshold = magnitude + (uint32)sine * (uint32)(sint32)entry->corners[1].vz;
    normal.vx = (sint32)((uint32)(sint32)second->coord[2] - (uint32)(sint32)first->coord[2]);
    normal.vy = 0;
    normal.vz = (sint32)((uint32)(sint32)first->coord[0] - (uint32)(sint32)second->coord[0]);
    normal.pad = 0;
    vector_normalize(&normal, &normal);
    value = (uint32)(entry->position[0] >> 8) - (uint32)(sint32)first->coord[0] - section->origin[0];
    distance = value * (uint32)normal.vx;
    value = (uint32)(entry->position[2] >> 8) - (uint32)(sint32)first->coord[2] - section->origin[2];
    distance += value * (uint32)normal.vz;
    distance -= threshold;
    if ((sint32)distance < 0)
    {
        angle = sub_80043450((uint32)(sint32)second->coord[2] - (uint32)(sint32)first->coord[2], (uint32)(sint32)second->coord[0] - (uint32)(sint32)first->coord[0]);
        scene_wall_impulse(entry, entry->position, (sint32)angle, (sint32)(distance + 4095u) >> 12);
        scene_integrate_object(entry);
    }
}

void scene_resolve_ground(SCENE_OBJECT *entry)
{
    uint32 section = (uint32)(sint32)entry->track.section, segment = entry->track.lane, index, mask = 0u;
    sint32 lowest = 0;
    if (entry->velocity[1] >= 0)
        return;
    for (index = 0u; index < 8u; ++index)
    {
        TRACK_LOCATION *state = track_samples.location + index;
        sint32 difference;
        state->section = (sint16)(uint16)section;
        state->lane = (uint8)segment;
        const sint32 *position = entry->world_corners[index];
        track_find(state, position);
        track_height(state, position, &track_samples.height[index]);
        difference = (sint32)((uint32)position[1] - (uint32)track_samples.height[index]);
        if (difference < 0)
        {
            if (difference < lowest)
                lowest = difference;
            mask |= 1u << index;
        }
    }
    if (mask)
    {
        entry->position[1] = (sint32)((uint32)entry->position[1] - (uint32)lowest);
        scene_integrate_object(entry);
        scene_ground_response(entry, mask);
    }
}

void effect_update_sprite(RACE_EFFECT *effect)
{
    FUNCTION_MARKER(0x800A9504u, "GAME.BIN");
    const EFFECT_FRAME *frame = &effect->frames[effect->frame_index];
    uint32 component;
    for (component = 0; component < 3u; ++component)
    {
        uint32 sum = effect->velocity[component] + effect->acceleration[component];
        effect->velocity[component] = (uint16)sum;
        effect->position[component] += (uint32)((sint32)(sum << 16) >> 12);
    }
    --effect->ticks;
    if (!effect->ticks)
    {
        effect->frame_index = frame->next;
        frame = &effect->frames[effect->frame_index];
        effect->ticks = frame->ticks;
        effect->dimensions_angle[0] = (uint16)(frame->width << 4);
        effect->dimensions_angle[1] = (uint16)(frame->height << 4);
        memcpy(effect->color, frame->color, 4u);
        effect_prepare_packets(effect);
    }
    for (component = 0; component < 3u; ++component)
    {
        effect->dimensions_angle[component] = (uint16)(effect->dimensions_angle[component] + frame->step[component]);
    }
    for (component = 0; component < 3u; ++component)
    {
        effect->color[component] = (uint8)(effect->color[component] + frame->color_step[component]);
    }
}

void effect_draw_quad(const RACE_EFFECT *node)
{
    FUNCTION_MARKER(0x800A96C4u, "GAME.BIN");
    SVECTOR inputs[4];
    uint32 component, index;
    POLY_FT4 *packet = &node->packets[frame_state.buffer_index];
    sint32 screen[3], depths[3], screen4, depth4, flags, area, area4, depth;
    uint32 center[3];
    for (component = 0; component < 3u; ++component)
    {
        center[component] = node->position[component] - (uint32)geometry.view_rot.t[component];
    }
    for (index = 0; index < 4u; ++index)
    {
        inputs[index].vx = (sint16)(center[0] + (index ? (uint16)node->detail.quad.offsets[index - 1u][0] : 0u));
        inputs[index].vy = (sint16)(center[1] + (index ? (uint16)node->detail.quad.offsets[index - 1u][1] : 0u));
        inputs[index].vz = (sint16)(center[2] + (index ? (uint16)node->detail.quad.offsets[index - 1u][2] : 0u));
        inputs[index].pad = 0;
    }
    gte_project3_full_depth(inputs, screen, depths, &flags);
    if ((uint32)flags & 0x01C66000u)
        return;
    area = NormalClip(screen[0], screen[1], screen[2]);
    packet->p[0].xy.x = (sint16)screen[0];
    packet->p[0].xy.y = (sint16)((uint32)screen[0] >> 16);
    packet->p[1].xy.x = (sint16)screen[1];
    packet->p[1].xy.y = (sint16)((uint32)screen[1] >> 16);
    packet->p[2].xy.x = (sint16)screen[2];
    packet->p[2].xy.y = (sint16)((uint32)screen[2] >> 16);
    depth4 = gte_project_full_depth(&inputs[3], &screen4, &flags);
    if ((uint32)flags & 0x01C66000u)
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
    AddPrim(frame_state.current->ot + depth, packet);
}

void effect_draw_sprite(const RACE_EFFECT *effect)
{
    FUNCTION_MARKER(0x800A9078u, "GAME.BIN");
    POLY_FT4 *packet = &effect->packets[frame_state.buffer_index];
    uint32 values[3], squared = 0u, i;
    SVECTOR position;
    sint32 screen, flags, depth, width, height, cosine, sine, angle;
    sint32 horizontal_cos, horizontal_sin, vertical_cos, vertical_sin;
    uint32 x, y;
    for (i = 0; i < 3u; ++i)
    {
        uint32 component = effect->position[i];
        values[i] = (uint32)object_shift(component, 8u) - (uint32)geometry.view_rot.t[i];
        component = (uint32)((sint32)values[i] >> 6);
        squared += component * component;
    }
    if ((sint32)squared > 0x100000)
        return;
    position.vx = (sint16)values[0];
    position.vy = (sint16)values[1];
    position.vz = (sint16)values[2];
    position.pad = 0;
    depth = gte_project_full_depth(&position, &screen, &flags) >> 2;
    if ((uint32)flags & 0x01C66000u)
        return;
    width = object_shift((uint32)object_shift((uint32)(sint32)(sint16)effect->dimensions_angle[0], 4u) * projection_state.scale, 12u);
    height = object_shift((uint32)object_shift((uint32)(sint32)(sint16)effect->dimensions_angle[1], 4u) * projection_state.scale, 12u);
    angle = (sint16)effect->dimensions_angle[2];
    if (depth < 33 || depth >= (sint32)frame_state.ot_entries)
        return;
    setRGB0(packet, effect->color[0], effect->color[1], effect->color[2]);
    width = object_div((uint32)width * projection_state.distance, (uint32)depth);
    height = object_div((uint32)height * projection_state.distance, (uint32)depth);
    cosine = draft_agent3_missing_800437EC((uint32)angle);
    sine = draft_agent3_missing_8004388C((uint32)angle);
    horizontal_sin = object_shift((uint32)width * (uint32)sine, 14u);
    horizontal_cos = object_shift((uint32)width * (uint32)cosine, 14u);
    vertical_sin = object_shift((uint32)height * (uint32)sine, 14u);
    vertical_cos = object_shift((uint32)height * (uint32)cosine, 14u);
    x = (uint16)screen;
    y = (uint16)((uint32)screen >> 16);
    if (effect->kind == 1u)
    {
        packet->p[0].xy.x = (sint16)(uint16)(x - (uint32)horizontal_cos + (uint32)vertical_sin);
        packet->p[0].xy.y = (sint16)(uint16)(y - (uint32)horizontal_sin - (uint32)vertical_cos);
        packet->p[1].xy.x = (sint16)(uint16)(x + (uint32)horizontal_cos + (uint32)vertical_sin);
        packet->p[1].xy.y = (sint16)(uint16)(y + (uint32)horizontal_sin - (uint32)vertical_cos);
        packet->p[2].xy.x = (sint16)(uint16)(x - (uint32)horizontal_cos - (uint32)vertical_sin);
        packet->p[2].xy.y = (sint16)(uint16)(y - (uint32)horizontal_sin + (uint32)vertical_cos);
        packet->p[3].xy.x = (sint16)(uint16)(x + (uint32)horizontal_cos - (uint32)vertical_sin);
        packet->p[3].xy.y = (sint16)(uint16)(y + (uint32)horizontal_sin + (uint32)vertical_cos);
    }
    else
    {
        packet->p[0].xy.x = (sint16)(uint16)(x + (uint32)vertical_sin * 2u - (uint32)horizontal_cos);
        packet->p[0].xy.y = (sint16)(uint16)(y - (uint32)horizontal_sin - (uint32)vertical_cos * 2u);
        packet->p[1].xy.x = (sint16)(uint16)(x + (uint32)horizontal_cos + (uint32)vertical_sin * 2u);
        packet->p[1].xy.y = (sint16)(uint16)(y + (uint32)horizontal_sin - (uint32)vertical_cos * 2u);
        packet->p[2].xy.x = (sint16)(uint16)(x - (uint32)horizontal_cos);
        packet->p[2].xy.y = (sint16)(uint16)(y - (uint32)horizontal_sin);
        packet->p[3].xy.x = (sint16)(uint16)(x + (uint32)horizontal_cos);
        packet->p[3].xy.y = (sint16)(uint16)(y + (uint32)horizontal_sin);
    }
    AddPrim(frame_state.current->ot + depth, packet);
}
