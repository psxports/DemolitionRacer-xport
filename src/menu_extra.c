#include <stdlib.h>

#include "game.h"
#include "psx_gpu.h"

static void extra_texture_packets(const TEXTURE_RECORD *texture)
{
    uint32 i, u = texture->u, v = texture->v;
    uint32 width = texture->w, height = texture->h;
    {
        sint32 registered = gpu_register_packet_range(&selection_packets, sizeof(selection_packets));
        XASSERT(registered);
    }
    for (i = 0; i < 2; ++i)
    {
        POLY_FT4 *poly = &selection_packets.logo[i];
        setPolyFT4(poly);
        setShadeTex(poly, 1);
        setUV4(poly, u, v, u + width - 1u, v, u, v + height - 1u, u + width - 1u, v + height - 1u);
        setXY4(poly, 256u, 196u - height, width + 255u, 196u - height, 256u, 195u, width + 255u, 195u);
        poly->p[1].attr = texture->tpage;
        poly->p[0].attr = texture->clut;
    }
}

static void extra_load_model(void)
{
    uint32 model = game_selection.vehicle;
    menu_load_vehicle_preview(model);
    vehicle_paint_apply(0, vehicle_paints[0] + model);
    extra_texture_packets(texture_lookup(vehicle_texture_names[model]));
}

void split_mode_menu_init(void)
{
    FUNCTION_MARKER(0x80099268, "PRES.BIN");
    static const uint8 modes[6] = {5, 6, 1, 4, 3, 2};
    uint32 i, first = menu_nav.grp[0];
    for (i = 0; i < 6; ++i)
    {
        menu_objects.node[(first + i)].disabled = unlocks.mode_locked[modes[i]] == 1;
    }
}

void split_mode_menu_input(MENU_LABEL_ID object)
{
    FUNCTION_MARKER(0x80099508, "PRES.BIN");
    uint32 buttons = pad_inputs[0].pressed, selected;
    static const uint32 modes[6] = {5, 6, 1, 2, 3, 4};
    if (buttons & 0x1000)
    {
        audio_play_menu_sound(3);
        menu_flow.next_scr = 0;
        menu_flow.action = 3;
        return;
    }
    if (!(buttons & 0x4008))
        return;
    selected = menu_nav.sel;
    if ((sint16)menu_objects.node[(menu_nav.grp[0] + selected)].disabled)
        return;
    menu_flow.action = 1;
    if (selected < 6)
        game_selection.mode = modes[selected];
    menu_flow.next_scr = 3;
    audio_play_menu_sound(1);
}

void split_vehicle_menu_init(void)
{
    FUNCTION_MARKER(0x80099610, "PRES.BIN");
    uint32 i;
    projection_set_center(255, 80, 0);
    projection_set_distance(144);
    projection_set_far_clip(65536);
    extra_load_model();
    for (i = 0; i < 2; ++i)
    {
        POLY_F4 *poly = &selection_packets.panel[i];
        setPolyF4(poly);
        setSemiTrans(poly, 1);
        setXY4(poly, 134u, 146u, 238u, 146u, 134u, 196u, 238u, 196u);
    }
    for (i = 0; i < 8; ++i)
    {
        POLY_G4 *poly = &selection_packets.bar[i / 2][i & 1];
        setPolyG4(poly);
        setcode(poly, 0x39u);
    }
}

void split_vehicle_menu_input(MENU_LABEL_ID object)
{
    FUNCTION_MARKER(0x800998E4, "PRES.BIN");
    uint32 model;
    uint32 first;
    uint32 buffer;
    uint8 *head;
    uint32 i;
    vehicle_motion[0].front_rotation += 64u;
    vehicle_motion[0].rear_rotation += 64u;
    model = game_selection.vehicle;
    if (pad_inputs[0].pressed & 0x1000)
    {
        audio_play_menu_sound(3);
        menu_flow.action = 3;
        menu_flow.next_scr = 3;
    }
    else if (pad_inputs[0].pressed & 0x8000 && unlocks.vehicle_locked[model] != 1)
    {
        audio_play_menu_sound(2);
        menu_flow.action = 2;
        menu_begin_exit();
        menu_flow.anim_phase = 1;
        menu_flow.next_scr = 9;
    }
    else if (pad_inputs[0].pressed & 0x4008 && unlocks.vehicle_locked[model] != 1)
    {
        audio_play_menu_sound(0);
        menu_flow.action = 1;
        menu_begin_exit();
        menu_flow.anim_phase = 1;
        menu_flow.next_scr = 9;
    }
    else if (menu_objects.node[(menu_nav.grp[0] + 2)].phase[0] == 4096)
    {
        if (pad_inputs[0].pressed & 0x80 && (sint32)model > 0)
        {
            audio_play_menu_sound(2);
            game_selection.vehicle -= 1;
            extra_load_model();
        }
        else if (pad_inputs[0].pressed & 0x20 && (sint32)model < (sint32)(UNLOCK_VEHICLE_COUNT - 1u))
        {
            audio_play_menu_sound(2);
            game_selection.vehicle += 1;
            extra_load_model();
        }
    }
    model = game_selection.vehicle;
    first = menu_nav.grp[0];
    menu_object_apply_flags(model == 0 ? 16 : model == UNLOCK_VEHICLE_COUNT - 1u ? 8 : 512, (menu_objects.node + first));
    menu_object_apply_flags(model == 0 ? 8 : model == UNLOCK_VEHICLE_COUNT - 1u ? 16 : 512, (menu_objects.node + (first + 1)));
    XASSERT(model < UNLOCK_VEHICLE_COUNT);
    menu_labels[LABEL_CAR_NAME].text[0] = menu_vehicle_names[model];
    menu_object_apply_flags(unlocks.vehicle_locked[model] == 0 ? 16 : 8, (menu_objects.node + menu_nav.grp[1]));
    buffer = frame_state.buffer_index;
    head = (uint8 *)frame_state.current->ot;
    AddPrim((uint8 *)((uintptr)head + (intptr)1024), &selection_packets.logo[buffer]);
    for (i = 0; i < 4; ++i)
    {
        POLY_G4 *poly = &selection_packets.bar[i][buffer];
        uint32 value = vehicle_ratings[model][i];
        uint32 y = 149 + 12 * i;
        setXY4(poly, 136u, y, 146u + 10u * value, y, 136u, y + 8u, 146u + 10u * value, y + 8u);
        setRGB0(poly, 240u, 96u, 16u);
        setRGB2(poly, 240u, 96u, 16u);
        setRGB1(poly, 240u - 16u * value, 96u + 16u * value, 16u);
        setRGB3(poly, 240u - 16u * value, 96u + 16u * value, 16u);
        AddPrim(head, poly);
    }
    AddPrim(head, &selection_packets.panel[buffer]);
}
