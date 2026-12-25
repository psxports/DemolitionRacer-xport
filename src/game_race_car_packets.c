#include "draft_signatures.h"
#include "game_race_scene_packets.h"
#include <stdio.h>
#include <stdlib.h>

static sint32 car_sub(uint32 a, uint32 b)
{
    uint32 result = a - b;
    if (((a ^ b) & (a ^ result) & 0x80000000u) != 0u)
    {
        draft_agent1_missing_diagnostic("Car packet original signed SUB overflow\n");
        abort();
    }
    return (sint32)result;
}

static uint32 car_add(uint32 a, uint32 b)
{
    uint32 result = a + b;
    if ((~(a ^ b) & (a ^ result) & 0x80000000u) != 0u)
    {
        draft_agent1_missing_diagnostic("Car packet original signed ADD overflow\n");
        abort();
    }
    return result;
}

static SVECTOR car_vertex(const uint8 *address, sint32 dx, sint32 dy, sint32 dz)
{
    SVECTOR v;
    uint32 packed = xport_load_le32(address);
    v.vx = (sint16)(car_add(packed, (uint32)dx) & 0xFFFFu);
    v.vy = (sint16)((car_add(packed, ((uint32)dy << 16)) & 0xFFFF0000u) >> 16);
    v.vz = (sint16)car_add(xport_load_le32(address + 4u), (uint32)dz);
    v.pad = 0;
    return v;
}

void scene_draw_transformed(MODEL_MESH model)
{
    const MODEL_HEADER *header = (const MODEL_HEADER *)model.data;
    PsxGteSnapshot saved;
    uint32 i;
    SVECTOR position;
    position.vx = (sint16)car_sub((uint32)header->pos.x, (uint32)geometry.view_rot.t[0]);
    position.vy = (sint16)car_sub((uint32)header->pos.y, (uint32)geometry.view_rot.t[1]);
    position.vz = (sint16)car_sub((uint32)header->pos.z, (uint32)geometry.view_rot.t[2]);
    position.pad = 0;
    xport_gte_write_data(0u, (uint16)position.vx | ((uint32)(uint16)position.vy << 16));
    xport_gte_write_data(1u, (uint16)position.vz);
    xport_gte_mvmva(0x486012u);
    for (i = 0u; i < 3u; ++i)
    {
        xport_gte_write_control(5u + i, xport_gte_read_data(25u + i));
    }
    psx_gte_snapshot(&saved);
    for (i = 0u; i < 5u; ++i)
    {
        xport_gte_write_control(i, xport_load_le32((const uint8 *)&geometry.view_aux[1] + 0u + i * 4u));
    }
    scene_packet_far_core(model, 0, 0, 0);
    SetRotMatrix(&saved.rotation);
}

void scene_draw_translated_mesh(MODEL_MESH model)
{
    sint32 dx, dy, dz, shift, limit;
    const MODEL_HEADER *header = (const MODEL_HEADER *)model.data;
    const uint8 *group, *vertices;
    uint8 *primitive;
    uint32 remaining, bank_bytes;
    uint8 *ordering;
    uint32 type;
    uint32 i;
    if (model.bytes < sizeof(*header) || frame_state.buffer_index > 1u ||
        header->vertices_offset < sizeof(*header) || header->groups_offset < header->vertices_offset ||
        header->vertex_count > (header->groups_offset - header->vertices_offset) / sizeof(SVECTOR) ||
        header->groups_offset > header->packet_offset[0] || header->packet_offset[0] > header->packet_offset[1] ||
        header->packet_offset[1] > model.bytes)
        abort();
    bank_bytes = header->packet_offset[1] - header->packet_offset[0];
    if (bank_bytes > model.bytes - header->packet_offset[1])
        abort();
    remaining = header->packet_offset[0] - header->groups_offset;
    for (i = 0u; i < 3u; ++i)
    {
        xport_gte_write_control(5u + i, 0u);
    }
    dx = car_sub((uint32)(header->pos.x >> 8), (uint32)geometry.view_rot.t[0]);
    dy = car_sub((uint32)(header->pos.y >> 8), (uint32)geometry.view_rot.t[1]);
    dz = car_sub((uint32)(header->pos.z >> 8), (uint32)geometry.view_rot.t[2]);
    group = model.data + header->groups_offset;
    vertices = model.data + header->vertices_offset;
    primitive = model.data + header->packet_offset[frame_state.buffer_index];
    shift = car_sub(projection_state.ot_depth_shift, projection_state.coordinate_shift);
    ordering = (uint8 *)((uintptr)((uint8 *)frame_state.current->ot) + (intptr)(sint32)(uint32)(((uint32)((sint32)header->ot_bias >> (shift & 31)) * 4u)));
    limit = (sint32)projection_state.packet_depth_limit;
    for (;;)
    {
        if (remaining < 4u)
            abort();
        sint32 count = (sint16)xport_load_le16(group);
        uint32 first = 1u;
        type = group[2u];
        if (!count)
            return;
        if (type >= 4u || count < 0)
        {
            draft_agent1_missing_diagnostic("TODO Car50700 primitive table index %u\n", type);
            abort();
        }
        group += 4u;
        remaining -= 4u;
        do
        {
            SVECTOR input[3], fourth;
            sint32 screen[3], depths[3], screen4, depth4, area, depth;
            uint32 stride = (type == 0u || type == 1u) ? 20u : (type == 2u ? 44u : 56u);
            uint32 packet_size = type == 0u ? 32u : (type == 3u ? 52u : 40u);
            uint32 xy_stride = type < 2u ? 8u : 12u;
            int quad = (type == 1u || type == 3u);
            if (stride > remaining || packet_size > bank_bytes)
                abort();
            remaining -= stride;
            bank_bytes -= packet_size;
            for (i = 0u; i < 3u; ++i)
            {
                sint32 index;
                if (quad && !first)
                    index = (sint16)xport_load_le16(group + i * 2u);
                else if (type == 1u)
                    index = group[i * 2u];
                else
                    index = (sint8)group[i * 2u];
                if ((uint32)index >= header->vertex_count)
                    abort();
                input[i] = car_vertex(vertices + (uint32)index * 8u, dx, dy, dz);
            }
            gte_project3_full_depth(input, screen, depths, NULL);
            area = NormalClip(screen[0], screen[1], screen[2]);
            if (!quad)
            {
                depth = AverageZ3(depths[0], depths[1], depths[2]);
                if (area <= 0 && depth > 0)
                {
                    xport_store_le32(primitive + 8u, (uint32)screen[0]);
                    if (depth < limit)
                    {
                        uint8 *slot = (uint8 *)((uintptr)(ordering) + (intptr)(sint32)(uint32)(((uint32)(depth >> (shift & 31)) * 4u)));
                        uint32 head;
                        xport_store_le32(primitive + 8u + xy_stride, (uint32)screen[1]);
                        xport_store_le32(primitive + 8u + xy_stride * 2u, (uint32)screen[2]);
                        head = xport_load_le32(slot);
                        xport_store_le32(slot, gpu_packet_link((uintptr)primitive));
                        xport_store_le32(primitive, (type == 0u ? 0x07000000u : 0x09000000u) | (head & 0xFFFFFFu));
                    }
                }
            }
            else
            {
                sint32 fourth_index = type == 1u ? (sint32)group[6u] : (sint32)(sint8)group[6u];
                xport_store_le32(primitive + 8u, (uint32)screen[0]);
                xport_store_le32(primitive + 8u + xy_stride, (uint32)screen[1]);
                xport_store_le32(primitive + 8u + xy_stride * 2u, (uint32)screen[2]);
                if ((uint32)fourth_index >= header->vertex_count)
                    abort();
                fourth = car_vertex(vertices + (uint32)fourth_index * 8u, dx, dy, dz);
                depth4 = gte_project_full_depth(&fourth, &screen4, NULL);
                if (area <= 0 || NormalClip(screen[1], screen[2], screen4) >= 0)
                {
                    depth = AverageZ4(depths[0], depths[1], depths[2], depth4);
                    xport_store_le32(primitive + 8u + xy_stride * 3u, (uint32)screen4);
                    if (depth > 0 && depth < limit)
                    {
                        uint8 *slot = (uint8 *)((uintptr)(ordering) + (intptr)(sint32)(uint32)(((uint32)(depth >> (shift & 31)) * 4u)));
                        uint32 head = xport_load_le32(slot);
                        xport_store_le32(slot, gpu_packet_link((uintptr)primitive));
                        xport_store_le32(primitive, (type == 1u ? 0x09000000u : 0x0C000000u) | (head & 0xFFFFFFu));
                    }
                }
            }
            count = (sint32)((uint32)count - 1u);
            group += stride;
            primitive += packet_size;
            first = 0u;
        } while (count);
    }
}
