#include "game.h"

static void alignment_transform(const SVECTOR *vertex, sint32 output[3])
{
    uint32 axis;
    xport_gte_write_data(0, ((uint16)vertex->vx) | (uint32)(uint16)vertex->vy << 16);
    xport_gte_write_data(1, ((uint16)vertex->vz) | (uint32)(uint16)vertex->pad << 16);
    xport_gte_execute(0x480012);
    for (axis = 0; axis < 3; ++axis)
    {
        output[axis] = xport_gte_read_data(25 + axis);
    }
}

static uint32 alignment_ground(TRACK_LOCATION *state, uint32 index, sint32 position[3])
{
    uint32 axis;
    for (axis = 0; axis < 3; ++axis)
    {
        position[axis] = (uint32)position[axis] << 8;
    }
    track_find(state, position);
    track_height(state, position, &track_samples.height[index]);
    return (sint32)((uint32)position[1] - (uint32)track_samples.height[index]) < 0 ? 1u << index : 0u;
}

uint32 vehicle_sample_ground(uint32 player)
{
    VEHICLE_GROUND *ground = &vehicle_ground[player];
    uint32 index, axis, result = 0;
    TRACK_LOCATION *states = vehicle_contacts[player];
    uint16 section = vehicle_track[player].section;
    uint8 lane = vehicle_track[player].lane;
    SetRotMatrix(&vehicle_orientation[player].transform);
    SetTransMatrix(&vehicle_orientation[player].transform);
    for (index = 0; index < 4; ++index)
    {
        TRACK_LOCATION *state = states + index;
        sint32 *position = ground->body_point[index].component;
        SVECTOR *wheel = &ground->wheel_mount[index];
        sint32 *wheel_output = ground->wheel_center[index].component;
        uint32 suspension = ground->travel[index];
        state->section = (sint16)section;
        state->lane = lane;
        alignment_transform(vehicle_collision_points + index, position);
        if ((sint32)suspension < 0)
            suspension += 255;
        wheel->vy = (sint16)((uint16)wheel_geometry.mount[index].vy - (uint32)((sint32)suspension >> 8));
        alignment_transform(wheel, wheel_output);
        for (axis = 0; axis < 3; ++axis)
        {
            ground->wheel_point[index].component[axis] = (uint32)wheel_output[axis] << 8;
        }
        result |= alignment_ground(state, index, position);
    }
    for (index = 4; index < 8; ++index)
    {
        TRACK_LOCATION *state = states + index;
        sint32 *position = ground->body_point[index].component;
        state->section = (sint16)section;
        state->lane = lane;
        alignment_transform(vehicle_collision_points + index, position);
        result |= alignment_ground(state, index, position);
    }
    return result;
}
