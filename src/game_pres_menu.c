#include "draft_signatures.h"
#include <stdint.h>
#include <string.h>
#include <stdlib.h>


void main_menu_init(void)
{
    FUNCTION_MARKER(0x80093CC0u, "PRES.BIN");
    w_u32(0x800A31D4u, 300u);
}

void unlock_notice_menu_init(void)
{
    FUNCTION_MARKER(0x8009880Cu, "PRES.BIN");
    /* The complete original body is JR RA with a NOP delay slot */
}

/* Exact original SDK 8004D578: normal vector, RGB, NCCS and RGB2 store */


/* Full PRES CFG 800939C0 through 80093CBC */


extern void menu_font_set_color(uint32 style);
extern void menu_text_draw(uint32 font, sint32 x, sint32 y, const char *text);

static uint32 pres_message_pointer(uint32 table)
{
    return r_u32(table + game_settings.language * 4u);
}

static void pres_message_center(uint32 font, sint32 y, uint32 table)
{
    uint32 width = menu_text_measure(font, (const char *)psx_addr(pres_message_pointer(table), 1u));
    uint32 remaining = 512u - width;
    uint32 text = pres_message_pointer(table);
    sint32 x = (sint32)(remaining + (remaining >> 31)) >> 1;
    menu_text_draw(font, x, y, (const char *)psx_addr(text, 1u));
}

static void pres_message_row(sint32 y, uint32 label_table, uint32 value_word, uint32 value_table)
{
    menu_text_draw(1u, 48, y, (const char *)psx_addr(pres_message_pointer(label_table), 1u));
    menu_text_draw(1u, 216, y, (const char *)psx_addr(value_table ? pres_message_pointer(value_table) : r_u32(value_word), 1u));
}

/* Full PRES CFG 80098814 through 800991D8 */
void pres_80098814(uint32 object)
{
    uint32 mode;
    if ((int32_t)r_u32(0x80064BE0u) < 100)
    {
        menu_font_set_color(1u);
        pres_message_center(1u, 14, 0x800A6FCCu);
        menu_font_set_color(0u);
        pres_message_center(2u, 42, 0x800A6ED0u);
    }
    else
    {
        menu_font_set_color(1u);
        pres_message_center(1u, 14, 0x800A7028u);
        menu_font_set_color(0u);
        pres_message_center(2u, 84, 0x800A7064u);
    }
    menu_font_set_color(2u);
    mode = r_u32(0x80064BE0u);
    switch (mode)
    {
        case 8u:
            pres_message_row(66, 0x800A6F8Cu, 0u, 0x800A70ECu);
            pres_message_row(84, 0x800A6F8Cu, 0x800A1F30u, 0u);
            pres_message_row(102, 0x800A6F14u, 0x800A1EC8u, 0u);
            pres_message_row(120, 0x800A6F14u, 0x800A1ECCu, 0u);
            pres_message_row(138, 0x800A6F50u, 0x800A1DB0u, 0u);
            break;
        case 9u:
            pres_message_row(66, 0x800A6F8Cu, 0u, 0x800A7130u);
            pres_message_row(84, 0x800A6F8Cu, 0x800A1F34u, 0u);
            pres_message_row(102, 0x800A6F14u, 0x800A1EC4u, 0u);
            pres_message_row(120, 0x800A6F50u, 0x800A1DD0u, 0u);
            pres_message_row(138, 0x800A6F50u, 0x800A1DB4u, 0u);
            pres_message_row(156, 0x800A6F50u, 0x800A1DBCu, 0u);
            pres_message_row(174, 0x800A6F50u, 0x800A1DC8u, 0u);
            break;
        case 10u:
            pres_message_row(66, 0x800A6F8Cu, 0u, 0x800A7170u);
            pres_message_row(84, 0x800A6F50u, 0x800A1D9Cu, 0u);
            pres_message_row(102, 0x800A6F50u, 0x800A1DC4u, 0u);
            pres_message_row(120, 0x800A6F50u, 0x800A1DCCu, 0u);
            break;
        case 11u:
            menu_text_draw(1u, 48, 66, (const char *)psx_addr(pres_message_pointer(0x800A71FCu), 1u));
            pres_message_row(84, 0x800A6F14u, 0x800A1ED4u, 0u);
            break;
        case 7u:
            pres_message_row(66, 0x800A6F8Cu, 0x800A1F3Cu, 0u);
            pres_message_row(84, 0x800A6F14u, 0x800A1ED0u, 0u);
            break;
        case 108u:
            pres_message_center(1u, 102, 0x800A70A8u);
            break;
        case 109u:
            pres_message_center(1u, 102, 0x800A70ECu);
            break;
        case 110u:
            pres_message_center(1u, 102, 0x800A7130u);
            break;
        case 111u:
            pres_message_center(1u, 102, 0x800A7170u);
            break;
        case 107u:
            pres_message_center(1u, 102, 0x800A71B8u);
            break;
        default:
            break;
    }
    if (pad_inputs[0].pressed & 0x4008u)
    {
        menu_flow.action = 1u;
        sub_8001D01C(0u);
        w_u32(0x80064BE0u, 0xFFFFFFFFu);
        menu_flow.route = 4u;
        menu_flow.next_scr = 0u;
        sub_8001D01C(1u);
    }
}

static void pres_card_hide_four(void)
{
    uint32 offset;
    for (offset = 0u; offset < 4u; ++offset)
        menu_object_apply_flags(16u, menu_objects.node + (offset + menu_nav.grp[0]));
}

/* Full PRES CFG 80093D1C through 80094140 */
void pres_80093D1C(uint32 object)
{
    uint32 state;
    menu_objects.node[menu_nav.grp[1]].disabled = pad_inputs[1].type == 255u ? 1u : 0u;
    state = r_u32(0x80064BDCu);
    if (state < 3u)
    {
        /* Load once on entry without memory-card polling or its countdown */
        save_load();
        w_u32(0x80064BDCu, 3u);
        pres_card_hide_four();
    }
    if ((pad_inputs[0].pressed & 0x4008u) != 0u && menu_flow.anim_phase == 0u)
    {
        w_u32(0x80064BDCu, 3u);
        pres_card_hide_four();
        menu_flow.action = 1u;
        if (object == 0x800A2770u)
            menu_flow.next_scr = 2u;
        else if (object == 0x800A25D4u)
            menu_flow.next_scr = 7u;
        else if (object == 0x800A2658u && (sint16)menu_objects.node[menu_nav.grp[1]].disabled != 1)
            menu_flow.next_scr = 7u;
        else if (object == 0x800A26D4u)
            menu_flow.next_scr = 11u;
        sub_8001D01C(0u);
    }
}


/* Full PRES CFG 80092F64 through 80093004 */



}

extern sint32 draft_agent3_missing_8004388C(uint32 angle);
extern sint32 draft_agent3_missing_800437EC(uint32 angle);

static void paint_line_colors(uint32 line, uint32 color)
{
    uint8 *packet = (uint8 *)paint_packets.slider[line + frame_state.buffer_index];
    xport_store_u8(packet + 4u, (uint8)color);
    xport_store_u8(packet + 5u, (uint8)color);
    xport_store_u8(packet + 6u, (uint8)color);
    xport_store_u8(packet + 12u, (uint8)color);
    xport_store_u8(packet + 13u, (uint8)color);
    xport_store_u8(packet + 14u, (uint8)color);
}

/* Full PRES CFG 8009D56C through 8009DA04 */
void paint_draw_sliders(void)
{
    uint8 *frame_ot = NULL;
    FUNCTION_MARKER(0x8009D56Cu, "PRES.BIN");
    const PAINT_PARAMETERS *settings = paint_edit->parameters + (r_u32(0x800A5A08u) == 0u ? 0 : 1);
    uint32 flashing = menu_flow.frame << 3;
    uint32 color = r_u32(0x800A5A04u) == 0u ? flashing : 255u;
    uint8 *packet;
    uint32 position;
    paint_line_colors(0u, color);
    position = settings->palette_index + 72u;
    packet = (uint8 *)paint_packets.slider[0u + frame_state.buffer_index];
    frame_ot = (uint8 *)frame_state.current->ot;
    xport_store_le16(packet + 8u, 24u);
    xport_store_le16(packet + 10u, (uint16)position);
    xport_store_le16(packet + 16u, 56u);
    xport_store_le16(packet + 18u, (uint16)position);
    AddPrim(frame_ot, packet);
    color = r_u32(0x800A5A04u) == 1u ? flashing : 255u;
    paint_line_colors(1u, color);
    position = settings->fade + 128u;
    packet = (uint8 *)paint_packets.slider[1u + frame_state.buffer_index];
    frame_ot = (uint8 *)frame_state.current->ot;
    xport_store_le16(packet + 8u, 64u);
    xport_store_le16(packet + 10u, (uint16)position);
    xport_store_le16(packet + 16u, 103u);
    xport_store_le16(packet + 18u, (uint16)position);
    AddPrim(frame_ot, packet);
    paint_line_colors(2u, color);
    packet = (uint8 *)paint_packets.slider[2u + frame_state.buffer_index];
    position = settings->blend + 64u;
    xport_store_le16(packet + 8u, (uint16)position);
    xport_store_le16(packet + 10u, 128u);
    frame_ot = (uint8 *)frame_state.current->ot;
    xport_store_le16(packet + 18u, 167u);
    position = settings->blend + 64u;
    xport_store_le16(packet + 16u, (uint16)position);
    AddPrim(frame_ot, packet);
}

enum { MENU_MODE_COUNT = 5 };

static void menu_load_mode_logo(uint32 slot, uint32 selection)
{
    FUNCTION_MARKER(0x80090D44u, "PRES.BIN");
    static const uint32 offsets[MENU_MODE_COUNT] = {25532u, 51618u, 13026u, 38930u, 0u};
    RNC_RECORD record = menu_archive_record(&menu_logos, offsets, MENU_MODE_COUNT, selection);
    uint32 bytes = rnc_capacity(&record);
    uint32 image = resource_heap_alloc_guest(bytes);
    const TEXTURE_RECORD *texture;
    uint32 clut, page;
    PSX_RECT rectangle;
    uint8 *pixels = psx_addr(image, bytes);
    rnc_unpack(&record, pixels, bytes < 65536u ? bytes : 65536u);
    texture = texture_lookup(slot != 0u ? "Chase" : "Chick");
    clut = texture->clut;
    rectangle.y = (sint16)(clut >> 6u);
    rectangle.w = 256;
    rectangle.h = 1;
    rectangle.x = (sint16)((clut - ((clut >> 6u) << 6u)) << 4u);
    if (record.decoded_bytes < 544u)
        abort();
    LoadImagePSX(&rectangle, (uint32 *)(pixels + 20u));
    DrawSync(0);
    page = texture->tpage;
    rectangle.x = (sint16)((texture->u >> 1u) + ((page << 6u) & 0x3FFu));
    page = texture->tpage;
    rectangle.w = 128;
    rectangle.y = (sint16)(texture->v + ((page << 4u) & 0x100u) + ((page >> 2u) & 0x200u));
    rectangle.h = (sint16)texture->h;
    if ((uint32)rectangle.h > (record.decoded_bytes - 544u) / 256u)
        abort();
    LoadImagePSX(&rectangle, (uint32 *)(pixels + 544u));
    DrawSync(0);
    resource_heap_release_guest(image);
}

/* Full PRES MIPS CFG 80096E38 through 80096EC8 */
void pres_80096E38(void)
{
    uint32 selection;
    if ((int32_t)game_selection.mode >= 5)
        game_selection.mode = 0u;
    selection = game_selection.mode;
    w_u32(0x800A5158u, r_u32(0x800A1F2Cu + selection * 4u));
    menu_load_mode_logo(0u, selection);
    selection = game_selection.mode;
    if (selection != MENU_MODE_COUNT - 1u)
        menu_load_mode_logo(1u, selection + 1u);
    w_u32(0x800AD6B0u, 0u);
}

static MENU_OBJECT *pres_mode_preview_entry(uint32 index)
{
    return menu_objects.node + (menu_nav.grp[0] + index);
}

static void pres_mode_slide(uint32 direction)
{
    uint32 toggle = r_u32(0x800AD6B0u);
    MENU_OBJECT *entry = pres_mode_preview_entry(toggle == 0u ? 4u : 2u);
    MENU_OBJECT_DESC *node = entry->desc;
    uint32 index, packed;
    uint32 shift = direction == 0xFFFFFFFFu ? 512u : 0u - 512u;
    node->pos[0] = direction == 0xFFFFFFFFu ? 0x0002FEFFu : 0x000202FFu;
    menu_load_mode_logo(toggle == 0u ? 1u : 0u, game_selection.mode + direction);
    for (index = 2u; index <= 4u; index += 2u)
    {
        entry = pres_mode_preview_entry(index);
        node = entry->desc;
        entry->phase[0] = 0u;
        node->start[0] = node->pos[0];
        node = entry->desc;
        packed = node->pos[0];
        node->pos[0] = (packed & 0xFFFF0000u) | ((packed + shift) & 0xFFFFu);
    }
    toggle = r_u32(0x800AD6B0u);
    w_u32(0x800AD6B0u, toggle == 0u ? 1u : 0u);
    game_selection.mode = game_selection.mode + direction;
}

/* Full PRES MIPS CFG 80096ECC through 80097488 */
void pres_80096ECC(uint32 object)
{
    uint32 buttons = pad_inputs[0].pressed;
    uint32 selected;
    if ((buttons & 0x1000u) != 0u)
    {
        sub_8001D01C(3u);
        menu_flow.next_scr = 0u;
        menu_flow.action = 3u;
    }
    else if ((buttons & 0x4008u) != 0u && unlocks.mode_locked[game_selection.mode] != 1u)
    {
        sub_8001D01C(0u);
        menu_flow.action = 1u;
        menu_flow.next_scr = 3u;
        sub_8001D01C(1u);
    }
    else if (pres_mode_preview_entry(2u)->phase[0] == 4096u)
    {
        if ((pad_inputs[0].pressed & 0x80u) != 0u && (int32_t)game_selection.mode > 0)
        {
            sub_8001D01C(2u);
            pres_mode_slide(0xFFFFFFFFu);
        }
        else if ((pad_inputs[0].pressed & 0x20u) != 0u && (int32_t)game_selection.mode < (int32_t)(MENU_MODE_COUNT - 1u))
        {
            sub_8001D01C(2u);
            pres_mode_slide(1u);
        }
    }
    selected = game_selection.mode;
    if (selected == 0u)
    {
        menu_object_apply_flags(16, pres_mode_preview_entry(0u));
        menu_object_apply_flags(8, pres_mode_preview_entry(1u));
    }
    else if (selected == MENU_MODE_COUNT - 1u)
    {
        menu_object_apply_flags(8, pres_mode_preview_entry(0u));
        menu_object_apply_flags(16, pres_mode_preview_entry(1u));
    }
    else
    {
        menu_object_apply_flags(512, pres_mode_preview_entry(0u));
        menu_object_apply_flags(512, pres_mode_preview_entry(1u));
    }
    selected = game_selection.mode;
    w_u32(0x800A5158u, r_u32(0x800A1F2Cu + selected * 4u));
    menu_object_apply_flags(unlocks.mode_locked[selected] == 0u ? 16 : 8, (menu_objects.node + menu_nav.grp[1]));
}
