#include "game.h"

static uint32 path_shift(uint32 value, uint32 shift)
{
    if ((sint32)value < 0)
        value += (1u << shift) - 1u;
    return (uint32)((sint32)value >> shift);
}

void ai_lane_position(sint32 segment, uint32 lane, VECTOR *output, sint32 offset)
{
    FUNCTION_MARKER(0x800B5F90, "GAME.BIN");
    const TRACK_SECTION *descriptor = track_section(segment);
    uint32 first_index = descriptor->first_vertex, shape = descriptor->type, count = descriptor->lanes & 15;
    uint32 translation_x = descriptor->origin[0], adjust = track_edge_rules[shape].outer_first_bias;
    const TRACK_VERTEX *first = track_vertex(first_index), *second = track_vertex(first_index + count + adjust);
    uint32 x0 = translation_x + first->coord[0], x1 = translation_x + second->coord[0];
    uint32 dx = x1 - x0, translation_z = descriptor->origin[2];
    uint32 z0 = translation_z + first->coord[2], z1 = translation_z + second->coord[2], dz = z1 - z0;
    VECTOR delta;
    SVECTOR normalized;
    output->vx = (x0 << 8) + lane * dx;
    output->vz = (z0 << 8) + lane * dz;
    delta.vx = (sint16)dx;
    delta.vy = 0;
    delta.vz = (sint16)dz;
    delta.pad = 0;
    vector_normalize_short(&delta, &normalized);
    output->vx = (uint32)output->vx + (path_shift(normalized.vx * (uint32)offset, 12) << 8);
    output->vz = (uint32)output->vz + (path_shift(normalized.vz * (uint32)offset, 12) << 8);
}

void ai_apply_throttle(uint32 car, sint32 mode)
{
    FUNCTION_MARKER(0x800B60F8, "GAME.BIN");
    AI_DRIVER *ai = &ai_drivers[car];
    sint32 index = vehicle_track[car].next_section;
    uint32 factor = ai_route_point(ai->route, index)->speed, scale = (sint32)ai->speed_scale;
    uint32 throttle = (sint32)ai->throttle, amount = path_shift(factor * scale, 8);
    if (ai->forward_speed < (sint32)amount)
        vehicle_drive[car].throttle = (sint16)(throttle + mode);
    else
        vehicle_drive[car].throttle = 0;
    vehicle_drive[car].braking = 0;
    vehicle_drive[car].brake_latch = 0;
}
