#include <stdlib.h>
#include <string.h>

#include "draft_signatures.h"
#include "psx_gpu.h"

CAR_PART_GEOMETRY car_part_geometry;
VEHICLE_PANEL_PACKETS vehicle_panel_packets[2][16];
WHEEL_GEOMETRY wheel_geometry;
CAR_PART_SPEC car_part_specs[2];
CAR_PART_SOUND car_part_sounds[2];

void vehicle_read_geometry(const uint8 *source, uint32 source_bytes)
{
    if (source_bytes < 222u)
    {
        xport_message_error("Demolition Racer: vehicle data", "Vehicle geometry chunk is truncated");
        abort();
    }
    uint32 index;
    for (index = 0u; index < 13u; ++index)
    {
        const uint8 *bytes = source + index * 16u;
        if (index == 8u)
        {
            vehicle_bounds.radius = (sint16)xport_load_le16(bytes + 0u);
            wheel_geometry.radius = (sint16)xport_load_le16(bytes + 2u);
            wheel_geometry.half_width = (sint16)xport_load_le16(bytes + 4u);
            vehicle_bounds.lower_height = (sint16)xport_load_le16(bytes + 6u);
            vehicle_bounds.reserved = xport_load_le16(bytes + 8u);
            car_part_specs[1].half_width = (sint16)xport_load_le16(bytes + 10u);
            car_part_specs[1].origin_y = (sint16)xport_load_le16(bytes + 12u);
            car_part_specs[1].origin_z = (sint16)xport_load_le16(bytes + 14u);
        }
        else if (index == 9u)
        {
            car_part_specs[1].height = (sint16)xport_load_le16(bytes + 0u);
            car_part_specs[1].depth = (sint16)xport_load_le16(bytes + 2u);
            car_part_specs[1].rest_angle = (sint16)xport_load_le16(bytes + 4u);
            car_part_specs[1].min_angle = (sint16)xport_load_le16(bytes + 6u);
            car_part_specs[0].half_width = (sint16)xport_load_le16(bytes + 8u);
            car_part_specs[0].origin_y = (sint16)xport_load_le16(bytes + 10u);
            car_part_specs[0].origin_z = (sint16)xport_load_le16(bytes + 12u);
            car_part_specs[0].height = (sint16)xport_load_le16(bytes + 14u);
        }
        else if (index == 10u)
        {
            car_part_specs[0].depth = (sint16)xport_load_le16(bytes + 0u);
            car_part_specs[0].rest_angle = (sint16)xport_load_le16(bytes + 2u);
            car_part_specs[0].min_angle = (sint16)xport_load_le16(bytes + 4u);
            damage_uv_rects[0].left = bytes[6];
            damage_uv_rects[0].top = bytes[7];
            damage_uv_rects[0].right = bytes[8];
            damage_uv_rects[0].bottom = bytes[9];
            damage_uv_rects[1].left = bytes[10];
            damage_uv_rects[1].top = bytes[11];
            damage_uv_rects[1].right = bytes[12];
            damage_uv_rects[1].bottom = bytes[13];
            damage_uv_rects[2].left = bytes[14];
            damage_uv_rects[2].top = bytes[15];
        }
        else if (index == 11u)
        {
            damage_uv_rects[2].right = bytes[0];
            damage_uv_rects[2].bottom = bytes[1];
            damage_uv_rects[3].left = bytes[2];
            damage_uv_rects[3].top = bytes[3];
            damage_uv_rects[3].right = bytes[4];
            damage_uv_rects[3].bottom = bytes[5];
            damage_uv_rects[4].left = bytes[6];
            damage_uv_rects[4].top = bytes[7];
            damage_uv_rects[4].right = bytes[8];
            damage_uv_rects[4].bottom = bytes[9];
            damage_uv_rects[5].left = bytes[10];
            damage_uv_rects[5].top = bytes[11];
            damage_uv_rects[5].right = bytes[12];
            damage_uv_rects[5].bottom = bytes[13];
            damage_uv_rects[6].left = bytes[14];
            damage_uv_rects[6].top = bytes[15];
        }
        else if (index == 12u)
        {
            damage_uv_rects[6].right = bytes[0];
            damage_uv_rects[6].bottom = bytes[1];
            damage_uv_rects[7].left = bytes[2];
            damage_uv_rects[7].top = bytes[3];
            damage_uv_rects[7].right = bytes[4];
            damage_uv_rects[7].bottom = bytes[5];
            damage_uv_rects[8].left = bytes[6];
            damage_uv_rects[8].top = bytes[7];
            damage_uv_rects[8].right = bytes[8];
            damage_uv_rects[8].bottom = bytes[9];
            damage_uv_rects[9].left = bytes[10];
            damage_uv_rects[9].top = bytes[11];
            damage_uv_rects[9].right = bytes[12];
            damage_uv_rects[9].bottom = bytes[13];
            damage_uv_rects[10].left = bytes[14];
            damage_uv_rects[10].top = bytes[15];
        }
        else if (index == 4u || index == 5u)
        {
            SVECTOR *mount = wheel_geometry.mount + (index - 4u) * 2u;
            mount[0].vx = (sint16)xport_load_le16(bytes + 0u);
            mount[0].vy = (sint16)xport_load_le16(bytes + 2u);
            mount[0].vz = (sint16)xport_load_le16(bytes + 4u);
            mount[0].pad = (sint16)xport_load_le16(bytes + 6u);
            mount[1].vx = (sint16)xport_load_le16(bytes + 8u);
            mount[1].vy = (sint16)xport_load_le16(bytes + 10u);
            mount[1].vz = (sint16)xport_load_le16(bytes + 12u);
            mount[1].pad = (sint16)xport_load_le16(bytes + 14u);
        }
        else if (index == 6u || index == 7u)
        {
            SVECTOR *origin = vehicle_effect_origins + (index - 6u) * 2u;
            origin[0].vx = (sint16)xport_load_le16(bytes + 0u);
            origin[0].vy = (sint16)xport_load_le16(bytes + 2u);
            origin[0].vz = (sint16)xport_load_le16(bytes + 4u);
            origin[0].pad = (sint16)xport_load_le16(bytes + 6u);
            origin[1].vx = (sint16)xport_load_le16(bytes + 8u);
            origin[1].vy = (sint16)xport_load_le16(bytes + 10u);
            origin[1].vz = (sint16)xport_load_le16(bytes + 12u);
            origin[1].pad = (sint16)xport_load_le16(bytes + 14u);
        }
        else
        {
            SVECTOR *point = vehicle_collision_points + index * 2u;
            point[0].vx = (sint16)xport_load_le16(bytes + 0u);
            point[0].vy = (sint16)xport_load_le16(bytes + 2u);
            point[0].vz = (sint16)xport_load_le16(bytes + 4u);
            point[0].pad = (sint16)xport_load_le16(bytes + 6u);
            point[1].vx = (sint16)xport_load_le16(bytes + 8u);
            point[1].vy = (sint16)xport_load_le16(bytes + 10u);
            point[1].vz = (sint16)xport_load_le16(bytes + 12u);
            point[1].pad = (sint16)xport_load_le16(bytes + 14u);
        }
    }
    {
        const uint8 *bytes = source + 208u;
        uint16 tail = xport_load_le16(source + 220u);
        damage_uv_rects[10].right = bytes[0];
        damage_uv_rects[10].bottom = bytes[1];
        damage_uv_rects[11].left = bytes[2];
        damage_uv_rects[11].top = bytes[3];
        damage_uv_rects[11].right = bytes[4];
        damage_uv_rects[11].bottom = bytes[5];
        damage_uv_rects[12].left = bytes[6];
        damage_uv_rects[12].top = bytes[7];
        damage_uv_rects[12].right = bytes[8];
        damage_uv_rects[12].bottom = bytes[9];
        damage_uv_rects[13].left = bytes[10];
        damage_uv_rects[13].top = bytes[11];
        damage_uv_rects[13].right = (uint8)tail;
        damage_uv_rects[13].bottom = (uint8)(tail >> 8);
    }
}


/* Full original MIPS and complete canonical pseudocode 80033FAC */
uint32 car_parts_init_geometry(void)
{
    FUNCTION_MARKER(0x80033FACu, "SLUS_009.69");
    uint32 width0 = ((uint16)car_part_specs[0].half_width);
    uint32 width1 = ((uint16)car_part_specs[1].half_width);
    uint16 height0 = ((uint16)car_part_specs[0].origin_y);
    uint16 depth0 = ((uint16)car_part_specs[0].origin_z);
    uint16 height1 = ((uint16)car_part_specs[1].origin_y);
    uint16 depth1 = ((uint16)car_part_specs[1].origin_z);
    uint32 result = 0u - width0;
    car_part_geometry.hinge[1].vx = (sint16)(0u);
    car_part_geometry.hinge[0].vx = (sint16)(0u);
    car_part_geometry.edge[0][1].vy = (sint16)(height0);
    car_part_geometry.edge[0][0].vy = (sint16)(height0);
    car_part_geometry.edge[1][1].vy = (sint16)(height1);
    car_part_geometry.edge[1][0].vy = (sint16)(height1);
    car_part_geometry.edge[0][2].vx = (sint16)((uint16)result);
    car_part_geometry.edge[0][0].vx = (sint16)((uint16)result);
    car_part_geometry.edge[1][3].vx = (sint16)((uint16)(0u - width1));
    car_part_geometry.edge[1][1].vx = (sint16)((uint16)(0u - width1));
    car_part_geometry.edge[0][3].vx = (sint16)((uint16)width0);
    car_part_geometry.edge[0][1].vx = (sint16)((uint16)width0);
    car_part_geometry.edge[1][2].vx = (sint16)((uint16)width1);
    car_part_geometry.edge[1][0].vx = (sint16)((uint16)width1);
    car_part_geometry.hinge[0].vy = (sint16)((uint16)(height0 + 10u));
    car_part_geometry.edge[0][1].vz = (sint16)(depth0);
    car_part_geometry.edge[0][0].vz = (sint16)(depth0);
    car_part_geometry.hinge[0].vz = (sint16)(depth0);
    car_part_geometry.hinge[1].vy = (sint16)((uint16)(height1 + 10u));
    car_part_geometry.edge[1][1].vz = (sint16)(depth1);
    car_part_geometry.edge[1][0].vz = (sint16)(depth1);
    car_part_geometry.hinge[1].vz = (sint16)(depth1);
    return result;
}

extern sint32 draft_agent3_missing_800437EC(uint32 angle);
extern sint32 draft_agent3_missing_8004388C(uint32 angle);

static void part_vertex(uint32 slot, sint16 x, sint16 y, sint16 z)
{
    xport_gte_write_data(slot * 2u, (uint32)(uint16)x | ((uint32)(uint16)y << 16));
    xport_gte_write_data(slot * 2u + 1u, (uint16)z);
}

static void part_load_vertex(uint32 slot, const SVECTOR *vertex)
{
    xport_gte_write_data(slot * 2u, (uint32)(uint16)vertex->vx | ((uint32)(uint16)vertex->vy << 16));
    xport_gte_write_data(slot * 2u + 1u, (uint32)(uint16)vertex->vz | ((uint32)(uint16)vertex->pad << 16));
}

static void part_quad(POLY_FT4 *packet, const uint32 xy[4], const uint32 z[4])
{
    uint32 i, sum = z[0] + z[1] + z[2] + z[3];
    uint32 depth = (uint32)((sint32)sum >> ((projection_state.ot_depth_shift + 2u) & 31u));
    for (i = 0u; i < 4u; ++i)
    {
        packet->p[i].xy.xy = xy[i];
    }
    if (depth < frame_state.ot_entries)
        AddPrim(frame_state.current->ot + depth, packet);
}

static void part_surface(uint32 player, uint32 side, uint32 sine, uint32 cosine)
{
    SVECTOR *base = car_part_geometry.edge[side], *extension = car_part_geometry.seam[side];
    uint32 width = (uint32)(sint32)(sint16)((uint16)car_part_specs[side].depth);
    uint32 y = (uint16)base[0].vy, z = (uint16)base[0].vz, dy = (uint32)((sint32)(cosine * width) >> 12), dz = (uint32)((sint32)(sine * width) >> 12);
    uint32 near_y = y + (uint32)((sint32)(sine * width) >> 15), near_z = side ? z - (uint32)((sint32)(cosine * width) >> 15) : z + (uint32)((sint32)(cosine * width) >> 15);
    const SVECTOR *vertices[4] = {base, extension, base + 2, extension + 1};
    uint32 xy[4], depth[4], i;
    VEHICLE_PANEL_PACKETS *panels = &vehicle_panel_packets[frame_state.buffer_index][player];
    base[2].vy = (sint16)((uint16)(y + dy));
    base[3].vy = (sint16)((uint16)(y + dy));
    base[2].vz = (sint16)((uint16)(side ? z + dz : z - dz));
    base[3].vz = (sint16)((uint16)(side ? z + dz : z - dz));
    extension[0].vy = (sint16)((uint16)near_y);
    extension[0].vz = (sint16)((uint16)near_z);
    extension[1].vy = (sint16)((uint16)(near_y + dy));
    extension[1].vz = (sint16)((uint16)(side ? near_z + dz : near_z - dz));
    for (i = 0u; i < 4u; ++i)
    {
        part_load_vertex(0u, vertices[i]);
        xport_gte_execute(0x180001u);
        xy[i] = xport_gte_read_data(14u);
        depth[i] = xport_gte_read_data(19u);
    }
    part_quad(&panels->first[side], xy, depth);
    part_load_vertex(0u, base + 1);
    xport_gte_execute(0x180001u);
    xy[0] = xport_gte_read_data(14u);
    depth[0] = xport_gte_read_data(19u);
    part_load_vertex(0u, base + 3);
    xport_gte_execute(0x180001u);
    xy[2] = xport_gte_read_data(14u);
    depth[2] = xport_gte_read_data(19u);
    {
        uint32 reverse[4] = {xy[1], xy[0], xy[3], xy[2]};
        part_quad(&panels->second[side], reverse, depth);
    }
}

void vehicle_draw_panels(uint32 player)
{
    FUNCTION_MARKER(0x800340F0u, "SLUS_009.69");
    uint32 side;
    if (!(vehicle_damage[player].flags & 0x14u))
        return;
    for (side = 0u; side < 2u; ++side)
    {
        const VEHICLE_PANEL *panel = &vehicle_damage[player].panels[side];
        sint32 angle, limit, minimum;
        uint32 sine, cosine, i;
        MODEL_MESH model;
        if (!(vehicle_damage[player].flags & (side ? 16u : 4u)))
            continue;
        angle = side ? panel->angle : -panel->angle;
        limit = panel->limit;
        minimum = (sint16)((uint16)car_part_specs[side].min_angle);
        if (limit < angle)
            angle = limit;
        if (angle < minimum)
            angle = minimum;
        angle = (sint32)((uint32)angle + (uint32)(sint32)(sint16)((uint16)car_part_specs[side].rest_angle));
        sine = (uint32)draft_agent3_missing_800437EC((uint32)angle);
        cosine = (uint32)draft_agent3_missing_8004388C((uint32)angle);
        model = vehicle_models[player].panel[side];
        if (model.data)
        {
            sint16 vertex[3];
            MATRIX matrix = {0};
            uint32 rotated[3], a = (uint32)((sint16)((uint16)car_part_specs[side].depth) / 2), b = (uint32)((sint16)((uint16)car_part_specs[side].height) / 2);
            vertex[0] = car_part_geometry.hinge[side].vx;
            vertex[1] = (sint16)((uint16)car_part_geometry.hinge[side].vy + (uint32)((sint32)(cosine * a + sine * b) >> 12));
            vertex[2] = (sint16)((uint16)car_part_geometry.hinge[side].vz + (side ? 1u : 0xFFFFFFFFu) * (uint32)((sint32)(sine * a - cosine * b) >> 12));
            SetRotMatrix(&vehicle_orientation[player].transform);
            part_vertex(0u, vertex[0], vertex[1], vertex[2]);
            xport_gte_execute(0x486012u);
            for (i = 0u; i < 3u; ++i)
            {
                rotated[i] = xport_gte_read_data(25u + i);
            }
            MODEL_HEADER *header = (MODEL_HEADER *)model.data;
            header->pos.x = (sint32)((uint32)vehicle_position[player][0] + (rotated[0] << 8));
            header->pos.y = (sint32)((uint32)vehicle_position[player][1] + (rotated[1] << 8));
            header->pos.z = (sint32)((uint32)vehicle_position[player][2] + (rotated[2] << 8));
            if (model_visible(&header->pos, &header->center, header->radius))
            {
                matrix.m[0][0] = 4096;
                matrix.m[1][1] = (sint16)sine;
                matrix.m[1][2] = (sint16)(side ? cosine : 0u - cosine);
                matrix.m[2][1] = (sint16)(side ? 0u - cosine : cosine);
                matrix.m[2][2] = (sint16)sine;
                MulMatrix0(&vehicle_orientation[player].transform, &matrix, &matrix);
                geometry_set_object_view(&matrix, &header->pos);
                model_draw_mesh(model);
            }
        }
        else
            part_surface(player, side, sine, cosine);
    }
}

WHEEL_TILE wheel_tiles[4];
POLY_FT4 wheel_packets[2][16][4][2];
const SVECTOR wheel_normals[4] = {
    {-4096, 0, 0, 0}, {4096, 0, 0, 0}, {-4096, 0, 0, 0}, {4096, 0, 0, 0}
};

void vehicle_init_wheel_packets(void)
{
    FUNCTION_MARKER(0x8001860Cu, "SLUS_009.69");
    const TEXTURE_RECORD *texture = texture_lookup("stanhub");
    uint32 tile, item, bank;
    sint32 color;
    if (sizeof(POLY_FT4) != 40u || !gpu_register_packet_range(wheel_packets, sizeof(wheel_packets)))
        abort();
    for (tile = 0u; tile < 4u; ++tile)
    {
        wheel_tiles[tile].tpage = texture->tpage;
        wheel_tiles[tile].clut = texture->clut;
        wheel_tiles[tile].u = (uint8)(texture->u + ((tile & 1u) ? 32u : 0u));
        wheel_tiles[tile].v = (uint8)(texture->v + ((tile & 2u) ? 32u : 0u));
    }
    for (item = 0u; (sint32)item < (sint32)(race_config.vehicle_count << 3); ++item)
    {
        for (bank = 0u; bank < 2u; ++bank)
        {
            POLY_FT4 *packet = &wheel_packets[bank][item / 8u][item / 2u % 4u][item % 2u];
            setPolyFT4(packet);
            setRGB0(packet, 32, 32, 32);
        }
    }
    for (item = 0u; (sint32)item < (sint32)race_config.vehicle_count; ++item)
    {
        for (color = 3; color >= 0; --color)
        {
            vehicle_damage[item].wheel_alpha[color] = 255u;
        }
    }
}

void vehicle_draw_simple_wheels(uint32 player)
{
    FUNCTION_MARKER(0x80019304u, "SLUS_009.69");
    static const uint8 mount_order[4] = {0, 2, 1, 3};
    const WHEEL_TILE *texture;
    uint32 object = 0x80066D14u + player * 952u, angle = 0u - ((uint32)(sint32)(sint16)vehicle_motion[player].front_rotation << 2);
    uint32 radius = (uint32)(sint32)wheel_geometry.radius, sine, cosine, i, j, frame;
    sint16 width = wheel_geometry.half_width, vertices[4][3];
    uint32 centers[4][3];
    sine = (uint32)((sint32)((uint32)draft_agent3_missing_800437EC(angle) * radius) / 4096);
    cosine = (uint32)((sint32)((uint32)draft_agent3_missing_8004388C(angle) * radius) / 4096);
    frame = (uint32)(vehicle_motion[(object - 0x80066D14u) / 952u].front_speed >> 8);
    if ((sint32)frame < 0)
        frame = 0u - frame;
    frame = (uint32)((sint32)frame / 64);
    texture = &wheel_tiles[frame < 4u ? frame : 3u];
    for (i = 0u; i < 4u; ++i)
    {
        part_load_vertex(0u, &vehicle_ground[(object - 0x80066D14u) / 952u].wheel_mount[i]);
        xport_gte_execute(0x480012u);
        for (j = 0u; j < 3u; ++j)
        {
            centers[i][j] = xport_gte_read_data(25u + j);
        }
    }
    vertices[0][0] = (sint16)(0u - (uint32)(sint32)width);
    vertices[0][1] = (sint16)cosine;
    vertices[0][2] = (sint16)sine;
    vertices[1][0] = vertices[0][0];
    vertices[1][1] = (sint16)sine;
    vertices[1][2] = (sint16)(0u - cosine);
    vertices[2][0] = vertices[0][0];
    vertices[2][1] = (sint16)(0u - sine);
    vertices[2][2] = (sint16)cosine;
    vertices[3][0] = vertices[0][0];
    vertices[3][1] = (sint16)(0u - cosine);
    vertices[3][2] = (sint16)(0u - sine);
    for (i = 0u; i < 4u; ++i)
    {
        POLY_FT4 *packet = &wheel_packets[frame_state.buffer_index][player][i][0];
        uint32 index = mount_order[i], u = texture->u, v = texture->v, clip, depth;
        SVECTOR projected[3];
        sint32 screen[3], project_depth[3], flag;
        for (j = 0u; j < 3u; ++j)
        {
            xport_gte_write_control(5u + j, centers[index][j]);
        }
        if (i == 2u)
        {
            for (j = 0u; j < 4u; ++j)
            {
                vertices[j][0] = width;
            }
            vertices[1][1] = (sint16)(0u - sine);
            vertices[1][2] = (sint16)cosine;
            vertices[2][1] = (sint16)sine;
            vertices[2][2] = (sint16)(0u - cosine);
        }
        for (j = 0u; j < 4u; ++j)
        {
            packet->p[j].uv.u = (uint8)(u + ((j & 1u) ? 31u : 0u));
            packet->p[j].uv.v = (uint8)(v + (j >= 2u ? 31u : 0u));
        }
        for (j = 0u; j < 3u; ++j)
        {
            projected[j].vx = vertices[j][0];
            projected[j].vy = vertices[j][1];
            projected[j].vz = vertices[j][2];
            projected[j].pad = 0;
        }
        gte_project3_full_depth(projected, screen, project_depth, &flag);
        packet->p[1].attr = texture->tpage;
        packet->p[0].attr = texture->clut;
        for (j = 0u; j < 3u; ++j)
        {
            packet->p[j].xy.xy = xport_gte_read_data(12u + j);
        }
        if ((uint32)flag & 0x1C66000u)
            continue;
        xport_gte_execute(0x1400006u);
        clip = xport_gte_read_data(24u);
        part_vertex(0u, vertices[3][0], vertices[3][1], vertices[3][2]);
        xport_gte_execute(0x180001u);
        packet->p[3].xy.xy = xport_gte_read_data(14u);
        xport_gte_execute(0x168002Eu);
        depth = xport_gte_read_data(7u);
        if ((sint32)clip >= 0)
        {
            uint32 limit = frame_state.ot_entries - 1u;
            depth += 32u;
            if ((sint32)limit < (sint32)depth)
                depth = limit;
            AddPrim(frame_state.current->ot + depth, packet);
            packet->rgbc.rgbc = 0x2C000000u;
        }
        else
        {
            xport_gte_write_data(6u, 0x2C808080u);
            part_load_vertex(0u, &wheel_normals[index]);
            xport_gte_execute(0xE80413u);
            depth -= 32u;
            if ((sint32)depth < 0)
                depth = 0u;
            if (depth < frame_state.ot_entries)
                AddPrim(frame_state.current->ot + depth, packet);
            packet->rgbc.rgbc = xport_gte_read_data(22u);
        }
    }
}


static uint32 part_quarter(uint32 value)
{
    if ((sint32)value < 0)
        value += 3u;
    return (uint32)((sint32)value >> 2);
}

static void part_update_panel(uint32 player, uint32 side, uint32 impulse, uint32 drag, uint8 *flags)
{
    VEHICLE_PANEL *panel = &vehicle_damage[player].panels[side ? 0u : 1u];
    CAR_PART_SOUND *sound = car_part_sounds + (side ? 0u : 1u);
    uint32 lower = (uint32)(sint32)(sint16)((uint16)car_part_specs[side ? 0u : 1u].min_angle);
    uint32 upper = (uint32)(sint32)panel->limit;
    uint32 velocity = (uint32)(sint32)panel->velocity;
    uint32 position;
    velocity += impulse - drag - (uint32)((sint32)velocity >> 2);
    position = (uint32)(sint32)panel->angle + velocity;
    if ((sint32)race_config.last_local_player >= (sint32)player)
    {
        if (!sound->lower[player] && (sint32)(lower + 256u) < (sint32)position)
            sound->lower[player] = 1u;
        if (!sound->upper[player] && (sint32)position < (sint32)(upper - 256u))
            sound->upper[player] = 1u;
    }
    if ((sint32)upper < (sint32)position)
    {
        if (*flags & (side ? 8u : 32u))
        {
            *flags &= (uint8) ~(side ? 4u : 16u);
            vehicle_detach_panel(player, side);
        }
        else
        {
            velocity -= part_quarter(position - upper);
            if ((sint32)race_config.last_local_player >= (sint32)player && sound->upper[player])
            {
                uint32 volume = velocity << 2;
                if ((sint32)volume < 0)
                    volume = 0u - volume;
                if ((sint32)volume >= 2049)
                    volume = 2048u;
                audio_play_sound(17u, ~0u, volume, 4096, vehicle_position[player], NULL);
                sound->upper[player] = 0u;
            }
        }
    }
    else if ((sint32)position < (sint32)lower)
    {
        velocity += part_quarter(lower - position);
        if ((sint32)race_config.last_local_player >= (sint32)player && sound->lower[player])
        {
            uint32 volume = velocity << 2;
            if ((sint32)volume >= 2049)
                volume = 2048u;
            audio_play_sound(16u, ~0u, volume, 4096, vehicle_position[player], NULL);
            sound->lower[player] = 0u;
        }
    }
    panel->angle = (sint16)position;
    panel->velocity = (sint16)velocity;
}

static void car_parts_update(uint32 player)
{
    FUNCTION_MARKER(0x80033918u, "SLUS_009.69");
    uint8 flags = vehicle_damage[player].flags;
    uint32 impulse, speed, drag = 11u;
    if (!(flags & 20u))
        return;
    impulse = (uint32)((sint32)((uint32)vehicle_damage[player].previous_vertical_speed - (uint32)vehicle_velocity[player][1]) >> 4);
    vehicle_damage[player].previous_vertical_speed = vehicle_velocity[player][1];
    if (impulse + 9u < 44u)
        impulse = 0u;
    speed = (uint32)(vehicle_motion[player].rear_speed >> 8) - 500u;
    if ((sint32)speed > 0)
        drag -= speed;
    if (flags & 16u)
        part_update_panel(player, 0u, impulse, drag, &flags);
    if (flags & 4u)
        part_update_panel(player, 1u, impulse, drag, &flags);
    vehicle_damage[player].flags = flags;
}

uint32 car_parts_update_all(void)
{
    FUNCTION_MARKER(0x8003408Cu, "SLUS_009.69");
    uint32 count = race_config.vehicle_count, index = 0u;
    if ((sint32)count <= 0)
        return count;
    do
    {
        car_parts_update(index);
        count = race_config.vehicle_count;
        ++index;
    } while ((sint32)index < (sint32)count);
    return 0u;
}

SVECTOR wheel_tread_vertices[16][18];
POLY_F4 wheel_tread_packets[2][16][4][8];

void wheel_mesh_init(uint32 index, const WHEEL_GEOMETRY *wheel)
{
    FUNCTION_MARKER(0x80018430u, "SLUS_009.69");
    uint32 bank, row, item, angle;
    SVECTOR *mesh = wheel_tread_vertices[index];
    sint32 radius, height, value;
    if (sizeof(POLY_F4) != 24u || !gpu_register_packet_range(wheel_tread_packets, sizeof(wheel_tread_packets)))
        abort();
    for (bank = 0u; bank < 2u; ++bank)
    {
        for (row = 0u; row < 4u; ++row)
        {
            for (item = 0u; item < 8u; ++item)
            {
                POLY_F4 *packet = &wheel_tread_packets[bank][index][row][item];
                setPolyF4(packet);
                setRGB0(packet, 0, 0, 0);
            }
        }
    }
    radius = wheel->radius * 195 / 256;
    height = wheel->half_width + 4;
    for (item = 0u; item < 18u; item += 2u)
    {
        mesh[item].vx = (sint16)(0u - (uint32)height);
        angle = item << 8;
        value = fixed_div4096(fixed_mul((uint32)rcos((sint32)angle), (uint32)radius));
        mesh[item].vy = (sint16)value;
        value = fixed_div4096(fixed_mul((uint32)rsin((sint32)angle), (uint32)radius));
        mesh[item].vz = (sint16)value;
        mesh[item + 1u].vx = (sint16)height;
        value = fixed_div4096(fixed_mul((uint32)rcos((sint32)angle), (uint32)radius));
        mesh[item + 1u].vy = (sint16)value;
        value = fixed_div4096(fixed_mul((uint32)rsin((sint32)angle), (uint32)radius));
        mesh[item + 1u].vz = (sint16)value;
    }
}

static void wheel_transform_mount(const SVECTOR *vertex, sint32 *transformed)
{
    xport_gte_write_data(0u, (uint32)(uint16)vertex->vx | (uint32)(uint16)vertex->vy << 16);
    xport_gte_write_data(1u, (uint32)(uint16)vertex->vz);
    xport_gte_execute(0x480012u);
    transformed[0] = (sint32)xport_gte_read_data(25u);
    transformed[1] = (sint32)xport_gte_read_data(26u);
    transformed[2] = (sint32)xport_gte_read_data(27u);
}

static void wheel_draw_tread(uint32 player, uint32 side)
{
    FUNCTION_MARKER(0x800187D0u, "SLUS_009.69");
    uint32 face;
    for (face = 0u; face < 8u; ++face)
    {
        const SVECTOR *vertex = &wheel_tread_vertices[player][face * 2u];
        POLY_F4 *packet = &wheel_tread_packets[frame_state.buffer_index][player][side][face];
        sint32 screen[4], z[4], first_area, second_area, depth;
        gte_project3_full_depth(vertex, screen, z, NULL);
        first_area = NormalClip(screen[0], screen[1], screen[2]);
        packet->p[0].xy = (uint32)screen[0];
        packet->p[1].xy = (uint32)screen[1];
        packet->p[2].xy = (uint32)screen[2];
        z[3] = gte_project_full_depth(vertex + 3, &screen[3], NULL);
        second_area = NormalClip(screen[1], screen[2], screen[3]);
        depth = AverageZ4(z[0], z[1], z[2], z[3]);
        if ((first_area <= 0 || second_area >= 0) && depth > 0 && (uint32)depth < frame_state.ot_entries)
        {
            uint32 bucket = (uint32)depth + 32u;
            packet->p[3].xy = (uint32)screen[3];
            if (bucket < frame_state.ot_entries)
                AddPrim(frame_state.current->ot + bucket, packet);
        }
    }
}

static void wheel_apply_tile(POLY_FT4 *packet, const WHEEL_TILE *texture)
{
    uint32 u = texture->u, v = texture->v;
    setUV4(packet, u, v, u + 31u, v, u, v + 31u, u + 31u, v + 31u);
    packet->p[1].attr = texture->tpage;
    packet->p[0].attr = texture->clut;
}

void vehicle_draw_wheels(uint32 object_index)
{
    FUNCTION_MARKER(0x8001896Cu, "SLUS_009.69");
    uint32 side;
    sint32 radius = wheel_geometry.radius, width = wheel_geometry.half_width;
    uint32 angle_a = (0u - (uint32)(sint32)(sint16)vehicle_motion[object_index].rear_rotation) << 2;
    uint32 angle_b = (0u - (uint32)(sint32)(sint16)vehicle_motion[object_index].front_rotation) << 2;
    sint32 extent_x[2], extent_y[2], swing[2], translations[4][3];
    MATRIX yaw = {0}, temporary = {0};
    uint32 i;
    swing[0] = draft_agent3_missing_800437EC(angle_a);
    extent_x[0] = (sint32)fixed_mul((uint32)swing[0], (uint32)radius) / 4096;
    extent_y[0] = (sint32)fixed_mul((uint32)draft_agent3_missing_8004388C(angle_a), (uint32)radius) / 4096;
    swing[1] = draft_agent3_missing_800437EC(angle_b);
    extent_x[1] = (sint32)fixed_mul((uint32)swing[1], (uint32)radius) / 4096;
    extent_y[1] = (sint32)fixed_mul((uint32)draft_agent3_missing_8004388C(angle_b), (uint32)radius) / 4096;
    for (i = 0; i < 4; ++i)
    {
        wheel_transform_mount(&vehicle_ground[object_index].wheel_mount[i], translations[i]);
    }
    for (side = 0; side < 4; ++side)
    {
        uint32 axis = side / 2u;
        POLY_FT4 *packet;
        const WHEEL_TILE *texture;
        sint32 fade = 255 - vehicle_damage[object_index].wheel_alpha[side], sine, cosine, speed, texture_index;
        MATRIX *matrix;
        SVECTOR vertices[4] = {0};
        sint32 screen[4], z[4], flags;
        sint32 area, depth, bucket;
        if (side == 2u)
        {
            uint32 angle = (uint32)(vehicle_drive[object_index].steering_q8 / 256);
            sine = draft_agent3_missing_800437EC(angle);
            cosine = draft_agent3_missing_8004388C(angle);
            yaw.m[0][0] = (sint16)sine;
            yaw.m[0][1] = 0;
            yaw.m[0][2] = (sint16)cosine;
            yaw.m[1][0] = 0;
            yaw.m[1][1] = 4096;
            yaw.m[1][2] = 0;
            yaw.m[2][0] = (sint16)(0u - (uint32)cosine);
            yaw.m[2][1] = 0;
            yaw.m[2][2] = (sint16)sine;
        }
        if (fade <= 0)
        {
            if (side < 2u)
                matrix = &geometry.object_view;
            else
            {
                MulMatrix0(&geometry.object_view, &yaw, &temporary);
                matrix = &temporary;
            }
        }
        else
        {
            uint32 angle = (uint32)((sint32)fixed_mul((uint32)fade, (uint32)swing[axis]) / 2048);
            sine = draft_agent3_missing_800437EC(angle);
            cosine = draft_agent3_missing_8004388C(angle);
            temporary.m[0][0] = (sint16)sine;
            temporary.m[0][1] = (sint16)cosine;
            temporary.m[0][2] = 0;
            temporary.m[1][0] = (sint16)(0u - (uint32)cosine);
            temporary.m[1][1] = (sint16)sine;
            temporary.m[1][2] = 0;
            temporary.m[2][0] = 0;
            temporary.m[2][1] = 0;
            temporary.m[2][2] = 4096;
            MulMatrix0(&geometry.object_view, &temporary, &temporary);
            if (side >= 2u)
                MulMatrix0(&temporary, &yaw, &temporary);
            matrix = &temporary;
        }
        SetRotMatrix(matrix);
        for (i = 0u; i < 3u; ++i)
        {
            xport_gte_write_control(5u + i, (uint32)translations[(side + 2u) & 3u][i]);
        }
        wheel_draw_tread(object_index, side);
        vertices[0].vx = vertices[1].vx = vertices[2].vx = vertices[3].vx = (sint16)((side & 1u) ? width : -width);
        vertices[0].vy = (sint16)extent_y[axis];
        vertices[0].vz = (sint16)extent_x[axis];
        if (side & 1u)
        {
            vertices[1].vy = (sint16)(0u - (uint32)extent_x[axis]);
            vertices[1].vz = (sint16)extent_y[axis];
            vertices[2].vy = (sint16)extent_x[axis];
            vertices[2].vz = (sint16)(0u - (uint32)extent_y[axis]);
        }
        else
        {
            vertices[1].vy = (sint16)extent_x[axis];
            vertices[1].vz = (sint16)(0u - (uint32)extent_y[axis]);
            vertices[2].vy = (sint16)(0u - (uint32)extent_x[axis]);
            vertices[2].vz = (sint16)extent_y[axis];
        }
        vertices[3].vy = (sint16)(0u - (uint32)extent_y[axis]);
        vertices[3].vz = (sint16)(0u - (uint32)extent_x[axis]);
        speed = (axis ? vehicle_motion[object_index].front_speed : vehicle_motion[object_index].rear_speed) >> 8;
        if (speed < 0)
            speed = (sint32)(0u - (uint32)speed);
        texture_index = speed / 64;
        texture = &wheel_tiles[texture_index < 4 ? texture_index : 3];
        packet = &wheel_packets[frame_state.buffer_index][object_index][side][0];
        wheel_apply_tile(packet, texture);
        gte_project3_full_depth(vertices, screen, z, &flags);
        packet->p[0].xy.xy = (uint32)screen[0];
        packet->p[1].xy.xy = (uint32)screen[1];
        packet->p[2].xy.xy = (uint32)screen[2];
        if (!(flags & 0x1C66000u))
        {
            area = NormalClip(screen[0], screen[1], screen[2]);
            z[3] = gte_project_full_depth(&vertices[3], &screen[3], NULL);
            packet->p[3].xy.xy = (uint32)screen[3];
            depth = AverageZ4(z[0], z[1], z[2], z[3]);
            if (area >= 0)
            {
                bucket = (sint32)(frame_state.ot_entries - 1u);
                if ((sint32)((uint32)depth + 8u) < bucket)
                    bucket = (sint32)((uint32)depth + 8u);
                if ((uint32)bucket < frame_state.ot_entries)
                    AddPrim(frame_state.current->ot + bucket, packet);
                packet->rgbc.rgbc = 0x2C000000u;
            }
            else
            {
                bucket = (sint32)((uint32)depth - 8u);
                if (bucket < 0)
                    bucket = 0;
                if ((uint32)bucket < frame_state.ot_entries)
                    AddPrim(frame_state.current->ot + bucket, packet);
                packet->rgbc.rgbc = gte_normal_color_col_depth(&wheel_normals[side], 0x2C808080u);
            }
        }
        for (i = 0; i < 4; ++i)
        {
            vertices[i].vx = (sint16)(0u - (uint32)(uint16)vertices[i].vx);
        }
        packet = &wheel_packets[frame_state.buffer_index][object_index][side][1];
        wheel_apply_tile(packet, texture);
        gte_project3_full_depth(vertices, screen, z, &flags);
        packet->p[0].xy.xy = (uint32)screen[0];
        packet->p[1].xy.xy = (uint32)screen[1];
        packet->p[2].xy.xy = (uint32)screen[2];
        if (!(flags & 0x1C66000u))
        {
            area = NormalClip(screen[0], screen[1], screen[2]);
            z[3] = gte_project_full_depth(&vertices[3], &screen[3], NULL);
            packet->p[3].xy.xy = (uint32)screen[3];
            depth = AverageZ4(z[0], z[1], z[2], z[3]);
            if (area > 0)
            {
                bucket = (sint32)(frame_state.ot_entries - 1u);
                if ((sint32)((uint32)depth + 8u) < bucket)
                    bucket = (sint32)((uint32)depth + 8u);
                if ((uint32)bucket < frame_state.ot_entries)
                    AddPrim(frame_state.current->ot + bucket, packet);
            }
        }
    }
}
