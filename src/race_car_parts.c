#include <stdlib.h>
#include <string.h>

#include "game.h"
#include "psx_gpu.h"

CAR_PART_GEOMETRY car_part_geometry;
VEHICLE_PANEL_PACKETS vehicle_panel_packets[2][16];
WHEEL_GEOMETRY wheel_geometry;
CAR_PART_SPEC car_part_specs[2];
CAR_PART_SOUND car_part_sounds[2];

typedef struct VEHICLE_DIMENSIONS
{
    sint16 radius, wheel_radius, wheel_half_width, lower_height;
    uint16 reserved;
} VEHICLE_DIMENSIONS;

typedef char VEHICLE_GEOMETRY_SIZE_CHECK[sizeof(vehicle_collision_points) == 64 && sizeof(wheel_geometry.mount) == 32 && sizeof(vehicle_effect_origins) == 32 && sizeof(VEHICLE_DIMENSIONS) == 10 && sizeof(CAR_PART_SPEC) == 14 && sizeof(damage_uv_rects) == 56 ? 1 : -1];

void vehicle_read_geometry(const uint8 *source, uint32 source_bytes)
{
    XASSERT(source_bytes >= 222);
    VEHICLE_DIMENSIONS dimensions;
    memcpy(vehicle_collision_points, source, sizeof(vehicle_collision_points));
    memcpy(wheel_geometry.mount, source + 64, sizeof(wheel_geometry.mount));
    memcpy(vehicle_effect_origins, source + 96, sizeof(vehicle_effect_origins));
    memcpy(&dimensions, source + 128, sizeof(dimensions));
    vehicle_bounds.radius = dimensions.radius;
    wheel_geometry.radius = dimensions.wheel_radius;
    wheel_geometry.half_width = dimensions.wheel_half_width;
    vehicle_bounds.lower_height = dimensions.lower_height;
    vehicle_bounds.reserved = dimensions.reserved;
    /* the file lists the two panels in reverse order */
    memcpy(&car_part_specs[1], source + 138, sizeof(CAR_PART_SPEC));
    memcpy(&car_part_specs[0], source + 152, sizeof(CAR_PART_SPEC));
    memcpy(damage_uv_rects, source + 166, sizeof(damage_uv_rects));
}

/* Full original MIPS and complete canonical pseudocode 80033FAC */
uint32 car_parts_init_geometry(void)
{
    FUNCTION_MARKER(0x80033FAC, "SLUS_009.69");
    uint32 width0 = ((uint16)car_part_specs[0].half_width);
    uint32 width1 = ((uint16)car_part_specs[1].half_width);
    uint16 height0 = car_part_specs[0].origin_y;
    uint16 depth0 = car_part_specs[0].origin_z;
    uint16 height1 = car_part_specs[1].origin_y;
    uint16 depth1 = car_part_specs[1].origin_z;
    uint32 result = 0 - width0;
    car_part_geometry.hinge[1].vx = (sint16)0;
    car_part_geometry.hinge[0].vx = (sint16)0;
    car_part_geometry.edge[0][1].vy = (sint16)height0;
    car_part_geometry.edge[0][0].vy = (sint16)height0;
    car_part_geometry.edge[1][1].vy = (sint16)height1;
    car_part_geometry.edge[1][0].vy = (sint16)height1;
    car_part_geometry.edge[0][2].vx = (sint16)result;
    car_part_geometry.edge[0][0].vx = (sint16)result;
    car_part_geometry.edge[1][3].vx = (sint16)(0 - width1);
    car_part_geometry.edge[1][1].vx = (sint16)(0 - width1);
    car_part_geometry.edge[0][3].vx = (sint16)width0;
    car_part_geometry.edge[0][1].vx = (sint16)width0;
    car_part_geometry.edge[1][2].vx = (sint16)width1;
    car_part_geometry.edge[1][0].vx = (sint16)width1;
    car_part_geometry.hinge[0].vy = (sint16)(height0 + 10u);
    car_part_geometry.edge[0][1].vz = (sint16)depth0;
    car_part_geometry.edge[0][0].vz = (sint16)depth0;
    car_part_geometry.hinge[0].vz = (sint16)depth0;
    car_part_geometry.hinge[1].vy = (sint16)(height1 + 10u);
    car_part_geometry.edge[1][1].vz = (sint16)depth1;
    car_part_geometry.edge[1][0].vz = (sint16)depth1;
    car_part_geometry.hinge[1].vz = (sint16)depth1;
    return result;
}

static void part_vertex(uint32 slot, sint16 x, sint16 y, sint16 z)
{
    xport_gte_write_data(slot * 2, ((uint16)x) | (uint32)(uint16)y << 16);
    xport_gte_write_data(slot * 2 + 1, (uint16)z);
}

static void part_load_vertex(uint32 slot, const SVECTOR *vertex)
{
    xport_gte_write_data(slot * 2, ((uint16)vertex->vx) | (uint32)(uint16)vertex->vy << 16);
    xport_gte_write_data(slot * 2 + 1, ((uint16)vertex->vz) | (uint32)(uint16)vertex->pad << 16);
}

static void part_quad(POLY_FT4 *packet, const uint32 xy[4], const uint32 z[4])
{
    uint32 i, sum = z[0] + z[1] + z[2] + z[3];
    uint32 depth = (sint32)sum >> (projection_state.ot_depth_shift + 2 & 31);
    for (i = 0; i < 4; ++i)
    {
        packet->p[i].xy.xy = xy[i];
    }
    if (depth < frame_state.ot_entries)
        AddPrim(frame_state.current->ot + depth, packet);
}

static void part_surface(uint32 player, uint32 side, uint32 s, uint32 c)
{
    SVECTOR *base = car_part_geometry.edge[side], *extension = car_part_geometry.seam[side];
    uint32 width = (sint32)car_part_specs[side].depth;
    uint32 y = (uint16)base[0].vy, z = (uint16)base[0].vz, dy = (sint32)(c * width) >> 12, dz = (sint32)(s * width) >> 12;
    uint32 near_y = y + ((sint32)(s * width) >> 15), near_z = side ? z - ((sint32)(c * width) >> 15) : z + ((sint32)(c * width) >> 15);
    const SVECTOR *vertices[4] = {base, extension, base + 2, extension + 1};
    uint32 xy[4], depth[4], i;
    VEHICLE_PANEL_PACKETS *panels = &vehicle_panel_packets[frame_state.buffer_index][player];
    base[2].vy = (sint16)(y + dy);
    base[3].vy = (sint16)(y + dy);
    base[2].vz = (sint16)(side ? z + dz : z - dz);
    base[3].vz = (sint16)(side ? z + dz : z - dz);
    extension[0].vy = (sint16)near_y;
    extension[0].vz = (sint16)near_z;
    extension[1].vy = (sint16)(near_y + dy);
    extension[1].vz = (sint16)(side ? near_z + dz : near_z - dz);
    for (i = 0; i < 4; ++i)
    {
        part_load_vertex(0, vertices[i]);
        xport_gte_execute(0x180001);
        xy[i] = xport_gte_read_data(14);
        depth[i] = xport_gte_read_data(19);
    }
    hd_pose(&vehicle_panel_packets[0][player].first[side], 0, 0, 0);
    SVECTOR panel[3] = {base[0], extension[0], base[2]};
    hd_face(&panels->first[side], panel, extension + 1);
    part_quad(&panels->first[side], xy, depth);
    part_load_vertex(0, base + 1);
    xport_gte_execute(0x180001);
    xy[0] = xport_gte_read_data(14);
    depth[0] = xport_gte_read_data(19);
    part_load_vertex(0, base + 3);
    xport_gte_execute(0x180001);
    xy[2] = xport_gte_read_data(14);
    depth[2] = xport_gte_read_data(19);
    {
        uint32 reverse[4] = {xy[1], xy[0], xy[3], xy[2]};
        SVECTOR other[3] = {extension[0], base[1], extension[1]};
        hd_face(&panels->second[side], other, base + 3);
        part_quad(&panels->second[side], reverse, depth);
    }
}

static void draw_panels(uint32 player, MODEL_MESH *capture)
{
    uint32 side;
    if (!(vehicle_damage[player].flags & 0x14))
        return;
    for (side = 0; side < 2; ++side)
    {
        const VEHICLE_PANEL *panel = &vehicle_damage[player].panels[side];
        sint32 angle, minimum;
        uint32 c, s, i;
        MODEL_MESH model;
        if (!(vehicle_damage[player].flags & (side ? 16 : 4)))
            continue;
        angle = side ? panel->angle : -panel->angle;
        minimum = car_part_specs[side].min_angle;
        if (panel->limit < angle)
            angle = panel->limit;
        if (angle < minimum)
            angle = minimum;
        angle = (uint32)angle + (uint32)car_part_specs[side].rest_angle;
        c = rcos(angle);
        s = rsin(angle);
        model = capture ? capture[side] : vehicle_models[player].panel[side];
        if (model.data)
        {
            sint16 vertex[3];
            MATRIX matrix = {0};
            uint32 rotated[3], a = car_part_specs[side].depth / 2, b = car_part_specs[side].height / 2;
            vertex[0] = car_part_geometry.hinge[side].vx;
            vertex[1] = (sint16)((uint16)car_part_geometry.hinge[side].vy + (uint32)((sint32)(s * a + c * b) >> 12));
            vertex[2] = (sint16)((uint16)car_part_geometry.hinge[side].vz + (side ? 1 : 0xFFFFFFFF) * ((sint32)(c * a - s * b) >> 12));
            SetRotMatrix(&vehicle_orientation[player].transform);
            part_vertex(0, vertex[0], vertex[1], vertex[2]);
            xport_gte_execute(0x486012);
            for (i = 0; i < 3; ++i)
            {
                rotated[i] = xport_gte_read_data(25 + i);
            }
            MODEL_HEADER *header = (MODEL_HEADER *)model.data;
            header->pos.x = vehicle_position[player].x + (rotated[0] << 8);
            header->pos.y = vehicle_position[player].y + (rotated[1] << 8);
            header->pos.z = vehicle_position[player].z + (rotated[2] << 8);
            if (capture || model_visible(&header->pos, &header->center, header->radius))
            {
                matrix.m[0][0] = 4096;
                matrix.m[1][1] = (sint16)c;
                matrix.m[1][2] = (sint16)(side ? s : 0 - s);
                matrix.m[2][1] = (sint16)(side ? 0 - s : s);
                matrix.m[2][2] = (sint16)c;
                MulMatrix0(&vehicle_orientation[player].transform, &matrix, &matrix);
                geometry_set_object_view(&matrix, &header->pos);
                if (capture)
                    hd_panel(player, side, model);
                else
                    model_draw_mesh(model);
            }
        }
        else if (!capture)
            part_surface(player, side, c, s);
    }
}

void hd_panels(uint32 player, MODEL_MESH *panels)
{
    draw_panels(player, panels);
}

void vehicle_draw_panels(uint32 player)
{
    FUNCTION_MARKER(0x800340F0, "SLUS_009.69");
    draw_panels(player, NULL);
}

WHEEL_TILE wheel_tiles[4];
POLY_FT4 wheel_packets[2][16][4][2];
static const SVECTOR wheel_normals[4] = {
    {-4096, 0, 0, 0},
    {4096,  0, 0, 0},
    {-4096, 0, 0, 0},
    {4096,  0, 0, 0},
};

void vehicle_init_wheel_packets(void)
{
    FUNCTION_MARKER(0x8001860C, "SLUS_009.69");
    const TEXTURE_RECORD *texture = texture_lookup("stanhub");
    uint32 tile, item, bank;
    sint32 color;
    {
        sint32 registered = sizeof(POLY_FT4) == 40u && gpu_register_packet_range(wheel_packets, sizeof(wheel_packets));
        XASSERT(registered);
    }
    for (tile = 0; tile < 4; ++tile)
    {
        wheel_tiles[tile].tpage = texture->tpage;
        wheel_tiles[tile].clut = texture->clut;
        wheel_tiles[tile].u = (uint8)(texture->u + ((tile & 1) ? 32 : 0));
        wheel_tiles[tile].v = (uint8)(texture->v + ((tile & 2) ? 32 : 0));
    }
    for (item = 0; (sint32)item < (sint32)(race_config.vehicle_count << 3); ++item)
    {
        for (bank = 0; bank < 2; ++bank)
        {
            POLY_FT4 *packet = &wheel_packets[bank][item / 8][item / 2 % 4][item % 2];
            setPolyFT4(packet);
            setRGB0(packet, 32, 32, 32);
        }
    }
    for (item = 0; (sint32)item < (sint32)race_config.vehicle_count; ++item)
    {
        for (color = 3; color >= 0; --color)
        {
            vehicle_damage[item].wheel_alpha[color] = 255;
        }
    }
}

void vehicle_draw_simple_wheels(uint32 player)
{
    FUNCTION_MARKER(0x80019304, "SLUS_009.69");
    static const uint8 mount_order[4] = {0, 2, 1, 3};
    const WHEEL_TILE *texture;
    uint32 angle = 0u - ((uint32)(sint16)vehicle_motion[player].front_rotation << 2);
    uint32 radius = wheel_geometry.radius, s, c, i, j, frame;
    sint16 width = wheel_geometry.half_width, vertices[4][3];
    uint32 centers[4][3];
    s = (sint32)(rcos((sint32)angle) * radius) / 4096;
    c = (sint32)(rsin((sint32)angle) * radius) / 4096;
    frame = vehicle_motion[player].front_speed >> 8;
    if ((sint32)frame < 0)
        frame = 0 - frame;
    frame = (sint32)frame / 64;
    texture = &wheel_tiles[frame < 4 ? frame : 3];
    for (i = 0; i < 4; ++i)
    {
        part_load_vertex(0, &vehicle_ground[player].wheel_mount[i]);
        xport_gte_execute(0x480012);
        for (j = 0; j < 3; ++j)
        {
            centers[i][j] = xport_gte_read_data(25 + j);
        }
    }
    vertices[0][0] = (sint16)(0u - width);
    vertices[0][1] = (sint16)c;
    vertices[0][2] = (sint16)s;
    vertices[1][0] = vertices[0][0];
    vertices[1][1] = (sint16)s;
    vertices[1][2] = (sint16)(0 - c);
    vertices[2][0] = vertices[0][0];
    vertices[2][1] = (sint16)(0 - s);
    vertices[2][2] = (sint16)c;
    vertices[3][0] = vertices[0][0];
    vertices[3][1] = (sint16)(0 - c);
    vertices[3][2] = (sint16)(0 - s);
    for (i = 0; i < 4; ++i)
    {
        POLY_FT4 *packet = &wheel_packets[frame_state.buffer_index][player][i][0];
        uint32 index = mount_order[i], u = texture->u, v = texture->v, clip, depth;
        SVECTOR projected[3];
        sint32 screen[3], project_depth[3], flag;
        for (j = 0; j < 3; ++j)
        {
            xport_gte_write_control(5 + j, centers[index][j]);
        }
        if (i == 2)
        {
            for (j = 0; j < 4; ++j)
            {
                vertices[j][0] = width;
            }
            vertices[1][1] = (sint16)(0 - s);
            vertices[1][2] = (sint16)c;
            vertices[2][1] = (sint16)s;
            vertices[2][2] = (sint16)(0 - c);
        }
        for (j = 0; j < 4; ++j)
        {
            packet->p[j].uv.u = (uint8)(u + ((j & 1) ? 31 : 0));
            packet->p[j].uv.v = (uint8)(v + (j >= 2 ? 31 : 0));
        }
        projected[0].vx = vertices[0][0];
        projected[0].vy = vertices[0][1];
        projected[0].vz = vertices[0][2];
        projected[0].pad = 0;
        projected[1].vx = vertices[1][0];
        projected[1].vy = vertices[1][1];
        projected[1].vz = vertices[1][2];
        projected[1].pad = 0;
        projected[2].vx = vertices[2][0];
        projected[2].vy = vertices[2][1];
        projected[2].vz = vertices[2][2];
        projected[2].pad = 0;
        SVECTOR fourth = {vertices[3][0], vertices[3][1], vertices[3][2], 0};
        gte_project3_full_depth(projected, screen, project_depth, &flag);
        packet->p[1].attr = texture->tpage;
        packet->p[0].attr = texture->clut;
        for (j = 0; j < 3; ++j)
        {
            packet->p[j].xy.xy = xport_gte_read_data(12 + j);
        }
        if (flag & 0x1C66000)
            continue;
        xport_gte_execute(0x1400006);
        clip = xport_gte_read_data(24);
        part_vertex(0, vertices[3][0], vertices[3][1], vertices[3][2]);
        xport_gte_execute(0x180001);
        packet->p[3].xy.xy = xport_gte_read_data(14);
        xport_gte_execute(0x168002E);
        depth = xport_gte_read_data(7);
        if ((sint32)clip >= 0)
        {
            uint32 limit = frame_state.ot_entries - 1;
            depth += 32;
            if ((sint32)limit < (sint32)depth)
                depth = limit;
            AddPrim(frame_state.current->ot + depth, packet);
            packet->rgbc.rgbc = 0x2C000000;
        }
        else
        {
            xport_gte_write_data(6, 0x2C808080);
            part_load_vertex(0, &wheel_normals[index]);
            xport_gte_execute(0xE80413);
            depth -= 32;
            if ((sint32)depth < 0)
                depth = 0;
            if (depth < frame_state.ot_entries)
                AddPrim(frame_state.current->ot + depth, packet);
            packet->rgbc.rgbc = xport_gte_read_data(22);
        }
    }
}

static uint32 part_quarter(uint32 value)
{
    if ((sint32)value < 0)
        value += 3;
    return (uint32)((sint32)value >> 2);
}

static void part_update_panel(uint32 player, uint32 side, uint32 impulse, uint32 drag, uint8 *flags)
{
    VEHICLE_PANEL *panel = &vehicle_damage[player].panels[side ? 0 : 1];
    CAR_PART_SOUND *sound = car_part_sounds + (side ? 0 : 1);
    uint32 lower = (sint32)car_part_specs[side ? 0 : 1].min_angle;
    uint32 upper = panel->limit;
    uint32 velocity = panel->velocity;
    uint32 position;
    velocity += impulse - drag - ((sint32)velocity >> 2);
    position = panel->angle + velocity;
    if ((sint32)race_config.last_local_player >= (sint32)player)
    {
        if (!sound->lower[player] && (sint32)(lower + 256) < (sint32)position)
            sound->lower[player] = 1;
        if (!sound->upper[player] && (sint32)position < (sint32)(upper - 256))
            sound->upper[player] = 1;
    }
    if ((sint32)upper < (sint32)position)
    {
        if (*flags & (side ? 8 : 32u))
        {
            *flags &= (uint8) ~(side ? 4 : 16);
            vehicle_detach_panel(player, side);
        }
        else
        {
            velocity -= part_quarter(position - upper);
            if ((sint32)race_config.last_local_player >= (sint32)player && sound->upper[player])
            {
                uint32 volume = velocity << 2;
                if ((sint32)volume < 0)
                    volume = 0 - volume;
                if ((sint32)volume >= 2049)
                    volume = 2048;
                audio_play_sound(17, -1, volume, 4096, vehicle_position[player].component, NULL);
                sound->upper[player] = 0;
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
                volume = 2048;
            audio_play_sound(16, -1, volume, 4096, vehicle_position[player].component, NULL);
            sound->lower[player] = 0;
        }
    }
    panel->angle = (sint16)position;
    panel->velocity = (sint16)velocity;
}

static void car_parts_update(uint32 player)
{
    FUNCTION_MARKER(0x80033918, "SLUS_009.69");
    uint8 flags = vehicle_damage[player].flags;
    uint32 impulse, speed, drag = 11;
    if (!(flags & 20))
        return;
    impulse = (sint32)((uint32)vehicle_damage[player].previous_vertical_speed - (uint32)vehicle_velocity[player].y) >> 4;
    vehicle_damage[player].previous_vertical_speed = vehicle_velocity[player].y;
    if (impulse + 9 < 44)
        impulse = 0;
    speed = (vehicle_motion[player].rear_speed >> 8) - 500;
    if ((sint32)speed > 0)
        drag -= speed;
    if (flags & 16)
        part_update_panel(player, 0, impulse, drag, &flags);
    if (flags & 4)
        part_update_panel(player, 1, impulse, drag, &flags);
    vehicle_damage[player].flags = flags;
}

uint32 car_parts_update_all(void)
{
    FUNCTION_MARKER(0x8003408C, "SLUS_009.69");
    uint32 count = race_config.vehicle_count, index = 0;
    if ((sint32)count <= 0)
        return count;
    do
    {
        car_parts_update(index);
        count = race_config.vehicle_count;
        ++index;
    } while ((sint32)index < (sint32)count);
    return 0;
}

SVECTOR wheel_tread_vertices[16][18];
POLY_F4 wheel_tread_packets[2][16][4][8];

void wheel_mesh_init(uint32 index, const WHEEL_GEOMETRY *wheel)
{
    FUNCTION_MARKER(0x80018430, "SLUS_009.69");
    uint32 bank, row, item, angle;
    SVECTOR *mesh = wheel_tread_vertices[index];
    sint32 radius, height, value;
    {
        sint32 registered = sizeof(POLY_F4) == 24u && gpu_register_packet_range(wheel_tread_packets, sizeof(wheel_tread_packets));
        XASSERT(registered);
    }
    for (bank = 0; bank < 2; ++bank)
    {
        for (row = 0; row < 4; ++row)
        {
            for (item = 0; item < 8; ++item)
            {
                POLY_F4 *packet = &wheel_tread_packets[bank][index][row][item];
                setPolyF4(packet);
                setRGB0(packet, 0, 0, 0);
            }
        }
    }
    radius = wheel->radius * 195 / 256;
    height = wheel->half_width + 4;
    for (item = 0; item < 18; item += 2)
    {
        mesh[item].vx = (sint16)(0u - height);
        angle = item << 8;
        value = fixed_div4096(fixed_mul(rcos((sint32)angle), radius));
        mesh[item].vy = (sint16)value;
        value = fixed_div4096(fixed_mul(rsin((sint32)angle), radius));
        mesh[item].vz = (sint16)value;
        mesh[item + 1].vx = (sint16)height;
        mesh[item + 1].vy = mesh[item].vy;
        mesh[item + 1].vz = mesh[item].vz;
    }
}

static void wheel_transform_mount(const SVECTOR *vertex, sint32 *transformed)
{
    xport_gte_write_data(0, ((uint16)vertex->vx) | (uint32)(uint16)vertex->vy << 16);
    xport_gte_write_data(1, ((uint16)vertex->vz));
    xport_gte_execute(0x480012);
    transformed[0] = xport_gte_read_data(25);
    transformed[1] = xport_gte_read_data(26);
    transformed[2] = xport_gte_read_data(27);
}

static void wheel_draw_tread(uint32 player, uint32 side)
{
    FUNCTION_MARKER(0x800187D0, "SLUS_009.69");
    uint32 face;
    for (face = 0; face < 8; ++face)
    {
        const SVECTOR *vertex = &wheel_tread_vertices[player][face * 2];
        POLY_F4 *packet = &wheel_tread_packets[frame_state.buffer_index][player][side][face];
        sint32 screen[4], z[4], first_area, second_area, depth;
        gte_project3_full_depth(vertex, screen, z, NULL);
        first_area = NormalClip(screen[0], screen[1], screen[2]);
        packet->p[0].xy = screen[0];
        packet->p[1].xy = screen[1];
        packet->p[2].xy = screen[2];
        z[3] = gte_project_full_depth(vertex + 3, &screen[3], NULL);
        second_area = NormalClip(screen[1], screen[2], screen[3]);
        depth = AverageZ4(z[0], z[1], z[2], z[3]);
        if ((first_area <= 0 || second_area >= 0) && depth > 0 && (uint32)depth < frame_state.ot_entries)
        {
            uint32 bucket = depth + 32u;
            packet->p[3].xy = screen[3];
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

static void draw_wheels(uint32 object_index, sint32 capture)
{
    FUNCTION_MARKER(0x8001896C, "SLUS_009.69");
    uint32 side;
    sint32 radius = wheel_geometry.radius, width = wheel_geometry.half_width;
    uint32 angle_a = (0u - ((sint16)vehicle_motion[object_index].rear_rotation)) << 2;
    uint32 angle_b = (0u - ((sint16)vehicle_motion[object_index].front_rotation)) << 2;
    sint32 extent_x[2], extent_y[2], swing[2], translations[4][3];
    MATRIX yaw = {0}, temporary = {0};
    uint32 i;
    swing[0] = rcos((sint32)angle_a);
    extent_x[0] = (sint32)fixed_mul(swing[0], radius) / 4096;
    extent_y[0] = (sint32)fixed_mul(rsin((sint32)angle_a), radius) / 4096;
    swing[1] = rcos((sint32)angle_b);
    extent_x[1] = (sint32)fixed_mul(swing[1], radius) / 4096;
    extent_y[1] = (sint32)fixed_mul(rsin((sint32)angle_b), radius) / 4096;
    for (i = 0; i < 4; ++i)
    {
        wheel_transform_mount(&vehicle_ground[object_index].wheel_mount[i], translations[i]);
    }
    for (side = 0; side < 4; ++side)
    {
        uint32 axis = side / 2;
        POLY_FT4 *packet;
        const WHEEL_TILE *texture;
        sint32 fade = 255 - vehicle_damage[object_index].wheel_alpha[side], c, s, speed, texture_index;
        MATRIX *matrix;
        SVECTOR vertices[4] = {0};
        sint32 screen[4], z[4], flags;
        sint32 area, depth, bucket;
        if (side == 2)
        {
            uint32 angle = vehicle_drive[object_index].steering_q8 / 256;
            c = rcos((sint32)angle);
            s = rsin((sint32)angle);
            yaw.m[0][0] = (sint16)c;
            yaw.m[0][1] = 0;
            yaw.m[0][2] = (sint16)s;
            yaw.m[1][0] = 0;
            yaw.m[1][1] = 4096;
            yaw.m[1][2] = 0;
            yaw.m[2][0] = (sint16)(0u - s);
            yaw.m[2][1] = 0;
            yaw.m[2][2] = (sint16)c;
        }
        if (fade <= 0)
        {
            if (side < 2)
                matrix = &geometry.object_view;
            else
            {
                MulMatrix0(&geometry.object_view, &yaw, &temporary);
                matrix = &temporary;
            }
        }
        else
        {
            uint32 angle = (sint32)fixed_mul(fade, swing[axis]) / 2048;
            c = rcos((sint32)angle);
            s = rsin((sint32)angle);
            temporary.m[0][0] = (sint16)c;
            temporary.m[0][1] = (sint16)s;
            temporary.m[0][2] = 0;
            temporary.m[1][0] = (sint16)(0u - s);
            temporary.m[1][1] = (sint16)c;
            temporary.m[1][2] = 0;
            temporary.m[2][0] = 0;
            temporary.m[2][1] = 0;
            temporary.m[2][2] = 4096;
            MulMatrix0(&geometry.object_view, &temporary, &temporary);
            if (side >= 2)
                MulMatrix0(&temporary, &yaw, &temporary);
            matrix = &temporary;
        }
        SetRotMatrix(matrix);
        for (i = 0; i < 3; ++i)
        {
            xport_gte_write_control(5 + i, translations[side + 2 & 3][i]);
        }
        if (!capture)
            wheel_draw_tread(object_index, side);
        vertices[0].vx = vertices[1].vx = vertices[2].vx = vertices[3].vx = (sint16)((side & 1) ? width : -width);
        vertices[0].vy = (sint16)extent_y[axis];
        vertices[0].vz = (sint16)extent_x[axis];
        if (side & 1)
        {
            vertices[1].vy = (sint16)(0u - extent_x[axis]);
            vertices[1].vz = (sint16)extent_y[axis];
            vertices[2].vy = (sint16)extent_x[axis];
            vertices[2].vz = (sint16)(0u - extent_y[axis]);
        }
        else
        {
            vertices[1].vy = (sint16)extent_x[axis];
            vertices[1].vz = (sint16)(0u - extent_y[axis]);
            vertices[2].vy = (sint16)(0u - extent_x[axis]);
            vertices[2].vz = (sint16)extent_y[axis];
        }
        vertices[3].vy = (sint16)(0u - extent_y[axis]);
        vertices[3].vz = (sint16)(0u - extent_x[axis]);
        speed = (axis ? vehicle_motion[object_index].front_speed : vehicle_motion[object_index].rear_speed) >> 8;
        if (speed < 0)
            speed = 0u - speed;
        texture_index = speed / 64;
        texture = &wheel_tiles[texture_index < 4 ? texture_index : 3];
        if (capture)
        {
            POLY_FT4 tile = {0};
            wheel_apply_tile(&tile, texture);
            hd_pose(&wheel_packets[0][object_index][side][0], 0, 0, 0);
            for (uint32 face = 0; face < 8; ++face)
            {
                // wind both tread triangles outward like the wheel sidewalls
                const SVECTOR *strip = &wheel_tread_vertices[object_index][face * 2];
                SVECTOR tread[4] = {strip[1], strip[0], strip[3], strip[2]};
                hd_car_quad(tread, NULL, 0, 0);
            }
            uint32 color = gte_normal_color_col(&wheel_normals[side], 0x2C808080);
            hd_car_quad(vertices, &tile, color, 0);
            for (i = 0; i < 4; ++i)
            {
                vertices[i].vx = (sint16)(0 - (uint32)(uint16)vertices[i].vx);
            }
            SVECTOR swap = vertices[1];
            vertices[1] = vertices[2];
            vertices[2] = swap;
            hd_car_quad(vertices, &tile, 0x202020, 0);
            continue;
        }
        packet = &wheel_packets[frame_state.buffer_index][object_index][side][0];
        wheel_apply_tile(packet, texture);
        gte_project3_full_depth(vertices, screen, z, &flags);
        packet->p[0].xy.xy = screen[0];
        packet->p[1].xy.xy = screen[1];
        packet->p[2].xy.xy = screen[2];
        if (!(flags & 0x1C66000u))
        {
            area = NormalClip(screen[0], screen[1], screen[2]);
            z[3] = gte_project_full_depth(&vertices[3], &screen[3], NULL);
            packet->p[3].xy.xy = screen[3];
            depth = AverageZ4(z[0], z[1], z[2], z[3]);
            if (area >= 0)
            {
                bucket = frame_state.ot_entries - 1;
                if ((sint32)(depth + 8u) < bucket)
                    bucket = depth + 8u;
                if ((uint32)bucket < frame_state.ot_entries)
                    AddPrim(frame_state.current->ot + bucket, packet);
                packet->rgbc.rgbc = 0x2C000000;
            }
            else
            {
                bucket = depth - 8u;
                if (bucket < 0)
                    bucket = 0;
                if ((uint32)bucket < frame_state.ot_entries)
                    AddPrim(frame_state.current->ot + bucket, packet);
                packet->rgbc.rgbc = gte_normal_color_col_depth(&wheel_normals[side], 0x2C808080);
            }
        }
        for (i = 0; i < 4; ++i)
        {
            vertices[i].vx = (sint16)(0 - (uint32)(uint16)vertices[i].vx);
        }
        packet = &wheel_packets[frame_state.buffer_index][object_index][side][1];
        wheel_apply_tile(packet, texture);
        gte_project3_full_depth(vertices, screen, z, &flags);
        packet->p[0].xy.xy = screen[0];
        packet->p[1].xy.xy = screen[1];
        packet->p[2].xy.xy = screen[2];
        if (!(flags & 0x1C66000u))
        {
            area = NormalClip(screen[0], screen[1], screen[2]);
            z[3] = gte_project_full_depth(&vertices[3], &screen[3], NULL);
            packet->p[3].xy.xy = screen[3];
            depth = AverageZ4(z[0], z[1], z[2], z[3]);
            if (area > 0)
            {
                bucket = frame_state.ot_entries - 1;
                if ((sint32)(depth + 8u) < bucket)
                    bucket = depth + 8u;
                if ((uint32)bucket < frame_state.ot_entries)
                    AddPrim(frame_state.current->ot + bucket, packet);
            }
        }
    }
}

void vehicle_draw_wheels(uint32 player)
{
    draw_wheels(player, 0);
}

void hd_wheels(uint32 player)
{
    draw_wheels(player, 1);
}
