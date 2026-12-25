#include "draft_signatures.h"
#include <stdlib.h>

const sint16 damage_stage_thresholds[5] = {0, 256, 512, 768, 1025};

const sint16 damage_region_parts[13][3] = {
    {2, 8, 11},
    {1, 2, 11},
    {1, 7, 11},
    {7, 12, -1},
    {9, -1, -1},
    {5, 12, -1},
    {3, 5, 12},
    {3, 4, 12},
    {4, 6, 12},
    {6, -1, -1},
    {10, -1, -1},
    {8, 11, -1},
    {0, -1, -1}
};

static const uint8 damage_part_wheel[13] = {255, 255, 255, 255, 255, 0, 1, 2, 3, 255, 255, 255, 255};

static sint32 region_test(uint32 mask, uint32 u, uint32 v, sint32 coordinate)
{
    return (sint32)damage_hits_regions(mask, (sint32)u, (sint32)v, coordinate);
}

static uint32 region_random_damage(uint32 player, sint32 damage)
{
    return (uint32)((vehicle_random(player) & 255u) + 512u) < (uint32)damage;
}

/* Both original geometry streams share the same four packet layouts */
static void region_packets(MODEL_MESH mesh, uint32 mask, uint32 stage, uint32 object, uint32 alternate)
{
    const MODEL_HEADER *header = (const MODEL_HEADER *)mesh.data;
    const SVECTOR *vertices = (const SVECTOR *)(mesh.data + header->vertices_offset);
    uint32 stream, type, texture, replacement, index, vertex, count_vertices;
    uint32 packet_stride, descriptor_stride, uv_stride, clut_offset, sum_u, sum_v, u, v, add_u, add_v;
    sint32 count, entry, excluded, object_clut;
    replacement = alternate ? vehicle_damage_materials.page[DAMAGE_LOW_DETAIL_PAGE] : vehicle_damage_materials.page[stage];
    excluded = (sint16)vehicle_damage_materials.chassis;
    object_clut = (sint16)vehicle_appearance[(object - 0x80066D14u) / 952u].tpage;
    add_u = (stage & 1u) << 6;
    add_v = (stage & 2u) << 6;
    for (stream = 0u; stream < 2u; ++stream)
    {
        const uint8 *descriptor = mesh.data + header->groups_offset;
        uint8 *packet = mesh.data + header->packet_offset[stream];
        while (descriptor[3])
        {
            count = (sint16)xport_load_le16(descriptor);
            type = descriptor[2];
            descriptor += 4u;
            if (type > 3u)
                continue;
            count_vertices = (type & 1u) ? 4u : 3u;
            uv_stride = type < 2u ? 8u : 12u;
            clut_offset = type < 2u ? 22u : 26u;
            packet_stride = type == 0u ? 32u : type == 3u ? 52u : 40u;
            descriptor_stride = type < 2u ? 20u : type == 2u ? 44u : 56u;
            for (index = 0u; (sint32)index < count; ++index)
            {
                texture = xport_load_le16(packet + clut_offset);
                if (alternate ? texture == replacement : ((sint32)texture != excluded && (sint32)texture != object_clut))
                {
                    sum_u = 0u;
                    sum_v = 0u;
                    for (vertex = 0u; vertex < count_vertices; ++vertex)
                    {
                        sum_u += packet[12u + vertex * uv_stride];
                        sum_v += packet[13u + vertex * uv_stride];
                    }
                    u = sum_u / count_vertices;
                    v = sum_v / count_vertices;
                    if (alternate)
                    {
                        u = (u & 63u) << 1;
                        v = (v & 127u) << 1;
                    }
                    entry = (sint16)xport_load_le16(descriptor);
                    if (region_test(mask, u, v, vertices[entry].vx))
                    {
                        if (alternate)
                        {
                            /* Read all UV bytes before storing the replacement */
                            uint8 uv[8];
                            for (vertex = 0u; vertex < count_vertices; ++vertex)
                            {
                                uv[vertex * 2u] = (uint8)((packet[12u + vertex * uv_stride] & 63u) + add_u);
                                uv[vertex * 2u + 1u] = (uint8)((packet[13u + vertex * uv_stride] & 127u) + add_v);
                            }
                            for (vertex = 0u; vertex < count_vertices; ++vertex)
                            {
                                packet[12u + vertex * uv_stride] = uv[vertex * 2u];
                                packet[13u + vertex * uv_stride] = uv[vertex * 2u + 1u];
                            }
                        }
                        else
                            xport_store_le16(packet + clut_offset, (uint16)replacement);
                    }
                }
                packet += packet_stride;
            }
            descriptor += (uint32)count * descriptor_stride;
        }
    }
}

/* Full boot 30470 with the live incoming fourth damage argument */
void vehicle_update_damage_region(uint32 player, uint32 object, uint32 region, sint32 damage)
{
    FUNCTION_MARKER(0x80030470u, "SLUS_009.69");
    const VEHICLE_MODELS *models = &vehicle_models[(object - 0x80066D14u) / 952u];
    const MODEL_HEADER *header = (const MODEL_HEADER *)models->current.data;
    SVECTOR *vertices = (SVECTOR *)(models->current.data + header->vertices_offset);
    uint32 mapped, slot, mask = 0u, stage = 0u;
    VEHICLE_DAMAGE *state = &vehicle_damage[(object - 0x80066D14u) / 952u];
    uint32 part, current, flags, map, alpha, bit;
    sint32 owner_count = (sint32)race_config.last_local_player, limit;
    if ((sint32)region < 3)
        mapped = 3u - region;
    else if ((sint32)region < 12)
        mapped = 14u - region;
    else
        mapped = region;
    if (owner_count >= (sint32)player)
    {
        vehicle_deform_group(0u, mapped, vertices, state->region);
    }
    else if (vehicle_appearance[(object - 0x80066D14u) / 952u].detailed)
    {
        vehicle_deform_group(1u, mapped, vertices, state->region);
    }
    for (slot = 0u; slot < 3u; ++slot)
    {
        sint32 signed_part = damage_region_parts[region][slot];
        if (signed_part == -1)
            continue;
        part = (uint32)signed_part;
        current = state->stage[part];
        XASSERT(current < 4u && damage <= 1024);
        if (current >= 4u || damage > 1024)
            abort();
        if (damage >= damage_stage_thresholds[current + 1u])
        {
            stage = current + 1u;
            while (stage < 4u && damage >= damage_stage_thresholds[stage + 1u])
            {
                ++stage;
            }
            state->stage[part] = (uint8)stage;
            mask += 1u << (part & 31u);
        }
        if (part == 12u && damage >= 769)
            (void)damage_region_12_panel(state, damage);
        if (part == 11u && damage >= 769)
            (void)damage_region_11_panel(state, damage);
        if (part == 2u || part == 1u)
        {
            if (damage >= 769 || (damage >= 513 && region_random_damage(player, damage)))
                state->light_mask &= (uint8)(part == 2u ? 0xBFu : 0x7Fu);
        }
        if (part == 4u || part == 3u)
        {
            if (damage >= 769)
                state->light_mask &= (uint8)(part == 4u ? 0xEAu : 0xD5u);
            else if (damage >= 513)
            {
                flags = state->light_mask;
                for (bit = 0u; bit < 3u; ++bit)
                {
                    if (region_random_damage(player, damage))
                        flags &= ~(1u << (bit * 2u + (part == 4u ? 0u : 1u)));
                }
                state->light_mask = (uint8)flags;
            }
        }
        map = damage_part_wheel[part];
        if (map >= 4u)
            continue;
        alpha = state->wheel_alpha[map];
        limit = 255 - (damage >> 4);
        if ((sint32)alpha < limit)
            limit = (sint32)alpha;
        state->wheel_alpha[map] = (uint8)limit;
    }
    if (!mask)
        return;
    if (owner_count >= (sint32)player || vehicle_appearance[(object - 0x80066D14u) / 952u].detailed)
        region_packets(models->current, mask, stage, object, 0u);
    if (owner_count < (sint32)player)
        region_packets(models->base, mask, stage, object, 1u);
}
