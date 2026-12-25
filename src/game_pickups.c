#include "draft_signatures.h"
#include <limits.h>

extern void sub_80035458(const sint16 *first, const sint16 *second, sint16 *output);

static sint32 pickup_sub(sint32 first, sint32 second)
{
    return (sint32)((uint32)first - (uint32)second);
}

static sint32 pickup_mul(sint32 first, sint32 second)
{
    return (sint32)((uint32)first * (uint32)second);
}

static sint32 pickup_div(sint32 value, sint32 divisor)
{
    if (!divisor)
        xport_mips_break(7);
    if (value == INT_MIN && divisor == -1)
        xport_mips_break(6);
    return value / divisor;
}

static sint32 pickup_abs(sint32 value)
{
    return value < 0 ? pickup_sub(0, value) : value;
}

static void pickup_quaternion(uint32 owner, sint16 quaternion[4], sint16 inverse[4])
{
    uint32 index;
    for (index = 0; index < 4; ++index)
    {
        quaternion[index] = vehicle_orientation[owner].quaternion[index];
    }
    for (index = 0; index < 3; ++index)
    {
        inverse[index] = (sint16)(0 - (uint16)quaternion[index]);
    }
    inverse[3] = quaternion[3];
}

uint32 sub_80015968(const sint32 position[3])
{
    uint32 model = r_u32(0x80066D14), owner = 0, axis, zone;
    sint32 width = r_s16(model + 40) * 2, length = r_s16(model + 44) * 2;
    sint32 strength, distance, result = r_s16(model + 44);
    VECTOR delta;
    sint16 quaternion[4], inverse[4], vector[4];
    w_u32(0x800651F4, 0);
    if ((sint32)race_config.vehicle_count <= 0)
        return (uint32)result;
    do
    {
        delta.vx = pickup_sub(position[0], vehicle_position[owner][0]) >> 8;
        delta.vy = pickup_sub(position[1], vehicle_position[owner][1]) >> 8;
        delta.vz = pickup_sub(position[2], vehicle_position[owner][2]) >> 8;
        if ((sint32)dr_pair_squared_distance(&delta) <= 3999999)
        {
            vector[0] = (sint16)delta.vx;
            vector[1] = (sint16)delta.vy;
            vector[2] = (sint16)delta.vz;
            vector[3] = 0;
            pickup_quaternion(owner, quaternion, inverse);
            sub_80035458(inverse, vector, vector);
            sub_80035458(vector, quaternion, vector);
            distance = pickup_abs(vector[0]);
            strength = width < distance ? pickup_div((sint32)((uint32)width << 12), distance) : 4096;
            distance = pickup_abs(vector[2]);
            if (length < distance)
                strength = pickup_div(pickup_mul(strength, length), distance);
            distance = pickup_abs(vector[1]);
            if (width < distance)
                strength = pickup_div(pickup_mul(strength, width), distance);
            zone = delta.vz > 0 ? (delta.vx > 0 ? 2 : 0) : (delta.vx > 0 ? 6 : 8);
            vehicle_apply_damage(owner, zone, strength >> 1);
            pickup_quaternion(owner, quaternion, inverse);
            vector[0] = 0;
            vector[1] = (sint16)strength;
            vector[2] = 0;
            vector[3] = 0;
            sub_80035458(quaternion, vector, vector);
            sub_80035458(vector, inverse, vector);
            for (axis = 0; axis < 2; ++axis)
            {
                vehicle_velocity[owner][axis] = (sint32)(uint32)((uint32)vehicle_velocity[owner][axis] + ((uint32)(sint32)vector[axis] << 4));
            }
            w_u32(0x800651F4, r_u32(0x800651F4) + 1);
            vehicle_velocity[owner][2] = (sint32)(uint32)((uint32)vehicle_velocity[owner][2] + ((uint32)(sint32)vector[2] << 4));
        }
        ++owner;
        result = (sint32)owner < (sint32)race_config.vehicle_count;
    } while (result);
    return (uint32)result;
}

uint32 vehicle_repair_damage(uint32 player)
{
    FUNCTION_MARKER(0x8002FEF4u, "SLUS_009.69");
    uint32 index, classification, vertex;
    sint32 previous = vehicle_damage[player].total, value, scale, scaled;
    value = pickup_mul(vehicle_damage[player].limit, 3);
    value = pickup_sub(previous, value / 10);
    if (value <= 0)
        vehicle_reset_damage(1u << (player & 31));
    else
    {
        vehicle_damage[player].total = (sint16)value;
        for (index = 0; index < 13; ++index)
        {
            vehicle_damage[player].stage[12 - index] = 0;
        }
        scale = pickup_div((sint32)((uint32)value << 10), previous);
        for (index = 0; index < 13; ++index)
        {
            scaled = pickup_mul(vehicle_damage[player].region[index], scale) / 1024;
            vehicle_damage[player].region[index] = (sint16)scaled;
            for (classification = 0; classification < 4; ++classification)
            {
                if (scaled >= damage_stage_thresholds[classification] && scaled < damage_stage_thresholds[classification + 1u])
                    break;
            }
            for (vertex = 0; vertex < 3; ++vertex)
            {
                sint32 part = damage_region_parts[index][vertex];
                if ((uint32)part >= 13u)
                    continue;
                if (vehicle_damage[player].stage[part] < classification)
                    vehicle_damage[player].stage[part] = (uint8)classification;
            }
        }
        if (vehicle_damage[player].stage[12] < 3)
            vehicle_damage[player].flags = vehicle_damage[player].flags & 0xF3;
        if (vehicle_damage[player].stage[11] < 3)
            vehicle_damage[player].flags = vehicle_damage[player].flags & 0xCF;
    }
    return (uint32)vehicle_update_materials(player, 31);
}

uint32 sub_80015780(uint32 player, uint32 type, const sint32 position[3])
{
    uint32 flags = vehicle_damage[player].flags, points;
    RACE_STANDING *standing = &race_flow.standings[player];
    sint32 total, pending;
    if (flags & 1)
        return flags & 1;
    switch (type)
    {
        case 6:
            vehicle_damage[player].flags = (uint8)(flags | 0x40u);
            vehicle_damage[player].shield_until = race_clock.tick + 500;
            break;
        case 7:
            vehicle_repair_damage(player);
            vehicle_damage[player].flags |= (uint8)(flags & 0x40u);
            break;
        case 8:
            points = (vehicle_random(player) % 11) * 10 + 50;
            if (!standing->finished)
            {
                total = standing->points;
                pending = standing->pending_points;
                if ((sint32)race_config.last_local_player < (sint32)player || pending < 0)
                    total += points;
                else
                {
                    total += pending;
                    standing->pending_points = (sint16)points;
                    standing->score_tick = race_clock.tick;
                }
                standing->points = (sint16)total;
                standing->popup_kind = 13;
            }
            break;
        case 9:
            sub_80015968(position);
            break;
    }
    if ((sint32)type < 6)
        return 8;
    if (type != 8)
    {
        uint16 total_message = (uint16)standing->points, pending_message = (uint16)standing->pending_points;
        standing->pending_points = (sint16)(0u - type);
        standing->points = (sint16)(total_message + pending_message);
        standing->score_tick = race_clock.tick;
    }
    return 0 - type;
}
