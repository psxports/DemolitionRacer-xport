#include "game.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

uint32 records_menu_update(void)
{
    FUNCTION_MARKER(0x8009017C, "PRES.BIN");
    static char title[32];
    HIGH_SCORE *const tables[5] = {high_scores.demolition, high_scores.chase, high_scores.chicken, high_scores.last_man_standing, high_scores.suicide};
    static const uint32 counts[5] = {10, 10, 10, 3, 3};
    uint32 selection = menu_flow.score_category, row, y = 64, count;
    HIGH_SCORE *record;
    uint32 time, minutes, seconds, denominator;
    char text[72];
    XASSERT(selection < 5);
    snprintf(title, sizeof(title), "HIGH SCORES - %s", menu_mode_names[selection]);
    menu_labels[LABEL_SCORES_TITLE].text[0] = title;
    record = tables[selection];
    count = counts[selection];
    for (row = 0; (sint32)row < (sint32)count; ++row, y += 12)
    {
        menu_font_set_color(2);
        XASSERT(record->track < 15);
        menu_text_draw(0, 64, (sint32)y, menu_track_names[record->track]);
        selection = menu_flow.score_category;
        if (selection == 0 || selection == 3)
            snprintf(text, sizeof(text), "%d", (sint32)record->points);
        else
        {
            time = record->ticks * 100;
            denominator = frame_state.nominal_rate;
            denominator = (sint32)(denominator + (denominator >> 31)) >> 1;
            XASSERT(denominator && (time != 0x80000000 || denominator != 0xFFFFFFFF));
            time = (sint32)time / (sint32)denominator;
            minutes = (sint32)time / 6000;
            time -= minutes * 6000;
            seconds = (sint32)time / 100;
            time -= seconds * 100;
            /* The third field is the fifth argument in the original call */
            snprintf(text, sizeof(text), "%02d : %02d : %02d", (sint32)minutes, (sint32)seconds, (sint32)time);
        }
        menu_text_draw(0, 256, (sint32)y, text);
        snprintf(text, sizeof(text), "%s", record->name);
        menu_text_draw(0, 370, (sint32)y, text);
        ++record;
    }
    if (pad_inputs[0].pressed & 0x20 && menu_flow.score_category < 4)
    {
        audio_play_menu_sound(2);
        ++menu_flow.score_category;
    }
    if (pad_inputs[0].pressed & 0x80 && (sint32)menu_flow.score_category > 0)
    {
        audio_play_menu_sound(2);
        --menu_flow.score_category;
    }
    if (!(pad_inputs[0].pressed & 0x5000))
        return 0;
    audio_play_menu_sound(0);
    return 1;
}

static uint16 *pres_record_disabled(uint32 index)
{
    return &menu_objects.node[index].disabled;
}

void league_progress_menu_init(void)
{
    FUNCTION_MARKER(0x80098404, "PRES.BIN");
    uint32 index = menu_nav.grp[0] + 1;
    (*pres_record_disabled(index)) = league_progress.valid == 1 ? 0 : 1;
}

void league_progress_menu_input(MENU_LABEL_ID object)
{
    FUNCTION_MARKER(0x8009847C, "PRES.BIN");
    if (pad_inputs[0].pressed & 0x1000)
    {
        audio_play_menu_sound(3);
        menu_flow.next_scr = 0;
        menu_flow.action = 3;
        return;
    }
    if (!(pad_inputs[0].pressed & 0x4008) || menu_flow.anim_phase)
        return;
    audio_play_menu_sound(0);
    menu_flow.action = 1;
    if (object == LABEL_LEAGUE_MENU)
    {
        memset(league_session.entries, 0, sizeof(league_session.entries));
        memset(league_session.standings, 0, sizeof(league_session.standings));
        menu_flow.next_scr = 12;
        league_session.stage = 0;
    }
    else if (object == LABEL_CONTINUE_LEAGUE && league_progress.valid == 1)
    {
        league_transfer_snapshot(1);
        menu_flow.anim_phase = 1;
        menu_flow.action = 7;
        league_session.stage = league_progress.stage;
    }
}

void league_selection_menu_init(void)
{
    FUNCTION_MARKER(0x800985A8, "PRES.BIN");
    uint32 index;
    static const uint8 leagues[5] = {1, 2, 3, 4, 0};
    league_progress.valid = 0;
    for (index = 0; index < 5; ++index)
    {
        if (unlocks.league_locked[leagues[index]] == 1)
            (*pres_record_disabled(menu_nav.grp[0] + index)) = 1;
    }
}

void league_selection_menu_input(MENU_LABEL_ID object)
{
    FUNCTION_MARKER(0x800986F4, "PRES.BIN");
    uint32 buttons = pad_inputs[0].pressed, selected;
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
    if ((sint16)(*pres_record_disabled(menu_nav.grp[0] + selected)) == 1)
        return;
    audio_play_menu_sound(0);
    menu_flow.action = 1;
    menu_flow.next_scr = 0;
    audio_play_menu_sound(1);
    selected = menu_nav.sel;
    if (selected < 5)
        game_selection.mode = selected == 4 ? 7 : selected + 8;
}
