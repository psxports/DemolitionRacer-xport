#include "game.h"

char player_names[2][10];
PLAYER_NAME_EDIT player_name_edits[2];
PLAYER_NAME_EDIT *active_name_edit;

static char name_cells[8][13] = {"A ", "   ", "    ", "     ", "      ", "        ", "          ", "            "};
static const char *const name_titles[][5] = {
    {"ENTER PLAYER1 NAME", "ENTRER NOM JOUEUR 1", "INTRODUCIR NOMBRE DEL JUGADOR 1", "NAME SPIELER 1 EINGEBEN", "INSERISCI IL NOME DEL GIOCATORE 1"},
    {"ENTER PLAYER2 NAME", "ENTRER NOM JOUEUR 2", "INTRODUCIR NOMBRE DEL JUGADOR 2", "NAME SPIELER 2 EINGEBEN", "INSERISCI IL NOME DEL GIOCATORE 2"},
    {"ENTER YOUR NAME",    "ENTRER NOM",          "INTRODUCIR NOMBRE",               "NAME EINGEBEN",           "INSERISCI IL TUO NOME"            },
};

/* Full PRES MIPS CFG 8009A4A4 through 8009A8C8 */
void player_name_menu_init(void)
{
    FUNCTION_MARKER(0x8009A4A4, "PRES.BIN");
    uint32 state = menu_flow.name_target;
    uint32 language = game_selection.language;
    uint32 player = state == 1 ? 1 : 0;
    const char *source = player_names[player];
    uint32 index;
    active_name_edit = player_name_edits + player;
    menu_labels[LABEL_NAME_TITLE].text[language] = name_titles[state < 2 ? state : 2][language];
    active_name_edit->cursor = 0;
    for (index = 0; index < 8; ++index)
    {
        name_cells[index][0] = index == 0 ? 'A' : ' ';
        menu_labels[LABEL_NAME_1 + index].text[language] = name_cells[index];
    }
    if ((uint8)source[0] == 0u)
    {
        for (index = 0; index < 8; ++index)
        {
            active_name_edit->text[index] = ' ';
        }
        menu_nav.sel = 0;
        menu_nav.prev = 0;
        return;
    }
    while ((uint8)source[active_name_edit->cursor] != 0u)
    {
        uint32 *cursor_pointer = &active_name_edit->cursor;
        uint32 cursor = *cursor_pointer;
        if ((sint32)cursor >= 8)
            break;
        name_cells[cursor][0] = source[cursor];
        cursor_pointer = &active_name_edit->cursor;
        cursor = *cursor_pointer;
        menu_objects.node[menu_nav.grp[0] + cursor].desc->content.gradient = name_cell_active;
        *cursor_pointer += 1;
    }
    menu_nav.sel = 29;
    menu_nav.prev = 29;
}

static void pres_name_fill_empty(void)
{
    uint32 index;
    for (index = 0; index < 8; ++index)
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

/* Full PRES MIPS CFG 8009A8CC through 8009AE04 */
void player_name_menu_input(MENU_LABEL_ID object)
{
    FUNCTION_MARKER(0x8009A8CC, "PRES.BIN");
    static const char characters[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ *ab";
    uint32 buttons, cursor;
    uint32 *cursor_pointer;
    uint8 character;
    if (menu_flow.name_target == 1)
        menu_fonts.context.active_pad = 1;
    buttons = pad_inputs[menu_fonts.context.active_pad].pressed;
    if ((buttons & 0x1000) != 0)
    {
        audio_play_menu_sound(3);
        pres_name_fill_empty();
        menu_flow.action = 3;
        menu_flow.next_scr = 0;
        return;
    }
    if ((buttons & 0x4000) != 0)
    {
        audio_play_menu_sound(0);
        character = characters[menu_nav.sel];
        if (character == 'b')
        {
            pres_name_fill_empty();
            menu_flow.action = 1;
            menu_flow.next_scr = 0;
            audio_play_menu_sound(1);
            return;
        }
        cursor_pointer = &active_name_edit->cursor;
        cursor = *cursor_pointer;
        if (character == 'a' && cursor == 8)
        {
            *cursor_pointer = 7;
            active_name_edit->text[active_name_edit->cursor] = (char)32u;
        }
        else if (character != 'a' && (sint32)cursor < 8)
        {
            menu_object_apply_flags(0x200, pres_name_descriptor(menu_nav.grp[1], cursor));
            cursor_pointer = &active_name_edit->cursor;
            cursor = *cursor_pointer;
            pres_name_descriptor(menu_nav.grp[0], cursor + 1)->desc->content.gradient = name_cell_active;
            active_name_edit->text[cursor] = (char)characters[menu_nav.sel];
            cursor_pointer = &active_name_edit->cursor;
            *cursor_pointer += 1;
        }
        else if (cursor != 0 && characters[menu_nav.sel] == 'a')
        {
            pres_name_descriptor(menu_nav.grp[0], cursor)->desc->content.gradient = name_cell_empty;
            name_cells[*cursor_pointer][0] = ' ';
            cursor_pointer = &active_name_edit->cursor;
            *cursor_pointer -= 1;
            active_name_edit->text[active_name_edit->cursor] = (char)32u;
        }
        if (active_name_edit->cursor == 8)
            menu_nav.sel = 29;
    }
    character = characters[menu_nav.sel];
    if (character == 'a' || character == 'b')
        character = 64;
    cursor_pointer = &active_name_edit->cursor;
    cursor = *cursor_pointer;
    if (cursor == 8)
        return;
    if (character != menu_flow.name_character)
    {
        menu_flow.name_character = character;
        pres_name_descriptor(menu_nav.grp[1], *cursor_pointer)->blink = 24;
    }
    name_cells[active_name_edit->cursor][0] = (char)character;
    menu_object_apply_flags(8, pres_name_descriptor(menu_nav.grp[1], active_name_edit->cursor));
}
