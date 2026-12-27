#include "game.h"
#include "psx_gpu.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "race_scene_packets.h"

const SCENE_SUBDIVISION_RULE scene_triangle_rules[8] = {
    {0, 0},
    {1, 0},
    {1, 1},
    {2, 0},
    {1, 2},
    {2, 2},
    {2, 1},
    {3, 0},
};

const SCENE_SUBDIVISION_RULE scene_quad_rules[16] = {
    {0, 0},
    {1, 0},
    {1, 1},
    {2, 0},
    {1, 2},
    {3, 0},
    {2, 1},
    {4, 0},
    {1, 3},
    {2, 3},
    {3, 1},
    {4, 3},
    {2, 2},
    {4, 2},
    {4, 1},
    {5, 0},
};

typedef struct SCENE_FACE_FORMAT
{
    uint8 stride, words;
} SCENE_FACE_FORMAT;

static const SCENE_FACE_FORMAT scene_face_formats[4] = {
    {20, 7 },
    {24, 9 },
    {24, 9 },
    {28, 12},
};

typedef struct SCENE_TEXTURE
{
    uint16 uv0, clut, uv1, tpage, uv2, uv3;
} SCENE_TEXTURE;

typedef char SCENE_TEXTURE_SIZE_CHECK[sizeof(SCENE_TEXTURE) == 12 ? 1 : -1];
typedef char SCENE_PACKET_SIZE_CHECK[sizeof(POLY_FT3) == 32 && sizeof(POLY_FT4) == 40 && sizeof(POLY_GT3) == 40 && sizeof(POLY_GT4) == 52 ? 1 : -1];

void scene_load_subdivision_vertex(uint32 index, const SceneSubdivisionVertex *vertex)
{
    xport_gte_write_data(index * 2, (uint16)vertex->x | (uint32)(uint16)vertex->y << 16);
    xport_gte_write_data(index * 2 + 1, vertex->z);
}

uint32 scene_link_subdivision(void *packet, uint8 *ordering, uint32 depth, uint32 bytes)
{
    uint32 *slot = (uint32 *)((uintptr)ordering + (intptr)(sint32)(depth * 4));
    setlen(packet, (uint8)(bytes / 4u - 1u));
    AddPrim(slot, packet);
    scene_packets.cursor = (uint8 *)packet + bytes;
    return *slot;
}

void scene_validate_packed(MODEL_MESH model)
{
    const MODEL_HEADER *header;
    uint32 group;
    XASSERT(model.bytes >= sizeof(MODEL_HEADER) && !(((uintptr)model.data & 3u)));
    header = (const MODEL_HEADER *)model.data;
    group = header->groups_offset;
    XASSERT(header->signature == 0x00585350 && header->vertices_offset == sizeof(*header) && group == sizeof(*header) + header->vertex_count * sizeof(SVECTOR) && group <= model.bytes && !(header->packet_offset[0]) && !(header->packet_offset[1]));
    for (;;)
    {
        uint32 count, kind, stride, i;
        XASSERT(model.bytes - group >= 4);
        uint16 faces;
        memcpy(&faces, model.data + group, sizeof(faces));
        count = faces;
        kind = model.data[group + 2];
        stride = model.data[group + 3];
        group += 4;
        if (!count && !stride)
            return;
        XASSERT(count && count <= 32767 && kind < 4 && stride == scene_face_formats[kind].stride && count <= (model.bytes - group) / stride);
        for (i = 0; i < count; ++i)
        {
            uint32 j, quad = kind & 1;
            const uint8 *indices = model.data + group + (quad ? 12 : 10);
            for (j = 0; j < 3 + quad; ++j)
            {
                XASSERT(indices[j] < header->vertex_count);
            }
            group += stride;
        }
    }
}

static void scene_packet_vertex(SceneSubdivisionVertex *vertex, const SVECTOR *source, uint32 dx, uint32 dy, uint32 dz)
{
    vertex->x = (sint16)((uint32)source->vx + dx);
    vertex->y = (sint16)((uint32)source->vy + dy);
    vertex->z = (sint16)((uint32)source->vz + dz);
}

static void scene_packet_load_vertex(const SceneSubdivisionVertex *vertex, uint32 slot)
{
    xport_gte_write_data(slot, (uint16)vertex->x | (uint32)(uint16)vertex->y << 16);
    xport_gte_write_data(slot + 1, (uint16)vertex->z);
}

static sint16 scene_packet_clip(uint32 screen)
{
    sint32 x = (sint16)screen, y = (sint16)(screen >> 16);
    uint32 result = x < 0 ? 1 : 0;
    if (x >= (sint32)frame_state.viewport_width)
        result |= 2;
    if (y < 0)
        result |= 4;
    if (y >= (sint32)frame_state.viewport_height)
        result |= 8;
    return (sint16)result;
}

void scene_draw_detail(MODEL_MESH model)
{
    uint8 *frame_ot = NULL;
    const MODEL_HEADER *mesh = (const MODEL_HEADER *)model.data;
    const uint8 *stream = model.data + mesh->groups_offset;
    const SVECTOR *vertices = (const SVECTOR *)(model.data + mesh->vertices_offset);
    uint8 *ordering;
    uint32 dx;
    uint32 dy;
    uint32 dz;
    sint32 maximum;
    uint32 i;
    if ((sint32)projection_state.visible_depth >= (sint16)mesh->lod_word)
    {
        scene_draw_distant(model);
        return;
    }
    for (i = 0; i < 3; ++i)
    {
        xport_gte_write_control(5 + i, 0);
    }
    dx = mesh->pos.x - (uint32)geometry.view_rot.t[0];
    dy = mesh->pos.y - (uint32)geometry.view_rot.t[1];
    dz = mesh->pos.z - (uint32)geometry.view_rot.t[2];
    frame_ot = (uint8 *)frame_state.current->ot;
    ordering = (uint8 *)((uintptr)frame_ot + (intptr)(sint32)((mesh->ot_bias >> (projection_state.ot_depth_shift - projection_state.coordinate_shift & 31)) * 4u));
    maximum = (sint32)projection_state.far_clip >> 4;
    if (!stream[3])
    {
        gpu_packet_link((uintptr)frame_ot);
        return;
    }
    while (stream[3])
    {
        sint16 count;
        sint32 index;
        memcpy(&count, stream, sizeof(count));
        uint32 kind = stream[2];
        stream += 4u;
        for (index = 0; index < count; ++index)
        {
            if (kind > 3)
                break;
            SceneSubdivisionVertex vertex[4] = {
                {0},
            };
            SceneSubdivisionFace face = {
                {&vertex[0], &vertex[1], &vertex[2], &vertex[3]},
                {0}
            };
            SceneSubdivisionHeader header = {0};
            uint32 quad = kind & 1;
            uint32 shaded = kind >> 1;
            uint32 vertex_count = quad ? 4 : 3;
            uint32 stride = scene_face_formats[kind].stride;
            uint8 *output = scene_packets.cursor;
            uint32 screen[4] = {0}, colors[4] = {0};
            uint32 threshold;
            uint32 command;
            uint32 words = scene_face_formats[kind].words;
            uint32 bytes = (words + 1) * 4;
            sint32 area, depth;
            XASSERT(scene_packets.capacity >= bytes && (uintptr)output - (uintptr)scene_packets.bank[frame_state.buffer_index] <= scene_packets.capacity - bytes);
            TEXTURED_FACE polygon;
            SCENE_TEXTURE texture = {0};
            texture_bind_face(&polygon, output, kind);
            memcpy(&texture, stream, quad ? sizeof(texture) : 10);
            for (i = 0; i < vertex_count; ++i)
            {
                scene_packet_vertex(&vertex[i], vertices + stream[(quad ? 12 : 10) + i], dx, dy, dz);
            }
            for (i = 0; i < 3; ++i)
            {
                scene_packet_load_vertex(&vertex[i], i * 2);
            }
            xport_gte_execute(0x280030);
            xport_gte_execute(0x1400006);
            area = xport_gte_read_data(24);
            if (!quad && area > 0)
            {
                stream += stride;
                continue;
            }
            if (!quad)
                xport_gte_execute(0x158002D);
            for (i = 0; i < 3; ++i)
            {
                screen[i] = xport_gte_read_data(12 + i);
                polygon.position[i]->xy = screen[i];
            }
            if (quad)
            {
                scene_packet_load_vertex(&vertex[3], 0);
                xport_gte_execute(0x180001);
                xport_gte_execute(0x1400006);
                if (area > 0 && (sint32)xport_gte_read_data(24) < 0)
                {
                    stream += stride;
                    continue;
                }
                xport_gte_execute(0x168002E);
                screen[3] = xport_gte_read_data(14);
                polygon.position[3]->xy = screen[3];
            }
            depth = xport_gte_read_data(7);
            if (depth < 0 || depth >= maximum)
            {
                stream += stride;
                continue;
            }
            if (!shaded)
            {
                uint32 color_index = quad ? 20 : 16;
                colors[0] = fog_palette[stream[color_index]] | (uint32)stream[color_index + 2] << 24;
                threshold = stream[color_index + 1];
            }
            else
            {
                uint32 color_index = quad ? 20 : 16;
                command = (stream[(quad ? 25 : 20)] & 3u) << 24;
                for (i = 0; i < vertex_count; ++i)
                {
                    colors[i] = fog_palette[stream[color_index + i]] | command;
                }
                threshold = stream[(quad ? 24 : 19)];
            }
            if (depth < (sint32)(threshold * 4))
            {
                uint32 emitted;
                const uint16 uv[4] = {texture.uv0, texture.uv1, texture.uv2, texture.uv3};
                header.ordering = ordering;
                header.color = quad ? colors[0] & 0x03FFFFFF : colors[0];
                header.tpage = texture.tpage;
                header.clut = texture.clut;
                for (i = 0; i < 4; ++i)
                {
                    face.edges[i] = stream[(quad ? 16 : 13) + i];
                }
                for (i = 0; i < vertex_count; ++i)
                {
                    sint32 z = xport_gte_read_data((quad ? 16 : 17) + i);
                    vertex[i].depth = (sint16)(z < 128 ? 128 : z > 2048 ? 2048 : z);
                    vertex[i].uv = (sint16)uv[i];
                    vertex[i].clip = scene_packet_clip(screen[i]);
                    if (shaded)
                        vertex[i].color = colors[i];
                }
                emitted = kind == 0 ? scene_subdivide_ft3(&header, &face, 0) : kind == 1 ? scene_subdivide_ft4(&header, &face, 0) : kind == 2 ? scene_subdivide_gt3(&header, &face, 0) : scene_subdivide_gt4(&header, &face, 0);
                if (!emitted)
                {
                    stream += stride;
                    continue;
                }
            }
            if (shaded)
            {
                for (i = 0; i < vertex_count; ++i)
                {
                    polygon.color[i]->rgbc = colors[i] | (!i ? (quad ? 0x3C000000 : 0x34000000) : 0);
                }
            }
            else
                polygon.color[0]->rgbc = colors[0];
            polygon.uv[0]->uv = texture.uv0;
            *polygon.palette = texture.clut;
            polygon.uv[1]->uv = texture.uv1;
            *polygon.page = texture.tpage;
            polygon.uv[2]->uv = texture.uv2;
            if (quad)
                polygon.uv[3]->uv = texture.uv3;
            uint32 shift = projection_state.ot_depth_shift - projection_state.coordinate_shift & 31;
            uint32 *bucket = (uint32 *)((uintptr)ordering + (intptr)(sint32)((depth >> shift) * 4u));
            *polygon.tag = words << 24;
            AddPrim(bucket, output);
            scene_packets.cursor += bytes;
            stream += stride;
        }
    }
}

void scene_packet_far_core(MODEL_MESH model, sint32 relative_x, sint32 relative_y, sint32 relative_z)
{
    const MODEL_HEADER *mesh = (const MODEL_HEADER *)model.data;
    const uint8 *stream = model.data + mesh->groups_offset;
    const SVECTOR *vertices = (const SVECTOR *)(model.data + mesh->vertices_offset);
    uint8 *output = scene_packets.cursor;
    uint32 i;
    uint8 *ordering;
    uint32 shift = projection_state.ot_depth_shift - projection_state.coordinate_shift & 31;
    sint32 maximum = projection_state.packet_depth_limit;
    ordering = (uint8 *)((uintptr)((uint8 *)frame_state.current->ot) + (intptr)(sint32)((mesh->ot_bias >> shift) * 4u));
    for (;;)
    {
        sint16 count;
        sint32 index;
        memcpy(&count, stream, sizeof(count));
        uint32 selector = stream[2];
        if (!count)
            break;
        XASSERT(selector < 4);
        stream += 4u;
        for (index = 0; index < count; ++index)
        {
            uint32 kind = selector;
            uint32 quad = kind & 1;
            uint32 shaded = kind >> 1;
            uint32 vertex_count = quad ? 4 : 3;
            uint32 stride = scene_face_formats[kind].stride;
            uint32 words = scene_face_formats[kind].words;
            uint32 colors[4] = {0};
            sint32 area, depth;
            SceneSubdivisionVertex vertex[4] = {
                {0},
            };
            XASSERT(scene_packets.capacity >= (words + 1) * 4 && (uintptr)output - (uintptr)scene_packets.bank[frame_state.buffer_index] <= scene_packets.capacity - (words + 1u) * 4u);
            TEXTURED_FACE polygon;
            SCENE_TEXTURE texture = {0};
            texture_bind_face(&polygon, output, kind);
            memcpy(&texture, stream, quad ? sizeof(texture) : 10);
            for (i = 0; i < vertex_count; ++i)
            {
                scene_packet_vertex(&vertex[i], vertices + stream[(quad ? 12 : 10) + i], relative_x, relative_y, relative_z);
            }
            for (i = 0; i < 3; ++i)
            {
                scene_packet_load_vertex(&vertex[i], i * 2);
            }
            if (shaded)
            {
                uint32 color_index = quad ? 20 : 16;
                for (i = 0; i < vertex_count; ++i)
                {
                    colors[i] = fog_palette[stream[color_index + i]];
                    if (!i)
                        colors[i] |= (uint32)stream[(quad ? 25 : 20)] << 24;
                    polygon.color[i]->rgbc = colors[i];
                }
                polygon.uv[0]->uv = texture.uv0;
                *polygon.palette = texture.clut;
                polygon.uv[1]->uv = texture.uv1;
                *polygon.page = texture.tpage;
                polygon.uv[2]->uv = texture.uv2;
                if (quad)
                    polygon.uv[3]->uv = texture.uv3;
            }
            xport_gte_execute(0x280030);
            xport_gte_execute(0x1400006);
            area = xport_gte_read_data(24);
            if (!shaded && !quad)
            {
                colors[0] = fog_palette[stream[16]] | (uint32)stream[18] << 24;
                polygon.color[0]->rgbc = colors[0];
                polygon.uv[0]->uv = texture.uv0;
                *polygon.palette = texture.clut;
            }
            if (quad)
            {
                if (!shaded)
                {
                    polygon.uv[0]->uv = texture.uv0;
                    *polygon.palette = texture.clut;
                    polygon.uv[1]->uv = texture.uv1;
                    *polygon.page = texture.tpage;
                }
                for (i = 0; i < 3; ++i)
                {
                    polygon.position[i]->xy = xport_gte_read_data(12 + i);
                }
                scene_packet_load_vertex(&vertex[3], 0);
                xport_gte_execute(0x180001);
                if (!shaded)
                {
                    colors[0] = fog_palette[stream[20]] | (uint32)stream[22] << 24;
                    polygon.color[0]->rgbc = colors[0];
                }
                if (area > 0)
                {
                    sint32 second_area;
                    xport_gte_execute(0x1400006);
                    second_area = xport_gte_read_data(24);
                    xport_gte_execute(0x168002E);
                    if (second_area < 0)
                    {
                        stream += stride;
                        continue;
                    }
                }
                else
                {
                    xport_gte_execute(0x168002E);
                }
                depth = xport_gte_read_data(7);
                polygon.position[3]->xy = xport_gte_read_data(14);
                if (depth <= 0 || depth >= maximum)
                {
                    stream += stride;
                    continue;
                }
                if (!shaded)
                {
                    polygon.uv[2]->uv = texture.uv2;
                    polygon.uv[3]->uv = texture.uv3;
                }
            }
            else
            {
                /* AVSZ3 executes in the original positive-area branch delay slot */
                xport_gte_execute(0x158002D);
                if (area > 0)
                {
                    stream += stride;
                    continue;
                }
                if (!shaded)
                {
                    polygon.uv[1]->uv = texture.uv1;
                    *polygon.page = texture.tpage;
                    polygon.uv[2]->uv = texture.uv2;
                }
                depth = xport_gte_read_data(7);
                if (depth <= 0)
                {
                    stream += stride;
                    continue;
                }
                /* First SXY store is the maximum-depth branch delay slot */
                polygon.position[0]->xy = xport_gte_read_data(12);
                if (depth >= maximum)
                {
                    stream += stride;
                    continue;
                }
                polygon.position[1]->xy = xport_gte_read_data(13);
                polygon.position[2]->xy = xport_gte_read_data(14);
            }
            {
                uint32 *bucket = (uint32 *)((uintptr)ordering + (intptr)(sint32)((depth >> shift) * 4u));
                uint32 previous = *bucket;
                *bucket = gpu_packet_link((uintptr)output);
                *polygon.tag = words << 24 | previous & 0x00FFFFFF;
                output += (words + 1) * 4;
            }
            stream += stride;
        }
    }
    scene_packets.cursor = output;
}

void scene_draw_distant(MODEL_MESH model)
{
    const MODEL_HEADER *mesh = (const MODEL_HEADER *)model.data;
    uint32 i;
    for (i = 0; i < 3; ++i)
    {
        xport_gte_write_control(5 + i, 0);
    }
    scene_packet_far_core(model, (sint32)((uint32)mesh->pos.x - (uint32)geometry.view_rot.t[0]), (sint32)((uint32)mesh->pos.y - (uint32)geometry.view_rot.t[1]), (sint32)((uint32)mesh->pos.z - (uint32)geometry.view_rot.t[2]));
}

SCENE_PACKET_ARENA scene_packets;

static uint32 scene_packet_pool[2][0x16000 / 4];

uint32 scene_packets_init(uint32 bytes)
{
    FUNCTION_MARKER(0x80042710, "SLUS_009.69");
    XASSERT(bytes == 0xE000 || bytes == 0x16000);
    {
        sint32 registered = gpu_register_packet_range(scene_packet_pool, sizeof(scene_packet_pool));
        XASSERT(registered);
    }
    scene_packets.bank[0] = (uint8 *)scene_packet_pool[0];
    scene_packets.bank[1] = (uint8 *)scene_packet_pool[1];
    scene_packets.capacity = bytes;
    scene_packets.peak = 0;
    return gpu_packet_link((uintptr)scene_packets.bank[1]);
}

uint32 scene_packets_begin(void)
{
    FUNCTION_MARKER(0x80042754, "SLUS_009.69");
    uint8 *bank = scene_packets.bank[frame_state.buffer_index];
    scene_packets.remaining = scene_packets.capacity;
    scene_packets.cursor = bank;
    return gpu_packet_link((uintptr)bank);
}

uint32 scene_packets_track_usage(void)
{
    FUNCTION_MARKER(0x80042784, "SLUS_009.69");
    uint32 maximum = scene_packets.peak;
    uint32 used = (uint32)((uintptr)scene_packets.cursor - (uintptr)scene_packets.bank[frame_state.buffer_index]);
    uint32 result = maximum < used;
    scene_packets.last_used = used;
    if (result)
        maximum = used;
    scene_packets.peak = maximum;
    return result;
}
