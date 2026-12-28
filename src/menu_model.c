#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "game.h"
#include "psx_gpu.h"

enum
{
    MENU_MODEL_POLY_COUNT = 200,
    MENU_PREVIEW_BYTES = 26424
};

typedef struct MENU_MODEL_PACKETS
{
    POLY_FT3 tri[2][MENU_MODEL_POLY_COUNT];
    POLY_FT4 quad[2][MENU_MODEL_POLY_COUNT];

    struct
    {
        MODEL_HEADER header;
        uint8 payload[MENU_PREVIEW_BYTES - sizeof(MODEL_HEADER)];
    } preview;
} MENU_MODEL_PACKETS;

static MENU_MODEL_PACKETS model_packets;
static const TEXTURE_RECORD *model_tex;

void menu_model_packets_init(void)
{
    FUNCTION_MARKER(0x8008EFE0, "PRES.BIN");
    uint32 index, bank;
    model_tex = texture_lookup("sun3");
    {
        sint32 registered = gpu_register_packet_range(&model_packets, sizeof(model_packets));
        XASSERT(registered);
    }
    for (index = 0; index < MENU_MODEL_POLY_COUNT; ++index)
    {
        for (bank = 0; bank < 2; ++bank)
        {
            POLY_FT3 *poly = &model_packets.tri[bank][index];
            setPolyFT3(poly);
            poly->p[1].attr = model_tex->tpage;
            poly->rgbc.code = (uint8)((poly->rgbc.code | 2) & 0xFE);
            setRGB0(poly, 0x80u, 0x80u, 0x80u);
            poly->p[0].attr = model_tex->clut;
        }
    }
    for (index = 0; index < MENU_MODEL_POLY_COUNT; ++index)
    {
        for (bank = 0; bank < 2; ++bank)
        {
            POLY_FT4 *poly = &model_packets.quad[bank][index];
            setPolyFT4(poly);
            poly->p[1].attr = model_tex->tpage;
            poly->rgbc.code = (uint8)((poly->rgbc.code | 2) & 0xFE);
            setRGB0(poly, 0x80u, 0x80u, 0x80u);
            poly->p[0].attr = model_tex->clut;
        }
    }
}

void menu_set_preview_mesh(MODEL_MESH model)
{
    /* keep packets alive through the outgoing menu animation */
    XASSERT(model.bytes <= sizeof(model_packets.preview));
    memcpy(&model_packets.preview, model.data, model.bytes);
    vehicle_models[0].current.data = (uint8 *)&model_packets.preview;
    vehicle_models[0].current.bytes = model.bytes;
}

static uint32 model_divide(uint32 numerator, uint32 denominator)
{
    XASSERT(denominator && (numerator != 0x80000000 || denominator != ~0u));
    return (uint32)((sint32)numerator / (sint32)denominator);
}

static uint32 model_product12(uint32 left, uint32 right)
{
    uint32 product = left * right;
    if ((sint32)product < 0)
        product += 4095;
    return (uint32)((sint32)product >> 12);
}

static void model_load_normal(const SVECTOR *normal)
{
    xport_gte_write_data(0, (uint16)normal->vx | (uint32)(uint16)normal->vy << 16);
    xport_gte_write_data(1, (uint16)normal->vz | (uint32)(uint16)normal->pad << 16);
}

static void model_uv(POINT_T *point, const SVECTOR *normal, uint32 center_x, uint32 center_y, uint32 scale_x, uint32 scale_y, uint32 normal_scale, uint32 texture_x, uint32 texture_y, uint32 bias)
{
    PsxGteSnapshot saved;
    uint32 transformed_x, transformed_y;
    psx_gte_snapshot(&saved);
    xport_gte_write_data(0, (uint16)normal->vx | (uint32)(uint16)normal->vy << 16);
    xport_gte_write_data(1, (uint16)normal->vz);
    xport_gte_mvmva(0x486012);
    xport_gte_write_data(0, (uint16)saved.v0[0] | (uint32)(uint16)saved.v0[1] << 16);
    xport_gte_write_data(1, (uint16)saved.v0[2]);
    transformed_x = (sint32)(sint16)xport_gte_read_data(9);
    transformed_y = (sint32)(sint16)xport_gte_read_data(10);
    /* IR3 is also read by the original even though its local is unused */
    xport_gte_read_data(11);
    point->uv.u = (uint8)(model_product12(point->xy.x - center_x, scale_x) + model_product12(transformed_x, normal_scale) + texture_x + bias);
    point->uv.v = (uint8)(model_product12(point->xy.y - center_y, scale_y) + model_product12(transformed_y, normal_scale) + texture_y + bias);
}

static void menu_model_draw_envmap_scaled(MODEL_MESH model, uint32 scale)
{
    FUNCTION_MARKER(0x8008F170, "PRES.BIN");
    const MODEL_HEADER *header = (const MODEL_HEADER *)model.data;
    uint32 projection = projection_state.distance;
    uint32 horizontal = model_divide(32 * scale, projection);
    uint32 vertical = model_divide(32 * scale, projection);
    uint32 normalization = projection_state.scale;
    uint32 scale_x = model_divide(horizontal << 12, normalization);
    uint32 scale_y = model_divide(vertical << 12, normalization);
    uint32 bias = 128;
    uint32 center_x = 180;
    uint32 center_y = 128;
    uint32 depth_shift = projection_state.ot_depth_shift;
    const uint8 *group = model.data + header->groups_offset;
    uint32 normal_scale = 256;
    const TEXTURE_RECORD *texture = model_tex;
    uint32 depth_limit = projection_state.far_clip;
    uint32 texture_x = texture->u;
    uint32 texture_y = texture->v;
    const SVECTOR *vertices = (const SVECTOR *)(model.data + header->vertices_offset);
    uint8 *table;
    uint32 kind;
    uint16 count;
    void *packet;
    POINT_T *points;
    RGBC *rgbc;
    uint32 index;
    uint32 record_size;
    const uint8 *normal_data;
    uint32 first_area;
    uint32 second_area;
    uint32 depth;
    SVECTOR positions[3], normals[3], fourth_position, fourth_normal;
    sint32 projected[3], projected_fourth, depths[3], depth_fourth;
    depth_shift -= projection_state.coordinate_shift;
    depth_limit = (sint32)depth_limit >> (projection_state.coordinate_shift + 2 & 31);
    table = (uint8 *)((uintptr)((uint8 *)frame_state.current->ot) + (intptr)(sint32)((uint32)(header->ot_bias >> (depth_shift & 31)) << 2));
    normal_scale = model_divide(normal_scale << 12, normalization);
    hd_pose(model.data, 0, 0, 0);
    while (group[3])
    {
        kind = group[2];
        memcpy(&count, group, sizeof(count));
        group += 4u;
        if (kind == 0 || kind == 1)
        {
            group += count * 20u;
            continue;
        }
        if (kind != 2 && kind != 3)
            continue;
        XASSERT(count <= MENU_MODEL_POLY_COUNT);
        record_size = kind == 2 ? 44 : 56;
        for (index = 0; (sint32)index < count; ++index, group += record_size)
        {
            if (kind == 2)
            {
                POLY_FT3 *poly = &model_packets.tri[frame_state.buffer_index][index];
                packet = poly;
                points = poly->p;
                rgbc = &poly->rgbc;
            }
            else
            {
                POLY_FT4 *poly = &model_packets.quad[frame_state.buffer_index][index];
                packet = poly;
                points = poly->p;
                rgbc = &poly->rgbc;
            }
            uint16 indices[4];
            memcpy(indices, group, sizeof(indices));
            positions[0] = vertices[indices[0]];
            positions[1] = vertices[indices[1]];
            positions[2] = vertices[indices[2]];
            gte_project3_full_depth(positions, projected, depths, NULL);
            first_area = NormalClip(projected[0], projected[1], projected[2]);
            if (kind == 2)
            {
                depth = AverageZ3(depths[0], depths[1], depths[2]);
                if ((sint32)first_area > 0)
                    continue;
                if ((sint32)depth >= (sint32)depth_limit)
                    continue;
                points[0].xy.xy = projected[0];
                points[1].xy.xy = projected[1];
                points[2].xy.xy = projected[2];
            }
            else
            {
                points[0].xy.xy = projected[0];
                points[1].xy.xy = projected[1];
                points[2].xy.xy = projected[2];
                fourth_position = vertices[indices[3]];
                depth_fourth = gte_project_full_depth(&fourth_position, &projected_fourth, NULL);
                second_area = NormalClip(projected[1], projected[2], projected_fourth);
                depth = AverageZ4(depths[0], depths[1], depths[2], depth_fourth);
                if ((sint32)first_area > 0 && (sint32)second_area < 0)
                    continue;
                if ((sint32)depth >= (sint32)depth_limit)
                    continue;
                points[3].xy.xy = projected_fourth;
            }
            hd_face(packet, positions, kind == 3 ? &fourth_position : NULL);
            AddPrim(((uint8 *)((uintptr)table + (intptr)(sint32)((uint32)((sint32)depth >> (depth_shift & 31)) << 2))), packet);
            normal_data = group + (kind == 2 ? 20 : 24);
            memcpy(normals, normal_data, sizeof(normals));
            model_load_normal(&normals[0]);
            model_uv(points, &normals[0], center_x, center_y, scale_x, scale_y, normal_scale, texture_x, texture_y, bias);
            model_uv(points + 1, &normals[1], center_x, center_y, scale_x, scale_y, normal_scale, texture_x, texture_y, bias);
            model_uv(points + 2, &normals[2], center_x, center_y, scale_x, scale_y, normal_scale, texture_x, texture_y, bias);
            if (kind == 3)
            {
                memcpy(&fourth_normal, group + 48, sizeof(SVECTOR));
                model_load_normal(&fourth_normal);
                model_uv(points + 3, &fourth_normal, center_x, center_y, scale_x, scale_y, normal_scale, texture_x, texture_y, bias);
            }
            rgbc->rgbc = 0x00808080 | (kind == 2 ? 0x26000000 : 0x2E000000);
        }
    }
}

void menu_model_draw_envmap(MODEL_MESH model)
{
    FUNCTION_MARKER(0x8008FC84, "PRES.BIN");
    menu_model_draw_envmap_scaled(model, 4000);
}

/* Complete original renderer entry 50D50 and its four table-selected loops */
void model_draw_mesh(MODEL_MESH model)
{
    FUNCTION_MARKER(0x80050D50, "SLUS_009.69");
    MODEL_HEADER mesh;
    uint32 group, packet, bank_bytes, remaining;
    const uint8 *vertices;
    XASSERT(model.bytes >= sizeof(mesh) && frame_state.buffer_index < 2);
    memcpy(&mesh, model.data, sizeof(mesh));
    group = mesh.groups_offset;
    XASSERT(mesh.vertices_offset >= sizeof(mesh) && group >= mesh.vertices_offset && mesh.vertex_count <= (group - mesh.vertices_offset) / sizeof(SVECTOR) && group <= mesh.packet_offset[0] && mesh.packet_offset[0] <= mesh.packet_offset[1] && mesh.packet_offset[1] <= model.bytes && !((mesh.packet_offset[0] | mesh.packet_offset[1]) & 3));
    bank_bytes = mesh.packet_offset[1] - mesh.packet_offset[0];
    XASSERT(bank_bytes <= model.bytes - mesh.packet_offset[1]);
    hd_mesh(model);
    remaining = bank_bytes;
    packet = mesh.packet_offset[frame_state.buffer_index];
    vertices = model.data + mesh.vertices_offset;
    uint32 shift = projection_state.ot_depth_shift - projection_state.coordinate_shift;
    uint8 *table;
    uint32 limit = projection_state.packet_depth_limit;
    uint32 kind;
    uint16 count;
    uint32 record_size;
    uint32 packet_size;
    sint64 difference = (sint64)(sint32)projection_state.ot_depth_shift - (sint32)projection_state.coordinate_shift;
    if (difference > 2147483647LL || difference < -2147483648LL)
        xport_mips_break(6);
    table = (uint8 *)((uintptr)((uint8 *)frame_state.current->ot) + (intptr)(sint32)((uint32)(mesh.ot_bias >> (shift & 31)) << 2));
    for (;;)
    {
        XASSERT(mesh.packet_offset[0] - group >= 4);
        memcpy(&count, model.data + group, sizeof(count));
        kind = model.data[group + 2];
        if (!count)
            return;
        XASSERT(kind <= 3);
        record_size = kind < 2 ? 20 : (kind == 2 ? 44 : 56);
        packet_size = kind == 0 ? 32 : (kind == 3 ? 52 : 40);
        group += 4;
        XASSERT(count <= (mesh.packet_offset[0] - group) / record_size && count <= remaining / packet_size);
        remaining -= count * packet_size;
        do
        {
            SVECTOR positions[3], fourth, normals[3], normal;
            sint32 screen[3], depths[3], screen_fourth, depth_fourth, area, depth;
            uint32 i;
            uint32 *slot;
            uint32 head;
            uint32 colors[3];
            uint32 code;
            uint32 fourth_index;
            uint32 source_color;
            const uint8 *face = model.data + group;
            TEXTURED_FACE polygon;
            uint16 indices[4];
            texture_bind_face(&polygon, model.data + packet, kind);
            memcpy(indices, face, sizeof(indices));
            for (i = 0; i < 3; ++i)
            {
                uint32 index = indices[i];
                XASSERT(index < mesh.vertex_count);
                memcpy(&positions[i], vertices + index * sizeof(SVECTOR), sizeof(SVECTOR));
            }
            gte_project3_full_depth(positions, screen, depths, NULL);
            area = NormalClip(screen[0], screen[1], screen[2]);
            if (kind == 0 || kind == 2)
            {
                depth = AverageZ3(depths[0], depths[1], depths[2]);
                if (area > 0 || depth <= 0)
                    goto next_primitive;
                /* The first coordinate write is also the original failed-limit delay slot */
                polygon.position[0]->xy = screen[0];
                if (depth >= (sint32)limit)
                    goto next_primitive;
                polygon.position[1]->xy = screen[1];
                polygon.position[2]->xy = screen[2];
            }
            else
            {
                fourth_index = indices[3];
                XASSERT(fourth_index < mesh.vertex_count);
                polygon.position[0]->xy = screen[0];
                polygon.position[1]->xy = screen[1];
                polygon.position[2]->xy = screen[2];
                memcpy(&fourth, vertices + fourth_index * sizeof(SVECTOR), sizeof(SVECTOR));
                depth_fourth = gte_project_full_depth(&fourth, &screen_fourth, NULL);
                if (area > 0 && NormalClip(screen[1], screen[2], screen_fourth) < 0)
                    goto next_primitive;
                depth = AverageZ4(depths[0], depths[1], depths[2], depth_fourth);
                polygon.position[3]->xy = screen_fourth;
                if (depth <= 0 || depth >= (sint32)limit)
                    goto next_primitive;
            }
            slot = (uint32 *)((uintptr)table + (intptr)(sint32)((uint32)(depth >> (shift & 31)) << 2));
            code = kind == 0 ? 0x07000000 : (kind == 3 ? 0x0C000000 : 0x09000000);
            if (kind < 2)
            {
                head = *slot;
                memcpy(&source_color, face + 8, sizeof(source_color));
                memcpy(&normal, face + 12, sizeof(SVECTOR));
                *slot = gpu_packet_link((uintptr)polygon.tag);
                colors[0] = gte_normal_color_col(&normal, source_color);
                *polygon.tag = code | head & 0xFFFFFF;
                polygon.color[0]->rgbc = colors[0];
            }
            else
            {
                memcpy(&source_color, face + 8, sizeof(source_color));
                memcpy(normals, face + (kind == 2 ? 20 : 24), sizeof(normals));
                if (kind == 2)
                {
                    head = *slot;
                    *slot = gpu_packet_link((uintptr)polygon.tag);
                    gte_normal_color_col3(normals, source_color, colors);
                    *polygon.tag = code | head & 0xFFFFFF;
                    polygon.color[0]->rgbc = colors[0];
                    polygon.color[1]->rgbc = colors[1];
                    polygon.color[2]->rgbc = colors[2];
                }
                else
                {
                    gte_normal_color_col3(normals, source_color, colors);
                    head = *slot;
                    *slot = gpu_packet_link((uintptr)polygon.tag);
                    polygon.color[0]->rgbc = colors[0];
                    polygon.color[1]->rgbc = colors[1];
                    polygon.color[2]->rgbc = colors[2];
                    memcpy(&normal, face + 48, sizeof(SVECTOR));
                    *polygon.tag = code | head & 0xFFFFFF;
                    polygon.color[3]->rgbc = gte_normal_color_col(&normal, source_color);
                }
            }
        next_primitive:
            group += record_size;
            packet += packet_size;
            --count;
        } while (count);
    }
}
