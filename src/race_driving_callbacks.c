#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game.h"

void vehicle_refresh_wheel_contacts(uint32 player)
{
    FUNCTION_MARKER(0x8009A8E8, "GAME.BIN");
    uint32 axis, kind, index, sum = 0, contacts = 0;
    uint32 rotation[5];
    uint32 angles[3], position[3];
    for (axis = 0; axis < 3; ++axis)
    {
        angles[axis] = vehicle_angles[player].component[axis];
    }
    for (axis = 0; axis < 3; ++axis)
    {
        position[axis] = vehicle_position[player].component[axis];
    }
    for (axis = 0; axis < 3; ++axis)
    {
        vehicle_orientation[player].euler.component[axis] = (sint16)((sint32)angles[axis] >> 8);
    }
    for (axis = 0; axis < 3; ++axis)
    {
        vehicle_orientation[player].transform.t[axis] = (sint32)position[axis] >> 8;
    }
    rotation_matrix_from_angles((sint16 *)vehicle_orientation[player].transform.m, vehicle_orientation[player].euler.component);
    vehicle_quaternion_from_angles(vehicle_orientation[player].euler.component, vehicle_orientation[player].quaternion.component);
    track_find(&vehicle_track[player], vehicle_position[player].component);
    track_normal(&vehicle_track[player], vehicle_position[player].component, vehicle_ground[player].normal.component);
    vehicle_sample_wheels(player);
    kind = vehicle_ground[player].airborne_mask;
    switch (kind)
    {
        case 0u:
        case 1u:
        case 2u:
        case 4u:
        case 6u:
        case 8u:
        case 9u:
            vehicle_align_pitch_roll(vehicle_orientation[player].euler.component, &vehicle_ground[player]);
            vehicle_angles[player].x = (uint32)vehicle_orientation[player].euler.x << 8;
            vehicle_angles[player].z = (uint32)vehicle_orientation[player].euler.z << 8;
            break;
        case 3u:
        case 12u:
            vehicle_align_roll(vehicle_orientation[player].euler.component, &vehicle_ground[player]);
            vehicle_angles[player].z = (uint32)vehicle_orientation[player].euler.z << 8;
            break;
        case 5u:
        case 10u:
            vehicle_align_pitch(vehicle_orientation[player].euler.component, &vehicle_ground[player]);
            vehicle_angles[player].x = (uint32)vehicle_orientation[player].euler.x << 8;
            break;
        default:
            break;
    }
    rotation_matrix_from_angles((sint16 *)vehicle_orientation[player].transform.m, vehicle_orientation[player].euler.component);
    vehicle_quaternion_from_angles(vehicle_orientation[player].euler.component, vehicle_orientation[player].quaternion.component);
    memcpy(rotation, &vehicle_orientation[player].transform, sizeof(rotation));
    for (index = 0; index < 5; ++index)
    {
        xport_gte_write_control(index, rotation[index]);
    }
    for (index = 0; index < 4; ++index)
    {
        if ((vehicle_ground[player].airborne_mask >> index & 1u) == 0u)
        {
            uint32 suspension = vehicle_ground[player].travel[index];
            SVECTOR *vector = &vehicle_ground[player].wheel_mount[index];
            sint16 *output = vehicle_ground[player].rotated_mount[index].component;
            uint32 height = ((uint16)wheel_geometry.mount[index].vy);
            sint32 result[3];
            if ((sint32)suspension < 0)
                suspension += 255;
            height -= (uint32)((sint32)suspension >> 8);
            height -= wheel_contact_offset;
            vector->vy = (sint16)height;
            gte_rotate_packed(rotation, ((uint16)vector->vx) | (uint32)(uint16)vector->vy << 16, ((uint16)vector->vz) | (uint32)(uint16)vector->pad << 16, result);
            output[0] = (sint16)result[0];
            output[1] = (sint16)result[1];
            output[2] = (sint16)result[2];
            vector->vy = (sint16)((uint16)vector->vy + (uint32)wheel_contact_offset);
            ++contacts;
            sum += vehicle_ground[player].wheel_point[index].y - ((uint32)output[1] << 8);
        }
    }
    if (contacts)
        vehicle_position[player].y = ((uint32)((sint32)sum / (sint32)contacts));
}

void vehicle_refresh_body_contacts(uint32 player)
{
    FUNCTION_MARKER(0x80096D84, "GAME.BIN");
    uint32 value, position[3], axis;
    track_find(&vehicle_track[player], vehicle_position[player].component);
    value = track_surface(&vehicle_track[player], vehicle_position[player].component, vehicle_ground[player].normal.component, 0);
    for (axis = 0; axis < 3; ++axis)
    {
        position[axis] = vehicle_position[player].component[axis];
    }
    vehicle_ground[player].surface_height = value;
    for (axis = 0; axis < 3; ++axis)
    {
        vehicle_orientation[player].transform.t[axis] = (sint32)position[axis] >> 8;
    }
    vehicle_sample_ground(player);
}
