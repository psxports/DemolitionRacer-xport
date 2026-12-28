#include "game.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "psx_gpu.h"

static void frame_apply(MATRIX *matrix, VECTOR *input, VECTOR *output)
{
    SetRotMatrix(matrix);
    ApplyMatrixLV(matrix, input, output);
}

static uint32 sky_visible(const SKY_MODEL *object)
{
    VECTOR point, rotated;
    uint32 shift = projection_state.coordinate_shift & 31;
    sint32 radius = object->radius >> shift;
    sint32 coefficient;
    point.vx = (uint32)(object->pos.x >> 8) + (uint32)object->center.x;
    point.vy = (uint32)(object->pos.y >> 8) + (uint32)object->center.y;
    point.vz = (uint32)(object->pos.z >> 8) + (uint32)object->center.z;
    point.pad = 0;
    frame_apply(&geometry.view_rot, &point, &rotated);
    if ((sint32)((uint32)rotated.vz + (uint32)radius) <= 0 || (sint32)((uint32)rotated.vz - (uint32)radius) >= (sint32)projection_state.far_clip >> shift)
        return 0;
    coefficient = projection_state.clip_normal[0][0];
    if ((sint32)((uint32)rotated.vx * (uint32)coefficient + (uint32)rotated.vz * (uint32)projection_state.clip_normal[0][2]) >> 12 >= radius || (sint32)((0u - rotated.vx) * coefficient + (uint32)rotated.vz * (uint32)projection_state.clip_normal[0][2]) >> 12 >= radius)
        return 0;
    coefficient = projection_state.clip_normal[1][1];
    if ((sint32)((uint32)rotated.vy * (uint32)coefficient + (uint32)rotated.vz * (uint32)projection_state.clip_normal[1][2]) >> 12 >= radius || (sint32)((0u - rotated.vy) * coefficient + (uint32)rotated.vz * (uint32)projection_state.clip_normal[1][2]) >> 12 >= radius)
        return 0;
    projection_state.visible_depth = rotated.vz;
    return 1;
}

static void sky_translation(const SKY_MODEL *object, sint32 y_offset)
{
    VECTOR input, output;
    input.vx = object->pos.x >> 8;
    input.vy = (uint32)(object->pos.y >> 8) + (uint32)y_offset;
    input.vz = object->pos.z >> 8;
    input.pad = 0;
    frame_apply(&geometry.view_rot, &input, &output);
    geometry.object_view.t[0] = (uint32)output.vx;
    geometry.object_view.t[1] = (uint32)output.vy;
    geometry.object_view.t[2] = (uint32)output.vz;
    xport_gte_write_control(5, geometry.object_view.t[0]);
    xport_gte_write_control(6, geometry.object_view.t[1]);
    xport_gte_write_control(7, geometry.object_view.t[2]);
}

static uint32 frame_outcode(sint32 screen)
{
    sint32 x = (sint16)screen, y = (sint16)((uint32)screen >> 16);
    uint32 code = 15;
    if (x >= 0)
    {
        code &= 14;
        if (x < 512)
            code &= 11;
    }
    if (y >= 0)
    {
        code &= 13;
        if (y < 240)
            code &= 7;
    }
    return code;
}

static void sky_render(const SKY_MODEL *model, uint16 visibility)
{
    uint32 face;
    uint32 *ot = frame_state.current->ot + frame_state.ot_entries - 1;
    for (face = 0; face < 16; ++face)
    {
        const SKY_FACE *polygon = model->faces + face;
        uint8 *packet = polygon->packet[frame_state.buffer_index];
        SVECTOR input[3];
        sint32 screens[3], depths[3], last;
        uint32 i, head;
        if (!(visibility & 1u << face))
            continue;
        for (i = 0; i < 3; ++i)
        {
            input[i] = *polygon->vertices[i];
        }
        gte_project3_full_depth(input, screens, depths, NULL);
        POINT_T *points = polygon->vertices[3] ? ((POLY_FT4 *)packet)->p : ((POLY_FT3 *)packet)->p;
        for (i = 0; i < 3; ++i)
        {
            points[i].xy.xy = screens[i];
        }
        if (polygon->vertices[3])
        {
            uint32 reject = 15;
            for (i = 0; i < 3; ++i)
            {
                reject &= frame_outcode(screens[i]);
            }
            gte_project_full_depth(polygon->vertices[3], &last, NULL);
            points[3].xy.xy = last;
            if (reject & frame_outcode(last))
                continue;
        }
        head = *ot;
        *ot = gpu_packet_link((uintptr)packet);
        *(uint32 *)packet = (polygon->vertices[3] ? 0x09000000 : 0x07000000) | head & 0xFFFFFF;
    }
}

void sky_draw(uint32 argument)
{
    FUNCTION_MARKER(0x800A7794, "GAME.BIN");
    static const uint16 visibility[3][2] = {
        {0,      0xFFFF},
        {0xDFAE, 0xFFFF},
        {0xFFFF, 0xFFFF},
    };
    static const sint16 height[31] = {0, -1000, -2000, -4000, -2000, 0, 0, 0, -1000, 0, -2000, 0, 0, -2000, -1000, 0, -1000, -2000, -4000, -2000, 0, 0, 0, -1000, 0, -2000, 0, 0, -2000, -1000, 0};
    uint32 group, index, bank = argument >> 31;
    XASSERT(race_config.level < 31 && frame_state.buffer_index < 2 && frame_state.ot_entries);
    for (group = 0; group < 3; ++group)
    {
        for (index = 0; index < 6; ++index)
        {
            const SKY_MODEL *model = &level_models.sky[group][index];
            hd_sky(model, visibility[group][bank], height[race_config.level]);
            if (sky_visible(model))
            {
                sky_translation(model, height[race_config.level]);
                sky_render(model, visibility[group][bank]);
            }
        }
    }
}

void surface_draw_trails(void)
{
    FUNCTION_MARKER(0x800B13A8, "GAME.BIN");
    uint32 index;
    for (index = 0; index < TRAIL_CAPACITY; ++index)
    {
        TRAIL_SEGMENT *segment = &surface_effects.segments[index];
        POLY_FT4 *packet = &surface_effects.packets[index][frame_state.buffer_index];
        VECTOR input, rotated;
        sint32 screen[3], depth[3], screen4, depth4, area, area4, average;
        if (!(segment->flags & 2))
            continue;
        ++segment->age;
        if ((sint16)segment->age >= 601)
            segment->flags = 0;
        if ((sint16)segment->age >= 301)
        {
            if (!((sint16)segment->age & 8) && segment->alpha)
                --segment->alpha;
            setRGB0(packet, segment->alpha, segment->alpha, segment->alpha);
        }
        input.vx = (uint32)((sint32)segment->position.bits[0] >> 8) - (uint32)geometry.view_rot.t[0];
        input.vy = (uint32)((sint32)segment->position.bits[1] >> 8) - (uint32)geometry.view_rot.t[1];
        input.vz = (uint32)((sint32)segment->position.bits[2] >> 8) - (uint32)geometry.view_rot.t[2];
        input.pad = 0;
        frame_apply(&geometry.view_rot, &input, &rotated);
        geometry.object_view.t[0] = (uint32)rotated.vx;
        geometry.object_view.t[1] = (uint32)rotated.vy;
        geometry.object_view.t[2] = (uint32)rotated.vz;
        xport_gte_write_control(5, geometry.object_view.t[0]);
        xport_gte_write_control(6, geometry.object_view.t[1]);
        xport_gte_write_control(7, geometry.object_view.t[2]);
        gte_project3_full_depth(segment->edge, screen, depth, NULL);
        area = NormalClip(screen[0], screen[1], screen[2]);
        packet->p[0].xy.xy = screen[0];
        packet->p[1].xy.xy = screen[1];
        packet->p[2].xy.xy = screen[2];
        depth4 = gte_project_full_depth(&segment->edge[3], &screen4, NULL);
        area4 = NormalClip(screen[1], screen[2], screen4);
        average = AverageZ4(depth[0], depth[1], depth[2], depth4);
        if (area > 0 && area4 < 0)
            continue;
        packet->p[3].xy.xy = screen4;
        average += 64u;
        if (average > 64 && average < (sint32)frame_state.ot_entries)
        {
            AddPrim(frame_state.current->ot + average, packet);
        }
    }
    hd_trails();
}

sint32 surface_find_segment(void)
{
    FUNCTION_MARKER(0x800B175C, "GAME.BIN");
    uint32 index, pass;
    for (pass = 0; pass < 2; ++pass)
    {
        for (index = pass ? 0 : surface_effects.next_slot; index < TRAIL_CAPACITY; ++index)
        {
            if (!(surface_effects.segments[index].flags & 1))
            {
                surface_effects.next_slot = index;
                return index;
            }
        }
    }
    return -1;
}

static sint32 frame_product12(uint32 a, uint32 b)
{
    uint32 product = a * b;
    if ((sint32)product < 0)
        product += 4095;
    return (sint32)product >> 12;
}

static void frame_edges(TRAIL_SEGMENT *segment, uint32 width, sint32 c, sint32 s)
{
    segment->edge[2].vx = (sint16)frame_product12(0 - width, c);
    segment->edge[2].vz = (sint16)frame_product12(0 - (0 - width) * s, 1);
    segment->edge[2].vy = 0;
    segment->edge[3].vx = (sint16)frame_product12(width, c);
    segment->edge[3].vz = (sint16)frame_product12(0 - width * s, 1);
    segment->edge[3].vy = 0;
}

void surface_update_trails(void)
{
    FUNCTION_MARKER(0x800B053C, "GAME.BIN");
    uint32 emitter;
    for (emitter = 0; emitter < 8; ++emitter)
    {
        SURFACE_EMITTER *record = surface_effects.emitter + emitter;
        uint32 player, lane, index, width;
        const sint32 *position;
        TRAIL_SEGMENT *segment, *next;
        sint32 new_index;
        uint32 dx, dy, dz, speed, amount, angle;
        sint32 c, s;
        if (!record->active)
            continue;
        player = record->owner;
        lane = record->attachment;
        index = record->segment;
        segment = &surface_effects.segments[index];
        width = record->width;
        speed = vehicle_motion[player].rear_speed;
        if ((sint32)speed < 0)
            speed = 0 - speed;
        amount = (sint32)speed >> 15;
        if ((sint32)amount <= 0)
            amount = 1;
        else if ((sint32)amount >= 4)
            amount = 3;
        amount = 3 - amount;
        position = vehicle_ground[player].wheel_point[lane].component;
        dx = (sint32)(position[0] - segment->position.bits[0]) >> 8;
        dz = (sint32)(position[2] - segment->position.bits[2]) >> 8;
        dy = (sint32)(position[1] - segment->position.bits[1]) >> 8;
        angle = race_atan2(dx, dz);
        c = rcos((sint32)angle);
        s = rsin((sint32)angle);
        if (!(segment->flags & 2) && (dx || dz))
        {
            segment->flags |= 2;
            segment->angle = angle;
            if (segment->previous >= 0)
            {
                TRAIL_SEGMENT *previous = &surface_effects.segments[segment->previous];
                uint32 previous_angle = previous->angle, current_angle = segment->angle;
                uint32 delta = current_angle - previous_angle;
                sint32 folded, sin_delta, cos_delta;
                if ((sint32)current_angle < (sint32)previous_angle)
                    delta += 4096;
                delta = (sint32)delta < 2049 ? delta + 2048 : delta - 2048;
                if (delta < 512)
                    folded = 0 - delta;
                else if (delta - 512 < 512)
                    folded = -512;
                else if (delta - 1024 < 512)
                    folded = 512;
                else if (delta - 1536 < 512)
                    folded = delta - 2048;
                else if (delta - 2048 < 512)
                    folded = delta - 2048;
                else if (delta - 2560 < 512)
                    folded = -512;
                else if (delta - 3072 < 512)
                    folded = 512;
                else
                    folded = delta - 4096;
                if ((sint32)(previous_angle - current_angle) < 0)
                    folded = 0u - folded;
                sin_delta = rsin(folded);
                cos_delta = rcos(folded);
                segment->edge[2].vx = (sint16)frame_product12(0 - width, cos_delta);
                segment->edge[2].vz = (sint16)frame_product12(0 - (0 - width) * sin_delta, 1);
                segment->edge[3].vx = (sint16)frame_product12(width, cos_delta);
                segment->edge[3].vz = (sint16)frame_product12(0 - width * sin_delta, 1);
                previous->edge[0].vx = (sint16)((uint16)segment->edge[2].vx + previous->dx);
                previous->edge[0].vz = (sint16)((uint16)segment->edge[2].vz + previous->dz);
                previous->edge[1].vx = (sint16)((uint16)segment->edge[3].vx + previous->dx);
                previous->edge[1].vz = (sint16)((uint16)segment->edge[3].vz + previous->dz);
            }
            else
                frame_edges(segment, width, c, s);
        }
        segment->edge[0].vx = (sint16)(dx + frame_product12(0 - width, c));
        segment->edge[0].vz = (sint16)(dz + frame_product12(0 - (0 - width) * s, 1));
        segment->edge[0].vy = (sint16)dy;
        segment->edge[1].vx = (sint16)(dx + frame_product12(width, c));
        segment->edge[1].vz = (sint16)(dz + frame_product12(0 - width * s, 1));
        segment->edge[1].vy = (sint16)dy;
        segment->dx = dx;
        segment->dz = dz;
        if (segment->flags == 1)
            continue;
        if ((sint32)segment->angle >> 7 == (sint32)angle >> 7 && (sint16)segment->age <= (sint32)amount)
            continue;
        new_index = surface_find_segment();
        if (new_index < 0 || new_index >= TRAIL_CAPACITY)
            continue;
        next = &surface_effects.segments[new_index];
        segment->next = new_index;
        next->previous = index;
        next->next = -3;
        record->segment = (uint8)new_index;
        {
            sint32 difference = record->alpha - record->target_alpha;
            if (difference < 0)
                ++record->alpha;
            if (difference > 0)
                --record->alpha;
        }
        segment->flags &= 2;
        next->position.bits[0] = position[0];
        next->position.bits[1] = position[1];
        next->position.bits[2] = position[2];
        next->flags = 3;
        next->angle = angle;
        next->alpha = record->alpha;
        next->age = 0;
        {
            uint32 side;
            const uint8 *color = track_surfaces[vehicle_ground[player].surface_type].color;
            for (side = 0; side < 2; ++side)
            {
                uint32 x = (uint16)segment->edge[side].vx + (uint32)((sint32)segment->position.bits[0] >> 8) - (uint32)((sint32)next->position.bits[0] >> 8);
                uint32 z = (uint16)segment->edge[side].vz + (uint32)((sint32)segment->position.bits[2] >> 8) - (uint32)((sint32)next->position.bits[2] >> 8);
                next->edge[side + 2].vx = next->edge[side].vx = (sint16)x;
                next->edge[side + 2].vz = next->edge[side].vz = (sint16)z;
            }
            for (side = 0; side < 2; ++side)
            {
                POLY_FT4 *packet = &surface_effects.packets[new_index][side];
                setRGB0(packet, color[0], color[1], color[2]);
            }
        }
    }
}
