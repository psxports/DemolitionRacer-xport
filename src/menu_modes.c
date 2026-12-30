#include "game.h"
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

void main_menu_init(void)
{
    FUNCTION_MARKER(0x80093CC0, "PRES.BIN");
}

void unlock_notice_menu_init(void)
{
    FUNCTION_MARKER(0x8009880C, "PRES.BIN");
    /* The complete original body is JR RA with a NOP delay slot */
}

/* Exact original SDK 8004D578: normal vector, RGB, NCCS and RGB2 store */

/* Full PRES CFG 800939C0 through 80093CBC */

const char *const menu_track_names[15] = {"USS DEMOLITION", "REDNECK RACEWAY", "FREEWAY DRIVEBY", "PITBULL SPEEDWAY", "MELTDOWN", "TRACK6", "LYON STADIUM", "MELTDOWN", "SAN JOSE STADIUM", "HUNTERS QUARRY", "PARKING LOT", "CHEMICAL PLANT", "SCRAP HEAP", "GO KART CARNAGE", "PELTON STADIUM"};

const char *const menu_vehicle_names[8] = {"MARAUDER", "BOBCAT", "CRUISER", "PREDATOR", "RENEGADE", "MANTIS", "WIDOWMAKER", "VANDAL"};

const char *const menu_mode_names[5] = {"DEMOLITION", "CHASE", "CHICKEN", "LAST MAN STANDING", "SUICIDE"};

static const char *const notice_unlocked[5] = {"YOU UNLOCKED", "FRENCH", "SPANISH", "GERMAN", "ITALIAN"};
static const char *const notice_car[5] = {"CAR:", "FRENCH", "SPANISH", "GERMAN", "ITALIAN"};
static const char *const notice_track[5] = {"TRACK:", "FRENCH", "SPANISH", "GERMAN", "ITALIAN"};
static const char *const notice_game_mode[5] = {"GAME MODE:", "FRENCH", "SPANISH", "GERMAN", "ITALIAN"};
static const char *const notice_congratulations[5] = {"CONGRATULATIONS!", " FELICITATIONS", "ENHORABUENA", "BRAVO", "CONGRATULAZIONI"};
static const char *const notice_sorry[5] = {"SORRY!", "FRENCH", "SPANISH", "GERMAN", "ITALIAN"};
static const char *const notice_failed[5] = {"YOU FAILED THE", "FRENCH", "SPANISH", "GERMAN", "ITALIAN"};
static const char *const notice_rookie[5] = {"ROOKIE LEAGUE", "FRENCH", "SPANISH", "GERMAN", "ITALIAN"};
static const char *const notice_semi_pro[5] = {"SEMI PRO LEAGUE", "FRENCH", "SPANISH", "GERMAN", "ITALIAN"};
static const char *const notice_pro[5] = {"PRO LEAGUE", "FRENCH", "SPANISH", "GERMAN", "ITALIAN"};
static const char *const notice_endurance[5] = {"ENDURANCE LEAGUE", "FRENCH", "SPANISH", "GERMAN", "ITALIAN"};
static const char *const notice_arena[5] = {"ARENA LEAGUE", "FRENCH", "SPANISH", "GERMAN", "ITALIAN"};
static const char *const notice_reverse[5] = {"ALL REVERSE TRACKS!", "FRENCH", "SPANISH", "GERMAN", "ITALIAN"};

static void notice_center(uint32 font, sint32 y, const char *text)
{
    uint32 width = menu_text_measure(font, text);
    uint32 remaining = 512 - width;
    menu_text_draw(font, (sint32)(remaining + (remaining >> 31)) >> 1, y, text);
}

static void notice_row(sint32 y, const char *label, const char *value)
{
    menu_text_draw(1, 48, y, label);
    menu_text_draw(1, 216, y, value);
}

void unlock_notice_menu_input(MENU_LABEL_ID object)
{
    FUNCTION_MARKER(0x80098814, "PRES.BIN");
    uint32 language = game_settings.language;
    XASSERT(language < 5);
    if ((sint32)menu_session.unlock_notice < 100)
    {
        menu_font_set_color(1);
        notice_center(1, 14, notice_congratulations[language]);
        menu_font_set_color(0);
        notice_center(2, 42, notice_unlocked[language]);
    }
    else
    {
        menu_font_set_color(1);
        notice_center(1, 14, notice_sorry[language]);
        menu_font_set_color(0);
        notice_center(2, 84, notice_failed[language]);
    }
    menu_font_set_color(2);
    switch ((menu_session.unlock_notice))
    {
        case 8u:
            notice_row(66, notice_game_mode[language], notice_semi_pro[language]);
            notice_row(84, notice_game_mode[language], menu_mode_names[1]);
            notice_row(102, notice_car[language], menu_vehicle_names[4]);
            notice_row(120, notice_car[language], menu_vehicle_names[5]);
            notice_row(138, notice_track[language], menu_track_names[6]);
            break;
        case 9u:
            notice_row(66, notice_game_mode[language], notice_pro[language]);
            notice_row(84, notice_game_mode[language], menu_mode_names[2]);
            notice_row(102, notice_car[language], menu_vehicle_names[3]);
            notice_row(120, notice_track[language], menu_track_names[14]);
            notice_row(138, notice_track[language], menu_track_names[7]);
            notice_row(156, notice_track[language], menu_track_names[9]);
            notice_row(174, notice_track[language], menu_track_names[12]);
            break;
        case 10u:
            notice_row(66, notice_game_mode[language], notice_endurance[language]);
            notice_row(84, notice_track[language], menu_track_names[1]);
            notice_row(102, notice_track[language], menu_track_names[11]);
            notice_row(120, notice_track[language], menu_track_names[13]);
            break;
        case 11u:
            menu_text_draw(1, 48, 66, notice_reverse[language]);
            notice_row(84, notice_car[language], menu_vehicle_names[7]);
            break;
        case 7u:
            notice_row(66, notice_game_mode[language], menu_mode_names[4]);
            notice_row(84, notice_car[language], menu_vehicle_names[6]);
            break;
        case 108u:
            notice_center(1, 102, notice_rookie[language]);
            break;
        case 109u:
            notice_center(1, 102, notice_semi_pro[language]);
            break;
        case 110u:
            notice_center(1, 102, notice_pro[language]);
            break;
        case 111u:
            notice_center(1, 102, notice_endurance[language]);
            break;
        case 107u:
            notice_center(1, 102, notice_arena[language]);
            break;
        default:
            break;
    }
    if (pad_inputs[0].pressed & 0x4008)
    {
        menu_flow.action = 1;
        audio_play_menu_sound(0);
        menu_session.unlock_notice = 0xFFFFFFFF;
        menu_flow.route = 4;
        menu_flow.next_scr = 0;
        audio_play_menu_sound(1);
    }
}

static void pres_card_hide_four(void)
{
    uint32 offset;
    for (offset = 0; offset < 4; ++offset)
    {
        menu_object_apply_flags(16, menu_objects.node + (offset + menu_nav.grp[0]));
    }
}

/* Full PRES CFG 80093D1C through 80094140 */
void main_menu_update(MENU_LABEL_ID object)
{
    if (menu_session.save_load_phase < 3)
    {
        /* Load once on entry without memory-card polling or its countdown */
        save_load();
        menu_session.save_load_phase = 3;
        pres_card_hide_four();
    }
    if ((pad_inputs[0].pressed & 0x4008u) != 0 && menu_flow.anim_phase == 0)
    {
        if (object == LABEL_MULTIPLAYER)
        {
            audio_play_menu_sound(0);
            menu_last_sel[0] = (uint8)menu_nav.sel;
#if USE_NET
            online_transition(21);
#else
            menu_flow.scr = 21;
            menu_open(21);
#endif
            return;
        }
        menu_session.save_load_phase = 3;
        pres_card_hide_four();
        menu_flow.action = 1;
        if (object == LABEL_OPTIONS)
            menu_flow.next_scr = 2;
        else if (object == LABEL_SINGLE_RACE)
            menu_flow.next_scr = 7;
        else if (object == LABEL_LEAGUE)
            menu_flow.next_scr = 11;
        audio_play_menu_sound(0);
    }
}

enum
{
    MENU_MODE_COUNT = 5
};

static void menu_load_mode_logo(uint32 slot, uint32 selection)
{
    FUNCTION_MARKER(0x80090D44, "PRES.BIN");
    static const uint32 offsets[MENU_MODE_COUNT] = {25532, 51618, 13026, 38930, 0};
    RNC_RECORD record = menu_archive_record(&menu_logos, offsets, MENU_MODE_COUNT, selection);
    menu_upload_image(&record, slot != 0 ? "Chase" : "Chick");
}

/* Full PRES MIPS CFG 80096E38 through 80096EC8 */
void mode_menu_init(void)
{
    uint32 selection;
    if ((sint32)game_selection.mode >= 5)
        game_selection.mode = 0;
    selection = game_selection.mode;
    XASSERT(selection < MENU_MODE_COUNT);
    menu_labels[LABEL_MODE_NAME].text[0] = menu_mode_names[selection];
    menu_load_mode_logo(0, selection);
    selection = game_selection.mode;
    if (selection != MENU_MODE_COUNT - 1u)
        menu_load_mode_logo(1, selection + 1);
    menu_flow.mode_logo_slot = 0;
}

static MENU_OBJECT *pres_mode_preview_entry(uint32 index)
{
    return menu_objects.node + (menu_nav.grp[0] + index);
}

static void pres_mode_slide(uint32 direction)
{
    uint32 toggle = menu_flow.mode_logo_slot;
    MENU_OBJECT *entry = pres_mode_preview_entry(toggle == 0 ? 4 : 2);
    MENU_OBJECT_DESC *node = entry->desc;
    uint32 index;
    uint32 shift = direction == 0xFFFFFFFF ? 512 : 0 - 512u;
    node->pos[0] = direction == 0xFFFFFFFF ? 0x0002FEFF : 0x000202FF;
    menu_load_mode_logo(toggle == 0 ? 1 : 0, game_selection.mode + direction);
    for (index = 2; index <= 4; index += 2)
    {
        entry = pres_mode_preview_entry(index);
        node = entry->desc;
        entry->phase[0] = 0;
        node->start[0] = node->pos[0];
        node = entry->desc;
        node->pos[0] = node->pos[0] & 0xFFFF0000 | node->pos[0] + shift & 0xFFFF;
    }
    menu_flow.mode_logo_slot = toggle == 0 ? 1 : 0;
    game_selection.mode += direction;
}

/* Full PRES MIPS CFG 80096ECC through 80097488 */
void mode_menu_update(MENU_LABEL_ID object)
{
    uint32 selected;
    if ((pad_inputs[0].pressed & 0x1000u) != 0)
    {
        audio_play_menu_sound(3);
        menu_flow.next_scr = 0;
        menu_flow.action = 3;
    }
    else if ((pad_inputs[0].pressed & 0x4008u) != 0 && (online_selecting() || unlocks.mode_locked[game_selection.mode] != 1))
    {
        audio_play_menu_sound(0);
        menu_flow.action = 1;
        menu_flow.next_scr = 3;
        audio_play_menu_sound(1);
    }
    else if (pres_mode_preview_entry(2)->phase[0] == 4096)
    {
        if ((pad_inputs[0].pressed & 0x80u) != 0 && (sint32)game_selection.mode > 0)
        {
            audio_play_menu_sound(2);
            pres_mode_slide(0xFFFFFFFF);
        }
        else if ((pad_inputs[0].pressed & 0x20u) != 0 && (sint32)game_selection.mode < (sint32)(MENU_MODE_COUNT - 1u))
        {
            audio_play_menu_sound(2);
            pres_mode_slide(1);
        }
    }
    selected = game_selection.mode;
    if (selected == 0)
    {
        menu_object_apply_flags(16, pres_mode_preview_entry(0));
        menu_object_apply_flags(8, pres_mode_preview_entry(1));
    }
    else if (selected == MENU_MODE_COUNT - 1u)
    {
        menu_object_apply_flags(8, pres_mode_preview_entry(0));
        menu_object_apply_flags(16, pres_mode_preview_entry(1));
    }
    else
    {
        menu_object_apply_flags(512, pres_mode_preview_entry(0));
        menu_object_apply_flags(512, pres_mode_preview_entry(1));
    }
    selected = game_selection.mode;
    XASSERT(selected < MENU_MODE_COUNT);
    menu_labels[LABEL_MODE_NAME].text[0] = menu_mode_names[selected];
    menu_object_apply_flags(online_selecting() || unlocks.mode_locked[selected] == 0 ? 16 : 8, (menu_objects.node + menu_nav.grp[1]));
}
