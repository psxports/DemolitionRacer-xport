#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "draft_signatures.h"
#define R32(a) (*(uint32 *)psx_addr((a), 4u))
#define R16(a) (*(uint16 *)psx_addr((a), 2u))
#define R8(a) (*(uint8 *)psx_addr((a), 1u))
extern void game_80097080(uint32 object);

void game_8009A8E8(uint32 object)
{
    uint32 axis, kind, index, sum = 0u, contacts = 0u;
    uint32 rotation[5];
    uint32 angles[3], position[3];
    for (axis = 0u; axis < 3u; ++axis)
    {
        angles[axis] = (uint32)vehicle_angles[(object - 0x80066D14u) / 952u][axis];
    }
    for (axis = 0u; axis < 3u; ++axis)
        position[axis] = (uint32)vehicle_position[((object - 0x80066D14u) / 952u)][axis];
    for (axis = 0u; axis < 3u; ++axis)
    {
        vehicle_orientation[(object - 0x80066D14u) / 952u].euler[axis] = (sint16)((uint16)((sint32)angles[axis] >> 8));
    }
    for (axis = 0u; axis < 3u; ++axis)
    {
        vehicle_orientation[(object - 0x80066D14u) / 952u].transform.t[axis] = (sint32)position[axis] >> 8;
    }
    sub_8003C960((sint16 *)vehicle_orientation[(object - 0x80066D14u) / 952u].transform.m, vehicle_orientation[(object - 0x80066D14u) / 952u].euler);
    vehicle_quaternion_from_angles(vehicle_orientation[(object - 0x80066D14u) / 952u].euler, vehicle_orientation[(object - 0x80066D14u) / 952u].quaternion);
    track_find(&vehicle_track[(((object) - 0x80066D14u) / 952u)], vehicle_position[((object - 0x80066D14u) / 952u)]);
    track_normal(&vehicle_track[(((object) - 0x80066D14u) / 952u)], vehicle_position[((object - 0x80066D14u) / 952u)], vehicle_ground[(object - 0x80066D14u) / 952u].normal);
    game_80097080(object);
    kind = vehicle_ground[(object - 0x80066D14u) / 952u].airborne_mask;
    switch (kind)
    {
        case 0u:
        case 1u:
        case 2u:
        case 4u:
        case 6u:
        case 8u:
        case 9u:
            vehicle_align_pitch_roll(vehicle_orientation[(object - 0x80066D14u) / 952u].euler, &vehicle_ground[(object - 0x80066D14u) / 952u]);
            vehicle_angles[(object - 0x80066D14u) / 952u][0] = (sint32)((uint32)(sint32)vehicle_orientation[(object - 0x80066D14u) / 952u].euler[0] << 8);
            vehicle_angles[(object - 0x80066D14u) / 952u][2] = (sint32)((uint32)(sint32)vehicle_orientation[(object - 0x80066D14u) / 952u].euler[2] << 8);
            break;
        case 3u:
        case 12u:
            vehicle_align_roll(vehicle_orientation[(object - 0x80066D14u) / 952u].euler, &vehicle_ground[(object - 0x80066D14u) / 952u]);
            vehicle_angles[(object - 0x80066D14u) / 952u][2] = (sint32)((uint32)(sint32)vehicle_orientation[(object - 0x80066D14u) / 952u].euler[2] << 8);
            break;
        case 5u:
        case 10u:
            vehicle_align_pitch(vehicle_orientation[(object - 0x80066D14u) / 952u].euler, &vehicle_ground[(object - 0x80066D14u) / 952u]);
            vehicle_angles[(object - 0x80066D14u) / 952u][0] = (sint32)((uint32)(sint32)vehicle_orientation[(object - 0x80066D14u) / 952u].euler[0] << 8);
            break;
        default:
            break;
    }
    sub_8003C960((sint16 *)vehicle_orientation[(object - 0x80066D14u) / 952u].transform.m, vehicle_orientation[(object - 0x80066D14u) / 952u].euler);
    vehicle_quaternion_from_angles(vehicle_orientation[(object - 0x80066D14u) / 952u].euler, vehicle_orientation[(object - 0x80066D14u) / 952u].quaternion);
    memcpy(rotation, &vehicle_orientation[(object - 0x80066D14u) / 952u].transform, sizeof(rotation));
    for (index = 0u; index < 5u; ++index)
    {
        xport_gte_write_control(index, rotation[index]);
    }
    for (index = 0u; index < 4u; ++index)
    {
        if (((vehicle_ground[(object - 0x80066D14u) / 952u].airborne_mask >> index) & 1u) == 0u)
        {
            uint32 suspension = (uint32)vehicle_ground[(object - 0x80066D14u) / 952u].travel[index];
            SVECTOR *vector = &vehicle_ground[(object - 0x80066D14u) / 952u].wheel_mount[index];
            sint16 *output = vehicle_ground[(object - 0x80066D14u) / 952u].rotated_mount[index];
            uint32 height = ((uint16)wheel_geometry.mount[index].vy);
            sint32 result[3];
            if ((sint32)suspension < 0)
                suspension += 255u;
            height -= (uint32)((sint32)suspension >> 8);
            height -= (uint32)wheel_contact_offset;
            vector->vy = (sint16)height;
            gte_rotate_packed(rotation, ((uint32)(uint16)vector->vx | ((uint32)(uint16)vector->vy << 16)), ((uint32)(uint16)vector->vz | ((uint32)(uint16)vector->pad << 16)), result);
            output[0] = (sint16)result[0];
            output[1] = (sint16)result[1];
            output[2] = (sint16)result[2];
            vector->vy = (sint16)((uint16)vector->vy + (uint32)wheel_contact_offset);
            ++contacts;
            sum += (uint32)vehicle_ground[(object - 0x80066D14u) / 952u].wheel_point[index][1] - ((uint32)(sint32)output[1] << 8);
        }
    }
    if (contacts)
        vehicle_position[((object - 0x80066D14u) / 952u)][1] = (sint32)(uint32)((uint32)((sint32)sum / (sint32)contacts));
}

extern uint32 vehicle_sample_ground(uint32 object);

void game_80096D84(uint32 object)
{
    uint32 value, position[3], axis;
    track_find(&vehicle_track[(((object) - 0x80066D14u) / 952u)], vehicle_position[((object - 0x80066D14u) / 952u)]);
    value = track_surface(&vehicle_track[(((object) - 0x80066D14u) / 952u)], vehicle_position[((object - 0x80066D14u) / 952u)], vehicle_ground[(object - 0x80066D14u) / 952u].normal, 0u);
    for (axis = 0u; axis < 3u; ++axis)
        position[axis] = (uint32)vehicle_position[((object - 0x80066D14u) / 952u)][axis];
    R32(object + 824u) = value;
    for (axis = 0u; axis < 3u; ++axis)
    {
        vehicle_orientation[(object - 0x80066D14u) / 952u].transform.t[axis] = (sint32)position[axis] >> 8;
    }
    vehicle_sample_ground(object);
}
