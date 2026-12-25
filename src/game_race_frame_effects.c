#include "draft_signatures.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "psx_gpu.h"

uint32 sub_80043450(uint32 x, uint32 z);
extern sint32 draft_agent3_missing_800437EC(uint32 angle);
extern sint32 draft_agent3_missing_8004388C(uint32 angle);

static void frame_apply(MATRIX *matrix, VECTOR *input, VECTOR *output)
{
    SetRotMatrix(matrix);
    ApplyMatrixLV(matrix, input, output);
}

static uint32 sky_visible(const SKY_MODEL *object)
{
    VECTOR point, rotated;
    uint32 shift = projection_state.coordinate_shift & 31u, value;
    sint32 radius = object->radius >> shift;
    sint32 z, x, y, coefficient;
    point.vx = (sint32)((uint32)(object->pos.x >> 8) + (uint32)object->center.x);
    point.vy = (sint32)((uint32)(object->pos.y >> 8) + (uint32)object->center.y);
    point.vz = (sint32)((uint32)(object->pos.z >> 8) + (uint32)object->center.z);
    point.pad = 0;
    frame_apply(&geometry.view_rot, &point, &rotated);
    z = rotated.vz;
    x = rotated.vx;
    y = rotated.vy;
    if ((sint32)((uint32)z + (uint32)radius) <= 0)
        return 0u;
    if ((sint32)((uint32)z - (uint32)radius) >= ((sint32)projection_state.far_clip >> shift))
        return 0u;
    coefficient = (sint16)(uint16)projection_state.clip_normal[0][0];
    value = (uint32)x * (uint32)coefficient + (uint32)z * (uint32)(sint32)(sint16)(uint16)projection_state.clip_normal[0][2];
    if (((sint32)value >> 12) >= radius)
        return 0u;
    value = (0u - (uint32)x) * (uint32)coefficient + (uint32)z * (uint32)(sint32)(sint16)(uint16)projection_state.clip_normal[0][2];
    if (((sint32)value >> 12) >= radius)
        return 0u;
    coefficient = (sint16)(uint16)projection_state.clip_normal[1][1];
    value = (uint32)y * (uint32)coefficient + (uint32)z * (uint32)(sint32)(sint16)(uint16)projection_state.clip_normal[1][2];
    if (((sint32)value >> 12) >= radius)
        return 0u;
    value = (0u - (uint32)y) * (uint32)coefficient + (uint32)z * (uint32)(sint32)(sint16)(uint16)projection_state.clip_normal[1][2];
    if (((sint32)value >> 12) >= radius)
        return 0u;
    projection_state.visible_depth = (uint32)z;
    return 1u;
}

static void sky_translation(const SKY_MODEL *object, sint32 y_offset)
{
    VECTOR input, output;
    input.vx = object->pos.x >> 8;
    input.vy = (sint32)((uint32)(object->pos.y >> 8) + (uint32)y_offset);
    input.vz = object->pos.z >> 8;
    input.pad = 0;
    frame_apply(&geometry.view_rot, &input, &output);
    geometry.object_view.t[0] = (uint32)output.vx;
    geometry.object_view.t[1] = (uint32)output.vy;
    geometry.object_view.t[2] = (uint32)output.vz;
    xport_gte_write_control(5u, (uint32)geometry.object_view.t[0]);
    xport_gte_write_control(6u, (uint32)geometry.object_view.t[1]);
    xport_gte_write_control(7u, (uint32)geometry.object_view.t[2]);
}

static uint32 frame_outcode(sint32 screen)
{
    sint32 x = (sint16)screen, y = (sint16)((uint32)screen >> 16);
    uint32 code = 15u;
    if (x >= 0)
    {
        code &= 14u;
        if (x < 512)
            code &= 11u;
    }
    if (y >= 0)
    {
        code &= 13u;
        if (y < 240)
            code &= 7u;
    }
    return code;
}

static void sky_render(const SKY_MODEL *model, uint16 visibility)
{
    uint32 face;
    uint32 *ot = frame_state.current->ot + frame_state.ot_entries - 1u;
    for (face = 0u; face < 16u; ++face)
    {
        const SKY_FACE *polygon = model->faces + face;
        uint8 *packet = polygon->packet[frame_state.buffer_index];
        SVECTOR input[3];
        sint32 screens[3], depths[3], last;
        uint32 i, head;
        if (!(visibility & (1u << face)))
            continue;
        for (i = 0u; i < 3u; ++i)
        {
            input[i] = *polygon->vertices[i];
        }
        gte_project3_full_depth(input, screens, depths, NULL);
        xport_store_le32(packet + 8u, (uint32)screens[0]);
        xport_store_le32(packet + 16u, (uint32)screens[1]);
        xport_store_le32(packet + 24u, (uint32)screens[2]);
        if (polygon->vertices[3])
        {
            uint32 reject = 15u;
            for (i = 0u; i < 3u; ++i)
            {
                reject &= frame_outcode(screens[i]);
            }
            (void)gte_project_full_depth(polygon->vertices[3], &last, NULL);
            xport_store_le32(packet + 32u, (uint32)last);
            if (reject & frame_outcode(last))
                continue;
        }
        head = *ot;
        *ot = gpu_packet_link((uintptr)packet);
        xport_store_le32(packet, (polygon->vertices[3] ? 0x09000000u : 0x07000000u) | (head & 0xFFFFFFu));
    }
}

void sky_draw(uint32 argument)
{
    FUNCTION_MARKER(0x800A7794u, "GAME.BIN");
    static const uint16 visibility[3][2] = {{0u, 0xFFFFu}, {0xDFAEu, 0xFFFFu}, {0xFFFFu, 0xFFFFu}};
    static const sint16 height[31] = {
        0, -1000, -2000, -4000, -2000, 0, 0, 0, -1000, 0, -2000, 0, 0, -2000, -1000,
        0, -1000, -2000, -4000, -2000, 0, 0, 0, -1000, 0, -2000, 0, 0, -2000, -1000, 0};
    uint32 group, index, bank = argument >> 31;
    if (race_config.level >= 31u || frame_state.buffer_index >= 2u || !frame_state.ot_entries)
        abort();
    for (group = 0u; group < 3u; ++group)
    {
        for (index = 0u; index < 6u; ++index)
        {
            const SKY_MODEL *model = &level_models.sky[group][index];
            if (sky_visible(model))
            {
                sky_translation(model, height[race_config.level]);
                sky_render(model, visibility[group][bank]);
            }
        }
    }
}

void game_800B3638(uint32 object)
{
    /* The original function consists of JR RA and a NOP delay slot */
}

void surface_draw_trails(void)
{
    FUNCTION_MARKER(0x800B13A8u, "GAME.BIN");
    uint32 index;
    for (index = 0; index < TRAIL_CAPACITY; ++index)
    {
        TRAIL_SEGMENT *segment = &surface_effects.segments[index];
        POLY_FT4 *packet = &surface_effects.packets[index][frame_state.buffer_index];
        VECTOR input, rotated;
        sint32 screen[3], depth[3], screen4, depth4, area, area4, average;
        if (!(segment->flags & 2u))
            continue;
        ++segment->age;
        if ((sint16)segment->age >= 601)
            segment->flags = 0u;
        if ((sint16)segment->age >= 301)
        {
            if (!((sint16)segment->age & 8) && segment->alpha)
                --segment->alpha;
            setRGB0(packet, segment->alpha, segment->alpha, segment->alpha);
        }
        input.vx = (sint32)((uint32)((sint32)segment->position[0] >> 8) - (uint32)geometry.view_rot.t[0]);
        input.vy = (sint32)((uint32)((sint32)segment->position[1] >> 8) - (uint32)geometry.view_rot.t[1]);
        input.vz = (sint32)((uint32)((sint32)segment->position[2] >> 8) - (uint32)geometry.view_rot.t[2]);
        input.pad = 0;
        frame_apply(&geometry.view_rot, &input, &rotated);
        geometry.object_view.t[0] = (uint32)rotated.vx;
        geometry.object_view.t[1] = (uint32)rotated.vy;
        geometry.object_view.t[2] = (uint32)rotated.vz;
        xport_gte_write_control(5u, (uint32)geometry.object_view.t[0]);
        xport_gte_write_control(6u, (uint32)geometry.object_view.t[1]);
        xport_gte_write_control(7u, (uint32)geometry.object_view.t[2]);
        gte_project3_full_depth(segment->edge, screen, depth, NULL);
        area = NormalClip(screen[0], screen[1], screen[2]);
        packet->p[0].xy.xy = (uint32)screen[0];
        packet->p[1].xy.xy = (uint32)screen[1];
        packet->p[2].xy.xy = (uint32)screen[2];
        depth4 = gte_project_full_depth(&segment->edge[3], &screen4, NULL);
        area4 = NormalClip(screen[1], screen[2], screen4);
        average = AverageZ4(depth[0], depth[1], depth[2], depth4);
        if (area > 0 && area4 < 0)
            continue;
        packet->p[3].xy.xy = (uint32)screen4;
        average = (sint32)((uint32)average + 64u);
        if (average > 64 && average < (sint32)frame_state.ot_entries)
            AddPrim(frame_state.current->ot + average, packet);
    }
}

uint32 surface_find_segment(void)
{
    FUNCTION_MARKER(0x800B175Cu, "GAME.BIN");
    uint32 index, pass;
    for (pass = 0; pass < 2u; ++pass)
    {
        for (index = pass ? 0u : surface_effects.next_slot; index < TRAIL_CAPACITY; ++index)
        {
            if (!(surface_effects.segments[index].flags & 1u))
            {
                surface_effects.next_slot = index;
                return index;
            }
        }
    }
    return ~0u;
}

static sint32 frame_product12(uint32 a, uint32 b)
{
    uint32 product = a * b;
    if ((sint32)product < 0)
        product += 4095u;
    return (sint32)product >> 12;
}

static void frame_edges(TRAIL_SEGMENT *segment, uint32 width, sint32 cosine, sint32 sine)
{
    segment->edge[2].vx = (sint16)(uint16)frame_product12(0u - width, (uint32)cosine);
    segment->edge[2].vz = (sint16)(uint16)frame_product12(0u - (0u - width) * (uint32)sine, 1u);
    segment->edge[2].vy = 0;
    segment->edge[3].vx = (sint16)(uint16)frame_product12(width, (uint32)cosine);
    segment->edge[3].vz = (sint16)(uint16)frame_product12(0u - width * (uint32)sine, 1u);
    segment->edge[3].vy = 0;
}

void surface_update_trails(void)
{
    FUNCTION_MARKER(0x800B053Cu, "GAME.BIN");
    uint32 emitter;
    for (emitter = 0u; emitter < 8u; ++emitter)
    {
        SURFACE_EMITTER *record = surface_effects.emitter + emitter;
        uint32 player, lane, index, width;
        const sint32 *position;
        TRAIL_SEGMENT *segment, *next;
        uint32 new_index;
        uint32 dx, dy, dz, speed, amount, angle;
        sint32 cosine, sine;
        if (!record->active)
            continue;
        player = record->owner;
        lane = record->attachment;
        index = record->segment;
        segment = &surface_effects.segments[index];
        width = record->width;
        speed = (uint32)vehicle_motion[player].rear_speed;
        if ((sint32)speed < 0)
            speed = 0u - speed;
        amount = (uint32)((sint32)speed >> 15);
        if ((sint32)amount <= 0)
            amount = 1u;
        else if ((sint32)amount >= 4)
            amount = 3u;
        amount = 3u - amount;
        position = vehicle_ground[player].wheel_point[lane];
        dx = (uint32)((sint32)((uint32)position[0] - segment->position[0]) >> 8);
        dz = (uint32)((sint32)((uint32)position[2] - segment->position[2]) >> 8);
        dy = (uint32)((sint32)((uint32)position[1] - segment->position[1]) >> 8);
        angle = (uint32)sub_80043450(dx, dz);
        cosine = draft_agent3_missing_800437EC(angle);
        sine = draft_agent3_missing_8004388C(angle);
        if (!(segment->flags & 2u) && (dx || dz))
        {
            segment->flags |= 2u;
            segment->angle = angle;
            if (segment->previous >= 0)
            {
                TRAIL_SEGMENT *previous = &surface_effects.segments[segment->previous];
                uint32 previous_angle = previous->angle, current_angle = segment->angle;
                uint32 delta = current_angle - previous_angle;
                sint32 folded, sin_delta, cos_delta;
                if ((sint32)current_angle < (sint32)previous_angle)
                    delta += 4096u;
                delta = (sint32)delta < 2049 ? delta + 2048u : delta - 2048u;
                if (delta < 512u)
                    folded = (sint32)(0u - delta);
                else if (delta - 512u < 512u)
                    folded = -512;
                else if (delta - 1024u < 512u)
                    folded = 512;
                else if (delta - 1536u < 512u)
                    folded = (sint32)(delta - 2048u);
                else if (delta - 2048u < 512u)
                    folded = (sint32)(delta - 2048u);
                else if (delta - 2560u < 512u)
                    folded = -512;
                else if (delta - 3072u < 512u)
                    folded = 512;
                else
                    folded = (sint32)(delta - 4096u);
                if ((sint32)(previous_angle - current_angle) < 0)
                    folded = (sint32)(0u - (uint32)folded);
                sin_delta = draft_agent3_missing_8004388C((uint32)folded);
                cos_delta = draft_agent3_missing_800437EC((uint32)folded);
                segment->edge[2].vx = (sint16)(uint16)frame_product12(0u - width, (uint32)cos_delta);
                segment->edge[2].vz = (sint16)(uint16)frame_product12(0u - (0u - width) * (uint32)sin_delta, 1u);
                segment->edge[3].vx = (sint16)(uint16)frame_product12(width, (uint32)cos_delta);
                segment->edge[3].vz = (sint16)(uint16)frame_product12(0u - width * (uint32)sin_delta, 1u);
                previous->edge[0].vx = (sint16)(uint16)((uint16)segment->edge[2].vx + previous->dx);
                previous->edge[0].vz = (sint16)(uint16)((uint16)segment->edge[2].vz + previous->dz);
                previous->edge[1].vx = (sint16)(uint16)((uint16)segment->edge[3].vx + previous->dx);
                previous->edge[1].vz = (sint16)(uint16)((uint16)segment->edge[3].vz + previous->dz);
            }
            else
                frame_edges(segment, width, cosine, sine);
        }
        segment->edge[0].vx = (sint16)(uint16)(dx + (uint32)frame_product12(0u - width, (uint32)cosine));
        segment->edge[0].vz = (sint16)(uint16)(dz + (uint32)frame_product12(0u - (0u - width) * (uint32)sine, 1u));
        segment->edge[0].vy = (sint16)(uint16)dy;
        segment->edge[1].vx = (sint16)(uint16)(dx + (uint32)frame_product12(width, (uint32)cosine));
        segment->edge[1].vz = (sint16)(uint16)(dz + (uint32)frame_product12(0u - width * (uint32)sine, 1u));
        segment->edge[1].vy = (sint16)(uint16)dy;
        segment->dx = dx;
        segment->dz = dz;
        if (segment->flags == 1u)
            continue;
        if (((sint32)segment->angle >> 7) == ((sint32)angle >> 7) && (sint16)segment->age <= (sint32)amount)
            continue;
        new_index = surface_find_segment();
        if (new_index >= TRAIL_CAPACITY)
            continue;
        next = &surface_effects.segments[new_index];
        segment->next = (sint32)new_index;
        next->previous = (sint32)index;
        next->next = -3;
        record->segment = (uint8)new_index;
        {
            sint32 difference = (sint32)record->alpha - record->target_alpha;
            if (difference < 0)
                ++record->alpha;
            if (difference > 0)
                --record->alpha;
        }
        segment->flags &= 2u;
        next->position[0] = (uint32)position[0];
        next->position[1] = (uint32)position[1];
        next->position[2] = (uint32)position[2];
        next->flags = 3u;
        next->angle = angle;
        next->alpha = record->alpha;
        next->age = 0;
        {
            uint32 side;
            const uint8 *color = track_surfaces[vehicle_ground[player].surface_type].color;
            for (side = 0; side < 2u; ++side)
            {
                uint32 x = (uint16)segment->edge[side].vx + (uint32)((sint32)segment->position[0] >> 8) - (uint32)((sint32)next->position[0] >> 8);
                uint32 z = (uint16)segment->edge[side].vz + (uint32)((sint32)segment->position[2] >> 8) - (uint32)((sint32)next->position[2] >> 8);
                next->edge[side + 2u].vx = next->edge[side].vx = (sint16)(uint16)x;
                next->edge[side + 2u].vz = next->edge[side].vz = (sint16)(uint16)z;
            }
            for (side = 0; side < 2u; ++side)
            {
                POLY_FT4 *packet = &surface_effects.packets[new_index][side];
                setRGB0(packet, color[0], color[1], color[2]);
            }
        }
    }
}
