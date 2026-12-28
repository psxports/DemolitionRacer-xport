#include "game.h"
#include "race_scene_packets.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static sint32 car_sub(uint32 a, uint32 b)
{
    uint32 result = a - b;
    XASSERT(!(((a ^ b) & (a ^ result) & 0x80000000) != 0));
    return (sint32)result;
}

static uint32 car_add(uint32 a, uint32 b)
{
    uint32 result = a + b;
    XASSERT(!((~(a ^ b) & (a ^ result) & 0x80000000) != 0));
    return result;
}

static SVECTOR car_vertex(const uint8 *address, sint32 dx, sint32 dy, sint32 dz)
{
    SVECTOR v;
    uint32 packed, packed_z;
    /* the signed overflow checks use both halves of each word */
    memcpy(&packed, address, sizeof(packed));
    memcpy(&packed_z, address + 4, sizeof(packed_z));
    v.vx = (sint16)(car_add(packed, dx) & 0xFFFF);
    v.vy = (sint16)((car_add(packed, (uint32)dy << 16) & 0xFFFF0000) >> 16);
    v.vz = (sint16)car_add(packed_z, dz);
    v.pad = 0;
    return v;
}

void scene_draw_transformed(MODEL_MESH model)
{
    const MODEL_HEADER *header = (const MODEL_HEADER *)model.data;
    PsxGteSnapshot saved;
    uint32 i;
    SVECTOR position;
    position.vx = (sint16)car_sub(header->pos.x, geometry.view_rot.t[0]);
    position.vy = (sint16)car_sub(header->pos.y, geometry.view_rot.t[1]);
    position.vz = (sint16)car_sub(header->pos.z, geometry.view_rot.t[2]);
    position.pad = 0;
    xport_gte_write_data(0, (uint16)position.vx | (uint32)(uint16)position.vy << 16);
    xport_gte_write_data(1, (uint16)position.vz);
    xport_gte_mvmva(0x486012);
    for (i = 0; i < 3; ++i)
    {
        xport_gte_write_control(5 + i, xport_gte_read_data(25 + i));
    }
    psx_gte_snapshot(&saved);
    SetRotMatrix(&geometry.view_aux[1]);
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
    XASSERT(model.bytes >= sizeof(*header) && frame_state.buffer_index <= 1 && header->vertices_offset >= sizeof(*header) && header->groups_offset >= header->vertices_offset && header->vertex_count <= (header->groups_offset - header->vertices_offset) / sizeof(SVECTOR) && header->groups_offset <= header->packet_offset[0] && header->packet_offset[0] <= header->packet_offset[1] && header->packet_offset[1] <= model.bytes);
    bank_bytes = header->packet_offset[1] - header->packet_offset[0];
    XASSERT(bank_bytes <= model.bytes - header->packet_offset[1]);
    remaining = header->packet_offset[0] - header->groups_offset;
    for (i = 0; i < 3; ++i)
    {
        xport_gte_write_control(5 + i, 0);
    }
    dx = car_sub(header->pos.x >> 8, geometry.view_rot.t[0]);
    dy = car_sub(header->pos.y >> 8, geometry.view_rot.t[1]);
    dz = car_sub(header->pos.z >> 8, geometry.view_rot.t[2]);
    hd_pose(model.data, dx, dy, dz);
    group = model.data + header->groups_offset;
    vertices = model.data + header->vertices_offset;
    primitive = model.data + header->packet_offset[frame_state.buffer_index];
    shift = car_sub(projection_state.ot_depth_shift, projection_state.coordinate_shift);
    ordering = (uint8 *)((uintptr)((uint8 *)frame_state.current->ot) + (intptr)(sint32)((header->ot_bias >> (shift & 31)) * 4u));
    limit = projection_state.packet_depth_limit;
    for (;;)
    {
        XASSERT(remaining >= 4);
        sint16 group_count;
        memcpy(&group_count, group, sizeof(group_count));
        sint32 count = group_count;
        uint32 first = 1;
        type = group[2];
        if (!count)
            return;
        XASSERT(type < 4 && count >= 0);
        group += 4u;
        remaining -= 4;
        do
        {
            SVECTOR input[3], fourth;
            sint32 screen[3], depths[3], screen4, depth4, area, depth;
            uint32 stride = (type == 0 || type == 1) ? 20 : (type == 2 ? 44 : 56);
            uint32 packet_size = type == 0 ? 32 : (type == 3 ? 52 : 40);
            TEXTURED_FACE face;
            int quad = type == 1 || type == 3;
            XASSERT(stride <= remaining && packet_size <= bank_bytes);
            remaining -= stride;
            bank_bytes -= packet_size;
            XASSERT(!((uintptr)primitive & 3u));
            texture_bind_face(&face, primitive, type);
            for (i = 0; i < 3; ++i)
            {
                sint32 index;
                if (quad && !first)
                {
                    sint16 vertex_index;
                    memcpy(&vertex_index, group + i * 2, sizeof(vertex_index));
                    index = vertex_index;
                }
                else if (type == 1)
                    index = group[i * 2];
                else
                    index = (sint8)group[i * 2];
                XASSERT((uint32)index < header->vertex_count);
                input[i] = car_vertex(vertices + index * 8u, dx, dy, dz);
            }
            gte_project3_full_depth(input, screen, depths, NULL);
            area = NormalClip(screen[0], screen[1], screen[2]);
            if (!quad)
            {
                depth = AverageZ3(depths[0], depths[1], depths[2]);
                if (area <= 0 && depth > 0)
                {
                    face.position[0]->xy = screen[0];
                    if (depth < limit)
                    {
                        uint32 *slot = (uint32 *)((uintptr)ordering + (intptr)(sint32)((depth >> (shift & 31)) * 4u));
                        uint32 head;
                        face.position[1]->xy = screen[1];
                        face.position[2]->xy = screen[2];
                        head = *slot;
                        *slot = gpu_packet_link((uintptr)primitive);
                        hd_face(primitive, input, NULL);
                        *face.tag = (type == 0 ? 0x07000000 : 0x09000000) | head & 0xFFFFFF;
                    }
                }
            }
            else
            {
                sint32 fourth_index = type == 1 ? (sint32)group[6] : (sint32)(sint8)group[6];
                face.position[0]->xy = screen[0];
                face.position[1]->xy = screen[1];
                face.position[2]->xy = screen[2];
                XASSERT((uint32)fourth_index < header->vertex_count);
                fourth = car_vertex(vertices + fourth_index * 8u, dx, dy, dz);
                depth4 = gte_project_full_depth(&fourth, &screen4, NULL);
                if (area <= 0 || NormalClip(screen[1], screen[2], screen4) >= 0)
                {
                    depth = AverageZ4(depths[0], depths[1], depths[2], depth4);
                    face.position[3]->xy = screen4;
                    if (depth > 0 && depth < limit)
                    {
                        uint32 *slot = (uint32 *)((uintptr)ordering + (intptr)(sint32)((depth >> (shift & 31)) * 4u));
                        uint32 head = *slot;
                        *slot = gpu_packet_link((uintptr)primitive);
                        hd_face(primitive, input, &fourth);
                        *face.tag = (type == 1 ? 0x09000000 : 0x0C000000) | head & 0xFFFFFF;
                    }
                }
            }
            count -= 1u;
            group += stride;
            primitive += packet_size;
            first = 0;
        } while (count);
    }
}
