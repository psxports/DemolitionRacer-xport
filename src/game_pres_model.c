#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "draft_signatures.h"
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
    FUNCTION_MARKER(0x8008EFE0u, "PRES.BIN");
    uint32 index, bank;
    model_tex = texture_lookup("sun3");
    if (!gpu_register_packet_range(&model_packets, sizeof(model_packets)))
        abort();
    for (index = 0u; index < MENU_MODEL_POLY_COUNT; ++index)
    {
        for (bank = 0u; bank < 2u; ++bank)
        {
            POLY_FT3 *poly = &model_packets.tri[bank][index];
            setPolyFT3(poly);
            poly->p[1].attr = model_tex->tpage;
            poly->rgbc.code = (uint8)((poly->rgbc.code | 2u) & 0xFEu);
            setRGB0(poly, 0x80u, 0x80u, 0x80u);
            poly->p[0].attr = model_tex->clut;
        }
    }
    for (index = 0u; index < MENU_MODEL_POLY_COUNT; ++index)
    {
        for (bank = 0u; bank < 2u; ++bank)
        {
            POLY_FT4 *poly = &model_packets.quad[bank][index];
            setPolyFT4(poly);
            poly->p[1].attr = model_tex->tpage;
            poly->rgbc.code = (uint8)((poly->rgbc.code | 2u) & 0xFEu);
            setRGB0(poly, 0x80u, 0x80u, 0x80u);
            poly->p[0].attr = model_tex->clut;
        }
    }
}

void menu_set_preview_mesh(MODEL_MESH model)
{
    /* keep packets alive through the outgoing menu animation */
    if (model.bytes > sizeof(model_packets.preview))
        abort();
    memcpy(&model_packets.preview, model.data, model.bytes);
    vehicle_models[0].current.data = (uint8 *)&model_packets.preview;
    vehicle_models[0].current.bytes = model.bytes;
}

static uint32 model_divide(uint32 numerator, uint32 denominator)
{
    if (!denominator || (numerator == 0x80000000u && denominator == ~0u))
    {
        draft_agent1_missing_diagnostic("PRES model renderer original DIV trap\n");
        abort();
    }
    return (uint32)((sint32)numerator / (sint32)denominator);
}

static uint32 model_product12(uint32 left, uint32 right)
{
    uint32 product = left * right;
    if ((sint32)product < 0)
        product += 4095u;
    return (uint32)((sint32)product >> 12);
}

static void model_load_vector(uint32 index, const uint8 *address)
{
    xport_gte_write_data(index, xport_load_le32(address));
    xport_gte_write_data(index + 1u, xport_load_le32(address + 4u));
}

static void model_uv(POINT_T *point, const SVECTOR *normal, uint32 center_x, uint32 center_y, uint32 scale_x, uint32 scale_y, uint32 normal_scale, uint32 texture_x, uint32 texture_y, uint32 bias)
{
    PsxGteSnapshot saved;
    uint32 transformed_x, transformed_y;
    psx_gte_snapshot(&saved);
    xport_gte_write_data(0u, (uint16)normal->vx | ((uint32)(uint16)normal->vy << 16));
    xport_gte_write_data(1u, (uint16)normal->vz);
    xport_gte_mvmva(0x486012u);
    xport_gte_write_data(0u, (uint16)saved.v0[0] | ((uint32)(uint16)saved.v0[1] << 16));
    xport_gte_write_data(1u, (uint16)saved.v0[2]);
    transformed_x = (uint32)(sint32)(sint16)xport_gte_read_data(9u);
    transformed_y = (uint32)(sint32)(sint16)xport_gte_read_data(10u);
    /* IR3 is also read by the original even though its local is unused */
    (void)xport_gte_read_data(11u);
    point->uv.u = (uint8)(model_product12((uint32)(sint32)point->xy.x - center_x, scale_x) + model_product12(transformed_x, normal_scale) + texture_x + bias);
    point->uv.v = (uint8)(model_product12((uint32)(sint32)point->xy.y - center_y, scale_y) + model_product12(transformed_y, normal_scale) + texture_y + bias);
}

static void menu_model_draw_envmap_scaled(MODEL_MESH model, uint32 scale)
{
    FUNCTION_MARKER(0x8008F170u, "PRES.BIN");
    const MODEL_HEADER *header = (const MODEL_HEADER *)model.data;
    uint32 projection = projection_state.distance;
    uint32 horizontal = model_divide(32u * scale, projection);
    uint32 vertical = model_divide(32u * scale, projection);
    uint32 normalization = projection_state.scale;
    uint32 scale_x = model_divide(horizontal << 12, normalization);
    uint32 scale_y = model_divide(vertical << 12, normalization);
    uint32 bias = 128u;
    uint32 center_x = 180u;
    uint32 center_y = 128u;
    uint32 depth_shift = projection_state.ot_depth_shift;
    const uint8 *group = model.data + header->groups_offset;
    uint32 normal_scale = 256u;
    const TEXTURE_RECORD *texture = model_tex;
    uint32 depth_limit = projection_state.far_clip;
    uint32 depth_reduction = projection_state.coordinate_shift;
    uint32 texture_x = texture->u;
    uint32 texture_y = texture->v;
    const SVECTOR *vertices = (const SVECTOR *)(model.data + header->vertices_offset);
    uint8 *table;
    uint32 kind;
    uint32 count;
    void *packet;
    POINT_T *points;
    RGBC *rgbc;
    uint32 index;
    uint32 record_size;
    const uint8 *normal_data;
    uint32 first_area;
    uint32 second_area;
    uint32 depth;
    uint8 *slot;
    SVECTOR positions[3], normals[3], fourth_position, fourth_normal;
    sint32 projected[3], projected_fourth, depths[3], depth_fourth;
    depth_shift -= depth_reduction;
    depth_limit = (uint32)((sint32)depth_limit >> ((depth_reduction + 2u) & 31u));
    table = (uint8 *)((uintptr)((uint8 *)frame_state.current->ot) + (intptr)(sint32)(uint32)(((uint32)((sint32)header->ot_bias >> (depth_shift & 31u)) << 2)));
    normal_scale = model_divide(normal_scale << 12, normalization);
    while (group[3])
    {
        kind = group[2];
        count = xport_load_le16(group);
        group += 4u;
        if (kind == 0u || kind == 1u)
        {
            group += count * 20u;
            continue;
        }
        if (kind != 2u && kind != 3u)
            continue;
        if ((sint32)count > MENU_MODEL_POLY_COUNT)
            abort();
        record_size = kind == 2u ? 44u : 56u;
        for (index = 0u; (sint32)index < (sint32)count; ++index, group += record_size)
        {
            if (kind == 2u)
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
            positions[0] = vertices[xport_load_le16(group)];
            positions[1] = vertices[xport_load_le16(group + 2u)];
            positions[2] = vertices[xport_load_le16(group + 4u)];
            gte_project3_full_depth(positions, projected, depths, NULL);
            first_area = (uint32)NormalClip(projected[0], projected[1], projected[2]);
            if (kind == 2u)
            {
                depth = (uint32)AverageZ3(depths[0], depths[1], depths[2]);
                if ((sint32)first_area > 0)
                    continue;
                if ((sint32)depth >= (sint32)depth_limit)
                    continue;
                points[0].xy.xy = (uint32)projected[0];
                points[1].xy.xy = (uint32)projected[1];
                points[2].xy.xy = (uint32)projected[2];
            }
            else
            {
                points[0].xy.xy = (uint32)projected[0];
                points[1].xy.xy = (uint32)projected[1];
                points[2].xy.xy = (uint32)projected[2];
                fourth_position = vertices[xport_load_le16(group + 6u)];
                depth_fourth = gte_project_full_depth(&fourth_position, &projected_fourth, NULL);
                second_area = (uint32)NormalClip(projected[1], projected[2], projected_fourth);
                depth = (uint32)AverageZ4(depths[0], depths[1], depths[2], depth_fourth);
                if ((sint32)first_area > 0 && (sint32)second_area < 0)
                    continue;
                if ((sint32)depth >= (sint32)depth_limit)
                    continue;
                points[3].xy.xy = (uint32)projected_fourth;
            }
            slot = (uint8 *)((uintptr)(table) + (intptr)(sint32)(uint32)(((uint32)((sint32)depth >> (depth_shift & 31u)) << 2)));
            AddPrim(slot, packet);
            normal_data = group + (kind == 2u ? 20u : 24u);
            memcpy(normals, normal_data, sizeof(normals));
            model_load_vector(0u, normal_data);
            model_uv(points + 0u, &normals[0], center_x, center_y, scale_x, scale_y, normal_scale, texture_x, texture_y, bias);
            model_uv(points + 1u, &normals[1], center_x, center_y, scale_x, scale_y, normal_scale, texture_x, texture_y, bias);
            model_uv(points + 2u, &normals[2], center_x, center_y, scale_x, scale_y, normal_scale, texture_x, texture_y, bias);
            if (kind == 3u)
            {
                memcpy(&fourth_normal, group + 48u, sizeof(SVECTOR));
                model_load_vector(0u, group + 48u);
                model_uv(points + 3u, &fourth_normal, center_x, center_y, scale_x, scale_y, normal_scale, texture_x, texture_y, bias);
            }
            rgbc->rgbc = 0x00808080u | (kind == 2u ? 0x26000000u : 0x2E000000u);
        }
    }
}

void menu_model_draw_envmap(MODEL_MESH model)
{
    FUNCTION_MARKER(0x8008FC84u, "PRES.BIN");
    menu_model_draw_envmap_scaled(model, 4000u);
}

/* Complete original renderer entry 50D50 and its four table-selected loops */
void model_draw_mesh(MODEL_MESH model)
{
    FUNCTION_MARKER(0x80050D50u, "SLUS_009.69");
    MODEL_HEADER mesh;
    uint32 group, packet, bank_bytes, remaining;
    const uint8 *vertices;
    if (model.bytes < sizeof(mesh) || frame_state.buffer_index >= 2u)
        abort();
    memcpy(&mesh, model.data, sizeof(mesh));
    group = mesh.groups_offset;
    if (mesh.vertices_offset < sizeof(mesh) || group < mesh.vertices_offset ||
        mesh.vertex_count > (group - mesh.vertices_offset) / sizeof(SVECTOR) ||
        group > mesh.packet_offset[0] || mesh.packet_offset[0] > mesh.packet_offset[1] ||
        mesh.packet_offset[1] > model.bytes || ((mesh.packet_offset[0] | mesh.packet_offset[1]) & 3u))
        abort();
    bank_bytes = mesh.packet_offset[1] - mesh.packet_offset[0];
    if (bank_bytes > model.bytes - mesh.packet_offset[1])
        abort();
    remaining = bank_bytes;
    packet = mesh.packet_offset[frame_state.buffer_index];
    vertices = model.data + mesh.vertices_offset;
    uint32 shift = projection_state.ot_depth_shift - projection_state.coordinate_shift;
    uint8 *table;
    uint32 limit = projection_state.packet_depth_limit;
    uint32 kind;
    uint32 count;
    uint32 record_size;
    uint32 packet_size;
    sint64 difference = (sint64)(sint32)projection_state.ot_depth_shift - (sint32)projection_state.coordinate_shift;
    if (difference > 2147483647LL || difference < -2147483648LL)
        xport_mips_break(6u);
    table = (uint8 *)((uintptr)((uint8 *)frame_state.current->ot) + (intptr)(sint32)(uint32)(((uint32)((sint32)mesh.ot_bias >> (shift & 31u)) << 2)));
    for (;;)
    {
        if (mesh.packet_offset[0] - group < 4u)
            abort();
        count = xport_load_le16(model.data + group);
        kind = model.data[group + 2u];
        if (!count)
            return;
        if (kind > 3u)
        {
            draft_agent1_missing_diagnostic("Unsupported original 50D50 primitive group %u\n", kind);
            abort();
        }
        record_size = kind < 2u ? 20u : (kind == 2u ? 44u : 56u);
        packet_size = kind == 0u ? 32u : (kind == 3u ? 52u : 40u);
        group += 4u;
        if (count > (mesh.packet_offset[0] - group) / record_size || count > remaining / packet_size)
            abort();
        remaining -= count * packet_size;
        do
        {
            SVECTOR positions[3], fourth, normals[3], normal;
            sint32 screen[3], depths[3], screen_fourth, depth_fourth, area, depth;
            uint32 i;
            uint8 *slot;
            uint32 head;
            uint32 colors[3];
            uint32 code;
            uint32 fourth_index;
            uint32 source_color;
            XY *xy[4];
            RGBC *rgb[4];
            uint32 *tag;
            const uint8 *face = model.data + group;
            void *packet_data = model.data + packet;
            if (kind == 0u)
            {
                POLY_FT3 *poly = packet_data;
                tag = &poly->tag;
                rgb[0] = &poly->rgbc;
                for (i = 0u; i < 3u; ++i)
                {
                    xy[i] = &poly->p[i].xy;
                }
            }
            else if (kind == 1u)
            {
                POLY_FT4 *poly = packet_data;
                tag = &poly->tag;
                rgb[0] = &poly->rgbc;
                for (i = 0u; i < 4u; ++i)
                {
                    xy[i] = &poly->p[i].xy;
                }
            }
            else if (kind == 2u)
            {
                POLY_GT3 *poly = packet_data;
                tag = &poly->tag;
                for (i = 0u; i < 3u; ++i)
                {
                    xy[i] = &poly->p[i].xy;
                    rgb[i] = &poly->p[i].rgbc;
                }
            }
            else
            {
                POLY_GT4 *poly = packet_data;
                tag = &poly->tag;
                for (i = 0u; i < 4u; ++i)
                {
                    xy[i] = &poly->p[i].xy;
                    rgb[i] = &poly->p[i].rgbc;
                }
            }
            for (i = 0u; i < 3u; ++i)
            {
                uint32 index = xport_load_le16(face + i * 2u);
                if (index >= mesh.vertex_count)
                    abort();
                memcpy(&positions[i], vertices + index * sizeof(SVECTOR), sizeof(SVECTOR));
            }
            gte_project3_full_depth(positions, screen, depths, NULL);
            area = NormalClip(screen[0], screen[1], screen[2]);
            if (kind == 0u || kind == 2u)
            {
                depth = AverageZ3(depths[0], depths[1], depths[2]);
                if (area > 0 || depth <= 0)
                    goto next_primitive;
                /* The first coordinate write is also the original failed-limit delay slot */
                xy[0]->xy = (uint32)screen[0];
                if ((sint32)(uint32)depth >= (sint32)limit)
                    goto next_primitive;
                xy[1]->xy = (uint32)screen[1];
                xy[2]->xy = (uint32)screen[2];
            }
            else
            {
                fourth_index = xport_load_le16(face + 6u);
                if (fourth_index >= mesh.vertex_count)
                    abort();
                xy[0]->xy = (uint32)screen[0];
                xy[1]->xy = (uint32)screen[1];
                xy[2]->xy = (uint32)screen[2];
                memcpy(&fourth, vertices + fourth_index * sizeof(SVECTOR), sizeof(SVECTOR));
                depth_fourth = gte_project_full_depth(&fourth, &screen_fourth, NULL);
                if (area > 0 && NormalClip(screen[1], screen[2], screen_fourth) < 0)
                    goto next_primitive;
                depth = AverageZ4(depths[0], depths[1], depths[2], depth_fourth);
                xy[3]->xy = (uint32)screen_fourth;
                if (depth <= 0 || (sint32)(uint32)depth >= (sint32)limit)
                    goto next_primitive;
            }
            slot = (uint8 *)((uintptr)(table) + (intptr)(sint32)(uint32)(((uint32)(depth >> (shift & 31u)) << 2)));
            code = kind == 0u ? 0x07000000u : (kind == 3u ? 0x0C000000u : 0x09000000u);
            if (kind < 2u)
            {
                head = xport_load_le32(slot);
                source_color = xport_load_le32(face + 8u);
                memcpy(&normal, face + 12u, sizeof(SVECTOR));
                xport_store_le32(slot, gpu_packet_link((uintptr)tag));
                colors[0] = gte_normal_color_col(&normal, source_color);
                *tag = code | (head & 0xFFFFFFu);
                rgb[0]->rgbc = colors[0];
            }
            else
            {
                source_color = xport_load_le32(face + 8u);
                memcpy(normals, face + (kind == 2u ? 20u : 24u), sizeof(normals));
                if (kind == 2u)
                {
                    head = xport_load_le32(slot);
                    xport_store_le32(slot, gpu_packet_link((uintptr)tag));
                    gte_normal_color_col3(normals, source_color, colors);
                    *tag = code | (head & 0xFFFFFFu);
                    rgb[0]->rgbc = colors[0];
                    rgb[1]->rgbc = colors[1];
                    rgb[2]->rgbc = colors[2];
                }
                else
                {
                    gte_normal_color_col3(normals, source_color, colors);
                    head = xport_load_le32(slot);
                    xport_store_le32(slot, gpu_packet_link((uintptr)tag));
                    rgb[0]->rgbc = colors[0];
                    rgb[1]->rgbc = colors[1];
                    rgb[2]->rgbc = colors[2];
                    memcpy(&normal, face + 48u, sizeof(SVECTOR));
                    *tag = code | (head & 0xFFFFFFu);
                    rgb[3]->rgbc = gte_normal_color_col(&normal, source_color);
                }
            }
        next_primitive:
            group += record_size;
            packet += packet_size;
            --count;
        } while (count);
    }
}
