#include "draft_signatures.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern void menu_font_set_color(uint32 style);
extern void menu_text_draw(uint32 font, sint32 x, sint32 y, const char *text);

/* These initializers are original JR RA and NOP leaves */
void pres_80094144(void)
{
}

void pres_80094238(void)
{
}

void pres_8009748C(void)
{
}

void pres_800983F4(void)
{
}

void pres_800991DC(void)
{
}

void pres_8009B270(void)
{
}

void pres_800983FC(uint32 object)
{
}

void pres_8009414C(uint32 object)
{
    uint32 language;
    if (!(pad_inputs[0].pressed & 0x4000u))
        return;
    menu_flow.action = 1u;
    if (object == 0x800A31E8u)
        language = 0u;
    else if (object == 0x800A3220u)
        language = 1u;
    else if (object == 0x800A325Cu)
        language = 2u;
    else if (object == 0x800A3294u)
        language = 3u;
    else if (object == 0x800A32CCu)
        language = 4u;
    else
        language = ~0u;
    if (language != ~0u)
    {
        game_settings.language = language;
        game_selection.language = language;
    }
    sub_8001D01C(0u);
    menu_flow.route = 4u;
    menu_flow.next_scr = 0u;
    w_u32(0x80064BE4u, 1u);
}

void pres_80094240(uint32 object)
{
    uint32 buttons = pad_inputs[0].pressed, menu;
    if (buttons & 0x1000u)
    {
        menu_flow.action = 3u;
        menu_flow.next_scr = 0u;
        sub_8001D01C(3u);
        return;
    }
    if (!(buttons & 0x4008u) || menu_flow.anim_phase)
        return;
    menu_flow.action = 1u;
    if (object == 0x800A35A0u)
        menu = 5u;
    else if (object == 0x800A3548u)
        menu = 6u;
    else if (object == 0x800A34C8u)
        menu = 19u;
    else if (object == 0x800A364Cu)
        menu = 8u;
    else if (object == 0x800A36E0u)
        menu = 20u;
    else if (object == 0x800A3798u)
        menu = 18u;
    else
        menu = ~0u;
    if (menu != ~0u)
        menu_flow.next_scr = menu;
    sub_8001D01C(0u);
}

void pres_80097494(uint32 object)
{
    if (pad_inputs[0].pressed & 0x1000u)
    {
        sub_8001D01C(3u);
        menu_flow.action = 3u;
        menu_flow.next_scr = 2u;
    }
    if (pad_inputs[0].pressed & 0x4000u)
    {
        sub_8001D01C(0u);
        if (object == 0x800A5674u)
        {
            w_u32(0x80064BE8u, 1u);
            menu_flow.anim_phase = 1u;
            menu_flow.action = 7u;
        }
    }
}

void pres_800991E4(uint32 object)
{
    uint32 buttons = pad_inputs[0].pressed;
    if (buttons & 0x1000u)
    {
        sub_8001D01C(3u);
        menu_flow.next_scr = 12u;
        menu_flow.action = 3u;
    }
    else if (buttons & 0x4008u)
    {
        sub_8001D01C(0u);
        menu_flow.action = 7u;
        menu_flow.next_scr = 3u;
        sub_8001D01C(1u);
    }
}


void pres_8009B278(uint32 object)
{
    if (records_menu_update())
        menu_flow.next_scr = 2u;
}

static uint32 pres_calibration_detect(uint32 port)
{
    uint32 waited = 0;
    for (;;)
    {
        uint32 state = PadGetStatePSX(port << 4);
        if (state == 6 || waited >= 31)
            break;
        VSync(0);
        ++waited;
    }
    if (waited >= 30)
        return 0;
    return PadInfoMode((sint32)(port << 4), 2, 0) != 0;
}

static PAD_SETTINGS calibration_backup[2];
static sint16 calibration_done;

static void pres_calibration_initialize(void)
{
    calibration_done = 0;
    pad_settings[0].stage = 0;
    pad_settings[1].stage = 0;
    pad_settings[0].mode_available = (sint16)pres_calibration_detect(0);
    pad_settings[1].mode_available = (sint16)pres_calibration_detect(1);
    calibration_backup[0] = pad_settings[0];
    calibration_backup[1] = pad_settings[1];
}

static void calibration_refresh_type(uint32 port)
{
    FUNCTION_MARKER(0x8008B9C8u, "PRES.BIN");
    const uint32 *type_address = &pad_inputs[port].type;
    PAD_SETTINGS *cfg = pad_settings + port;
    uint32 kind = *type_address, detected;
    if ((kind == 0x5000 || kind == 0x7000 || kind == 0x4000 || kind == 0x2000) && kind != cfg->preset_pad_type)
    {
        draft_agent1_missing_diagnostic("%s", (const char *)psx_addr(0x800A1C34, 0));
        kind = *type_address;
        (cfg->deadzone = (sint16)(uint16)(4));
        (cfg->sensitivity = (sint16)(uint16)(4));
        (cfg->vibration = (sint16)(uint16)(1));
        (cfg->axis_center = (sint16)(uint16)(128));
        (cfg->preset = (sint16)(uint16)(0));
        (cfg->stage = (sint16)(uint16)(0));
        (cfg->axis_min = (sint16)(uint16)(0));
        (cfg->axis_max = (sint16)(uint16)(255));
        (cfg->preset_pad_type = (kind));
    }
    kind = *type_address;
    if (kind == cfg->detected_pad_type)
        return;
    (cfg->pad_type = (kind));
    detected = pres_calibration_detect(port);
    kind = *type_address;
    (cfg->mode_available = (sint16)(uint16)(detected));
    (cfg->detected_pad_type = (kind));
    kind = cfg->pad_type;
    if (kind != 0x2000 && kind != 0x7000 && kind != 0x5000)
        (cfg->stage = (sint16)(uint16)(0));
}

static void calibration_digital_input(uint32 port)
{
    FUNCTION_MARKER(0x8008D274u, "PRES.BIN");
    sint32 limit = (sint16)port == 0 ? 2 : 1;
    PAD_SETTINGS *cfg = pad_settings + (sint16)port;
    const uint16 *buttons = &pad_inputs[(sint16)port].pressed;
    if (!cfg->mode_available)
        --limit;
    if ((*buttons & 0x10) && cfg->sel_row > 0)
    {
        (cfg->sel_row = (sint16)(uint16)(((uint16)cfg->sel_row) - 1));
        sub_8001D01C(2);
    }
    if ((*buttons & 0x40) && cfg->sel_row < limit)
    {
        (cfg->sel_row = (sint16)(uint16)(((uint16)cfg->sel_row) + 1));
        sub_8001D01C(2);
    }
    if (cfg->sel_row < 0)
        (cfg->sel_row = (sint16)(uint16)(0));
    if (cfg->sel_row > limit)
        (cfg->sel_row = (sint16)(uint16)((uint32)limit));
    if (*buttons & 0x20)
    {
        if (cfg->mode_available == 1)
        {
            if (!cfg->sel_row && cfg->vibration != 1)
            {
                (cfg->vibration = (sint16)(uint16)(((uint16)cfg->vibration) + 1));
                sub_8001D01C(2);
            }
            if (cfg->sel_row == 1 && cfg->preset < 4)
            {
                (cfg->preset = (sint16)(uint16)(((uint16)cfg->preset) + 1));
                sub_8001D01C(2);
            }
        }
        else if (!cfg->sel_row && cfg->preset < 4)
        {
            (cfg->preset = (sint16)(uint16)(((uint16)cfg->preset) + 1));
            sub_8001D01C(2);
        }
    }
    if (*buttons & 0x80)
    {
        if (cfg->mode_available == 1)
        {
            if (!cfg->sel_row && cfg->vibration)
            {
                (cfg->vibration = (sint16)(uint16)(((uint16)cfg->vibration) - 1));
                sub_8001D01C(2);
            }
            if (cfg->sel_row == 1 && cfg->preset > 0)
            {
                (cfg->preset = (sint16)(uint16)(((uint16)cfg->preset) - 1));
                sub_8001D01C(2);
            }
        }
        else if (!cfg->sel_row && cfg->preset > 0)
        {
            (cfg->preset = (sint16)(uint16)(((uint16)cfg->preset) - 1));
            sub_8001D01C(2);
        }
    }
    if (cfg->sel_row == limit && (*buttons & 0x4000))
        (calibration_done = 1);
}

static uint32 pres_calibration_message(uint32 table)
{
    return r_u32(table + game_settings.language * 4);
}

static uint32 pres_calibration_label(sint32 index)
{
    return index < 0 ? 0x800A1C28 : pres_calibration_message(0x800A0668 + (uint32)index * 20);
}

static sint32 pres_calibration_width(const char *text)
{
    uint32 width = 0, index;
    for (index = 0; (sint32)index < (sint32)(uint32)strlen(text); ++index)
        width += ((const uint8 *)&menu_fonts)[16u + (((uint8)text[index] - 32) & 255)];
    return (sint16)width;
}

static void pres_calibration_text_columns(uint32 first, uint32 second)
{
    menu_font.tab_stop = second;
    menu_font.second_column = first;
}

static void pres_calibration_digital_labels(uint32 port)
{
    PAD_SETTINGS *cfg = pad_settings + port;
    sint32 row = 0, x = (sint32)(port * 224 + 40);
    char text[128];
    menu_font_set_color(0);
    if (cfg->mode_available == 1)
    {
        menu_font_set_color(cfg->sel_row == 0);
        menu_text_draw(0, x, row * 10 + 48, (const char *)psx_addr(pres_calibration_message(0x800A07BC), 1u));
        ++row;
    }
    menu_font_set_color(cfg->sel_row == row);
    menu_text_draw(0, x, row * 10 + 48, (const char *)psx_addr(pres_calibration_message(0x800A07D0), 1u));
    ++row;
    if (!port)
    {
        menu_font_set_color(cfg->sel_row == row);
        menu_text_draw(0, x, row * 10 + 48, (const char *)psx_addr(pres_calibration_message(0x800A0C44), 1u));
        ++row;
    }
    row = 0;
    if (cfg->mode_available == 1)
    {
        menu_font_set_color(cfg->sel_row == 0);
        menu_text_draw(0, (sint32)(port * 224 + 220), 48, (const char *)psx_addr(pres_calibration_label(cfg->vibration + 20), 1u));
        ++row;
    }
    menu_font_set_color(cfg->sel_row == row);
    snprintf(text, sizeof(text), (const char *)psx_addr(0x800A1C74, 1), cfg->preset + 1);
    menu_text_draw(0, (sint32)(port * 224 + 220), row * 10 + 48, text);
    menu_font_set_color(2);
}

static void pres_calibration_digital(uint32 port)
{
    PAD_SETTINGS *cfg = pad_settings + port;
    uint32 index;
    char text[128];
    calibration_digital_input(port);
    pres_calibration_digital_labels(port);
    pres_calibration_text_columns(0, port * 224 + 116);
    if (cfg->preset < 0 || cfg->preset >= 5)
    {
        xport_message_error("Demolition Racer: controller", "Invalid controller preset");
        abort();
    }
    for (index = 0; index < 8; ++index)
    {
        sint32 length = (sint16)snprintf(text, sizeof(text), (const char *)psx_addr(0x800A1C70, 1));
        sint32 mapped;
        snprintf(text + length, sizeof(text) - (size_t)length, (const char *)psx_addr(pres_calibration_label((sint32)index + 2), 1));
        menu_text_draw(0, (sint32)(port * 224 + 40), (sint32)(index * 9 + 108), text);
        mapped = pad_digital_keys[index][cfg->preset] - 140;
        menu_text_draw(0, (sint32)(port * 224 + 124), (sint32)(index * 9 + 108), (const char *)psx_addr(pres_calibration_label(mapped), 1u));
    }
}

static void pres_calibration_center(uint32 port, sint32 y, const char *text)
{
    sint32 remaining = 256 - pres_calibration_width(text);
    sint32 half = (remaining + (sint32)((uint32)remaining >> 31)) >> 1;
    menu_text_draw(0, (sint32)(port * 256) + half, y, text);
}

static void pres_calibration_analog_input(uint32 port)
{
    PAD_SETTINGS *cfg = pad_settings + port;
    const uint16 *buttons = &pad_inputs[port].pressed;
    sint32 limit = port == 0 ? 4 : 3;
    if ((*buttons & 0x10) && cfg->sel_row > 0)
    {
        (cfg->sel_row = (sint16)(uint16)(((uint16)cfg->sel_row) - 1));
        sub_8001D01C(2);
    }
    if ((*buttons & 0x40) && cfg->sel_row < limit)
    {
        (cfg->sel_row = (sint16)(uint16)(((uint16)cfg->sel_row) + 1));
        sub_8001D01C(2);
    }
    if (cfg->sel_row < 0)
        (cfg->sel_row = (sint16)(uint16)(0));
    if (cfg->sel_row > limit)
        (cfg->sel_row = (sint16)(uint16)((uint32)limit));
    if (*buttons & 0x20)
    {
        switch (cfg->sel_row)
        {
            case 0:
                if (cfg->deadzone < 8)
                {
                    (cfg->deadzone = (sint16)(uint16)(((uint16)cfg->deadzone) + 1));
                    sub_8001D01C(2);
                }
                break;
            case 1:
                if (cfg->sensitivity < 8)
                {
                    (cfg->sensitivity = (sint16)(uint16)(((uint16)cfg->sensitivity) + 1));
                    sub_8001D01C(2);
                }
                break;
            case 2:
                if (cfg->mode_available == 1 && cfg->vibration != 1)
                {
                    (cfg->vibration = (sint16)(uint16)(((uint16)cfg->vibration) + 1));
                    sub_8001D01C(2);
                }
                break;
            case 3:
                if (cfg->preset < 4)
                {
                    sub_8001D01C(2);
                    (cfg->preset = (sint16)(uint16)(((uint16)cfg->preset) + 1));
                }
                break;
        }
    }
    if (*buttons & 0x80)
    {
        switch (cfg->sel_row)
        {
            case 0:
                if (cfg->deadzone > 0)
                {
                    (cfg->deadzone = (sint16)(uint16)(((uint16)cfg->deadzone) - 1));
                    sub_8001D01C(2);
                }
                break;
            case 1:
                if (cfg->sensitivity > 0)
                {
                    (cfg->sensitivity = (sint16)(uint16)(((uint16)cfg->sensitivity) - 1));
                    sub_8001D01C(2);
                }
                break;
            case 2:
                if (cfg->mode_available == 1 && cfg->vibration)
                {
                    (cfg->vibration = (sint16)(uint16)(((uint16)cfg->vibration) - 1));
                    sub_8001D01C(2);
                }
                break;
            case 3:
                if (cfg->preset > 0)
                {
                    (cfg->preset = (sint16)(uint16)(((uint16)cfg->preset) - 1));
                    sub_8001D01C(2);
                }
                break;
        }
    }
    if (!cfg->mode_available && cfg->sel_row == 2 && (*buttons & 0x4000))
        (cfg->stage = (sint16)(uint16)(1));
    if (cfg->sel_row == limit && (*buttons & 0x4000))
        (calibration_done = 1);
}

static void pres_calibration_analog_labels(uint32 port)
{
    PAD_SETTINGS *cfg = pad_settings + port;
    sint32 x = (sint32)(port * 224 + 40), right = (sint32)(port * 224 + 220);
    char text[128];
    menu_font_set_color(cfg->sel_row == 0);
    menu_text_draw(0, x, 48, (const char *)psx_addr(pres_calibration_message(0x800A0780), 1u));
    menu_font_set_color(cfg->sel_row == 1);
    menu_text_draw(0, x, 58, (const char *)psx_addr(pres_calibration_message(0x800A0794), 1u));
    menu_font_set_color(cfg->sel_row == 2);
    menu_text_draw(0, x, 68, (const char *)psx_addr(pres_calibration_message(cfg->mode_available == 0 ? 0x800A07A8 : 0x800A07BC), 1u));
    menu_font_set_color(cfg->sel_row == 3);
    menu_text_draw(0, x, 78, (const char *)psx_addr(pres_calibration_message(0x800A07D0), 1u));
    if (!port)
    {
        menu_font_set_color(cfg->sel_row == 4);
        menu_text_draw(0, x, 88, (const char *)psx_addr(pres_calibration_message(0x800A0C44), 1u));
    }
    menu_font_set_color(cfg->sel_row == 0);
    snprintf(text, sizeof(text), (const char *)psx_addr(0x800A1C64, 1), cfg->deadzone + 1);
    menu_text_draw(0, right, 48, text);
    menu_font_set_color(cfg->sel_row == 1);
    snprintf(text, sizeof(text), (const char *)psx_addr(0x800A1C68, 1), cfg->sensitivity + 1);
    menu_text_draw(0, right, 58, text);
    if (cfg->mode_available == 1)
    {
        menu_font_set_color(cfg->sel_row == 2);
        menu_text_draw(0, right, 68, (const char *)psx_addr(pres_calibration_label(cfg->vibration + 20), 1u));
    }
    menu_font_set_color(cfg->sel_row == 3);
    snprintf(text, sizeof(text), (const char *)psx_addr(0x800A1C6C, 1), cfg->preset + 1);
    menu_text_draw(0, right, 78, text);
    menu_font_set_color(0);
}

static void pres_calibration_analog(uint32 port)
{
    PAD_SETTINGS *cfg = pad_settings + port;
    uint32 index;
    const uint32 *axis = &pad_inputs[port].steering;
    sint32 x = (sint32)(port * 224 + 40), center;
    sint32 stage = cfg->stage;
    char text[128];
    if (stage == 0)
    {
        pres_calibration_analog_input(port);
        pres_calibration_analog_labels(port);
        pres_calibration_text_columns(0, port * 224 + 116);
        if (cfg->preset < 0 || cfg->preset >= 5)
        {
            xport_message_error("Demolition Racer: controller", "Invalid controller preset");
            abort();
        }
        for (index = 0; index < 8; ++index)
        {
            sint32 length = (sint16)snprintf(text, sizeof(text), (const char *)psx_addr(0x800A1C60, 1));
            sint32 mapped;
            snprintf(text + length, sizeof(text) - (size_t)length, (const char *)psx_addr(pres_calibration_label((sint32)index + 2), 1));
            menu_text_draw(0, x, (sint32)(index * 9 + 108), text);
            mapped = (sint16)pad_analog_keys[index][cfg->preset] - 140;
            menu_text_draw(0, x + 84, (sint32)(index * 9 + 108), (const char *)psx_addr(pres_calibration_label(mapped), 1u));
        }
    }
    else if (stage == 1)
    {
        menu_text_draw(0, x, 48, (const char *)psx_addr(pres_calibration_message(0x800A0820), 1u));
        menu_text_draw(0, x, 58, (const char *)psx_addr(pres_calibration_message(0x800A0834), 1u));
        if (pad_inputs[port].pressed & 8)
        {
            (cfg->stage = (sint16)(uint16)(2));
            (cfg->axis_center = (sint16)(uint16)(*axis));
            center = cfg->axis_center;
            if (center < 48)
                center = 48;
            else if (center > 208)
                center = 208;
            (cfg->axis_center = (sint16)(uint16)((uint32)center));
            (cfg->axis_max = (sint16)(uint16)(((uint16)cfg->axis_center) + 32));
            (cfg->axis_min = (sint16)(uint16)(((uint16)cfg->axis_center) - 32));
        }
    }
    else if (stage == 2)
    {
        menu_text_draw(0, x, 48, (const char *)psx_addr(pres_calibration_message(0x800A0848), 1u));
        menu_text_draw(0, x, 58, (const char *)psx_addr(pres_calibration_message(0x800A085C), 1u));
        menu_text_draw(0, x, 68, (const char *)psx_addr(pres_calibration_message(0x800A0870), 1u));
        if (cfg->axis_max < (sint32)*axis)
            (cfg->axis_max = (sint16)(uint16)(*axis));
        if ((sint32)*axis < cfg->axis_min)
            (cfg->axis_min = (sint16)(uint16)(*axis));
        if (pad_inputs[port].pressed & 8)
            (cfg->stage = (sint16)(uint16)(0));
    }
}

static void pres_calibration_steering_input(uint32 port)
{
    PAD_SETTINGS *cfg = pad_settings + port;
    const uint16 *buttons = &pad_inputs[port].pressed;
    sint32 limit = port == 0 ? 4 : 3;
    if ((*buttons & 0x10) && cfg->sel_row > 0)
    {
        (cfg->sel_row = (sint16)(uint16)(((uint16)cfg->sel_row) - 1));
        sub_8001D01C(2);
    }
    if ((*buttons & 0x40) && cfg->sel_row < limit)
    {
        (cfg->sel_row = (sint16)(uint16)(((uint16)cfg->sel_row) + 1));
        sub_8001D01C(2);
    }
    if (cfg->sel_row < 0)
        (cfg->sel_row = (sint16)(uint16)(0));
    if (cfg->sel_row > limit)
        (cfg->sel_row = (sint16)(uint16)((uint32)limit));
    if (*buttons & 0x20)
    {
        switch (cfg->sel_row)
        {
            case 0:
                if (cfg->deadzone < 8)
                {
                    (cfg->deadzone = (sint16)(uint16)(((uint16)cfg->deadzone) + 1));
                    sub_8001D01C(2);
                }
                break;
            case 1:
                if (cfg->sensitivity < 8)
                {
                    (cfg->sensitivity = (sint16)(uint16)(((uint16)cfg->sensitivity) + 1));
                    sub_8001D01C(2);
                }
                break;
            case 3:
                if (cfg->preset < 4)
                {
                    (cfg->preset = (sint16)(uint16)(((uint16)cfg->preset) + 1));
                    sub_8001D01C(2);
                }
                break;
        }
    }
    if (*buttons & 0x80)
    {
        switch (cfg->sel_row)
        {
            case 0:
                if (cfg->deadzone > 0)
                {
                    (cfg->deadzone = (sint16)(uint16)(((uint16)cfg->deadzone) - 1));
                    sub_8001D01C(2);
                }
                break;
            case 1:
                if (cfg->sensitivity > 0)
                {
                    (cfg->sensitivity = (sint16)(uint16)(((uint16)cfg->sensitivity) - 1));
                    sub_8001D01C(2);
                }
                break;
            case 3:
                if (cfg->preset > 0)
                {
                    (cfg->preset = (sint16)(uint16)(((uint16)cfg->preset) - 1));
                    sub_8001D01C(2);
                }
                break;
        }
    }
    if (cfg->sel_row == 2 && (*buttons & 0x4000))
        (cfg->stage = (sint16)(uint16)(1));
    if (cfg->sel_row == limit && (*buttons & 0x4000))
        (calibration_done = 1);
}

static void pres_calibration_steering_labels(uint32 port)
{
    PAD_SETTINGS *cfg = pad_settings + port;
    sint32 x = (sint32)(port * 224 + 40), right = (sint32)(port * 224 + 220);
    char text[128];
    menu_font_set_color(cfg->sel_row == 0);
    menu_text_draw(0, x, 48, (const char *)psx_addr(pres_calibration_message(0x800A0780), 1u));
    menu_font_set_color(cfg->sel_row == 1);
    menu_text_draw(0, x, 58, (const char *)psx_addr(pres_calibration_message(0x800A0794), 1u));
    menu_font_set_color(cfg->sel_row == 2);
    menu_text_draw(0, x, 68, (const char *)psx_addr(pres_calibration_message(0x800A07A8), 1u));
    menu_font_set_color(cfg->sel_row == 3);
    menu_text_draw(0, x, 78, (const char *)psx_addr(pres_calibration_message(0x800A07D0), 1u));
    if (!port)
    {
        menu_font_set_color(cfg->sel_row == 4);
        menu_text_draw(0, x, 88, (const char *)psx_addr(pres_calibration_message(0x800A0C44), 1u));
    }
    menu_font_set_color(cfg->sel_row == 0);
    snprintf(text, sizeof(text), (const char *)psx_addr(0x800A1C7C, 1), cfg->deadzone + 1);
    menu_text_draw(0, right, 48, text);
    menu_font_set_color(cfg->sel_row == 1);
    snprintf(text, sizeof(text), (const char *)psx_addr(0x800A1C80, 1), cfg->sensitivity + 1);
    menu_text_draw(0, right, 58, text);
    menu_font_set_color(cfg->sel_row == 3);
    snprintf(text, sizeof(text), (const char *)psx_addr(0x800A1C84, 1), cfg->preset + 1);
    menu_text_draw(0, right, 78, text);
    menu_font_set_color(0);
}

static void pres_calibration_steering(uint32 port)
{
    PAD_SETTINGS *cfg = pad_settings + port;
    uint32 index;
    const uint32 *axis = &pad_inputs[port].steering;
    sint32 x = (sint32)(port * 224 + 40), center;
    sint32 stage = cfg->stage;
    char text[128];
    if (stage == 0)
    {
        pres_calibration_steering_input(port);
        pres_calibration_steering_labels(port);
        pres_calibration_text_columns(0, port * 224 + 116);
        if (cfg->preset < 0 || cfg->preset >= 5)
        {
            xport_message_error("Demolition Racer: controller", "Invalid controller preset");
            abort();
        }
        for (index = 0; index < 8; ++index)
        {
            sint32 length = (sint16)snprintf(text, sizeof(text), (const char *)psx_addr(0x800A1C78, 1));
            sint32 mapped;
            snprintf(text + length, sizeof(text) - (size_t)length, (const char *)psx_addr(pres_calibration_label((sint32)index + 2), 1));
            menu_text_draw(0, x, (sint32)(index * 9 + 108), text);
            mapped = (sint16)pad_steering_keys[index][cfg->preset] - 140;
            menu_text_draw(0, x + 84, (sint32)(index * 9 + 108), (const char *)psx_addr(pres_calibration_label(mapped), 1u));
        }
    }
    else if (stage == 1)
    {
        menu_text_draw(0, x, 48, (const char *)psx_addr(pres_calibration_message(0x800A0BE0), 1u));
        menu_text_draw(0, x, 58, (const char *)psx_addr(pres_calibration_message(0x800A0BF4), 1u));
        if (pad_inputs[port].pressed & 8)
        {
            (cfg->stage = (sint16)(uint16)(2));
            (cfg->axis_center = (sint16)(uint16)(*axis));
            center = cfg->axis_center;
            if (center < 48)
                center = 48;
            else if (center > 208)
                center = 208;
            (cfg->axis_center = (sint16)(uint16)((uint32)center));
            (cfg->axis_max = (sint16)(uint16)(((uint16)cfg->axis_center) + 32));
            (cfg->axis_min = (sint16)(uint16)(((uint16)cfg->axis_center) - 32));
        }
    }
    else if (stage == 2)
    {
        menu_text_draw(0, x, 48, (const char *)psx_addr(pres_calibration_message(0x800A0C08), 1u));
        menu_text_draw(0, x, 58, (const char *)psx_addr(pres_calibration_message(0x800A0C1C), 1u));
        if (cfg->axis_max < (sint32)*axis)
            (cfg->axis_max = (sint16)(uint16)(*axis));
        if ((sint32)*axis < cfg->axis_min)
            (cfg->axis_min = (sint16)(uint16)(*axis));
        if (pad_inputs[port].pressed & 8)
            (cfg->stage = (sint16)(uint16)(0));
    }
}

static void pres_calibration_render(void)
{
    uint32 port;
    char text[128];
    for (port = 0; port < 2; ++port)
    {
        sint32 length;
        uint32 kind;
        menu_font_set_color(3);
        length = (sint16)snprintf(text, sizeof(text), (const char *)psx_addr(pres_calibration_message(0x800A067C), 1));
        snprintf(text + length, sizeof(text) - (size_t)length, (const char *)psx_addr(0x800A1C5C, 1), port + 1);
        pres_calibration_center(port, 16, text);
        kind = pad_inputs[port].type;
        if (kind == 0x5000 || kind == 0x7000)
            pres_calibration_analog(port);
        else if (kind == 0x4000)
            pres_calibration_digital(port);
        else if (kind == 0x2000)
        {
            pres_calibration_steering(port);
            snprintf(text, sizeof(text), (const char *)psx_addr(pres_calibration_message(0x800A0C58), 1));
            pres_calibration_center(port, 28, text);
        }
        else
        {
            snprintf(text, sizeof(text), (const char *)psx_addr(pres_calibration_message(0x800A0668), 1));
            pres_calibration_center(port, 28, text);
        }
    }
}

static uint32 pres_calibration_update(void)
{
    calibration_refresh_type(0);
    calibration_refresh_type(1);
    pres_calibration_render();
    (pad_calibrated_type[0] = pad_inputs[0].type);
    (pad_calibrated_type[1] = pad_inputs[1].type);
    if (calibration_done == 1)
        sub_8001D01C(2);
    return (uint32)(sint32)calibration_done;
}

void pres_8009B2A8(void)
{
    pres_calibration_initialize();
}

void pres_8009B2C8(uint32 object)
{
    if (pres_calibration_update())
        menu_flow.next_scr = 2u;
    (pad_vibration[0] = (uint32)(sint32)pad_settings[0].vibration);
    (pad_vibration[1] = (uint32)(sint32)pad_settings[1].vibration);
}
