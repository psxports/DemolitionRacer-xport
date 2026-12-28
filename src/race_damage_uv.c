#include "game.h"
#include <string.h>

DAMAGE_UV_RECT damage_uv_rects[DAMAGE_UV_RECT_COUNT];

/* Original signed UV comparisons use strict rectangle interiors */
uint32 damage_hits_regions(uint32 mask, sint32 x, sint32 y, sint32 side)
{
    FUNCTION_MARKER(0x80033554, "SLUS_009.69");
    uint32 index, selected;
    for (index = 0; index < DAMAGE_UV_REGION_COUNT; ++index)
    {
        selected = mask & 1u << index;
        if (!selected)
            continue;
        if (side < 0)
            selected <<= 16;
        if (!(selected & 0x1D5F1ABF))
            continue;
        if (damage_uv_rects[index].left < x && damage_uv_rects[index].top < y && x < damage_uv_rects[index].right && y < damage_uv_rects[index].bottom)
            return 1;
    }
    if (mask & 1 && damage_uv_rects[DAMAGE_UV_REGION_COUNT].left < x && damage_uv_rects[DAMAGE_UV_REGION_COUNT].top < y && x < damage_uv_rects[DAMAGE_UV_REGION_COUNT].right)
        return y < damage_uv_rects[DAMAGE_UV_REGION_COUNT].bottom;
    return 0;
}

static sint32 damage_find_region(sint32 x, sint32 y, sint32 bank)
{
    FUNCTION_MARKER(0x8003367C, "SLUS_009.69");
    uint32 index;
    for (index = 0; index < DAMAGE_UV_REGION_COUNT; ++index)
    {
        uint32 mask = 1u << index;
        if (bank < 0)
            mask <<= 16;
        if ((mask & 0x1D5F1ABF) != 0 && damage_uv_rects[index].left < x && damage_uv_rects[index].top < y && x < damage_uv_rects[index].right && y < damage_uv_rects[index].bottom)
            return (sint32)index;
    }
    if (damage_uv_rects[DAMAGE_UV_REGION_COUNT].left < x && damage_uv_rects[DAMAGE_UV_REGION_COUNT].top < y && x < damage_uv_rects[DAMAGE_UV_REGION_COUNT].right)
        return y < damage_uv_rects[DAMAGE_UV_REGION_COUNT].bottom ? 0 : -1;
    return -1;
}

enum
{
    APPLY_BODY_DAMAGE = 1,
    APPLY_BODY_SKIN = 2,
    APPLY_BASE_DAMAGE = 4,
    APPLY_BASE_SKIN = 8
};

typedef struct MATERIAL_UPDATE
{
    const VEHICLE_APPEARANCE *skin;
    const VEHICLE_APPEARANCE *previous;
    const VEHICLE_DAMAGE *damage;
    uint32 operations;
    uint16 palette;
} MATERIAL_UPDATE;

static sint32 uv_mean(const TEXTURED_FACE *face, uint32 component, uint32 count)
{
    sint32 sum = 0;
    for (uint32 i = 0; i < count; ++i)
    {
        sum += component ? face->uv[i]->v : face->uv[i]->u;
    }
    return sum / (sint32)count;
}

static uint8 limit_coordinate(sint32 value, sint32 maximum)
{
    if (value < 0)
        return 0;
    if (value > maximum)
        return (uint8)maximum;
    return (uint8)value;
}

static void update_body_texture(const TEXTURED_FACE *face, const MATERIAL_UPDATE *update, sint32 side)
{
    sint32 u = uv_mean(face, 0, face->corners);
    sint32 v = uv_mean(face, 1, face->corners);
    uint16 *page = face->page;
    const VEHICLE_APPEARANCE *skin = update->skin;
    if (update->operations & APPLY_BODY_DAMAGE)
    {
        sint32 region = damage_find_region(u, v, side);
        if ((uint32)region < DAMAGE_UV_REGION_COUNT)
            *page = vehicle_damage_materials.page[update->damage->stage[region]];
    }
    if (!(update->operations & APPLY_BODY_SKIN) || u >= 64 || v < 33 || v > 95)
        return;
    *page = skin->tpage;
    for (uint32 i = 0; i < face->corners; ++i)
    {
        UV *uv = face->uv[i];
        uv->u = (uint8)(skin->u + limit_coordinate(3 * uv->u / 4, 47));
        uv->v = (uint8)(skin->v + limit_coordinate(3 * (uv->v - 32) / 4, 47));
    }
}

static void update_base_texture(const TEXTURED_FACE *face, const MATERIAL_UPDATE *update, sint32 side)
{
    /* low detail uses the first three corners even on quads */
    sint32 u = uv_mean(face, 0, 3) & 63;
    sint32 v = uv_mean(face, 1, 3) & 127;
    const VEHICLE_APPEARANCE *skin = update->skin;
    if (update->operations & APPLY_BASE_DAMAGE)
    {
        sint32 region = damage_find_region(2 * u, 2 * v, side);
        if ((uint32)region < DAMAGE_UV_REGION_COUNT)
        {
            uint8 stage = update->damage->stage[region];
            for (uint32 i = 0; i < face->corners; ++i)
            {
                UV *uv = face->uv[i];
                uv->u = (uint8)((uv->u & 63) + ((stage & 1) << 6));
                uv->v = (uint8)((uv->v & 127) + ((stage & 2) << 6));
            }
        }
    }
    if (!(update->operations & APPLY_BASE_SKIN) || u >= 32 || v < 17 || v > 47)
        return;
    *face->page = skin->tpage;
    for (uint32 i = 0; i < face->corners; ++i)
    {
        UV *uv = face->uv[i];
        uv->u = limit_coordinate((sint16)skin->u + ((3 * (uv->u & 63)) >> 1), 255);
        uv->v = limit_coordinate((sint16)skin->v - 24 + ((3 * (uv->v & 127)) >> 1), 255);
    }
}

static void update_face_texture(const TEXTURED_FACE *face, const MATERIAL_UPDATE *update, sint32 side)
{
    const VEHICLE_APPEARANCE *previous = update->previous;
    uint16 *page = face->page;
    uint16 original_page = *page;
    if (original_page >= vehicle_damage_materials.page[0] && original_page <= vehicle_damage_materials.page[DAMAGE_LOW_DETAIL_PAGE])
    {
        if (update->operations & (APPLY_BODY_DAMAGE | APPLY_BODY_SKIN))
            update_body_texture(face, update, side);
        if (update->operations & (APPLY_BASE_DAMAGE | APPLY_BASE_SKIN))
            update_base_texture(face, update, side);
    }
    if (previous && *page == (sint16)previous->tpage)
    {
        sint32 u = uv_mean(face, 0, face->corners) - (sint16)previous->u;
        sint32 v = uv_mean(face, 1, face->corners) - (sint16)previous->v;
        if (u > 0 && u < 48 && v > 0 && v < 48)
        {
            *face->palette = update->palette;
            *page = update->skin->tpage;
            for (uint32 i = 0; i < face->corners; ++i)
            {
                UV *uv = face->uv[i];
                uv->u = (uint8)(uv->u + update->skin->u - previous->u);
                uv->v = (uint8)(uv->v + update->skin->v - previous->v);
            }
        }
    }
    if (*page != (sint16)vehicle_damage_materials.chassis)
        *face->palette = update->palette;
}

static void update_material_banks(uint8 *mesh, const SVECTOR *vertices, const MATERIAL_UPDATE *update)
{
    const MODEL_HEADER *header = (const MODEL_HEADER *)mesh;
    for (uint32 bank = 0; bank < 2; ++bank)
    {
        const uint8 *group = mesh + header->groups_offset;
        uint8 *packet = mesh + header->packet_offset[bank];
        while (group[3])
        {
            uint16 count, first_vertex;
            uint32 type = group[2];
            uint32 descriptor_size = group[3];
            memcpy(&count, group, sizeof(count));
            group += 4;
            /* all faces in a group use the first descriptor to select the damage side */
            memcpy(&first_vertex, group, sizeof(first_vertex));
            sint32 side = vertices[first_vertex].vx;
            for (uint32 i = 0; i < count; ++i)
            {
                TEXTURED_FACE face;
                packet = texture_bind_face(&face, packet, type);
                update_face_texture(&face, update, side);
            }
            group += count * descriptor_size;
        }
    }
}

void hd_vehicle_materials(uint32 player, MODEL_MESH body)
{
    const MODEL_HEADER *mesh = (const MODEL_HEADER *)body.data;
    const VEHICLE_APPEARANCE *skin = vehicle_appearance + player;
    const VEHICLE_DAMAGE *damage = vehicle_damage + player;
    uint32 owner = vehicle_motion[player].owner;
    uint16 palette = (uint16)((owner + vehicle_palette_origin.y) << 6 | vehicle_palette_origin.x >> 4 & 63);
    MATERIAL_UPDATE update = {skin, NULL, damage, APPLY_BODY_DAMAGE, palette};
    if ((sint16)skin->tpage > 0)
        update.operations |= APPLY_BODY_SKIN;
    SVECTOR *vertices = (SVECTOR *)(body.data + mesh->vertices_offset);
    PsxGteContext saved;
    psx_gte_save_context(&saved);
    vehicle_deform_model(1, vertices, damage->region);
    psx_gte_restore_context(&saved);
    update_material_banks(body.data, vertices, &update);
}

void hd_panel_materials(uint32 player, MODEL_MESH model)
{
    const MODEL_HEADER *header = (const MODEL_HEADER *)model.data;
    uint32 owner = vehicle_motion[player].owner;
    uint16 palette = (uint16)((owner + vehicle_palette_origin.y) << 6 | vehicle_palette_origin.x >> 4 & 63);
    MATERIAL_UPDATE update = {vehicle_appearance + player, NULL, vehicle_damage + player, 0, palette};
    update_material_banks(model.data, (const SVECTOR *)(model.data + header->vertices_offset), &update);
}

sint32 vehicle_update_materials(uint32 player, uint32 flags)
{
    FUNCTION_MARKER(0x8003132C, "SLUS_009.69");
    hd_vehicle_changed(player);
    const VEHICLE_MODELS *models = &vehicle_models[player];
    const VEHICLE_APPEARANCE *skin = &vehicle_appearance[player];
    const VEHICLE_DAMAGE *damage = &vehicle_damage[player];
    uint32 owner = vehicle_motion[player].owner;
    sint32 local = (sint32)race_config.last_local_player >= (sint32)owner;
    uint16 palette = (uint16)((owner + vehicle_palette_origin.y) << 6 | vehicle_palette_origin.x >> 4 & 63);
    for (uint32 part = 0; part < 4; ++part)
    {
        uint8 *mesh;
        MATERIAL_UPDATE update = {skin, NULL, damage, 0, palette};
        if (!(flags & 1u << part))
            continue;
        if (part == 0)
        {
            mesh = models->current.data;
            if (!local && mesh == models->base.data)
                continue;
        }
        else if (part == 3)
        {
            mesh = models->base.data;
            if (local && mesh == models->current.data)
                continue;
        }
        else
            mesh = models->panel[part - 1].data;
        if (!mesh)
            continue;
        if ((sint16)skin->tpage > 0 && (part == 0 || part == 3))
        {
            if (local || part == 3)
            {
                if (flags & 32)
                    update.operations |= local ? APPLY_BODY_SKIN : APPLY_BASE_SKIN;
            }
            else if (skin->detailed)
            {
                uint32 slot = 0;
                while (slot < vehicle_detail_pool.count && vehicle_detail_pool.detailed[slot].data != mesh)
                {
                    ++slot;
                }
                const VEHICLE_APPEARANCE *previous = vehicle_detail_pool.previous[slot];
                if (previous != skin)
                {
                    if (previous)
                        update.previous = previous;
                    else
                        update.operations |= APPLY_BODY_SKIN;
                    vehicle_detail_pool.previous[slot] = skin;
                }
            }
        }
        const MODEL_HEADER *header = (const MODEL_HEADER *)mesh;
        SVECTOR *vertices = (SVECTOR *)(mesh + header->vertices_offset);
        if (flags & 16)
        {
            if (part == 0)
            {
                update.operations |= APPLY_BODY_DAMAGE;
                vehicle_deform_model(!local, vertices, damage->region);
            }
            else if (part == 3)
                update.operations |= APPLY_BASE_DAMAGE;
        }
        update_material_banks(mesh, vertices, &update);
    }
    return 0;
}
