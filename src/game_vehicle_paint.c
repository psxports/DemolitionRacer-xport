#include <stdint.h>
#include <stdlib.h>

#include "draft_signatures.h"
#include "psx_gpu.h"

PAINT_PACKET_STATE paint_packets;
PAINT_GRADIENT paint_gradient;

const VEHICLE_PAINT vehicle_paint_defaults[2][8] = {
    {
        {{{31, 31, 31, 0}, {31, 0, 5, 0}}, {{0u, 0u, 0u}, {3u, 39u, 0u}}},
        {{{4, 0, 27, 0}, {31, 31, 0, 0}}, {{29u, 39u, 5u}, {80u, 39u, 0u}}},
        {{{31, 2, 22, 0}, {31, 0, 27, 0}}, {{11u, 37u, 0u}, {13u, 39u, 0u}}},
        {{{0, 23, 0, 0}, {31, 31, 31, 0}}, {{65u, 39u, 10u}, {0u, 0u, 0u}}},
        {{{0, 3, 24, 0}, {31, 31, 31, 0}}, {{34u, 39u, 9u}, {0u, 0u, 0u}}},
        {{{31, 31, 0, 0}, {0, 0, 0, 0}}, {{80u, 39u, 0u}, {0u, 39u, 39u}}},
        {{{0, 0, 0, 0}, {0, 0, 0, 0}}, {{0u, 39u, 39u}, {0u, 39u, 39u}}},
        {{{19, 0, 31, 0}, {0, 11, 31, 0}}, {{22u, 39u, 0u}, {38u, 39u, 0u}}},
    },
    {
        {{{31, 31, 0, 0}, {4, 0, 27, 0}}, {{80u, 39u, 0u}, {29u, 39u, 5u}}},
        {{{31, 0, 5, 0}, {31, 31, 31, 0}}, {{3u, 39u, 0u}, {0u, 0u, 0u}}},
        {{{0, 31, 0, 0}, {0, 31, 0, 0}}, {{65u, 39u, 0u}, {65u, 39u, 0u}}},
        {{{31, 31, 0, 0}, {0, 0, 0, 0}}, {{80u, 39u, 0u}, {0u, 39u, 39u}}},
        {{{31, 0, 0, 0}, {0, 0, 0, 0}}, {{0u, 39u, 0u}, {30u, 39u, 39u}}},
        {{{31, 31, 31, 0}, {0, 0, 0, 0}}, {{0u, 0u, 0u}, {0u, 39u, 39u}}},
        {{{17, 17, 17, 0}, {17, 17, 17, 0}}, {{0u, 0u, 18u}, {0u, 0u, 18u}}},
        {{{0, 0, 0, 0}, {31, 0, 0, 0}}, {{0u, 39u, 39u}, {0u, 39u, 0u}}},
    },
};

uint32 paint_palette_tim[5 + 32 * 96 / 2];
static uint32 paint_mix_color(uint8 *base_color, uint8 *mixed_color, uint32 palette_index, uint32 blend, uint32 fade)
{
    FUNCTION_MARKER(0x80019DA0u, "SLUS_009.69");
    uint16 packed;
    if (palette_index >= 96u)
        abort();
    packed = xport_load_le16((const uint8 *)(paint_palette_tim + 5) + (palette_index << 6));
    sint32 fade_white = (sint32)((0u - 255u) * fade) / 40;
    uint32 white = (uint32)fade_white + 255u;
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
        uint32 faded = c + (uint32)((sint32)((0u - c) * fade) / 40) - white;
        result = (sint32)(faded * blend) / 40;
        mixed_color[channel] = (uint8)((uint32)fade_white - 1u + (uint32)result);
    }
    return (uint32)result;
}

VEHICLE_PAINT vehicle_paints[2][8];
uint32 vehicle_decals[2];
VEHICLE_PAINT *paint_edit;
VEHICLE_PAINT *race_paints[2];
static VEHICLE_PAINT paint_backup;


uint32 vehicle_paint_apply(uint32 index, const VEHICLE_PAINT *paint)
{
    FUNCTION_MARKER(0x80019D80u, "SLUS_009.69");
    return vehicle_upload_paint(index, paint->colors[0], paint->colors[1]);
}

static void paint_copy(VEHICLE_PAINT *destination, const VEHICLE_PAINT *source)
{
    *destination = *source;
}

/* Full PRES MIPS CFG 80097540 through 800977B0 */
static void paint_preview_color(const uint8 *color)
{
    FUNCTION_MARKER(0x80097540u, "PRES.BIN");
    uint32 vertex, channel;
    for (vertex = 0u; vertex < 4u; ++vertex)
    {
        for (channel = 0u; channel < 3u; ++channel)
        {
            MENU_OBJECT *entry = menu_objects.node + menu_nav.grp[0];
            MENU_OBJECT_DESC *node = entry->desc;
            uint32 component = color[channel];
            node->content.gradient.rgb[vertex][channel] = (uint8)(component << 2u);
        }
    }
}

/* Full PRES MIPS CFG 800977B4 through 80097A74 */
void paint_menu_init(void)
{
    FUNCTION_MARKER(0x800977B4u, "PRES.BIN");
    VEHICLE_PAINT *paint = paint_edit;
    uint32 index, phase, choice;
    uint8 mixed[3];
    paint_copy(&paint_backup, paint);
    if (!gpu_register_packet_range(&paint_packets, sizeof(paint_packets)))
        abort();
    for (index = 0u; index < 248u; ++index)
    {
        xport_store_u8((uint8 *)paint_packets.strip[index] + 3u, 4u);
        xport_store_u8((uint8 *)paint_packets.strip[index] + 7u, 0x50u);
    }
    for (index = 0u; index < 6u; ++index)
    {
        xport_store_u8((uint8 *)paint_packets.slider[index] + 3u, 4u);
        xport_store_u8((uint8 *)paint_packets.slider[index] + 7u, 0x50u);
    }
    w_u32(0x800A5A04u, 2u);
    projection_set_center(255u, 120u, 2u);
    projection_set_distance(144u);
    projection_set_far_clip(65536u);
    menu_load_vehicle_preview(game_selection.vehicle);
    choice = r_u32(0x800A5A08u);
    paint = paint_edit;
    if (choice == 1u)
    {
        paint_mix_color(paint_gradient.start[1], mixed, paint->parameters[1].palette_index, paint->parameters[1].blend, paint->parameters[1].fade);
        vehicle_paint_apply(0u, paint_edit);
        paint_preview_color(paint_edit->colors[1]);
    }
    else
    {
        paint_mix_color(paint_gradient.start[1], mixed, paint->parameters[0].palette_index, paint->parameters[0].blend, paint->parameters[0].fade);
        vehicle_paint_apply(0u, paint_edit);
        paint_preview_color(paint_edit->colors[0]);
    }
    phase = menu_flow.paint_context;
    if (phase <= 2u)
    {
        w_u32(0x800A5A14u, phase == 0u ? 0x800A63A4u : phase == 1u ? 0x800A63B0u : 0x800A63C4u);
        vehicle_preview_logo(vehicle_decals[0]);
        if (phase == 2u)
            menu_last_sel[menu_flow.scr] = 4u;
    }
    else if (phase == 3u)
    {
        w_u32(0x800A5A14u, 0x800A63DCu);
        vehicle_preview_logo(vehicle_decals[1]);
    }
}

static MENU_OBJECT *pres_paint_entry(uint32 offset)
{
    return menu_objects.node + (menu_nav.grp[1] + offset);
}

static uint16 pres_paint_buttons(uint32 pressed)
{
    const PAD_INPUT *input = pad_inputs + menu_fonts.context.active_pad;
    return pressed ? input->pressed : input->buttons;
}

/* Full PRES MIPS CFG 80097A78 through 800983F0 */
void paint_menu_input(uint32 object)
{
    FUNCTION_MARKER(0x80097A78u, "PRES.BIN");
    uint32 phase = menu_flow.paint_context;
    uint32 *selection = vehicle_decals + (phase == 3u ? 1 : 0);
    VEHICLE_PAINT *paint = paint_edit;
    PAINT_PARAMETERS *parameters;
    uint8 *base_color;
    uint32 buttons, mode, choice, index;
    uint8 mixed[3];
    /* The original leaves the selection pointer undefined outside these modes */
    if (phase > 3u)
        abort();
    if (phase == 3u)
        menu_fonts.context.active_pad = 1u;
    choice = r_u32(0x800A5A08u);
    parameters = paint->parameters + (choice == 0u ? 0 : 1);
    base_color = paint->colors[choice == 0u ? 0 : 1];
    vehicle_motion[0].front_rotation += 80u;
    vehicle_motion[0].rear_rotation += 80u;
    if (object == 0x800A5A94u)
        w_u32(0x800A5A08u, 0u);
    else if (object == 0x800A5AF4u)
        w_u32(0x800A5A08u, 1u);
    else if (object == 0x800A5C34u)
    {
        w_u32(0x800A5A08u, 2u);
        vehicle_preview_logo(*selection);
    }
    buttons = pres_paint_buttons(1u);
    if ((buttons & 0x1000u) != 0u && r_u32(0x800A5A04u) == 2u)
    {
        sub_8001D01C(3u);
        menu_flow.action = 3u;
        menu_flow.next_scr = 0u;

    }
    else if ((pres_paint_buttons(1u) & 0x4008u) != 0u)
    {
        sub_8001D01C(0u);
        if (object == 0x800A5BC8u)
        {
            paint_copy(paint_edit, &paint_backup);
        }
        else if (object == 0x800A5C8Cu)
        {
            menu_flow.action = 1u;

            menu_flow.next_scr = 4u;
            w_u32(0x800A5A04u, 2u);
        }
        else
        {
            mode = r_u32(0x800A5A04u);
            if (mode == 2u)
            {
                menu_object_apply_flags(512, pres_paint_entry(r_u32(0x800A5A08u) == 2u ? 0xFFFFFFFEu : 0xFFFFFFFFu));
                w_u32(0x800A5A04u, 0u);
                if (object == 0x800A5A94u)
                    pres_paint_entry(0u)->disabled = 1u;
                else if (object == 0x800A5AF4u)
                    pres_paint_entry(1u)->disabled = 1u;
                else if (object == 0x800A5C34u)
                    pres_paint_entry(3u)->disabled = 1u;
            }
            else
            {
                menu_object_apply_flags(16, pres_paint_entry(0xFFFFFFFFu));
                menu_object_apply_flags(16, pres_paint_entry(0xFFFFFFFEu));
                w_u32(0x800A5A04u, 2u);
                if (object == 0x800A5A94u)
                    pres_paint_entry(0u)->disabled = 0u;
                else if (object == 0x800A5AF4u)
                    pres_paint_entry(1u)->disabled = 0u;
                else if (object == 0x800A5C34u)
                    pres_paint_entry(3u)->disabled = 0u;
            }
        }
    }
    choice = r_u32(0x800A5A08u);
    if (choice == 2u)
    {
        buttons = pres_paint_buttons(1u);
        if ((buttons & 0x80u) != 0u && (int32_t)*selection > 0)
        {
            sub_8001D01C(2u);
            index = *selection - 1u;
            *selection = index;
            vehicle_preview_logo(index);
        }
        else if ((pres_paint_buttons(1u) & 0x20u) != 0u && (int32_t)*selection < 47)
        {
            sub_8001D01C(2u);
            index = *selection + 1u;
            *selection = index;
            vehicle_preview_logo(index);
        }
    }
    else if (r_u32(0x800A5A04u) != 2u)
    {
        buttons = pres_paint_buttons(1u);
        if ((buttons & 0x800u) != 0u)
            w_u32(0x800A5A04u, 1u);
        if ((buttons & 0x400u) != 0u)
            w_u32(0x800A5A04u, 0u);
        buttons = pres_paint_buttons(0u);
        if ((buttons & 0x10u) != 0u)
        {
            sub_8001D01C(2u);
            mode = r_u32(0x800A5A04u);
            if (mode == 0u && (int32_t)parameters->palette_index > 0)
                parameters->palette_index = parameters->palette_index - 1u;
            else if (mode == 1u && (int32_t)parameters->fade > 0)
                parameters->fade = parameters->fade - 1u;
        }
        else if ((buttons & 0x40u) != 0u)
        {
            sub_8001D01C(2u);
            mode = r_u32(0x800A5A04u);
            if (mode == 0u && (int32_t)parameters->palette_index < 95)
                parameters->palette_index = parameters->palette_index + 1u;
            else if (mode == 1u && (int32_t)parameters->fade < 39)
                parameters->fade = parameters->fade + 1u;
        }
        else if ((buttons & 0x80u) != 0u)
        {
            sub_8001D01C(2u);
            if (r_u32(0x800A5A04u) == 1u && (int32_t)parameters->blend > 0)
                parameters->blend = parameters->blend - 1u;
        }
        else if ((buttons & 0x20u) != 0u)
        {
            sub_8001D01C(2u);
            if (r_u32(0x800A5A04u) == 1u && (int32_t)parameters->blend < 39)
                parameters->blend = parameters->blend + 1u;
        }
    }
    paint_mix_color(paint_gradient.start[1], mixed, parameters->palette_index, parameters->blend, parameters->fade);
    base_color[0] = (uint8)(mixed[0] >> 3u);
    base_color[1] = (uint8)(mixed[1] >> 3u);
    base_color[2] = (uint8)(mixed[2] >> 3u);
    paint_preview_color(base_color);
    paint = paint_edit;
    vehicle_paint_apply(0u, paint);
    if ((sint16)pres_paint_entry(3u)->disabled == 1)
    {
        index = *selection;
        if (index == 0u)
        {
            menu_object_apply_flags(16, pres_paint_entry(5u));
            menu_object_apply_flags(8, pres_paint_entry(6u));
        }
        else if (index == 47u)
        {
            menu_object_apply_flags(8, pres_paint_entry(5u));
            menu_object_apply_flags(16, pres_paint_entry(6u));
        }
        else
        {
            menu_object_apply_flags(512, pres_paint_entry(5u));
            menu_object_apply_flags(512, pres_paint_entry(6u));
        }
        menu_object_apply_flags(512, pres_paint_entry(0xFFFFFFFCu));
        menu_object_apply_flags(512, pres_paint_entry(0xFFFFFFFDu));
    }
    else
    {
        menu_object_apply_flags(16, pres_paint_entry(0xFFFFFFFCu));
        menu_object_apply_flags(16, pres_paint_entry(0xFFFFFFFDu));
        menu_object_apply_flags(16, pres_paint_entry(5u));
        menu_object_apply_flags(16, pres_paint_entry(6u));
    }
}
