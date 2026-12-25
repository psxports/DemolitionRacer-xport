#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "draft_signatures.h"
#include "psx_gpu.h"

SELECTION_PACKETS selection_packets;

#define S32(a) (*(uint32 *)psx_addr((a), 4u))
#define S16(a) (*(uint16 *)psx_addr((a), 2u))

const uint8 vehicle_ratings[UNLOCK_VEHICLE_COUNT][4] = {
    {4, 4, 4, 4},
    {6, 3, 6, 2},
    {2, 5, 3, 6},
    {9, 9, 9, 4},
    {6, 6, 6, 5},
    {7, 6, 4, 4},
    {9, 7, 4, 8},
    {9, 7, 4, 9},
};

static const uint8 mode_vehicle_locks[3][UNLOCK_VEHICLE_COUNT] = {
    {0, 0, 0, 1, 1, 1, 1, 1},
    {1, 1, 1, 1, 0, 0, 1, 1},
    {1, 1, 1, 0, 1, 1, 1, 1},
};

static void menu_load_track_flag(uint32 selected);
void menu_wave_init(void);

static void selection_entry_flags(sint32 flags, uint32 extra)
{
    menu_object_apply_flags(flags, (menu_objects.node + (menu_nav.grp[0] + extra)));
}

static void selection_free_track(void)
{
    resource_heap_release_guest(S32(0x800AD798u));
    resource_heap_release_guest(S32(0x800AD79Cu));
    resource_heap_release_guest(S32(0x800AD7A0u));
    resource_heap_release_guest(S32(0x800AD7A4u));
}

static void selection_projection(uint32 y)
{
    /* Original offset wrapper has no meaningful return */
    sub_8004FACC(255u, y);
    projection_state.center_x = 255u;
    projection_state.center_y = y;
    projection_set_distance(144u);
    projection_set_far_clip(65536u);
}

void pres_80094BF4(void)
{
    uint32 mode, table, category, index;
    /* Original 75-byte local copy is never read */
    if ((sint32)game_selection.track >= 15)
        game_selection.track -= 15u;
    selection_projection(120u);
    mode = menu_flow.track_grp;
    menu_objects.cursor_visible = 0u;
    menu_objects.track_prompt = 0u;
    if (mode == 2u)
        table = 0x800A3AD4u;
    else if (mode == 1u)
        table = 0x800A3B44u;
    else
        table = 0x800A3BC0u;
    S32(0x800A3A4Cu) = S32(table + game_settings.language * 4u);
    S32(0x800A3A40u) = game_selection.mode == 3u ? 1u : 0u;
    category = S32(0x800A3A40u);
    index = 64u + menu_flow.track_grp * 16u + category;
    if (index >= sizeof(track_routes))
        abort();
    index = track_routes[index];
    game_selection.track = index;
    S32(0x800A3D60u) = S32(0x800A1D98u + game_selection.track * 4u);
    menu_load_track_flag(index);
    menu_wave_init();
}

static void selection_texture_packets(const TEXTURE_RECORD *texture)
{
    uint32 index;
    if (!gpu_register_packet_range(&selection_packets, sizeof(selection_packets)))
        abort();
    for (index = 0u; index < 2u; ++index)
    {
        POLY_FT4 *poly = &selection_packets.logo[index];
        setPolyFT4(poly);
        setShadeTex(poly, 1);
        setUV4(poly, texture->u, texture->v, (uint8)(texture->u + texture->w + 255u), texture->v, texture->u, (uint8)(texture->v + texture->h + 255u), (uint8)(texture->u + texture->w + 255u), (uint8)(texture->v + texture->h + 255u));
        poly->p[0].xy.x = (sint16)(uint16)(256u);
        poly->p[0].xy.y = (sint16)(uint16)((uint16)(196u - texture->h));
        poly->p[1].xy.x = (sint16)(uint16)((uint16)(texture->w + 255u));
        poly->p[2].xy.x = (sint16)(uint16)(256u);
        poly->p[2].xy.y = (sint16)(uint16)(195u);
        poly->p[1].xy.y = (sint16)(uint16)((uint16)(196u - texture->h));
        poly->p[3].xy.y = (sint16)(uint16)(195u);
        poly->p[3].xy.x = (sint16)(uint16)((uint16)(texture->w + 255u));
        poly->p[1].attr = texture->tpage;
        poly->p[0].attr = texture->clut;
    }
}

void vehicle_menu_init(void)
{
    FUNCTION_MARKER(0x80095484u, "PRES.BIN");
    uint32 mode = game_selection.mode, index;
    if ((sint32)mode >= 5 && mode != 7u && mode != 11u)
    {
        if (mode == 8u)
            game_selection.vehicle = 0u;
        else if (mode == 9u)
            game_selection.vehicle = 4u;
        else if (mode == 10u)
            game_selection.vehicle = 3u;
    }
    selection_projection(80u);
    menu_load_vehicle_preview(game_selection.vehicle);
    index = game_selection.vehicle;
    vehicle_paint_apply(0u, vehicle_paints[0] + index);
    selection_texture_packets(texture_lookup(vehicle_texture_names[index]));
    for (index = 0u; index < 2u; ++index)
    {
        POLY_F4 *poly = &selection_packets.panel[index];
        setPolyF4(poly);
        setSemiTrans(poly, 1);
        setXY4(poly, 134u, 146u, 238u, 146u, 134u, 196u, 238u, 196u);
    }
    for (index = 0u; index < 8u; ++index)
    {
        POLY_G4 *poly = &selection_packets.bar[index / 2u][index & 1u];
        setPolyG4(poly);
        setcode(poly, 0x39u);
    }
}

void pres_80094E4C(uint32 object)
{
    uint32 selected = game_selection.track, category, mode, index, flag;
    const uint8 *warnings = (const uint8 *)psx_addr(0x8008B58Cu, 15u);
    S32(0x800A3D60u) = S32(0x800A1D98u + selected * 4u);
    if (pad_inputs[0].pressed & 0x1000u)
    {
        sub_8001D01C(3u);
        if (game_selection.mode != 2u && game_selection.player_count != 2u && menu_objects.track_prompt == 1u && unlocks.tracks.routes.reverse[game_selection.track] == 0u)
        {
            menu_objects.track_prompt = 0u;
            menu_objects.cursor_visible = 0u;
            selection_entry_flags(16, 2u);
            selection_entry_flags(16, 3u);
        }
        else
        {
            menu_flow.action = 3u;
            selection_free_track();
            menu_flow.next_scr = 7u;
        }
    }
    else if ((pad_inputs[0].pressed & 0x4008u) && unlocks.tracks.selection_slots[selected] != 1u)
    {
        menu_flow.action = 1u;
        sub_8001D01C(0u);
        if (game_selection.mode == 2u || game_selection.player_count == 2u)
        {
            selection_free_track();
            menu_flow.next_scr = 4u;
        }
        else
        {
            selected = game_selection.track;
            flag = unlocks.tracks.routes.reverse[selected];
            if (flag == 1u || (menu_objects.track_prompt == 1u && flag == 0u) || warnings[selected] == 0u)
            {
                selection_free_track();
                menu_flow.next_scr = 4u;
                if (object == 0x800A3C8Cu)
                    game_selection.track += 15u;
            }
            else
            {
                menu_objects.track_prompt = 1u;
                menu_objects.cursor_visible = 1u;
                selection_entry_flags(512, 2u);
                selection_entry_flags(512, 3u);
            }
        }
    }
    if ((pad_inputs[0].pressed & 128u) && (sint32)S32(0x800A3A40u) > 0 && menu_objects.track_prompt == 0u)
    {
        sub_8001D01C(2u);
        category = S32(0x800A3A40u) - 1u;
        mode = menu_flow.track_grp;
        S32(0x800A3A40u) = category;
        index = 64u + mode * 16u + category;
        if (index >= sizeof(track_routes))
            abort();
        game_selection.track = track_routes[index];
        menu_load_track_flag(game_selection.track);
    }
    else if (pad_inputs[0].pressed & 32u)
    {
        index = 65u + menu_flow.track_grp * 16u + S32(0x800A3A40u);
        if (index >= sizeof(track_routes))
            abort();
        if (track_routes[index] != 255u && menu_objects.track_prompt == 0u)
        {
            sub_8001D01C(2u);
            category = S32(0x800A3A40u) + 1u;
            mode = menu_flow.track_grp;
            S32(0x800A3A40u) = category;
            index = 64u + mode * 16u + category;
            if (index >= sizeof(track_routes))
                abort();
            game_selection.track = track_routes[index];
            menu_load_track_flag(game_selection.track);
        }
    }
    category = S32(0x800A3A40u);
    if (category == 0u)
    {
        selection_entry_flags(16, 0u);
        selection_entry_flags(8, 1u);
    }
    else
    {
        index = 65u + menu_flow.track_grp * 16u + category;
        if (index >= sizeof(track_routes))
            abort();
        if (track_routes[index] == 255u)
        {
            selection_entry_flags(8, 0u);
            selection_entry_flags(16, 1u);
        }
        else
        {
            selection_entry_flags(512, 0u);
            selection_entry_flags(512, 1u);
        }
    }
    index = menu_nav.grp[1];
    menu_object_apply_flags(unlocks.tracks.selection_slots[game_selection.track] == 0u ? 16 : 8, (menu_objects.node + index));
}

static void selection_reload_vehicle(void)
{
    uint32 offset;
    menu_load_vehicle_preview(game_selection.vehicle);
    offset = game_selection.vehicle;
    vehicle_paint_apply(0u, vehicle_paints[0] + offset);
    selection_texture_packets(texture_lookup(vehicle_texture_names[offset]));
}

void vehicle_menu_input(uint32 object)
{
    FUNCTION_MARKER(0x800957C0u, "PRES.BIN");
    const uint8 *locks;
    uint32 mode;
    uint32 selected;
    uint32 flags;
    uint32 index;
    uint32 value;
    uint32 x;
    uint32 y;
    uint8 *slot;
    selected = game_selection.vehicle;
    S32(0x800A40D4u) = S32(0x800A1EB8u + selected * 4u);
    mode = game_selection.mode;
    if ((sint32)mode < 5 || mode == 7u || mode == 11u)
        locks = unlocks.vehicle_locked;
    else if (mode >= 8u && mode <= 10u)
        locks = mode_vehicle_locks[mode - 8u];
    else
    {
        /* Original S2 is undefined for an unsupported game mode */
        draft_agent1_missing_diagnostic("Unsupported original vehicle selection mode %u\n", mode);
        abort();
    }
    menu_object_apply_flags(locks[selected] == 0u ? 16 : 8, (menu_objects.node + menu_nav.grp[1]));
    vehicle_motion[0].front_rotation += 64u;
    vehicle_motion[0].rear_rotation += 64u;
    flags = pad_inputs[0].pressed;
    if (flags & 0x1000u)
    {
        sub_8001D01C(3u);
        menu_flow.action = 3u;
        menu_flow.next_scr = 3u;
    }
    else if ((flags & 0x8000u) && locks[game_selection.vehicle] != 1u)
    {
        sub_8001D01C(2u);
        menu_flow.action = 2u;
        menu_begin_exit();
        menu_flow.anim_phase = 1u;
        menu_flow.next_scr = 9u;
    }
    else if ((pad_inputs[0].pressed & 0x4008u) && locks[game_selection.vehicle] != 1u)
    {
        sub_8001D01C(0u);
        menu_flow.action = 1u;
        menu_begin_exit();
        menu_flow.anim_phase = 1u;
        menu_flow.action = 7u;
    }
    else if (menu_objects.node[menu_nav.grp[0] + 2u].phase[0] == 4096u)
    {
        if ((pad_inputs[0].pressed & 128u) && (sint32)game_selection.vehicle > 0)
        {
            sub_8001D01C(2u);
            --game_selection.vehicle;
            selection_reload_vehicle();
        }
        else if ((pad_inputs[0].pressed & 32u) && (sint32)game_selection.vehicle < (sint32)(UNLOCK_VEHICLE_COUNT - 1u))
        {
            sub_8001D01C(2u);
            ++game_selection.vehicle;
            selection_reload_vehicle();
        }
    }
    selected = game_selection.vehicle;
    if (selected == 0u)
    {
        selection_entry_flags(16, 0u);
        selection_entry_flags(8, 1u);
    }
    else if (selected == UNLOCK_VEHICLE_COUNT - 1u)
    {
        selection_entry_flags(8, 0u);
        selection_entry_flags(16, 1u);
    }
    else
    {
        selection_entry_flags(512, 0u);
        selection_entry_flags(512, 1u);
    }
    menu_object_apply_flags(locks[game_selection.vehicle] == 0u ? 16 : 8, (menu_objects.node + menu_nav.grp[1]));
    AddPrim((uint8 *)((uintptr_t)((uint8 *)frame_state.current->ot) + (intptr_t)(sint32)(uint32)(1024u)), &selection_packets.logo[frame_state.buffer_index]);
    for (index = 0u; index < 4u; ++index)
    {
        POLY_G4 *poly = &selection_packets.bar[index][frame_state.buffer_index];
        value = vehicle_ratings[game_selection.vehicle][index];
        y = 149u + index * 12u;
        poly->p[0].xy.x = (sint16)(uint16)(136u);
        poly->p[0].xy.y = (sint16)(uint16)((uint16)y);
        poly->p[1].xy.x = (sint16)(uint16)((uint16)(value * 10u + 146u));
        poly->p[1].xy.y = (sint16)(uint16)((uint16)y);
        poly->p[2].xy.x = (sint16)(uint16)(136u);
        poly->p[2].xy.y = (sint16)(uint16)((uint16)(y + 8u));
        poly->p[3].xy.x = (sint16)(uint16)((uint16)(value * 10u + 146u));
        poly->p[3].xy.y = (sint16)(uint16)((uint16)(y + 8u));
        setRGB0(poly, 240u, 96u, 16u);
        setRGB2(poly, 240u, 96u, 16u);
        x = 240u - (value << 4);
        poly->p[1].rgbc.r = (uint8)((uint8)x);
        poly->p[1].rgbc.g = (uint8)((uint8)(96u + (value << 4)));
        poly->p[1].rgbc.b = (uint8)(16u);
        poly->p[3].rgbc.r = (uint8)((uint8)(240u - (value << 4)));
        poly->p[3].rgbc.g = (uint8)((uint8)(96u + (value << 4)));
        poly->p[3].rgbc.b = (uint8)(16u);
        slot = (uint8 *)frame_state.current->ot;
        AddPrim(slot, poly);
    }
    AddPrim((uint8 *)frame_state.current->ot, &selection_packets.panel[frame_state.buffer_index]);
}


void menu_load_vehicle_preview(uint32 model)
{
    FUNCTION_MARKER(0x80090730u, "PRES.BIN");
    static const uint32 offsets[UNLOCK_VEHICLE_COUNT] = {0u, 16957u, 31551u, 48433u, 67070u, 84837u, 101381u, 120593u};
    RNC_RECORD record;
    VEHICLE_ASSET asset;
    uint8 *data;
    uint32 size, index, x, y;
    TEXTURE_RECORD *texture;
    const TEXTURE_RECORD *chassis;
    uint32 tpage, clut, u, v;
    DrawSync(0);
    record = menu_archive_record(&menu_cars, offsets, UNLOCK_VEHICLE_COUNT, model);
    size = rnc_capacity(&record);
    if (size < 1084u || size > 0x7FFFFFFFu)
    {
        xport_message_error("Demolition Racer: vehicle data", "Invalid preview vehicle data size");
        abort();
    }
    data = malloc(size);
    if (!data)
    {
        xport_message_error("Demolition Racer: vehicle data", "Cannot allocate preview vehicle data");
        abort();
    }
    rnc_unpack(&record, data, size);
    vehicle_read_directory(&asset, data, record.decoded_bytes, 0);
    vehicle_read_geometry(asset.metadata, asset.metadata_bytes);
    texture = texture_lookup("HICAR");
    tpage = texture->tpage;
    x = (tpage << 6) & 1023u;
    y = ((tpage << 4) & 256u) + ((tpage >> 2) & 512u);
    texture->clut = GetClut(512, 255);
    texture_upload_tim(asset.textures[0], x, y, 512u, 255u, 1u);
    DrawSync(0);
    texture->w = 128u;
    texture->h = 0u;
    chassis = texture_lookup("CROSS");
    vehicle_prepare_model(asset.models[0], chassis, texture);
    DrawSync(0);
    menu_set_preview_mesh(asset.models[0]);
    vehicle_motion[0].owner = 0u;
    race_config.vehicle_count = 1u;
    vehicle_read_geometry(asset.metadata, asset.metadata_bytes);
    memset(&vehicle_models[0].base, 0, sizeof(vehicle_models[0].base));
    for (index = 0u; index < 4u; ++index)
    {
        vehicle_ground[0].wheel_mount[index] = wheel_geometry.mount[index];
    }
    vehicle_init_wheel_packets();
    wheel_mesh_init(0u, &wheel_geometry);
    wheel_mesh_init(1u, &wheel_geometry);
    wheel_mesh_init(2u, &wheel_geometry);
    wheel_mesh_init(3u, &wheel_geometry);
    texture = texture_lookup("stanhub");
    tpage = texture->tpage;
    u = texture->u;
    v = texture->v;
    clut = texture->clut;
    x = ((tpage << 6) & 1023u) | (u >> 2);
    y = (((tpage << 4) & 256u) + ((tpage >> 2) & 512u)) | v;
    texture_upload_tim(asset.hub, x, y, (clut & 63u) << 4, (clut >> 6) & 255u, 1u);
    DrawSync(0);
    vehicle_init_materials(1u);
    vehicle_upload_lights(0u, 207u);
    free(data);
}

static void menu_load_track_flag(uint32 selected)
{
    FUNCTION_MARKER(0x80090C08u, "PRES.BIN");
    static const uint32 offsets[UNLOCK_TRACK_COUNT] = {166166u, 134420u, 72360u, 123378u, 57958u, 3711u, 37662u, 57958u, 143634u, 13590u, 93737u, 0u, 17093u, 22325u, 118632u};
    RNC_RECORD record;
    uint32 size, buffer, clut, tpage, u, v;
    const TEXTURE_RECORD *texture;
    PSX_RECT rectangle;
    record = menu_archive_record(&menu_flags, offsets, UNLOCK_TRACK_COUNT, selected);
    size = rnc_capacity(&record);
    buffer = resource_heap_alloc_guest(size);
    uint8 *pixels = psx_addr(buffer, size);
    rnc_unpack(&record, pixels, size < 65536u ? size : 65536u);
    texture = texture_lookup("ftest");
    clut = texture->clut;
    rectangle.y = (sint16)(clut >> 6);
    rectangle.w = 256;
    rectangle.h = 1;
    rectangle.x = (sint16)((texture->clut - ((clut >> 6) << 6)) << 4);
    if (record.decoded_bytes < 544u)
        abort();
    LoadImagePSX(&rectangle, (uint32 *)(pixels + 20u));
    DrawSync(0);
    u = texture->u;
    tpage = texture->tpage;
    rectangle.x = (sint16)((u >> 1) + ((tpage << 6) & 1023u));
    tpage = texture->tpage;
    v = texture->v;
    rectangle.w = 128;
    rectangle.y = (sint16)(v + ((tpage << 4) & 256u) + ((tpage >> 2) & 512u));
    rectangle.h = (sint16)texture->h;
    if ((uint32)rectangle.h > (record.decoded_bytes - 544u) / 256u)
        abort();
    LoadImagePSX(&rectangle, (uint32 *)(pixels + 544u));
    DrawSync(0);
    resource_heap_release_guest(buffer);
}
