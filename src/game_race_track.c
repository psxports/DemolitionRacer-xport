#include "draft_signatures.h"
#include <stdlib.h>

const TRACK_SURFACE track_surfaces[32] = {
    {256, 0, 2, {0, 0, 0}},
    {256, 0, 1, {26, 26, 26}},
    {256, 0, 2, {0, 0, 0}},
    {256, 0, 2, {0, 0, 0}},
    {256, 0, 0, {80, 50, 0}},
    {128, 0, 0, {128, 128, 128}},
    {256, 32, 2, {0, 0, 0}},
    {256, 0, 1, {26, 26, 26}},
    {256, 0, 0, {80, 50, 0}},
    {256, 0, 0, {128, 95, 0}},
    {256, 0, 1, {26, 26, 26}},
    {256, 0, 0, {0, 128, 0}},
    {256, 0, 2, {0, 0, 0}},
    {256, 0, 2, {0, 0, 0}},
    {256, 0, 2, {0, 0, 0}},
    {256, 0, 2, {0, 0, 0}},
    {160, 32, 0, {0, 128, 0}},
    {256, 96, 0, {80, 50, 0}},
    {256, 0, 1, {26, 26, 26}},
    {256, 32, 2, {0, 0, 0}},
    {256, 0, 1, {26, 26, 26}},
    {64, 16, 0, {128, 128, 128}},
    {256, 0, 1, {26, 26, 26}},
    {256, 0, 1, {26, 26, 26}},
    {256, 0, 2, {0, 0, 0}},
    {96, 96, 2, {0, 0, 0}},
    {256, 64, 0, {128, 95, 0}},
    {256, 32, 0, {0, 0, 0}},
    {256, 32, 0, {0, 6, 255}},
    {256, 32, 0, {0, 0, 0}},
    {256, 32, 0, {0, 0, 0}},
    {256, 32, 0, {0, 0, 0}},
};

TRACK_SAMPLES track_samples;
TRACK_LOCATION vehicle_track[16];
TRACK_LOCATION vehicle_contacts[16][8];
TRACK_GRID_WORKSPACE track_grid_workspace;

const TRACK_SECTION *track_section(uint32 index)
{
    XASSERT(index < track_world.section_count);
    if (index >= track_world.section_count)
        abort();
    return track_world.sections + index;
}

static uint32 track_div(uint32 numerator, uint32 denominator)
{
    if (!denominator)
        xport_mips_break(7u);
    if (numerator == 0x80000000u && denominator == 0xFFFFFFFFu)
        xport_mips_break(6u);
    return (uint32)((sint32)numerator / (sint32)denominator);
}

static uint32 track_rem(uint32 numerator, uint32 denominator)
{
    (void)track_div(numerator, denominator);
    return (uint32)((sint32)numerator % (sint32)denominator);
}

static uint32 track_integer(uint32 value)
{
    if ((sint32)value < 0)
        value += 255u;
    return (uint32)((sint32)value >> 8);
}

const TRACK_VERTEX *track_vertex(uint32 index)
{
    XASSERT(index < track_world.vertex_count);
    if (index >= track_world.vertex_count)
        abort();
    return track_world.vertices + index;
}

static void track_edges(uint32 first, uint32 second, uint32 third, VECTOR *left, VECTOR *right)
{
    const TRACK_VERTEX *a = track_vertex(first), *b = track_vertex(second), *c = track_vertex(third);
    left->vx = (sint32)((uint32)(sint32)a->coord[0] - (uint32)(sint32)b->coord[0]);
    left->vy = (sint32)((uint32)(sint32)a->coord[1] - (uint32)(sint32)b->coord[1]);
    left->vz = (sint32)((uint32)(sint32)a->coord[2] - (uint32)(sint32)b->coord[2]);
    right->vx = (sint32)((uint32)(sint32)a->coord[0] - (uint32)(sint32)c->coord[0]);
    right->vy = (sint32)((uint32)(sint32)a->coord[1] - (uint32)(sint32)c->coord[1]);
    right->vz = (sint32)((uint32)(sint32)a->coord[2] - (uint32)(sint32)c->coord[2]);
}

uint32 sub_8002DA40(sint16 first, sint16 second, sint16 third, const sint32 *point)
{
    VECTOR left, right, cross;
    const TRACK_VERTEX *vertex;
    uint32 numerator;
    track_edges((uint32)(sint32)first, (uint32)(sint32)second, (uint32)(sint32)third, &left, &right);
    OuterProduct0(&left, &right, &cross);
    cross.vx >>= 4;
    cross.vy >>= 4;
    cross.vz >>= 4;
    vertex = track_vertex((uint32)(sint32)first);
    if (!cross.vx && !cross.vz)
        return (uint32)(sint32)vertex->coord[1] << 8;
    if (!cross.vy)
        cross.vy = 1;
    numerator = ((uint32)(sint32)vertex->coord[0] - (uint32)point[0]) * (uint32)cross.vx;
    numerator += ((uint32)(sint32)vertex->coord[2] - (uint32)point[2]) * (uint32)cross.vz;
    return (track_div(numerator, (uint32)cross.vy) + (uint32)(sint32)vertex->coord[1]) << 8;
}

static int track_positive_side(uint32 first, uint32 second, const sint32 *point)
{
    const TRACK_VERTEX *a = track_vertex(first), *b = track_vertex(second + 1u);
    uint32 value = ((uint32)point[2] - (uint32)(sint32)a->coord[2]) * ((uint32)(sint32)b->coord[0] - (uint32)(sint32)a->coord[0]);
    value -= ((uint32)point[0] - (uint32)(sint32)a->coord[0]) * ((uint32)(sint32)b->coord[2] - (uint32)(sint32)a->coord[2]);
    return (sint32)value > 0;
}

/* The four original jump tables select triangle corners by section type */
static int track_triangle(const TRACK_LOCATION *state, const sint32 *position, int height_only, const TRACK_SECTION **section, uint32 *first, uint32 *second, uint32 *third, sint32 *point)
{
    uint32 type, segment, count, left, right, i;
    *section = track_section((uint32)(sint32)state->section);
    type = (*section)->type;
    segment = state->lane;
    count = (*section)->lanes & 15u;
    left = (*section)->first_vertex;
    right = (*section)->second_vertex;
    for (i = 0u; i < 3u; ++i)
    {
        point[i] = (sint32)((uint32)(position[i] >> 8) - (*section)->origin[i]);
    }
    left += (uint32)(sint32)(sint8)track_edge_rules[type].first_vertex_bias;
    right += (uint32)(sint32)(sint8)track_edge_rules[type].second_vertex_bias;
    left += segment;
    right += segment;
    if (!segment)
    {
        if (height_only && (type - 1u) >= 11u)
            return 0;
        switch (type)
        {
            case 3u:
            case 4u:
                *first = left + 1u;
                *second = right;
                *third = right + 1u;
                return 1;
            case 1u:
            case 2u:
            case 5u:
            case 8u:
            case 9u:
            case 10u:
            case 11u:
                break;
            case 6u:
            case 7u:
            default:
                *first = left;
                *second = right + 1u;
                *third = left + 1u;
                return 1;
        }
    }
    else if (segment == count - 1u)
    {
        if (height_only && (type - 1u) >= 11u)
            return 0;
        switch (type)
        {
            case 2u:
            case 4u:
                *first = left;
                *second = right;
                *third = right + 1u;
                return 1;
            case 1u:
            case 3u:
            case 6u:
            case 8u:
            case 9u:
            case 10u:
            case 11u:
                break;
            case 5u:
            case 7u:
            default:
                *first = left;
                *second = right;
                *third = left + 1u;
                return 1;
        }
    }
    *first = left;
    if (track_positive_side(left, right, point))
    {
        *second = right + 1u;
        *third = left + 1u;
    }
    else
    {
        *second = right;
        *third = right + 1u;
    }
    return 1;
}

static sint32 arena_height_sample(uint32 index)
{
    /* extend only the flat perimeter beyond the stored height samples */
    if (index >= track_world.grid_samples)
        index = (sint32)index < 0 ? 0u : track_world.grid_samples - 1u;
    return track_world.grid_heights[index];
}

void track_grid_edges(const sint32 *position, GRID_SAMPLE *sample, VECTOR *left, VECTOR *right)
{
    uint32 width = track_world.grid_width, spacing = track_world.grid_spacing;
    uint32 half = (uint32)((sint32)(width + (width >> 31)) >> 1);
    uint32 bias = half * spacing, qx, qz, rx, rz, first;
    uint32 h00, h01, h10, h11;
    if (!track_world.grid_samples)
        abort();
    qx = track_div(track_integer((uint32)position[0]) + bias, spacing);
    sample->cell_x = (sint32)qx;
    if (sample == &track_grid_workspace.height)
    {
        qx = track_div(track_integer((uint32)position[0]) + bias, spacing);
        sample->cell_x = (sint32)qx;
    }
    qz = track_div(track_integer((uint32)position[2]) + bias, spacing);
    sample->cell_z = (sint32)qz;
    rx = track_rem(track_integer((uint32)position[0]) + bias, spacing);
    sample->x = (sint32)rx;
    rz = track_rem(track_integer((uint32)position[2]) + bias, spacing);
    first = qx * width + qz;
    h00 = (uint32)arena_height_sample(first);
    h01 = (uint32)arena_height_sample(first + 1u);
    h10 = (uint32)arena_height_sample(first + width);
    h11 = (uint32)arena_height_sample(first + width + 1u);
    sample->height[0][0] = (sint32)h00;
    sample->height[0][1] = (sint32)h01;
    sample->height[1][0] = (sint32)h10;
    sample->height[1][1] = (sint32)h11;
    sample->z = (sint32)rz;
    left->vx = (sint32)spacing;
    right->vz = (sint32)spacing;
    if ((sint32)rz < (sint32)rx)
    {
        left->vy = (sint32)(h10 - h00);
        left->vz = 0;
        right->vx = (sint32)spacing;
        right->vy = (sint32)(h11 - h00);
    }
    else
    {
        left->vy = (sint32)(h11 - h00);
        left->vz = (sint32)spacing;
        right->vx = 0;
        right->vy = (sint32)(h01 - h00);
    }
}

uint32 track_surface_type(const TRACK_LOCATION *state)
{
    FUNCTION_MARKER(0x8001685Cu, "SLUS_009.69");
    const TRACK_SECTION *record;
    uint32 offset, value;
    if (race_config.track_kind == 1u)
        return 1u;
    record = track_section((uint32)(sint32)state->section);
    offset = (uint32)record->surface_row * 8u + state->lane;
    XASSERT(offset < track_world.surface_bytes);
    if (offset >= track_world.surface_bytes)
        return 1u;
    value = track_world.surfaces[offset];
    return value < 32u ? value : 1u;
}

/* original 800AE420 section mapping */
uint32 track_map_section(uint32 track)
{
    FUNCTION_MARKER(0x800AE420u, "GAME.BIN");
    uint32 index;
    if ((sint32)track_world.lap_period >= (sint32)track)
        return track;
    for (index = 0u; index < track_world.branch_count; ++index)
    {
        const TRACK_BRANCH *branch = track_world.branches + index;
        if ((sint32)track >= branch->first_section && (sint32)track <= branch->last_section)
            return track - branch->first_section + branch->mapped_section;
    }
    return track;
}

/* original 800B4B58 section mapping */
uint32 track_unmap_section(uint32 track)
{
    FUNCTION_MARKER(0x800B4B58u, "GAME.BIN");
    uint32 index;
    for (index = 0u; index < track_world.branch_count; ++index)
    {
        const TRACK_BRANCH *branch = track_world.branches + index;
        uint32 last = (uint32)branch->mapped_section + branch->last_section - branch->first_section - 1u;
        if ((sint32)track >= branch->mapped_section && (sint32)track <= (sint32)last)
            return track - branch->mapped_section + branch->first_section;
    }
    return 0xFFFFFFFFu;
}

/* original 800168C8 track-range remapping */
uint32 track_map_location(TRACK_LOCATION *location)
{
    FUNCTION_MARKER(0x800168C8u, "SLUS_009.69");
    uint32 track = (uint32)(sint32)location->section, index;
    if (track_world.lap_period >= track)
    {
        location->next_section = (sint16)(uint16)track;
        return 0u;
    }
    for (index = 0u; index < track_world.branch_count; ++index)
    {
        const TRACK_BRANCH *branch = track_world.branches + index;
        if ((sint32)track >= branch->first_section && (sint32)track <= branch->last_section)
        {
            uint32 result = (uint32)branch->mapped_section + track - branch->first_section;
            location->next_section = (sint16)(uint16)result;
            return result;
        }
    }
    return 0u;
}

/* original 8001697C vehicle section mapping */
uint32 track_map_vehicles(void)
{
    FUNCTION_MARKER(0x8001697Cu, "SLUS_009.69");
    uint32 result = race_config.track_kind;
    sint32 index = 0;
    if (result)
        return result;
    result = race_config.vehicle_count;
    if ((sint32)result <= 0)
        return result;
    do
    {
        track_map_location(vehicle_track + index);
        ++index;
        result = (uint32)(index < (sint32)race_config.vehicle_count);
    } while (result);
    return result;
}

/* original 8002F374 coordinate interpolation */
uint32 track_place(TRACK_LOCATION *location, sint32 *destination)
{
    FUNCTION_MARKER(0x8002F374u, "SLUS_009.69");
    const TRACK_SECTION *record = track_section((uint32)(sint32)location->section);
    uint32 type = record->type, lanes = record->lanes & 15u;
    uint32 first = record->first_vertex + (uint32)(sint32)(sint8)track_edge_rules[type].first_vertex_bias;
    uint32 second = record->second_vertex + (uint32)(sint32)(sint8)track_edge_rules[type].second_vertex_bias;
    uint32 lane = location->lane, result = 0u, axis;
    if (lane >= lanes)
    {
        lane = lanes - 1u;
        location->lane = (uint8)lane;
    }
    const TRACK_VERTEX *a = track_vertex(first + lane);
    const TRACK_VERTEX *b = track_vertex(first + lane + 1u);
    const TRACK_VERTEX *c = track_vertex(second + lane);
    const TRACK_VERTEX *d = track_vertex(second + lane + 1u);
    for (axis = 0u; axis < 3u; ++axis)
    {
        uint32 sum = (uint32)(sint32)a->coord[axis] + (uint32)(sint32)b->coord[axis];
        sum += (uint32)(sint32)c->coord[axis] + (uint32)(sint32)d->coord[axis];
        result = sum << 6;
        destination[axis] = (sint32)((record->origin[axis] << 8) + result);
    }
    return result;
}

uint32 track_height(const TRACK_LOCATION *state, const sint32 *position, sint32 *height_output)
{
    FUNCTION_MARKER(0x8002DC38u, "SLUS_009.69");
    const TRACK_SECTION *section;
    uint32 first, second, third, result, numerator;
    sint32 point[3];
    if (!race_config.track_kind)
    {
        if (!track_triangle(state, position, 1, &section, &first, &second, &third, point))
            return ((uint32)section->type - 1u) << 2;
        result = sub_8002DA40((sint16)first, (sint16)second, (sint16)third, point);
        result += section->origin[1] << 8;
    }
    else
    {
        VECTOR left, right, cross;
        track_grid_edges(position, &track_grid_workspace.height, &left, &right);
        OuterProduct0(&left, &right, &cross);
        cross.vx >>= 7;
        cross.vy >>= 7;
        cross.vz >>= 7;
        if (!cross.vy)
            cross.vy = 1;
        numerator = (uint32)track_grid_workspace.height.x * (uint32)cross.vx + (uint32)track_grid_workspace.height.z * (uint32)cross.vz;
        result = (track_div(0u - numerator, (uint32)cross.vy) + (uint32)track_grid_workspace.height.height[0][0]) << 8;
    }
    *height_output = (sint32)result;
    return result;
}

uint32 track_surface(const TRACK_LOCATION *state, const sint32 *position, sint16 *normal_output, uint32 mode)
{
    FUNCTION_MARKER(0x8002E408u, "SLUS_009.69");
    VECTOR left, right, cross;
    SVECTOR normal;
    const TRACK_SECTION *section;
    const TRACK_VERTEX *vertex;
    uint32 first, second, third, numerator;
    sint32 point[3];
    if (!race_config.track_kind)
    {
        track_triangle(state, position, 0, &section, &first, &second, &third, point);
        track_edges(first, second, third, &left, &right);
        OuterProduct0(&left, &right, &cross);
        cross.vx >>= 12;
        cross.vz >>= 12;
        if (!cross.vx && !cross.vz)
        {
            normal_output[2] = 0;
            normal_output[0] = 0;
            normal_output[1] = -4096;
            return ((uint32)(sint32)track_vertex(first)->coord[1] + section->origin[1]) << 8;
        }
        cross.vy >>= 12;
        vector_normalize_short(&cross, &normal);
        normal_output[0] = normal.vx;
        normal_output[1] = normal.vy;
        normal_output[2] = normal.vz;
        vertex = track_vertex(first);
        if (mode)
        {
            numerator = ((uint32)(sint32)vertex->coord[0] + section->origin[0]) * (uint32)(sint32)normal_output[0];
            numerator += ((uint32)(sint32)vertex->coord[1] + section->origin[1]) * (uint32)(sint32)normal_output[1];
            numerator += ((uint32)(sint32)vertex->coord[2] + section->origin[2]) * (uint32)(sint32)normal_output[2];
            return (uint32)((sint32)(0u - numerator) >> 4);
        }
        if (!normal_output[1])
            normal_output[1] = 1;
        numerator = ((uint32)(sint32)vertex->coord[0] - (uint32)point[0]) * (uint32)(sint32)normal_output[0];
        numerator += ((uint32)(sint32)vertex->coord[2] - (uint32)point[2]) * (uint32)(sint32)normal_output[2];
        return (track_div(numerator, (uint32)(sint32)normal_output[1]) + (uint32)(sint32)vertex->coord[1] + section->origin[1]) << 8;
    }
    track_grid_edges(position, &track_grid_workspace.surface, &left, &right);
    OuterProduct0(&left, &right, &cross);
    cross.vx >>= 7;
    cross.vy >>= 7;
    cross.vz >>= 7;
    vector_normalize_short(&cross, &normal);
    normal_output[0] = normal.vx;
    normal_output[1] = normal.vy;
    normal_output[2] = normal.vz;
    if (mode)
    {
        uint32 width = track_world.grid_width, spacing = track_world.grid_spacing;
        uint32 half = (uint32)((sint32)(width + (width >> 31)) >> 1);
        uint32 x = ((uint32)track_grid_workspace.surface.cell_x - half) * spacing;
        uint32 z = ((uint32)track_grid_workspace.surface.cell_z - half) * spacing;
        numerator = x * (uint32)(sint32)normal_output[0] + z * (uint32)(sint32)normal_output[2];
        track_grid_workspace.surface.x = (sint32)x;
        track_grid_workspace.surface.z = (sint32)z;
        numerator += (uint32)track_grid_workspace.surface.height[0][0] * (uint32)(sint32)normal_output[1];
        return (uint32)((sint32)(0u - numerator) >> 4);
    }
    if (!cross.vy)
        cross.vy = 1;
    numerator = (uint32)track_grid_workspace.surface.x * (uint32)cross.vx + (uint32)track_grid_workspace.surface.z * (uint32)cross.vz;
    return (track_div(0u - numerator, (uint32)cross.vy) + (uint32)track_grid_workspace.surface.height[0][0]) << 8;
}

uint32 track_section_fraction(const TRACK_LOCATION *state, const sint32 *position)
{
    const TRACK_SECTION *section = track_section((uint32)(sint32)state->section);
    uint32 type = section->type, count = section->lanes & 15u;
    const TRACK_VERTEX *vertex_a, *vertex_b;
    uint32 lane = state->lane, first, second;
    uint32 ax, az, dx, dz, divisor, numerator, x, z;
    first = section->first_vertex + (uint32)(sint32)(sint8)track_edge_rules[type].first_vertex_bias;
    second = section->second_vertex + (uint32)(sint32)(sint8)track_edge_rules[type].second_vertex_bias;
    if ((sint32)lane >= (sint32)count)
        lane = count - 1u;
    vertex_a = track_vertex(first + lane);
    vertex_b = track_vertex(second + lane);
    ax = (uint32)(sint32)vertex_a->coord[0];
    dx = (uint32)(sint32)vertex_b->coord[0] - ax;
    az = (uint32)(sint32)vertex_a->coord[2];
    dz = (uint32)(sint32)vertex_b->coord[2] - az;
    x = (uint32)(position[0] >> 8) - section->origin[0];
    z = (uint32)(position[2] >> 8) - section->origin[2] - az;
    divisor = (uint32)((sint32)(dx * dx + dz * dz) >> 8);
    if (!divisor)
        return 128u;
    numerator = (x - ax) * dx + z * dz;
    return track_div(numerator, divisor);
}

void hud_set_lap(uint32 player, uint32 lap, uint32 lap_limit)
{
    FUNCTION_MARKER(0x800A7B6Cu, "GAME.BIN");
    uint32 shown_players;
    const TEXTURE_RECORD *texture;
    uint32 end, index, uoffset;
    POLY_FT4 *packet;
    if ((sint32)lap < 0)
        return;
    shown_players = race_config.last_local_player;
    if ((sint32)shown_players < (sint32)player)
        return;
    if (player >= 2u)
        abort();
    end = player + 2u;
    texture = hud_textures.bignum;
    index = player;
    if ((sint32)player < (sint32)(end - shown_players))
    {
        uoffset = lap * 12u;
        packet = hud_panel_packets.lap + player;
        do
        {
            setUV4(packet, texture->u + uoffset, texture->v,
                texture->u + uoffset + 12u, texture->v,
                texture->u + uoffset, texture->v + 16u,
                texture->u + uoffset + 12u, texture->v + 16u);
            shown_players = race_config.last_local_player;
            ++index;
            ++packet;
        } while ((sint32)index < (sint32)(end - shown_players));
    }
    hud_lap_flash.count[player] = lap == lap_limit ? 0xFFFFu : 7u;
    hud_lap_flash.ticks[player] = 8u;
}
