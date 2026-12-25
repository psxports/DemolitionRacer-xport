#include "draft_signatures.h"

extern void sub_80035458(const sint16 *first, const sint16 *second, sint16 *output);

static sint32 pair_vertical_absolute(sint16 value)
{
    return value < 0 ? -(sint32)value : (sint32)value;
}

static void pair_vertical_rotate(const sint16 quaternion[4], const sint16 *input, sint16 *output)
{
    sint16 conjugate[4];
    conjugate[0] = (sint16)(0u - (uint16)quaternion[0]);
    conjugate[1] = (sint16)(0u - (uint16)quaternion[1]);
    conjugate[2] = (sint16)(0u - (uint16)quaternion[2]);
    conjugate[3] = quaternion[3];
    output[0] = input[0];
    output[1] = input[1];
    output[2] = input[2];
    output[3] = 0;
    sub_80035458(conjugate, output, output);
    sub_80035458(output, quaternion, output);
}

uint32 game_80094DF0(uint32 upper_object, uint32 lower_object, const VECTOR *delta)
{
    uint32 model = r_u32(lower_object);
    sint32 width = (sint16)r_u16(model + 40u), length = (sint16)r_u16(model + 44u);
    sint16 input[4], rotated[4];
    width += width >> 1;
    length += length >> 1;
    if ((vehicle_damage[(upper_object - 0x80066D14u) / 952u].flags & 1u) != 0u || (vehicle_damage[(lower_object - 0x80066D14u) / 952u].flags & 1u) != 0u)
        return 0u;
    if ((sint32)(uint32)vehicle_velocity[((upper_object - 0x80066D14u) / 952u)][1] >= -32766)
        return 0u;
    input[0] = (sint16)delta->vx;
    input[1] = 0;
    input[2] = (sint16)delta->vz;
    input[3] = 0;
    pair_vertical_rotate(vehicle_orientation[(upper_object - 0x80066D14u) / 952u].quaternion, input, rotated);
    if (width < pair_vertical_absolute(rotated[0]) || length < pair_vertical_absolute(rotated[2]))
        return 0u;
    pair_vertical_rotate(vehicle_orientation[(lower_object - 0x80066D14u) / 952u].quaternion, input, rotated);
    if (width < pair_vertical_absolute(rotated[0]) || length < pair_vertical_absolute(rotated[2]))
        return 0u;
    (void)vehicle_destroy(vehicle_motion[(lower_object - 0x80066D14u) / 952u].owner, lower_object);
    (void)race_score_event(vehicle_motion[(upper_object - 0x80066D14u) / 952u].owner, 12u);
    return 1u;
}
