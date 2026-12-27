#include <stdlib.h>

#include "game.h"
#include "psx_gpu.h"

PAINT_PACKET_STATE paint_packets;
PAINT_GRADIENT paint_gradient;

const VEHICLE_PAINT vehicle_paint_defaults[2][8] = {
    {
     {{{31, 31, 31, 0}, {31, 0, 5, 0}}, {{0, 0, 0}, {3, 39, 0}}},
     {{{4, 0, 27, 0}, {31, 31, 0, 0}}, {{29, 39, 5}, {80, 39, 0}}},
     {{{31, 2, 22, 0}, {31, 0, 27, 0}}, {{11, 37, 0}, {13, 39, 0}}},
     {{{0, 23, 0, 0}, {31, 31, 31, 0}}, {{65, 39, 10}, {0, 0, 0}}},
     {{{0, 3, 24, 0}, {31, 31, 31, 0}}, {{34, 39, 9}, {0, 0, 0}}},
     {{{31, 31, 0, 0}, {0, 0, 0, 0}}, {{80, 39, 0}, {0, 39, 39}}},
     {{{0, 0, 0, 0}, {0, 0, 0, 0}}, {{0, 39, 39}, {0, 39, 39}}},
     {{{19, 0, 31, 0}, {0, 11, 31, 0}}, {{22, 39, 0}, {38, 39, 0}}},
     },
    {
     {{{31, 31, 0, 0}, {4, 0, 27, 0}}, {{80, 39, 0}, {29, 39, 5}}},
     {{{31, 0, 5, 0}, {31, 31, 31, 0}}, {{3, 39, 0}, {0, 0, 0}}},
     {{{0, 31, 0, 0}, {0, 31, 0, 0}}, {{65, 39, 0}, {65, 39, 0}}},
     {{{31, 31, 0, 0}, {0, 0, 0, 0}}, {{80, 39, 0}, {0, 39, 39}}},
     {{{31, 0, 0, 0}, {0, 0, 0, 0}}, {{0, 39, 0}, {30, 39, 39}}},
     {{{31, 31, 31, 0}, {0, 0, 0, 0}}, {{0, 0, 0}, {0, 39, 39}}},
     {{{17, 17, 17, 0}, {17, 17, 17, 0}}, {{0, 0, 18}, {0, 0, 18}}},
     {{{0, 0, 0, 0}, {31, 0, 0, 0}}, {{0, 39, 39}, {0, 39, 0}}},
     },
};

PAINT_PALETTE_TIM paint_palette_tim;

static uint32 paint_mix_color(uint8 *base_color, uint8 *mixed_color, uint32 palette_index, uint32 blend, uint32 fade)
{
    FUNCTION_MARKER(0x80019DA0, "SLUS_009.69");
    uint16 packed;
    XASSERT(palette_index < 96);
    packed = paint_palette_tim.pixels[palette_index][0];
    sint32 fade_white = (sint32)((0 - 255u) * fade) / 40;
    sint32 result = 0;
    uint32 channel;
    uint8 channels[3];
    channels[0] = (uint8)((packed & 31u) << 3);
    channels[1] = (uint8)((packed & 0x3E0u) >> 2);
    channels[2] = (uint8)((packed & 0x7C00u) >> 7);
    base_color[0] = channels[0];
    base_color[1] = channels[1];
    base_color[2] = channels[2];
    for (channel = 0; channel < 3; ++channel)
    {
        uint32 c = channels[channel];
        result = (sint32)((c + (sint32)((0 - c) * fade) / 40 - (fade_white + 255u)) * blend) / 40;
        mixed_color[channel] = (uint8)(fade_white - 1u + result);
    }
    return result;
}

VEHICLE_PAINT vehicle_paints[2][8];
uint32 vehicle_decals[2];
VEHICLE_PAINT *paint_edit;
VEHICLE_PAINT *race_paints[2];
static VEHICLE_PAINT paint_backup;

uint32 vehicle_paint_apply(uint32 index, const VEHICLE_PAINT *paint)
{
    FUNCTION_MARKER(0x80019D80, "SLUS_009.69");
    return vehicle_upload_paint(index, paint->colors[0], paint->colors[1]);
}

static void paint_copy(VEHICLE_PAINT *destination, const VEHICLE_PAINT *source)
{
    *destination = *source;
}

/* slider packets share adjacent buffer indices */
static void paint_draw_line(uint32 line, uint32 color, sint16 x0, sint16 y0, sint16 x1, sint16 y1)
{
    LINE_G2 *packet = &paint_packets.slider[line + frame_state.buffer_index];
    for (uint32 i = 0; i < 2; ++i)
    {
        packet->p[i].rgbc.r = (uint8)color;
        packet->p[i].rgbc.g = (uint8)color;
        packet->p[i].rgbc.b = (uint8)color;
    }
    packet->p[0].xy.x = x0;
    packet->p[0].xy.y = y0;
    packet->p[1].xy.x = x1;
    packet->p[1].xy.y = y1;
    AddPrim(frame_state.current->ot, packet);
}

void paint_draw_sliders(void)
{
    FUNCTION_MARKER(0x8009D56C, "PRES.BIN");
    const PAINT_PARAMETERS *settings = paint_edit->parameters + (menu_flow.paint_choice == PAINT_PRIMARY ? 0 : 1);
    uint32 flashing = menu_flow.frame << 3;
    uint32 color;
    sint16 hue = (sint16)(settings->palette_index + 72);
    paint_draw_line(0, (menu_flow.paint_mode == PAINT_HUE ? flashing : 255), 24, hue, 56, hue);
    color = menu_flow.paint_mode == PAINT_BLEND ? flashing : 255;
    sint16 fade = (sint16)(settings->fade + 128);
    sint16 blend = (sint16)(settings->blend + 64);
    paint_draw_line(1, color, 64, fade, 103, fade);
    paint_draw_line(2, color, blend, 128, blend, 167);
}

/* Full PRES MIPS CFG 80097540 through 800977B0 */
static void paint_preview_color(const uint8 *color)
{
    FUNCTION_MARKER(0x80097540, "PRES.BIN");
    uint32 vertex, channel;
    for (vertex = 0; vertex < 4; ++vertex)
    {
        for (channel = 0; channel < 3; ++channel)
        {
            MENU_OBJECT *entry = menu_objects.node + menu_nav.grp[0];
            MENU_OBJECT_DESC *node = entry->desc;
            uint32 component = color[channel];
            node->content.gradient.rgb[vertex][channel] = (uint8)(component << 2);
        }
    }
}

/* Full PRES MIPS CFG 800977B4 through 80097A74 */
void paint_menu_init(void)
{
    FUNCTION_MARKER(0x800977B4, "PRES.BIN");
    VEHICLE_PAINT *paint = paint_edit;
    static const char *const titles[] = {"PAINTSHOP", "SELECT TEAM COLORS", "SELECT PLAYER 1 COLORS", "SELECT PLAYER 2 COLORS"};
    uint32 index, phase;
    uint8 mixed[3];
    paint_copy(&paint_backup, paint);
    {
        sint32 registered = gpu_register_packet_range(&paint_packets, sizeof(paint_packets));
        XASSERT(registered);
    }
    for (index = 0; index < 248; ++index)
    {
        setlen(&paint_packets.strip[index], 4);
        paint_packets.strip[index].p[0].rgbc.code = 0x50;
    }
    for (index = 0; index < 6; ++index)
    {
        setlen(&paint_packets.slider[index], 4);
        paint_packets.slider[index].p[0].rgbc.code = 0x50;
    }
    menu_flow.paint_mode = PAINT_NAVIGATION;
    projection_set_center(255, 120, 2);
    projection_set_distance(144);
    projection_set_far_clip(65536);
    menu_load_vehicle_preview(game_selection.vehicle);
    paint = paint_edit;
    if (menu_flow.paint_choice == PAINT_SECONDARY)
    {
        paint_mix_color(paint_gradient.start[1], mixed, paint->parameters[1].palette_index, paint->parameters[1].blend, paint->parameters[1].fade);
        vehicle_paint_apply(0, paint_edit);
        paint_preview_color(paint_edit->colors[1]);
    }
    else
    {
        paint_mix_color(paint_gradient.start[1], mixed, paint->parameters[0].palette_index, paint->parameters[0].blend, paint->parameters[0].fade);
        vehicle_paint_apply(0, paint_edit);
        paint_preview_color(paint_edit->colors[0]);
    }
    phase = menu_flow.paint_context;
    if (phase <= 2)
    {
        menu_labels[LABEL_PAINT_TITLE].text[0] = titles[phase];
        vehicle_preview_logo(vehicle_decals[0]);
        if (phase == 2)
            menu_last_sel[menu_flow.scr] = 4;
    }
    else if (phase == 3)
    {
        menu_labels[LABEL_PAINT_TITLE].text[0] = titles[phase];
        vehicle_preview_logo(vehicle_decals[1]);
    }
}

static MENU_OBJECT *pres_paint_entry(sint32 offset)
{
    return menu_objects.node + menu_nav.grp[1] + offset;
}

static uint16 pres_paint_buttons(uint32 pressed)
{
    const PAD_INPUT *input = pad_inputs + menu_fonts.context.active_pad;
    return pressed ? input->pressed : input->buttons;
}

/* Full PRES MIPS CFG 80097A78 through 800983F0 */
void paint_menu_input(MENU_LABEL_ID object)
{
    FUNCTION_MARKER(0x80097A78, "PRES.BIN");
    uint32 phase = menu_flow.paint_context;
    uint32 *selection = vehicle_decals + (phase == 3 ? 1 : 0);
    VEHICLE_PAINT *paint = paint_edit;
    PAINT_PARAMETERS *parameters;
    uint8 *base_color;
    uint32 buttons, index;
    uint8 mixed[3];
    /* The original leaves the selection pointer undefined outside these modes */
    XASSERT(phase <= 3);
    if (phase == 3)
        menu_fonts.context.active_pad = 1;
    parameters = paint->parameters + (menu_flow.paint_choice == PAINT_PRIMARY ? 0 : 1);
    base_color = paint->colors[menu_flow.paint_choice == PAINT_PRIMARY ? 0 : 1];
    vehicle_motion[0].front_rotation += 80u;
    vehicle_motion[0].rear_rotation += 80u;
    if (object == LABEL_PRIMARY)
        menu_flow.paint_choice = PAINT_PRIMARY;
    else if (object == LABEL_SECONDARY)
        menu_flow.paint_choice = PAINT_SECONDARY;
    else if (object == LABEL_LOGO)
    {
        menu_flow.paint_choice = PAINT_DECAL;
        vehicle_preview_logo(*selection);
    }
    buttons = pres_paint_buttons(1);
    if ((buttons & 0x1000) != 0 && menu_flow.paint_mode == PAINT_NAVIGATION)
    {
        audio_play_menu_sound(3);
        menu_flow.action = 3;
        menu_flow.next_scr = 0;
    }
    else if ((pres_paint_buttons(1) & 0x4008u) != 0)
    {
        audio_play_menu_sound(0);
        if (object == LABEL_RESET)
        {
            paint_copy(paint_edit, &paint_backup);
        }
        else if (object == LABEL_FINISH)
        {
            menu_flow.action = 1;
            menu_flow.next_scr = 4;
            menu_flow.paint_mode = PAINT_NAVIGATION;
        }
        else
        {
            if (menu_flow.paint_mode == PAINT_NAVIGATION)
            {
                menu_object_apply_flags(512, pres_paint_entry(menu_flow.paint_choice == PAINT_DECAL ? -2 : -1));
                menu_flow.paint_mode = PAINT_HUE;
                if (object == LABEL_PRIMARY)
                    pres_paint_entry(0)->disabled = 1;
                else if (object == LABEL_SECONDARY)
                    pres_paint_entry(1)->disabled = 1;
                else if (object == LABEL_LOGO)
                    pres_paint_entry(3)->disabled = 1;
            }
            else
            {
                menu_object_apply_flags(16, pres_paint_entry(-1));
                menu_object_apply_flags(16, pres_paint_entry(-2));
                menu_flow.paint_mode = PAINT_NAVIGATION;
                if (object == LABEL_PRIMARY)
                    pres_paint_entry(0)->disabled = 0;
                else if (object == LABEL_SECONDARY)
                    pres_paint_entry(1)->disabled = 0;
                else if (object == LABEL_LOGO)
                    pres_paint_entry(3)->disabled = 0;
            }
        }
    }
    if (menu_flow.paint_choice == PAINT_DECAL)
    {
        buttons = pres_paint_buttons(1);
        if ((buttons & 0x80) != 0 && (sint32)*selection > 0)
        {
            audio_play_menu_sound(2);
            index = *selection - 1;
            *selection = index;
            vehicle_preview_logo(index);
        }
        else if ((pres_paint_buttons(1) & 0x20u) != 0 && (sint32)*selection < 47)
        {
            audio_play_menu_sound(2);
            index = *selection + 1;
            *selection = index;
            vehicle_preview_logo(index);
        }
    }
    else if (menu_flow.paint_mode != PAINT_NAVIGATION)
    {
        buttons = pres_paint_buttons(1);
        if ((buttons & 0x800) != 0)
            menu_flow.paint_mode = PAINT_BLEND;
        if ((buttons & 0x400) != 0)
            menu_flow.paint_mode = PAINT_HUE;
        buttons = pres_paint_buttons(0);
        if ((buttons & 0x10) != 0)
        {
            audio_play_menu_sound(2);
            if (menu_flow.paint_mode == PAINT_HUE && (sint32)parameters->palette_index > 0)
                parameters->palette_index -= 1;
            else if (menu_flow.paint_mode == PAINT_BLEND && (sint32)parameters->fade > 0)
                parameters->fade -= 1;
        }
        else if ((buttons & 0x40) != 0)
        {
            audio_play_menu_sound(2);
            if (menu_flow.paint_mode == PAINT_HUE && (sint32)parameters->palette_index < 95)
                parameters->palette_index += 1;
            else if (menu_flow.paint_mode == PAINT_BLEND && (sint32)parameters->fade < 39)
                parameters->fade += 1;
        }
        else if ((buttons & 0x80) != 0)
        {
            audio_play_menu_sound(2);
            if (menu_flow.paint_mode == PAINT_BLEND && (sint32)parameters->blend > 0)
                parameters->blend -= 1;
        }
        else if ((buttons & 0x20) != 0)
        {
            audio_play_menu_sound(2);
            if (menu_flow.paint_mode == PAINT_BLEND && (sint32)parameters->blend < 39)
                parameters->blend += 1;
        }
    }
    paint_mix_color(paint_gradient.start[1], mixed, parameters->palette_index, parameters->blend, parameters->fade);
    base_color[0] = (uint8)(mixed[0] >> 3);
    base_color[1] = (uint8)(mixed[1] >> 3);
    base_color[2] = (uint8)(mixed[2] >> 3);
    paint_preview_color(base_color);
    vehicle_paint_apply(0, paint_edit);
    if ((sint16)pres_paint_entry(3)->disabled == 1)
    {
        index = *selection;
        if (index == 0)
        {
            menu_object_apply_flags(16, pres_paint_entry(5));
            menu_object_apply_flags(8, pres_paint_entry(6));
        }
        else if (index == 47)
        {
            menu_object_apply_flags(8, pres_paint_entry(5));
            menu_object_apply_flags(16, pres_paint_entry(6));
        }
        else
        {
            menu_object_apply_flags(512, pres_paint_entry(5));
            menu_object_apply_flags(512, pres_paint_entry(6));
        }
        menu_object_apply_flags(512, pres_paint_entry(-4));
        menu_object_apply_flags(512, pres_paint_entry(-3));
    }
    else
    {
        menu_object_apply_flags(16, pres_paint_entry(-4));
        menu_object_apply_flags(16, pres_paint_entry(-3));
        menu_object_apply_flags(16, pres_paint_entry(5));
        menu_object_apply_flags(16, pres_paint_entry(6));
    }
}
