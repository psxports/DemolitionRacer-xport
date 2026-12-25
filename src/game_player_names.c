#include "draft_signatures.h"
#include <stdint.h>
#include <string.h>

char player_names[2][10];
PLAYER_NAME_EDIT player_name_edits[2];
PLAYER_NAME_EDIT *active_name_edit;


/* Full PRES MIPS CFG 8009A4A4 through 8009A8C8 */
void player_name_menu_init(void)
{
    FUNCTION_MARKER(0x8009A4A4u, "PRES.BIN");
    uint32 state = menu_flow.name_target;
    uint32 buffer = game_selection.language * 4u;
    const char *source;
    uint32 texture, index;
    if (state == 1u)
    {
        texture = r_u32(0x800A8508u + buffer);
        source = player_names[1];
        active_name_edit = player_name_edits + 1;
    }
    else
    {
        texture = r_u32((state == 0u ? 0x800A8470u : 0x800A8404u) + buffer);
        source = player_names[0];
        active_name_edit = player_name_edits + 0;
    }
    w_u32(0x800A8384u + buffer, texture);
    active_name_edit->cursor = 0u;
    for (index = 0u; index < 8u; ++index)
        w_u8(r_u32(0x800A9488u + index * 4u), index == 0u ? 65u : 32u);
    for (index = 0u; index < 8u; ++index)
        w_u32(0x800A80D4u + index * 68u + game_selection.language * 4u, r_u32(0x800A9488u + index * 4u));
    if ((uint8)source[0] == 0u)
    {
        for (index = 0u; index < 8u; ++index)
            active_name_edit->text[index] = (char)(32u);
        menu_nav.sel = 0u;
        menu_nav.prev = 0u;
        return;
    }
    while ((uint8)source[active_name_edit->cursor] != 0u)
    {
        uint32 *cursor_pointer = &active_name_edit->cursor;
        uint32 cursor = *cursor_pointer;
        uint32 node, text;
        if ((int32_t)cursor >= 8)
            break;
        node = menu_objects.desc[(menu_nav.grp[1]+cursor)].content.text_ref;
        text = r_u32(node + game_selection.language * 4u + 8u);
        w_u8(text, (uint8)source[cursor]);
        cursor_pointer = &active_name_edit->cursor;
        cursor = *cursor_pointer;
        menu_objects.node[menu_nav.grp[0] + cursor].desc->content.gradient = name_cell_active;
        *cursor_pointer = *cursor_pointer + 1u;
    }
    menu_nav.sel = 29u;
    menu_nav.prev = 29u;
}

static void pres_name_fill_empty(void)
{
    uint32 index;
    for (index = 0u; index < 8u; ++index)
    {
        char *byte = active_name_edit->text + index;
        if (*byte == 0)
            *byte = ' ';
    }
}

static MENU_OBJECT *pres_name_descriptor(uint32 base, uint32 cursor)
{
    return menu_objects.node + (base + cursor);
}

static uint32 pres_name_text(uint32 cursor)
{
    uint32 node = menu_objects.desc[(menu_nav.grp[1]+cursor)].content.text_ref;
    return r_u32(node + game_selection.language * 4u + 8u);
}

/* Full PRES MIPS CFG 8009A8CC through 8009AE04 */
void player_name_menu_input(uint32 object)
{
    FUNCTION_MARKER(0x8009A8CCu, "PRES.BIN");
    uint8 characters[31];
    uint32 buttons, cursor;
    uint32 *cursor_pointer;
    uint8 character;
    memcpy(characters, psx_addr(0x800A94F0u, 31u), 31u);
    if (menu_flow.name_target == 1u)
        menu_fonts.context.active_pad = 1u;
    buttons = pad_inputs[menu_fonts.context.active_pad].pressed;
    if ((buttons & 0x1000u) != 0u)
    {
        sub_8001D01C(3u);
        pres_name_fill_empty();
        menu_flow.action = 3u;
        menu_flow.next_scr = 0u;
        return;
    }
    if ((buttons & 0x4000u) != 0u)
    {
        sub_8001D01C(0u);
        character = characters[menu_nav.sel];
        if (character == 'b')
        {
            pres_name_fill_empty();
            menu_flow.action = 1u;
            menu_flow.next_scr = 0u;
            sub_8001D01C(1u);
            return;
        }
        cursor_pointer = &active_name_edit->cursor;
        cursor = *cursor_pointer;
        if (character == 'a' && cursor == 8u)
        {
            *cursor_pointer = 7u;
            active_name_edit->text[active_name_edit->cursor] = (char)(32u);
        }
        else if (character != 'a' && (int32_t)cursor < 8)
        {
            menu_object_apply_flags(0x200, pres_name_descriptor(menu_nav.grp[1], cursor));
            cursor_pointer = &active_name_edit->cursor;
            cursor = *cursor_pointer;
            pres_name_descriptor(menu_nav.grp[0], cursor + 1u)->desc->content.gradient = name_cell_active;
            active_name_edit->text[cursor] = (char)(characters[menu_nav.sel]);
            cursor_pointer = &active_name_edit->cursor;
            *cursor_pointer = *cursor_pointer + 1u;
        }
        else if (cursor != 0u && characters[menu_nav.sel] == 'a')
        {
            pres_name_descriptor(menu_nav.grp[0], cursor)->desc->content.gradient = name_cell_empty;
            w_u8(pres_name_text(*cursor_pointer), 32u);
            cursor_pointer = &active_name_edit->cursor;
            *cursor_pointer = *cursor_pointer - 1u;
            active_name_edit->text[active_name_edit->cursor] = (char)(32u);
        }
        if (active_name_edit->cursor == 8u)
            menu_nav.sel = 29u;
    }
    character = characters[menu_nav.sel];
    if (character == 'a' || character == 'b')
        character = 64u;
    cursor_pointer = &active_name_edit->cursor;
    cursor = *cursor_pointer;
    if (cursor == 8u)
        return;
    if (character != r_u8(0x800AD70Fu))
    {
        w_u8(0x800AD70Fu, character);
        pres_name_descriptor(menu_nav.grp[1], *cursor_pointer)->blink = 24u;
    }
    w_u8(pres_name_text(active_name_edit->cursor), character);
    menu_object_apply_flags(8, pres_name_descriptor(menu_nav.grp[1], active_name_edit->cursor));
}

