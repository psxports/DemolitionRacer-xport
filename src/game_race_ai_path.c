#include "draft_signatures.h"
#define R32(a) (*(uint32 *)psx_addr((a), 4u))
#define R16(a) (*(uint16 *)psx_addr((a), 2u))
#define R8(a) (*(uint8 *)psx_addr((a), 1u))

static uint32 path_shift(uint32 value, uint32 shift)
{
    if ((sint32)value < 0)
        value += (1u << shift) - 1u;
    return (uint32)((sint32)value >> shift);
}

void game_800B5F90(sint32 segment, uint32 lane, VECTOR *output, sint32 offset)
{
    const TRACK_SECTION *descriptor = track_section((uint32)segment);
    uint32 first_index = descriptor->first_vertex, shape = descriptor->type, count = descriptor->lanes & 15u;
    uint32 translation_x = descriptor->origin[0], adjust = (uint32)(sint32)track_edge_rules[shape].outer_first_bias;
    const TRACK_VERTEX *first = track_vertex(first_index), *second = track_vertex((first_index + count + adjust));
    uint32 x0 = translation_x + (uint32)(sint32)first->coord[0], x1 = translation_x + (uint32)(sint32)second->coord[0];
    uint32 dx = x1 - x0, translation_z = descriptor->origin[2];
    uint32 z0 = translation_z + (uint32)(sint32)first->coord[2], z1 = translation_z + (uint32)(sint32)second->coord[2], dz = z1 - z0;
    VECTOR delta;
    SVECTOR normalized;
    output->vx = (sint32)((x0 << 8) + lane * dx);
    output->vz = (sint32)((z0 << 8) + lane * dz);
    delta.vx = (sint16)dx;
    delta.vy = 0;
    delta.vz = (sint16)dz;
    delta.pad = 0;
    vector_normalize_short(&delta, &normalized);
    output->vx = (sint32)((uint32)output->vx + (path_shift((uint32)(sint32)normalized.vx * (uint32)offset, 12u) << 8));
    output->vz = (sint32)((uint32)output->vz + (path_shift((uint32)(sint32)normalized.vz * (uint32)offset, 12u) << 8));
}

void ai_apply_throttle(uint32 car, sint32 mode)
{
    FUNCTION_MARKER(0x800B60F8u, "GAME.BIN");
    AI_DRIVER *ai = &ai_drivers[car];
    uint32 object = 0x80066D14u + car * 952u;
    sint32 index = (sint16)(uint16)vehicle_track[(((object) - 0x80066D14u) / 952u)].next_section;
    uint32 factor = ai_route_point(ai->route, (uint32)index)->speed, scale = (uint32)(sint32)(sint16)(uint16)ai->speed_scale;
    uint32 throttle = (uint32)(sint32)(sint16)(uint16)ai->throttle, amount = path_shift(factor * scale, 8u);
    if ((sint16)(uint16)ai->forward_speed < (sint32)amount)
        vehicle_drive[(object - 0x80066D14u) / 952u].throttle = (sint16)((throttle + (uint32)mode));
    else
        vehicle_drive[(object - 0x80066D14u) / 952u].throttle = 0u;
    vehicle_drive[(object - 0x80066D14u) / 952u].braking = 0u;
    vehicle_drive[(object - 0x80066D14u) / 952u].brake_latch = 0u;
}
