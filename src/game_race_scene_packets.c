#include "draft_signatures.h"
#include <stdio.h>
#include <stdlib.h>

#include "game_race_scene_packets.h"
uint32 scene_80044B68(SceneSubdivisionHeader *, SceneSubdivisionFace *, uint32);
uint32 scene_80044F70(SceneSubdivisionHeader *, SceneSubdivisionFace *, uint32);

typedef struct SCENE_FACE_FORMAT
{
    uint8 stride, words;
} SCENE_FACE_FORMAT;

static const SCENE_FACE_FORMAT scene_face_formats[4] = {
    {20u, 7u},
    {24u, 9u},
    {24u, 9u},
    {28u, 12u}
};

void scene_validate_packed(MODEL_MESH model)
{
    const MODEL_HEADER *header;
    uint32 group;
    if (model.bytes < sizeof(MODEL_HEADER) || ((uintptr)model.data & 3u))
        abort();
    header = (const MODEL_HEADER *)model.data;
    group = header->groups_offset;
    if (header->signature != 0x00585350u || header->vertices_offset != sizeof(*header) ||
        group != sizeof(*header) + header->vertex_count * sizeof(SVECTOR) ||
        group > model.bytes || header->packet_offset[0] || header->packet_offset[1])
        abort();
    for (;;)
    {
        uint32 count, kind, stride, i;
        if (model.bytes - group < 4u)
            abort();
        count = xport_load_le16(model.data + group);
        kind = model.data[group + 2u];
        stride = model.data[group + 3u];
        group += 4u;
        if (!count && !stride)
            return;
        if (!count || count > 32767u || kind >= 4u || stride != scene_face_formats[kind].stride ||
            count > (model.bytes - group) / stride)
            abort();
        for (i = 0u; i < count; ++i)
        {
            uint32 j, quad = kind & 1u;
            const uint8 *indices = model.data + group + (quad ? 12u : 10u);
            for (j = 0u; j < 3u + quad; ++j)
            {
                if (indices[j] >= header->vertex_count)
                    abort();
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
    xport_gte_write_data(slot, (uint16)vertex->x | ((uint32)(uint16)vertex->y << 16));
    xport_gte_write_data(slot + 1u, (uint16)vertex->z);
}

static sint16 scene_packet_clip(uint32 screen)
{
    sint32 x = (sint16)screen, y = (sint16)(screen >> 16);
    uint32 result = x < 0 ? 1u : 0u;
    if (x >= (sint32)frame_state.viewport_width)
        result |= 2u;
    if (y < 0)
        result |= 4u;
    if (y >= (sint32)frame_state.viewport_height)
        result |= 8u;
    return (sint16)result;
}

void scene_draw_detail(MODEL_MESH model)
{
    uint8 *frame_ot = NULL;
    const MODEL_HEADER *mesh = (const MODEL_HEADER *)model.data;
    const uint8 *stream = model.data + mesh->groups_offset;
    const SVECTOR *vertices = (const SVECTOR *)(model.data + mesh->vertices_offset);
    uint8 *ordering;
    uint32 base;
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
    for (i = 0u; i < 3u; ++i)
    {
        xport_gte_write_control(5u + i, 0u);
    }
    dx = (uint32)mesh->pos.x - (uint32)geometry.view_rot.t[0];
    dy = (uint32)mesh->pos.y - (uint32)geometry.view_rot.t[1];
    dz = (uint32)mesh->pos.z - (uint32)geometry.view_rot.t[2];
    frame_ot = (uint8 *)frame_state.current->ot;
    ordering = (uint8 *)((uintptr)(frame_ot) + (intptr)(sint32)(uint32)((uint32)(mesh->ot_bias >> ((projection_state.ot_depth_shift - projection_state.coordinate_shift) & 31u)) * 4u));
    maximum = (sint32)projection_state.far_clip >> 4;
    if (!stream[3u])
    {
        (void)gpu_packet_link((uintptr)frame_ot);
        return;
    }
    while (stream[3u])
    {
        sint32 count = (sint16)xport_load_le16(stream), index;
        uint32 kind = stream[2u];
        stream += 4u;
        for (index = 0; index < count; ++index)
        {
            if (kind > 3u)
                break;
            SceneSubdivisionVertex vertex[4] = {{0}};
            SceneSubdivisionFace face = {{&vertex[0], &vertex[1], &vertex[2], &vertex[3]}, {0}};
            SceneSubdivisionHeader header = {0};
            uint32 quad = kind & 1u;
            uint32 shaded = kind >> 1;
            uint32 vertex_count = quad ? 4u : 3u;
            uint32 stride = scene_face_formats[kind].stride;
            uint8 *output = scene_packets.cursor;
            uint32 screen[4] = {0}, colors[4] = {0};
            uint32 screen_offset[4];
            uint32 color_offset[4];
            uint32 uv_offset[4];
            uint32 threshold;
            uint32 command;
            uint32 words = scene_face_formats[kind].words;
            uint32 bytes = (words + 1u) * 4u;
            sint32 area, depth;
            if (scene_packets.capacity < bytes ||
                (uintptr)output - (uintptr)scene_packets.bank[frame_state.buffer_index] > scene_packets.capacity - bytes)
                abort();
            for (i = 0u; i < vertex_count; ++i)
            {
                scene_packet_vertex(&vertex[i], vertices + stream[(quad ? 12u : 10u) + i], dx, dy, dz);
            }
            for (i = 0u; i < 3u; ++i)
            {
                scene_packet_load_vertex(&vertex[i], i * 2u);
            }
            xport_gte_execute(0x280030u);
            xport_gte_execute(0x1400006u);
            area = (sint32)xport_gte_read_data(24u);
            if (!quad && area > 0)
            {
                stream += stride;
                continue;
            }
            for (i = 0u; i < vertex_count; ++i)
            {
                screen_offset[i] = 8u + i * (shaded ? 12u : 8u);
                color_offset[i] = 4u + i * 12u;
                uv_offset[i] = 12u + i * (shaded ? 12u : 8u);
            }
            if (!quad)
                xport_gte_execute(0x158002Du);
            for (i = 0u; i < 3u; ++i)
            {
                screen[i] = xport_gte_read_data(12u + i);
                xport_store_le32(output + screen_offset[i], screen[i]);
            }
            if (quad)
            {
                scene_packet_load_vertex(&vertex[3], 0u);
                xport_gte_execute(0x180001u);
                xport_gte_execute(0x1400006u);
                if (area > 0 && (sint32)xport_gte_read_data(24u) < 0)
                {
                    stream += stride;
                    continue;
                }
                xport_gte_execute(0x168002Eu);
                screen[3] = xport_gte_read_data(14u);
                xport_store_le32(output + screen_offset[3], screen[3]);
            }
            depth = (sint32)xport_gte_read_data(7u);
            if (depth < 0 || depth >= maximum)
            {
                stream += stride;
                continue;
            }
            if (!shaded)
            {
                uint32 color_index = quad ? 20u : 16u;
                colors[0] = fog_palette[(uint32)stream[color_index]] | ((uint32)stream[color_index + 2u] << 24);
                threshold = stream[color_index + 1u];
            }
            else
            {
                uint32 color_index = quad ? 20u : 16u;
                command = ((uint32)stream[(quad ? 25u : 20u)] & 3u) << 24;
                for (i = 0u; i < vertex_count; ++i)
                {
                    colors[i] = fog_palette[(uint32)stream[color_index + i]] | command;
                }

                threshold = stream[(quad ? 24u : 19u)];
            }
            if (depth < (sint32)(threshold * 4u))
            {
                uint32 emitted;
                header.ordering = ordering;
                header.color = quad ? colors[0] & 0x03FFFFFFu : colors[0];
                header.tpage = xport_load_le16(stream + 6u);
                header.clut = xport_load_le16(stream + 2u);
                for (i = 0u; i < 4u; ++i)
                {
                    face.edges[i] = (sint16)stream[(quad ? 16u : 13u) + i];
                }
                for (i = 0u; i < vertex_count; ++i)
                {
                    sint32 z = (sint32)xport_gte_read_data((quad ? 16u : 17u) + i);
                    vertex[i].depth = (sint16)(z < 128 ? 128 : z > 2048 ? 2048 : z);
                    vertex[i].uv = (sint16)xport_load_le16(stream + (i < 2u ? i * 4u : 8u + (i - 2u) * 2u));
                    vertex[i].clip = scene_packet_clip(screen[i]);
                    if (shaded)
                        vertex[i].color = colors[i];
                }
                emitted = kind == 0u ? scene_80044024(&header, &face, 0u) : kind == 1u ? scene_8004442C(&header, &face, 0u) : kind == 2u ? scene_80044B68(&header, &face, 0u) : scene_80044F70(&header, &face, 0u);
                if (!emitted)
                {
                    stream += stride;
                    continue;
                }
            }
            if (shaded)
                for (i = 0u; i < vertex_count; ++i)
                {
                    xport_store_le32(output + color_offset[i], colors[i] | (!i ? (quad ? 0x3C000000u : 0x34000000u) : 0u));
                }
            else
                xport_store_le32(output + 4u, colors[0]);
            xport_store_le32(output + uv_offset[0], xport_load_le32(stream));
            xport_store_le32(output + uv_offset[1], xport_load_le32(stream + 4u));
            xport_store_le16(output + uv_offset[2], xport_load_le16(stream + 8u));
            if (quad)
                xport_store_le16(output + uv_offset[3], xport_load_le16(stream + 10u));
            xport_store_le32(output, words << 24);
            {
                uint8 *bucket = (uint8 *)((uintptr)(ordering) + (intptr)(sint32)(uint32)(((uint32)(depth >> ((projection_state.ot_depth_shift - projection_state.coordinate_shift) & 31u)) * 4u)));
                xport_store_le32(output, (xport_load_le32(bucket) & 0x00FFFFFFu) | (words << 24));
                base = xport_load_le32(bucket) & 0xFF000000u;
                scene_packets.cursor = scene_packets.cursor + bytes;
                xport_store_le32(bucket, base | (gpu_packet_link((uintptr)output)));
            }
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
    uint32 result;
    uint8 *ordering;
    uint32 dx = (uint32)relative_x;
    uint32 dy = (uint32)relative_y;
    uint32 dz = (uint32)relative_z;
    uint32 shift = (projection_state.ot_depth_shift - projection_state.coordinate_shift) & 31u;
    sint32 maximum = (sint32)projection_state.packet_depth_limit;
    result = (uint32)(mesh->ot_bias >> shift) * 4u;
    ordering = (uint8 *)((uintptr)((uint8 *)frame_state.current->ot) + (intptr)(sint32)(uint32)(result));
    for (;;)
    {
        sint32 count = (sint16)xport_load_le16(stream), index;
        uint32 selector = stream[2u];
        if (!count)
            break;
        if (selector >= 4u)
            abort();
        stream += 4u;
        for (index = 0; index < count; ++index)
        {
            uint32 kind = selector;
            uint32 quad = kind & 1u;
            uint32 shaded = kind >> 1;
            uint32 vertex_count = quad ? 4u : 3u;
            uint32 stride = scene_face_formats[kind].stride;
            uint32 coordinate_stride = shaded ? 12u : 8u;
            uint32 words = scene_face_formats[kind].words;
            uint32 colors[4] = {0};
            sint32 area, depth;
            SceneSubdivisionVertex vertex[4] = {{0}};
            if (scene_packets.capacity < (words + 1u) * 4u ||
                (uintptr)output - (uintptr)scene_packets.bank[frame_state.buffer_index] > scene_packets.capacity - (words + 1u) * 4u)
                abort();
            for (i = 0u; i < vertex_count; ++i)
            {
                scene_packet_vertex(&vertex[i], vertices + stream[(quad ? 12u : 10u) + i], dx, dy, dz);
            }
            for (i = 0u; i < 3u; ++i)
            {
                scene_packet_load_vertex(&vertex[i], i * 2u);
            }
            if (shaded)
            {
                uint32 color_index = quad ? 20u : 16u;
                for (i = 0u; i < vertex_count; ++i)
                {
                    colors[i] = fog_palette[(uint32)stream[color_index + i]];
                    if (!i)
                        colors[i] |= (uint32)stream[(quad ? 25u : 20u)] << 24;
                    xport_store_le32(output + 4u + i * 12u, colors[i]);
                }
                xport_store_le32(output + 12u, xport_load_le32(stream));
                xport_store_le32(output + 24u, xport_load_le32(stream + 4u));
                xport_store_le16(output + 36u, xport_load_le16(stream + 8u));
                if (quad)
                    xport_store_le16(output + 48u, xport_load_le16(stream + 10u));
            }
            xport_gte_execute(0x280030u);
            xport_gte_execute(0x1400006u);
            area = (sint32)xport_gte_read_data(24u);
            if (!shaded && !quad)
            {
                colors[0] = fog_palette[(uint32)stream[16u]] | ((uint32)stream[18u] << 24);
                xport_store_le32(output + 4u, colors[0]);
                xport_store_le32(output + 12u, xport_load_le32(stream));
            }
            if (quad)
            {
                if (!shaded)
                {
                    xport_store_le32(output + 12u, xport_load_le32(stream));
                    xport_store_le32(output + 20u, xport_load_le32(stream + 4u));
                }
                for (i = 0u; i < 3u; ++i)
                {
                    xport_store_le32(output + 8u + i * coordinate_stride, xport_gte_read_data(12u + i));
                }
                scene_packet_load_vertex(&vertex[3], 0u);
                xport_gte_execute(0x180001u);
                if (!shaded)
                {
                    colors[0] = fog_palette[(uint32)stream[20u]] | ((uint32)stream[22u] << 24);
                    xport_store_le32(output + 4u, colors[0]);
                }
                if (area > 0)
                {
                    sint32 second_area;
                    xport_gte_execute(0x1400006u);
                    second_area = (sint32)xport_gte_read_data(24u);
                    xport_gte_execute(0x168002Eu);
                    if (second_area < 0)
                    {
                        stream += stride;
                        continue;
                    }
                }
                else
                {
                    xport_gte_execute(0x168002Eu);
                }
                depth = (sint32)xport_gte_read_data(7u);
                xport_store_le32(output + 8u + 3u * coordinate_stride, xport_gte_read_data(14u));
                if (depth <= 0 || depth >= maximum)
                {
                    stream += stride;
                    continue;
                }
                if (!shaded)
                {
                    xport_store_le16(output + 28u, xport_load_le16(stream + 8u));
                    xport_store_le16(output + 36u, xport_load_le16(stream + 10u));
                }
            }
            else
            {
                /* AVSZ3 executes in the original positive-area branch delay slot */
                xport_gte_execute(0x158002Du);
                if (area > 0)
                {
                    stream += stride;
                    continue;
                }
                if (!shaded)
                {
                    xport_store_le32(output + 20u, xport_load_le32(stream + 4u));
                    xport_store_le16(output + 28u, xport_load_le16(stream + 8u));
                }
                depth = (sint32)xport_gte_read_data(7u);
                if (depth <= 0)
                {
                    stream += stride;
                    continue;
                }
                /* First SXY store is the maximum-depth branch delay slot */
                xport_store_le32(output + 8u, xport_gte_read_data(12u));
                if (depth >= maximum)
                {
                    stream += stride;
                    continue;
                }
                xport_store_le32(output + 8u + coordinate_stride, xport_gte_read_data(13u));
                xport_store_le32(output + 8u + 2u * coordinate_stride, xport_gte_read_data(14u));
            }
            {
                uint8 *bucket = (uint8 *)((uintptr)(ordering) + (intptr)(sint32)(uint32)((uint32)(depth >> shift) * 4u));
                uint32 previous = xport_load_le32(bucket);
                xport_store_le32(bucket, gpu_packet_link((uintptr)output));
                result = (words << 24) | (previous & 0x00FFFFFFu);
                xport_store_le32(output, result);
                output += (words + 1u) * 4u;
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
    for (i = 0u; i < 3u; ++i)
    {
        xport_gte_write_control(5u + i, 0u);
    }
    scene_packet_far_core(model, (sint32)((uint32)mesh->pos.x - (uint32)geometry.view_rot.t[0]), (sint32)((uint32)mesh->pos.y - (uint32)geometry.view_rot.t[1]), (sint32)((uint32)mesh->pos.z - (uint32)geometry.view_rot.t[2]));
}
