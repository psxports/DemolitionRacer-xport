#include "game.h"

static sint32 contact_add(sint32 a, sint32 b)
{
    return (sint32)((uint32)a + (uint32)b);
}

static sint32 contact_sub(sint32 a, sint32 b)
{
    return (sint32)((uint32)a - (uint32)b);
}

static sint32 contact_mul(sint32 a, sint32 b)
{
    return (sint32)((uint32)a * (uint32)b);
}

static sint32 contact_round(sint32 value, uint32 bits)
{
    return (value < 0 ? contact_add(value, (sint32)((1u << bits) - 1u)) : value) >> bits;
}

static void contact_edge(uint32 vehicle, const TRACK_SECTION *descriptor, const TRACK_VERTEX *first, const TRACK_VERTEX *second, sint32 extent)
{
    VECTOR input;
    SVECTOR normal;
    sint32 x, z, dx, dz, dot, angle, c, s, depth, vx, vz, tangent, approach, friction, reflected;
    input.vx = (sint16)((uint16)second->coord[2] - (uint16)first->coord[2]);
    input.vy = 0;
    input.vz = (sint16)((uint16)first->coord[0] - (uint16)second->coord[0]);
    vector_normalize_short(&input, &normal);
    x = first->coord[0];
    z = first->coord[2];
    dx = contact_sub(contact_sub(vehicle_position[vehicle].x >> 8, x), (sint32)descriptor->origin[0]);
    dz = contact_sub(contact_sub(vehicle_position[vehicle].z >> 8, z), (sint32)descriptor->origin[2]);
    dot = contact_sub(contact_add(contact_mul(dx, normal.vx), contact_mul(dz, normal.vz)), extent);
    if (dot >= 0)
        return;
    angle = race_atan2(contact_sub(second->coord[2], z), contact_sub(second->coord[0], x));
    c = rcos(angle);
    s = rsin(angle);
    depth = contact_add(contact_add(dot, 4095) >> 12, -4);
    dx = contact_round(contact_mul(contact_sub(0, depth), s), 4);
    dz = contact_round(contact_mul(depth, c), 4);
    vx = (uint32)vehicle_velocity[vehicle].x;
    vz = (uint32)vehicle_velocity[vehicle].z;
    vehicle_position[vehicle].x = ((uint32)contact_add(vehicle_position[vehicle].x, dx));
    vehicle_position[vehicle].z = ((uint32)contact_add(vehicle_position[vehicle].z, dz));
    tangent = contact_round(contact_add(contact_mul(vx, c), contact_mul(vz, s)), 12);
    approach = contact_round(contact_sub(contact_mul(vz, c), contact_mul(vx, s)), 12);
    if (approach < 0)
        return;
    reflected = contact_sub(0, approach) / 2;
    friction = tangent > 384 ? contact_add(tangent, -384) : tangent < -384 ? contact_add(tangent, 384) : 0;
    vehicle_velocity[vehicle].x = ((uint32)contact_round(contact_sub(contact_mul(friction, c), contact_mul(reflected, s)), 12));
    vehicle_velocity[vehicle].z = ((uint32)contact_round(contact_add(contact_mul(reflected, c), contact_mul(friction, s)), 12));
    vehicle_motion[vehicle].wall_hit = 0;
}

static sint32 contact_extent(uint32 object, uint32 segment)
{
    uint32 angle = track_heading(segment) & 2047;
    sint32 c, s, width, length;
    if (angle >= 1024)
        angle = 2047 - angle;
    c = rcos((sint32)angle);
    s = rsin((sint32)angle);
    width = vehicle_collision_points[1].vx;
    length = vehicle_collision_points[1].vz;
    return contact_add(contact_mul(c, width), contact_mul(s, length));
}

void ai_resolve_track_edges(uint32 vehicle)
{
    FUNCTION_MARKER(0x8009141C, "GAME.BIN");
    uint32 segment = (sint32)vehicle_track[vehicle].section;
    const TRACK_SECTION *descriptor = track_section(segment);
    uint32 count = descriptor->lanes & 15, progress = vehicle_track[vehicle].lane;
    const TRACK_SECTION *table;
    const TRACK_VERTEX *first, *second;
    uint32 kind;
    sint32 extent;
    if (progress < 2)
    {
        extent = contact_extent(vehicle, segment);
        table = track_section(segment);
        first = track_vertex(table->second_vertex);
        second = track_vertex(table->first_vertex);
        contact_edge(vehicle, descriptor, first, second, extent);
    }
    if ((sint32)progress < (sint32)count - 2)
        return;
    descriptor = track_section(segment);
    kind = descriptor->type;
    extent = contact_extent(vehicle, (uint32)vehicle_track[vehicle].section);
    table = track_section(segment);
    first = track_vertex(table->first_vertex + count + track_edge_rules[kind].outer_first_bias);
    second = track_vertex(table->second_vertex + count + track_edge_rules[kind].outer_second_bias);
    contact_edge(vehicle, descriptor, first, second, extent);
}
