#include "draft_signatures.h"

static void alignment_transform(const SVECTOR *vertex, sint32 output[3])
{
    uint32 axis;
    xport_gte_write_data(0u, (uint32)(uint16)vertex->vx | ((uint32)(uint16)vertex->vy << 16));
    xport_gte_write_data(1u, (uint32)(uint16)vertex->vz | ((uint32)(uint16)vertex->pad << 16));
    xport_gte_execute(0x480012u);
    for (axis = 0u; axis < 3u; ++axis)
    {
        output[axis] = (sint32)xport_gte_read_data(25u + axis);
    }
}

static uint32 alignment_ground(TRACK_LOCATION *state, uint32 index, sint32 position[3])
{
    uint32 axis;
    for (axis = 0u; axis < 3u; ++axis)
    {
        position[axis] = (sint32)((uint32)position[axis] << 8);
    }
    track_find(state, position);
    track_height(state, position, &track_samples.height[index]);
    return (sint32)((uint32)position[1] - (uint32)track_samples.height[index]) < 0 ? 1u << index : 0u;
}

uint32 vehicle_sample_ground(uint32 object)
{
    VEHICLE_GROUND *ground = &vehicle_ground[(object - 0x80066D14u) / 952u];
    uint32 index, axis, result = 0u;
    TRACK_LOCATION *states = vehicle_contacts[((object - 0x80066D14u) / 952u)];
    uint16 section = (uint16)vehicle_track[(((object) - 0x80066D14u) / 952u)].section;
    uint8 lane = vehicle_track[(((object) - 0x80066D14u) / 952u)].lane;
    SetRotMatrix(&vehicle_orientation[(object - 0x80066D14u) / 952u].transform);
    SetTransMatrix(&vehicle_orientation[(object - 0x80066D14u) / 952u].transform);
    for (index = 0u; index < 4u; ++index)
    {
        TRACK_LOCATION *state = states + index;
        sint32 *position = ground->body_point[index];
        SVECTOR *wheel = &ground->wheel_mount[index];
        sint32 *wheel_output = ground->wheel_center[index];
        uint32 suspension = (uint32)ground->travel[index];
        state->section = (sint16)section;
        state->lane = lane;
        alignment_transform(vehicle_collision_points + index, position);
        if ((sint32)suspension < 0)
            suspension += 255u;
        wheel->vy = (sint16)((uint16)wheel_geometry.mount[index].vy - (uint32)((sint32)suspension >> 8));
        alignment_transform(wheel, wheel_output);
        for (axis = 0u; axis < 3u; ++axis)
        {
            ground->wheel_point[index][axis] = (sint32)((uint32)wheel_output[axis] << 8);
        }
        result |= alignment_ground(state, index, position);
    }
    for (index = 4u; index < 8u; ++index)
    {
        TRACK_LOCATION *state = states + index;
        sint32 *position = ground->body_point[index];
        state->section = (sint16)section;
        state->lane = lane;
        alignment_transform(vehicle_collision_points + index, position);
        result |= alignment_ground(state, index, position);
    }
    return result;
}
