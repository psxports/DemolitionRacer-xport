#include <stdlib.h>

#include "draft_signatures.h"
#include "psx_gpu.h"


static void extra_texture_packets(const TEXTURE_RECORD *texture)
{
    uint32 i, u = texture->u, v = texture->v;
    uint32 width = texture->w, height = texture->h;
    if (!gpu_register_packet_range(&selection_packets, sizeof(selection_packets)))
        abort();
    for (i = 0; i < 2u; ++i)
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
    vehicle_paint_apply(0u, vehicle_paints[0] + model);
    extra_texture_packets(texture_lookup(vehicle_texture_names[model]));
}

void pres_80099268(void)
{
    static const uint8 modes[6] = {5, 6, 1, 4, 3, 2};
    uint32 i, first = menu_nav.grp[0];
    for (i = 0; i < 6u; ++i)
        menu_objects.node[(first+i)].disabled = unlocks.mode_locked[modes[i]] == 1u;
}

void pres_80099508(uint32 object)
{
    uint32 buttons = pad_inputs[0].pressed, selected;
    static const uint32 modes[6] = {5u, 6u, 1u, 2u, 3u, 4u};
    if (buttons & 0x1000u)
    {
        sub_8001D01C(3u);
        menu_flow.next_scr = 0u;
        menu_flow.action = 3u;
        return;
    }
    if (!(buttons & 0x4008u))
        return;
    selected = menu_nav.sel;
    if ((sint16)menu_objects.node[(menu_nav.grp[0]+selected)].disabled)
        return;
    menu_flow.action = 1u;
    if (selected < 6u)
        game_selection.mode = modes[selected];
    menu_flow.next_scr = 3u;
    sub_8001D01C(1u);
}

void split_vehicle_menu_init(void)
{
    FUNCTION_MARKER(0x80099610u, "PRES.BIN");
    uint32 i;
    projection_set_center(255u, 80u, 0u);
    projection_set_distance(144u);
    projection_set_far_clip(65536u);
    extra_load_model();
    for (i = 0; i < 2u; ++i)
    {
        POLY_F4 *poly = &selection_packets.panel[i];
        setPolyF4(poly);
        setSemiTrans(poly, 1);
        setXY4(poly, 134u, 146u, 238u, 146u, 134u, 196u, 238u, 196u);
    }
    for (i = 0; i < 8u; ++i)
    {
        POLY_G4 *poly = &selection_packets.bar[i / 2u][i & 1u];
        setPolyG4(poly);
        setcode(poly, 0x39u);
    }
}

void split_vehicle_menu_input(uint32 object)
{
    FUNCTION_MARKER(0x800998E4u, "PRES.BIN");
    uint32 buttons;
    uint32 model;
    uint32 first;
    uint32 buffer;
    uint8 *head;
    uint32 i;
    vehicle_motion[0].front_rotation += 64u;
    vehicle_motion[0].rear_rotation += 64u;
    buttons = pad_inputs[0].pressed;
    model = game_selection.vehicle;
    if (buttons & 0x1000u)
    {
        sub_8001D01C(3u);
        menu_flow.action = 3u;
        menu_flow.next_scr = 3u;
    }
    else if ((buttons & 0x8000u) && unlocks.vehicle_locked[model] != 1u)
    {
        sub_8001D01C(2u);
        menu_flow.action = 2u;
        menu_begin_exit();
        menu_flow.anim_phase = 1u;
        menu_flow.next_scr = 9u;
    }
    else if ((buttons & 0x4008u) && unlocks.vehicle_locked[model] != 1u)
    {
        sub_8001D01C(0u);
        menu_flow.action = 1u;
        menu_begin_exit();
        menu_flow.anim_phase = 1u;
        menu_flow.next_scr = 9u;
    }
    else if (menu_objects.node[(menu_nav.grp[0]+2u)].phase[0] == 4096u)
    {
        if ((buttons & 0x80u) && (sint32)model > 0)
        {
            sub_8001D01C(2u);
            game_selection.vehicle = game_selection.vehicle - 1u;
            extra_load_model();
        }
        else if ((buttons & 0x20u) && (sint32)model < (sint32)(UNLOCK_VEHICLE_COUNT - 1u))
        {
            sub_8001D01C(2u);
            game_selection.vehicle = game_selection.vehicle + 1u;
            extra_load_model();
        }
    }
    model = game_selection.vehicle;
    first = menu_nav.grp[0];
    menu_object_apply_flags(model == 0u ? 16 : model == UNLOCK_VEHICLE_COUNT - 1u ? 8 : 512, (menu_objects.node + first));
    menu_object_apply_flags(model == 0u ? 8 : model == UNLOCK_VEHICLE_COUNT - 1u ? 16 : 512, (menu_objects.node + (first + 1u)));
    w_u32(0x800A40D4u, r_u32(0x800A1EB8u + model * 4u));
    menu_object_apply_flags(unlocks.vehicle_locked[model] == 0u ? 16 : 8, (menu_objects.node + menu_nav.grp[1]));
    buffer = frame_state.buffer_index;
    head = (uint8 *)frame_state.current->ot;
    AddPrim((uint8 *)((uintptr_t)(head) + (intptr_t)(sint32)(uint32)(1024u)), &selection_packets.logo[buffer]);
    for (i = 0; i < 4u; ++i)
    {
        POLY_G4 *poly = &selection_packets.bar[i][buffer];
        uint32 value = vehicle_ratings[model][i];
        uint32 y = 149u + 12u * i;
        setXY4(poly, 136u, y, 146u + 10u * value, y, 136u, y + 8u, 146u + 10u * value, y + 8u);
        setRGB0(poly, 240u, 96u, 16u);
        setRGB2(poly, 240u, 96u, 16u);
        setRGB1(poly, 240u - 16u * value, 96u + 16u * value, 16u);
        setRGB3(poly, 240u - 16u * value, 96u + 16u * value, 16u);
        AddPrim(head, poly);
    }
    AddPrim(head, &selection_packets.panel[buffer]);
}
