#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game.h"
#include "psx_gpu.h"

SELECTION_PACKETS selection_packets;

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

static void selection_entry_flags(sint32 flags, uint32 extra)
{
    menu_object_apply_flags(flags, (menu_objects.node + (menu_nav.grp[0] + extra)));
}

static void selection_projection(uint32 y)
{
    projection_set_center(255, y, 0);
    projection_set_distance(144);
    projection_set_far_clip(65536);
}

void track_menu_init(void)
{
    FUNCTION_MARKER(0x80094BF4, "PRES.BIN");
    static const char *const track_titles[][5] = {
        {"SELECT TRACK -",   "SELECTIONNER PISTE",   "SELECCIONAR PISTA",    "SPUR WfHLEN",    "SCEGLI IL PERCORSO"},
        {"SELECT CIRCUIT -", "SELECTIONNER CIRCUIT", "SELECCIONAR CIRCUITO", "STRECKE WfHLEN", "SCEGLI IL CIRCUITO"},
        {"SELECT BOWL -",    "SELECTIONNER STADE",   "SELECCIONAR CIRCUITO", "STADIUM WfHLEN", "SCELTA STADIO"     },
    };
    uint32 mode, index;
    /* Original 75-byte local copy is never read */
    if ((sint32)game_selection.track >= 15)
        game_selection.track -= 15;
    selection_projection(120);
    mode = menu_flow.track_grp;
    menu_objects.cursor_visible = 0;
    menu_objects.track_prompt = 0;
    menu_labels[LABEL_TRACK_TITLE].text[0] = track_titles[mode <= 2 ? mode : 0][game_settings.language];
    menu_flow.track_category = game_selection.mode == 3 ? 1 : 0;
    index = 64 + menu_flow.track_grp * 16 + menu_flow.track_category;
    XASSERT(index < sizeof(track_routes));
    index = track_routes[index];
    if (online_selecting())
        index = online_track(0) % 15;
    game_selection.track = index;
    XASSERT(game_selection.track < UNLOCK_TRACK_COUNT);
    menu_labels[LABEL_TRACK_NAME].text[0] = menu_track_names[game_selection.track];
    menu_load_track_flag(index);
    menu_wave_init();
}

static void selection_texture_packets(const TEXTURE_RECORD *texture)
{
    uint32 index;
    {
        sint32 registered = gpu_register_packet_range(&selection_packets, sizeof(selection_packets));
        XASSERT(registered);
    }
    for (index = 0; index < 2; ++index)
    {
        POLY_FT4 *poly = &selection_packets.logo[index];
        setPolyFT4(poly);
        setShadeTex(poly, 1);
        setUV4(poly, texture->u, texture->v, (uint8)(texture->u + texture->w + 255u), texture->v, texture->u, (uint8)(texture->v + texture->h + 255u), (uint8)(texture->u + texture->w + 255u), (uint8)(texture->v + texture->h + 255u));
        poly->p[0].xy.x = ((uint16)256);
        poly->p[0].xy.y = (sint16)(196u - texture->h);
        poly->p[1].xy.x = ((uint16)(texture->w + 255));
        poly->p[2].xy.x = ((uint16)256);
        poly->p[2].xy.y = ((uint16)195);
        poly->p[1].xy.y = (sint16)(196u - texture->h);
        poly->p[3].xy.y = ((uint16)195);
        poly->p[3].xy.x = ((uint16)(texture->w + 255));
        poly->p[1].attr = texture->tpage;
        poly->p[0].attr = texture->clut;
    }
}

void vehicle_menu_init(void)
{
    FUNCTION_MARKER(0x80095484, "PRES.BIN");
    uint32 mode = game_selection.mode, index;
    if ((sint32)mode >= 5 && mode != 7 && mode != 11)
    {
        if (mode == 8)
            game_selection.vehicle = 0;
        else if (mode == 9)
            game_selection.vehicle = 4;
        else if (mode == 10)
            game_selection.vehicle = 3;
    }
    selection_projection(80);
    menu_load_vehicle_preview(game_selection.vehicle);
    index = game_selection.vehicle;
    vehicle_paint_apply(0, vehicle_paints[0] + index);
    selection_texture_packets(texture_lookup(vehicle_texture_names[index]));
    for (index = 0; index < 2; ++index)
    {
        POLY_F4 *poly = &selection_packets.panel[index];
        setPolyF4(poly);
        setSemiTrans(poly, 1);
        setXY4(poly, 134u, 146u, 238u, 146u, 134u, 196u, 238u, 196u);
    }
    for (index = 0; index < 8; ++index)
    {
        POLY_G4 *poly = &selection_packets.bar[index / 2][index & 1];
        setPolyG4(poly);
        setcode(poly, 0x39u);
    }
}

void track_menu_input(MENU_LABEL_ID object)
{
    FUNCTION_MARKER(0x80094E4C, "PRES.BIN");
    uint32 selected = game_selection.track, index, flag;
    static const uint8 warnings[15] = {1, 1, 1, 1, 1, 1, 0, 1, 0, 1, 1, 1, 1, 1, 0};
    if (online_selecting())
    {
        static char name[64];
        uint32 b = pad_inputs[0].pressed;
        uint32 full = online_track(b & 0xa0 ? b : 1);
        if (b & 0xa0)
        {
            game_selection.track = full % 15;
            menu_load_track_flag(game_selection.track);
            audio_play_menu_sound(2);
        }
        snprintf(name, sizeof(name), "%s%s", full == 4 ? "MELTDOWN 1" : game_selection.track == 7 ? "MELTDOWN 2" : menu_track_names[game_selection.track], full >= 15 ? " REV" : "");
        menu_labels[LABEL_TRACK_NAME].text[0] = name;
        selection_entry_flags(512, 0);
        selection_entry_flags(512, 1);
        menu_object_apply_flags(16, menu_objects.node + menu_nav.grp[1]);
        if (b & 0x5008)
        {
            menu_flow.action = b & 0x1000 ? 3 : 1;
            audio_play_menu_sound(b & 0x1000 ? 3 : 1);
        }
        return;
    }
    XASSERT(selected < UNLOCK_TRACK_COUNT);
    menu_labels[LABEL_TRACK_NAME].text[0] = menu_track_names[selected];
    if (pad_inputs[0].pressed & 0x1000)
    {
        audio_play_menu_sound(3);
        if (game_selection.mode != 2 && game_selection.player_count != 2 && menu_objects.track_prompt == 1 && unlocks.tracks.routes.reverse[game_selection.track] == 0)
        {
            menu_objects.track_prompt = 0;
            menu_objects.cursor_visible = 0;
            selection_entry_flags(16, 2);
            selection_entry_flags(16, 3);
        }
        else
        {
            menu_flow.action = 3;
            menu_flow.next_scr = 7;
        }
    }
    else if (pad_inputs[0].pressed & 0x4008 && unlocks.tracks.selection_slots[selected] != 1)
    {
        menu_flow.action = 1;
        audio_play_menu_sound(0);
        if (game_selection.mode == 2 || game_selection.player_count == 2)
        {
            menu_flow.next_scr = 4;
        }
        else
        {
            selected = game_selection.track;
            flag = unlocks.tracks.routes.reverse[selected];
            if (flag == 1 || menu_objects.track_prompt == 1 && flag == 0 || warnings[selected] == 0)
            {
                menu_flow.next_scr = 4;
                if (object == LABEL_REVERSE)
                    game_selection.track += 15;
            }
            else
            {
                menu_objects.track_prompt = 1;
                menu_objects.cursor_visible = 1;
                selection_entry_flags(512, 2);
                selection_entry_flags(512, 3);
            }
        }
    }
    if (pad_inputs[0].pressed & 128 && (sint32)menu_flow.track_category > 0 && menu_objects.track_prompt == 0)
    {
        audio_play_menu_sound(2);
        menu_flow.track_category -= 1;
        index = 64 + menu_flow.track_grp * 16 + menu_flow.track_category;
        XASSERT(index < sizeof(track_routes));
        game_selection.track = track_routes[index];
        menu_load_track_flag(game_selection.track);
    }
    else if (pad_inputs[0].pressed & 32)
    {
        index = 65 + menu_flow.track_grp * 16 + menu_flow.track_category;
        XASSERT(index < sizeof(track_routes));
        if (track_routes[index] != 255 && menu_objects.track_prompt == 0)
        {
            audio_play_menu_sound(2);
            menu_flow.track_category += 1;
            index = 64 + menu_flow.track_grp * 16 + menu_flow.track_category;
            XASSERT(index < sizeof(track_routes));
            game_selection.track = track_routes[index];
            menu_load_track_flag(game_selection.track);
        }
    }
    if (menu_flow.track_category == 0)
    {
        selection_entry_flags(16, 0);
        selection_entry_flags(8, 1);
    }
    else
    {
        index = 65 + menu_flow.track_grp * 16 + menu_flow.track_category;
        XASSERT(index < sizeof(track_routes));
        if (track_routes[index] == 255)
        {
            selection_entry_flags(8, 0);
            selection_entry_flags(16, 1);
        }
        else
        {
            selection_entry_flags(512, 0);
            selection_entry_flags(512, 1);
        }
    }
    index = menu_nav.grp[1];
    menu_object_apply_flags(unlocks.tracks.selection_slots[game_selection.track] == 0 ? 16 : 8, (menu_objects.node + index));
}

static void selection_reload_vehicle(void)
{
    uint32 offset;
    menu_load_vehicle_preview(game_selection.vehicle);
    offset = game_selection.vehicle;
    vehicle_paint_apply(0, vehicle_paints[0] + offset);
    selection_texture_packets(texture_lookup(vehicle_texture_names[offset]));
}

void vehicle_menu_input(MENU_LABEL_ID object)
{
    FUNCTION_MARKER(0x800957C0, "PRES.BIN");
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
    XASSERT(selected < UNLOCK_VEHICLE_COUNT);
    menu_labels[LABEL_CAR_NAME].text[0] = menu_vehicle_names[selected];
    mode = game_selection.mode;
    static const uint8 unlocked[UNLOCK_VEHICLE_COUNT] = {0};
    if (online_selecting())
        locks = unlocked;
    else if ((sint32)mode < 5 || mode == 7 || mode == 11)
        locks = unlocks.vehicle_locked;
    else if (mode >= 8 && mode <= 10)
        locks = mode_vehicle_locks[mode - 8];
    else
    {
        /* Original S2 is undefined for an unsupported game mode */
        XASSERT(!"unsupported vehicle selection mode");
        return;
    }
    menu_object_apply_flags(locks[selected] == 0 ? 16 : 8, (menu_objects.node + menu_nav.grp[1]));
    vehicle_motion[0].front_rotation += 64u;
    vehicle_motion[0].rear_rotation += 64u;
    flags = pad_inputs[0].pressed;
    if (flags & 0x1000)
    {
        audio_play_menu_sound(3);
        menu_flow.action = 3;
        menu_flow.next_scr = 3;
    }
    else if (flags & 0x8000 && !online_selecting() && locks[game_selection.vehicle] != 1)
    {
        audio_play_menu_sound(2);
        menu_flow.action = 2;
        menu_begin_exit();
        menu_flow.anim_phase = 1;
        menu_flow.next_scr = 9;
    }
    else if (pad_inputs[0].pressed & 0x4008 && locks[game_selection.vehicle] != 1)
    {
        audio_play_menu_sound(0);
        menu_flow.action = 1;
        menu_begin_exit();
        menu_flow.anim_phase = 1;
        menu_flow.action = 7;
    }
    else if (menu_objects.node[menu_nav.grp[0] + 2].phase[0] == 4096)
    {
        if (pad_inputs[0].pressed & 128 && (sint32)game_selection.vehicle > 0)
        {
            audio_play_menu_sound(2);
            --game_selection.vehicle;
            selection_reload_vehicle();
        }
        else if (pad_inputs[0].pressed & 32 && (sint32)game_selection.vehicle < (sint32)(UNLOCK_VEHICLE_COUNT - 1u))
        {
            audio_play_menu_sound(2);
            ++game_selection.vehicle;
            selection_reload_vehicle();
        }
    }
    selected = game_selection.vehicle;
    if (selected == 0)
    {
        selection_entry_flags(16, 0);
        selection_entry_flags(8, 1);
    }
    else if (selected == UNLOCK_VEHICLE_COUNT - 1u)
    {
        selection_entry_flags(8, 0);
        selection_entry_flags(16, 1);
    }
    else
    {
        selection_entry_flags(512, 0);
        selection_entry_flags(512, 1);
    }
    menu_object_apply_flags(locks[game_selection.vehicle] == 0 ? 16 : 8, (menu_objects.node + menu_nav.grp[1]));
    AddPrim((uint8 *)((uintptr)((uint8 *)frame_state.current->ot) + (intptr)1024), &selection_packets.logo[frame_state.buffer_index]);
    for (index = 0; index < 4; ++index)
    {
        POLY_G4 *poly = &selection_packets.bar[index][frame_state.buffer_index];
        value = vehicle_ratings[game_selection.vehicle][index];
        y = 149 + index * 12;
        poly->p[0].xy.x = ((uint16)136);
        poly->p[0].xy.y = (sint16)y;
        poly->p[1].xy.x = (sint16)(value * 10 + 146);
        poly->p[1].xy.y = (sint16)y;
        poly->p[2].xy.x = ((uint16)136);
        poly->p[2].xy.y = (sint16)(y + 8);
        poly->p[3].xy.x = (sint16)(value * 10 + 146);
        poly->p[3].xy.y = (sint16)(y + 8);
        setRGB0(poly, 240u, 96u, 16u);
        setRGB2(poly, 240u, 96u, 16u);
        x = 240 - (value << 4);
        poly->p[1].rgbc.r = ((uint8)x);
        poly->p[1].rgbc.g = ((uint8)(96 + (value << 4)));
        poly->p[1].rgbc.b = (uint8)16;
        poly->p[3].rgbc.r = ((uint8)(240 - (value << 4)));
        poly->p[3].rgbc.g = ((uint8)(96 + (value << 4)));
        poly->p[3].rgbc.b = (uint8)16;
        slot = (uint8 *)frame_state.current->ot;
        AddPrim(slot, poly);
    }
    AddPrim((uint8 *)frame_state.current->ot, &selection_packets.panel[frame_state.buffer_index]);
}

void menu_load_vehicle_preview(uint32 model)
{
    FUNCTION_MARKER(0x80090730, "PRES.BIN");
    static const uint32 offsets[UNLOCK_VEHICLE_COUNT] = {0, 16957, 31551, 48433, 67070, 84837, 101381, 120593};
    RNC_RECORD record;
    VEHICLE_ASSET asset;
    uint8 *data;
    uint32 size, index, x, y;
    TEXTURE_RECORD *texture;
    const TEXTURE_RECORD *chassis;
    uint32 clut;
    DrawSync(0);
    record = menu_archive_record(&menu_cars, offsets, UNLOCK_VEHICLE_COUNT, model);
    size = rnc_capacity(&record);
    XASSERT(size >= 1084 && size <= 0x7FFFFFFF);
    data = malloc(size);
    XASSERT(data);
    rnc_unpack(&record, data, size);
    vehicle_read_directory(&asset, data, record.decoded_bytes, 0);
    vehicle_read_geometry(asset.metadata, asset.metadata_bytes);
    texture = texture_lookup("HICAR");
    x = (uint32)texture->tpage << 6 & 1023;
    y = ((uint32)texture->tpage << 4 & 256) + ((uint32)texture->tpage >> 2 & 512);
    texture->clut = GetClut(512, 255);
    texture_upload_tim(asset.textures[0], x, y, 512, 255, 1);
    DrawSync(0);
    texture->w = 128;
    texture->h = 0;
    chassis = texture_lookup("CROSS");
    vehicle_prepare_model(asset.models[0], chassis, texture);
    DrawSync(0);
    menu_set_preview_mesh(asset.models[0]);
    vehicle_motion[0].owner = 0;
    race_config.vehicle_count = 1;
    vehicle_read_geometry(asset.metadata, asset.metadata_bytes);
    memset(&vehicle_models[0].base, 0, sizeof(vehicle_models[0].base));
    for (index = 0; index < 4; ++index)
    {
        vehicle_ground[0].wheel_mount[index] = wheel_geometry.mount[index];
    }
    vehicle_init_wheel_packets();
    wheel_mesh_init(0, &wheel_geometry);
    wheel_mesh_init(1, &wheel_geometry);
    wheel_mesh_init(2, &wheel_geometry);
    wheel_mesh_init(3, &wheel_geometry);
    texture = texture_lookup("stanhub");
    clut = texture->clut;
    texture_upload_tim(asset.hub, (uint32)texture->tpage << 6 & 1023 | (uint32)texture->u >> 2, ((uint32)texture->tpage << 4 & 256) + ((uint32)texture->tpage >> 2 & 512) | texture->v, (clut & 63) << 4, clut >> 6 & 255, 1);
    DrawSync(0);
    vehicle_init_materials(1);
    vehicle_upload_lights(0, 207);
    free(data);
}

static void menu_load_track_flag(uint32 selected)
{
    FUNCTION_MARKER(0x80090C08, "PRES.BIN");
    static const uint32 offsets[UNLOCK_TRACK_COUNT] = {166166, 134420, 72360, 123378, 57958, 3711, 37662, 57958, 143634, 13590, 93737, 0, 17093, 22325, 118632};
    RNC_RECORD record = menu_archive_record(&menu_flags, offsets, UNLOCK_TRACK_COUNT, selected);
    menu_upload_image(&record, "ftest");
}
