#include "draft_signatures.h"
extern uint32 game_800B5790(uint32 track);
extern uint32 sub_80043450(uint32 x, uint32 z);
extern sint32 draft_agent3_missing_800437EC(uint32 angle);
extern sint32 draft_agent3_missing_8004388C(uint32 angle);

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

static void contact_edge(uint32 object, const TRACK_SECTION *descriptor, const TRACK_VERTEX *first, const TRACK_VERTEX *second, sint32 extent)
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
    dx = contact_sub(contact_sub((sint32)(uint32)vehicle_position[((object - 0x80066D14u) / 952u)][0] >> 8, x), (sint32)descriptor->origin[0]);
    dz = contact_sub(contact_sub((sint32)(uint32)vehicle_position[((object - 0x80066D14u) / 952u)][2] >> 8, z), (sint32)descriptor->origin[2]);
    dot = contact_sub(contact_add(contact_mul(dx, normal.vx), contact_mul(dz, normal.vz)), extent);
    if (dot >= 0)
        return;
    angle = (sint32)sub_80043450((uint32)contact_sub(second->coord[2], z), (uint32)contact_sub(second->coord[0], x));
    c = draft_agent3_missing_800437EC((uint32)angle);
    s = draft_agent3_missing_8004388C((uint32)angle);
    depth = contact_add(contact_add(dot, 4095) >> 12, -4);
    dx = contact_round(contact_mul(contact_sub(0, depth), s), 4u);
    dz = contact_round(contact_mul(depth, c), 4u);
    vx = (sint32)(uint32)vehicle_velocity[((object - 0x80066D14u) / 952u)][0];
    vz = (sint32)(uint32)vehicle_velocity[((object - 0x80066D14u) / 952u)][2];
    vehicle_position[((object - 0x80066D14u) / 952u)][0] = (sint32)(uint32)((uint32)contact_add((sint32)(uint32)vehicle_position[((object - 0x80066D14u) / 952u)][0], dx));
    vehicle_position[((object - 0x80066D14u) / 952u)][2] = (sint32)(uint32)((uint32)contact_add((sint32)(uint32)vehicle_position[((object - 0x80066D14u) / 952u)][2], dz));
    tangent = contact_round(contact_add(contact_mul(vx, c), contact_mul(vz, s)), 12u);
    approach = contact_round(contact_sub(contact_mul(vz, c), contact_mul(vx, s)), 12u);
    if (approach < 0)
        return;
    reflected = contact_sub(0, approach) / 2;
    friction = tangent > 384 ? contact_add(tangent, -384) : tangent < -384 ? contact_add(tangent, 384) : 0;
    vehicle_velocity[((object - 0x80066D14u) / 952u)][0] = (sint32)(uint32)((uint32)contact_round(contact_sub(contact_mul(friction, c), contact_mul(reflected, s)), 12u));
    vehicle_velocity[((object - 0x80066D14u) / 952u)][2] = (sint32)(uint32)((uint32)contact_round(contact_add(contact_mul(reflected, c), contact_mul(friction, s)), 12u));
    vehicle_motion[(object - 0x80066D14u) / 952u].wall_hit = 0u;
}

static sint32 contact_extent(uint32 object, uint32 segment)
{
    uint32 angle = game_800B5790(segment) & 2047u;
    sint32 c, s, width, length;
    if (angle >= 1024u)
        angle = 2047u - angle;
    c = draft_agent3_missing_800437EC(angle);
    s = draft_agent3_missing_8004388C(angle);
    width = vehicle_collision_points[1].vx;
    length = vehicle_collision_points[1].vz;
    return contact_add(contact_mul(c, width), contact_mul(s, length));
}

void game_8009141C(uint32 car_index)
{
    uint32 object = 0x80066D14u + car_index * 952u, segment = (uint32)(sint32)(sint16)(uint16)vehicle_track[(((object) - 0x80066D14u) / 952u)].section;
    const TRACK_SECTION *descriptor = track_section(segment);
    uint32 count = descriptor->lanes & 15u, progress = vehicle_track[(((object) - 0x80066D14u) / 952u)].lane;
    const TRACK_SECTION *table;
    const TRACK_VERTEX *first, *second;
    uint32 kind;
    sint32 extent;
    if (progress < 2u)
    {
        extent = contact_extent(object, segment);
        table = track_section(segment);
        first = track_vertex(table->second_vertex);
        second = track_vertex(table->first_vertex);
        contact_edge(object, descriptor, first, second, extent);
    }
    if ((sint32)progress < (sint32)count - 2)
        return;
    descriptor = track_section(segment);
    kind = descriptor->type;
    extent = contact_extent(object, (uint32)(sint32)(sint16)(uint16)vehicle_track[(((object) - 0x80066D14u) / 952u)].section);
    table = track_section(segment);
    first = track_vertex((table->first_vertex + count + (uint32)(sint32)track_edge_rules[kind].outer_first_bias));
    second = track_vertex((table->second_vertex + count + (uint32)(sint32)track_edge_rules[kind].outer_second_bias));
    contact_edge(object, descriptor, first, second, extent);
}
