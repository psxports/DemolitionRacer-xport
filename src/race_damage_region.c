#include "game.h"
#include <stdlib.h>
#include <string.h>

const sint16 damage_stage_thresholds[5] = {0, 256, 512, 768, 1025};

const sint16 damage_region_parts[13][3] = {
    {2,  8,  11},
    {1,  2,  11},
    {1,  7,  11},
    {7,  12, -1},
    {9,  -1, -1},
    {5,  12, -1},
    {3,  5,  12},
    {3,  4,  12},
    {4,  6,  12},
    {6,  -1, -1},
    {10, -1, -1},
    {8,  11, -1},
    {0,  -1, -1},
};

static const uint8 damage_part_wheel[13] = {255, 255, 255, 255, 255, 0, 1, 2, 3, 255, 255, 255, 255};

static sint32 region_test(uint32 mask, uint32 u, uint32 v, sint32 coordinate)
{
    return (sint32)damage_hits_regions(mask, (sint32)u, (sint32)v, coordinate);
}

static uint32 region_random_damage(uint32 player, sint32 damage)
{
    return (vehicle_random(player) & 255) + 512 < (uint32)damage;
}

/* Both original geometry streams share the same four packet layouts */
static void region_packets(MODEL_MESH mesh, uint32 mask, uint32 stage, uint32 vehicle, uint32 alternate)
{
    const MODEL_HEADER *header = (const MODEL_HEADER *)mesh.data;
    const SVECTOR *vertices = (const SVECTOR *)(mesh.data + header->vertices_offset);
    uint32 stream, replacement, vertex;
    sint32 excluded, object_clut;
    replacement = alternate ? vehicle_damage_materials.page[DAMAGE_LOW_DETAIL_PAGE] : vehicle_damage_materials.page[stage];
    excluded = (sint16)vehicle_damage_materials.chassis;
    object_clut = (sint16)vehicle_appearance[vehicle].tpage;
    for (stream = 0; stream < 2; ++stream)
    {
        const uint8 *descriptor = mesh.data + header->groups_offset;
        uint8 *packet = mesh.data + header->packet_offset[stream];
        while (descriptor[3])
        {
            uint16 count, entry;
            uint32 type = descriptor[2];
            uint32 descriptor_stride = descriptor[3];
            memcpy(&count, descriptor, sizeof(count));
            descriptor += 4;
            memcpy(&entry, descriptor, sizeof(entry));
            for (uint32 index = 0; index < count; ++index)
            {
                TEXTURED_FACE face;
                packet = texture_bind_face(&face, packet, type);
                sint32 texture = *face.page;
                if (alternate ? (uint32)texture == replacement : (texture != excluded && texture != object_clut))
                {
                    uint32 sum_u = 0, sum_v = 0;
                    for (vertex = 0; vertex < face.corners; ++vertex)
                    {
                        sum_u += face.uv[vertex]->u;
                        sum_v += face.uv[vertex]->v;
                    }
                    uint32 u = sum_u / face.corners;
                    uint32 v = sum_v / face.corners;
                    if (alternate)
                    {
                        u = (u & 63) << 1;
                        v = (v & 127) << 1;
                    }
                    if (region_test(mask, u, v, vertices[entry].vx))
                    {
                        if (alternate)
                        {
                            UV uv[4];
                            for (vertex = 0; vertex < face.corners; ++vertex)
                            {
                                uv[vertex].u = (uint8)((face.uv[vertex]->u & 63) + ((stage & 1) << 6));
                                uv[vertex].v = (uint8)((face.uv[vertex]->v & 127) + ((stage & 2) << 6));
                            }
                            for (vertex = 0; vertex < face.corners; ++vertex)
                            {
                                *face.uv[vertex] = uv[vertex];
                            }
                        }
                        else
                            *face.page = (uint16)replacement;
                    }
                }
            }
            descriptor += (uint32)count * descriptor_stride;
        }
    }
}

/* Full boot 30470 with the live incoming fourth damage argument */
void vehicle_update_damage_region(uint32 player, uint32 vehicle, uint32 region, sint32 damage)
{
    FUNCTION_MARKER(0x80030470, "SLUS_009.69");
    const VEHICLE_MODELS *models = &vehicle_models[vehicle];
    const MODEL_HEADER *header = (const MODEL_HEADER *)models->current.data;
    SVECTOR *vertices = (SVECTOR *)(models->current.data + header->vertices_offset);
    uint32 mapped, slot, mask = 0, stage = 0;
    VEHICLE_DAMAGE *state = &vehicle_damage[vehicle];
    uint32 part, current, flags, map, alpha, bit;
    sint32 owner_count = race_config.last_local_player, limit;
    if ((sint32)region < 3)
        mapped = 3 - region;
    else if ((sint32)region < 12)
        mapped = 14 - region;
    else
        mapped = region;
    if (owner_count >= (sint32)player)
    {
        vehicle_deform_group(0, mapped, vertices, state->region);
    }
    else if (vehicle_appearance[vehicle].detailed)
    {
        vehicle_deform_group(1, mapped, vertices, state->region);
    }
    for (slot = 0; slot < 3; ++slot)
    {
        sint32 signed_part = damage_region_parts[region][slot];
        if (signed_part == -1)
            continue;
        part = signed_part;
        current = state->stage[part];
        XASSERT(current < 4u && damage <= 1024);
        XASSERT(current < 4 && damage <= 1024);
        if (damage >= damage_stage_thresholds[current + 1])
        {
            stage = current + 1;
            while (stage < 4 && damage >= damage_stage_thresholds[stage + 1])
            {
                ++stage;
            }
            state->stage[part] = (uint8)stage;
            mask += 1u << (part & 31);
        }
        if (part == 12 && damage >= 769)
            damage_region_12_panel(state, damage);
        if (part == 11 && damage >= 769)
            damage_region_11_panel(state, damage);
        if (part == 2 || part == 1)
        {
            if (damage >= 769 || damage >= 513 && region_random_damage(player, damage))
                state->light_mask &= (uint8)(part == 2 ? 0xBF : 0x7F);
        }
        if (part == 4 || part == 3)
        {
            if (damage >= 769)
                state->light_mask &= (uint8)(part == 4 ? 0xEA : 0xD5);
            else if (damage >= 513)
            {
                flags = state->light_mask;
                for (bit = 0; bit < 3; ++bit)
                {
                    if (region_random_damage(player, damage))
                        flags &= ~(1u << (bit * 2 + (part == 4 ? 0 : 1u)));
                }
                state->light_mask = (uint8)flags;
            }
        }
        map = damage_part_wheel[part];
        if (map >= 4)
            continue;
        alpha = state->wheel_alpha[map];
        limit = 255 - (damage >> 4);
        if ((sint32)alpha < limit)
            limit = alpha;
        state->wheel_alpha[map] = (uint8)limit;
    }
    if (!mask)
        return;
    if (owner_count >= (sint32)player || vehicle_appearance[vehicle].detailed)
        region_packets(models->current, mask, stage, vehicle, 0);
    if (owner_count < (sint32)player)
        region_packets(models->base, mask, stage, vehicle, 1);
}
