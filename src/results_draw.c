#include "game.h"
#include <stdio.h>
#include <string.h>

static int compare_results_final_rank(const void *first, const void *second)
{
    FUNCTION_MARKER(0x80025320, "SLUS_009.69");
    sint32 a = ((const RESULT_ROW *)first)->final_rank;
    sint32 b = ((const RESULT_ROW *)second)->final_rank;
    return a < b ? -1 : a != b;
}

static uint32 track_record_index(uint32 track)
{
    FUNCTION_MARKER(0x80025410, "SLUS_009.69");
    static const uint8 indices[29] = {0, 1, 2, 3, 0, 0, 0, 4, 0, 5, 6, 7, 8, 9, 0, 0, 1, 2, 3, 0, 0, 0, 4, 0, 5, 6, 7, 8, 9};
    sint32 mode = game_selection.mode;
    --track;
    if (mode < 0)
        return 0;
    if (mode < 3)
        return track < 29 ? indices[track] : 0;
    if (mode < 5)
        return track == 8 ? 1 : track == 14 ? 2 : 0;
    return 0;
}

static sint32 results_draw_half(uint32 value)
{
    return (sint32)(value + (value >> 31)) >> 1;
}

static void results_draw_text(sint32 x, sint32 y, const char *text)
{
    race_text_draw(5, x, y, text);
}

static void results_scroll(void)
{
    if (pad_inputs[0].buttons & 0x10 && (sint32)race_results.scroll_y < 80)
        ++race_results.scroll_y;
    if (pad_inputs[0].buttons & 0x40 && (sint32)(116 - race_config.vehicle_count * 28) < (sint32)race_results.scroll_y)
        --race_results.scroll_y;
}

static void results_continue(const char *const labels[14][5])
{
    const char *text;
    uint32 width;
    race_font_set_color(1);
    width = race_text_measure(5, labels[0][game_settings.language]);
    results_draw_text(results_draw_half(320 - width), 176, labels[0][game_settings.language]);
    race_font_set_color(0);
    text = results_press[game_settings.language];
    width = race_text_measure(5, text);
    results_draw_text(results_draw_half(320 - width), 200, text);
    race_font_set_color(8);
    results_draw_text((sint32)(results_draw_half(320 - width) + width + 4), 200, "X");
}

static uint32 results_record(HIGH_SCORE *records, uint32 lower)
{
    HIGH_SCORE *record = records + track_record_index(race_config.level);
    uint32 score = lower ? race_results.rows[0].ticks : race_results.rows[0].score;
    if (lower ? (sint32)record->ticks < (sint32)score : (sint32)score < (sint32)record->points)
        return 0;
    record = records + track_record_index(race_config.level);
    strcpy(record->name, player_names[0]);
    record = records + track_record_index(race_config.level);
    if (lower)
        record->ticks = race_results.rows[race_results.first_row].ticks;
    else
        record->points = race_results.rows[race_results.first_row].score;
    return 1;
}

static void results_time(char *text, size_t capacity, uint32 ticks)
{
    uint32 numerator = ticks * 100;
    sint32 divisor = results_draw_half(frame_state.nominal_rate);
    sint32 time;
    if (!divisor)
        xport_mips_break(7);
    if (divisor == -1 && numerator == 0x80000000)
        xport_mips_break(6);
    time = (sint32)numerator / divisor;
    snprintf(text, capacity, "%02d : %02d : %02d", time / 6000, time % 6000 / 100, time % 6000 % 100);
}

static void results_slide(uint32 points_mode)
{
    if (pad_inputs[0].pressed & 0x4000)
        race_results.scroll_y = race_results.target_y;
    if ((sint32)race_results.scroll_y < (sint32)race_results.target_y)
        ++race_results.scroll_y;
    else
        race_results.phase = points_mode && race_results.final_page ? 4 : 1;
}

uint32 results_draw_standings(void)
{
    FUNCTION_MARKER(0x800254DC, "SLUS_009.69");
    static const char *const labels[14][5] = {
        {"CONTINUE",        "CONTINUER",          "CONTINUAR",            "WEITER",                "CONTINUA"          },
        {"POS",             "POS",                "POS",                  "POS",                   "POS"               },
        {"NAME",            "NOM",                "NOMBRE",               "NAME",                  "NOME"              },
        {"MULT",            "MULT",               "MULT",                 "MULT",                  "MULT"              },
        {"TIME",            "FRENCH",             "SPANISH",              "GERMAN",                "ITALIAN"           },
        {"NEW HIGH SCORE!", "FRENCH",             "SPANISH",              "GERMAN",                "ITALIAN"           },
        {"INITIAL RESULTS", "RESULTATS INITIAUX", "RESULTADOS INICIALES", "VORLfUFIGE ERGEBNISSE", "RISULTATI INIZIALI"},
        {"FINAL RESULTS",   "RESULTATS FINAUX",   "RESULTADOS FINALES",   "ENDGuLTIGE ERGEBNISSE", "RISULTATI FINALI"  },
        {"DAMAGE",          "SCORE",              "DAdOS",                "UNFALL-",               "PUNT."             },
        {"SCORE",           "ACCID",              "",                     "PUNKTE",                "DANNI"             },
        {"FINAL",           "SCORE",              "PUNT.",                "ENDERGEBN",             "PUNT."             },
        {"SCORE",           "FIN",                "FINAL",                "",                      "FIN."              },
        {"FINAL",           "POS",                "POS",                  "ENDG.",                 "POS."              },
        {"POS",             "FIN",                "FINAL",                "POS.",                  "FIN."              },
    };
    RESULT_ROW *row;
    uint32 mode, value, second, amount, completed;
    uint32 done = 0, new_record = 0;
    sint32 index, y;
    char text[64];
    race_font_set_color(3);
    if (!race_results.final_page)
        strcpy(text, labels[6][game_settings.language]);
    else if ((sint32)race_results.frame % 16 < 8)
        strcpy(text, labels[7][game_settings.language]);
    else
        text[0] = 0;
    race_text_draw(5, 24, 16, text);
    y = race_results.scroll_y;
    mode = game_selection.mode;
    if (mode < 12 && mode != 1 && mode != 2 && mode != 4)
    {
        for (index = 0; index < (sint32)race_config.vehicle_count; ++index)
        {
            row = &race_results.rows[index];
            if (y >= 56 && y < 176 - race_results.row_gap)
            {
                race_font_set_color(race_results.final_page ? 5 : 3);
                results_draw_text(24, 32, labels[1][game_settings.language]);
                race_font_set_color(5);
                results_draw_text(60, 32, labels[2][game_settings.language]);
                results_draw_text(136, 32, labels[3][game_settings.language]);
                results_draw_text(172, 32, labels[8][game_settings.language]);
                results_draw_text(172, 44, labels[9][game_settings.language]);
                results_draw_text(222, 32, labels[10][game_settings.language]);
                results_draw_text(222, 44, labels[11][game_settings.language]);
                race_font_set_color(race_results.final_page == 1 ? 3 : 5);
                results_draw_text(272, 32, labels[12][game_settings.language]);
                results_draw_text(272, 44, labels[13][game_settings.language]);
                race_font_set_color(race_results.final_page ? 2 : 3);
                results_draw_text(24, y, row->initial_place);
                race_font_set_color((uint32)index == race_results.first_row || game_selection.player_count == 2 && (uint32)index == race_results.second_row ? 1 : 2);
                results_draw_text(60, y, row->name);
                if (game_selection.mode == 3 || game_selection.mode == 7 || row->retired != 1)
                {
                    snprintf(text, sizeof(text), "%2d X", (sint32)row->multiplier);
                    race_text_draw(5, 136, y, text);
                    snprintf(text, sizeof(text), "%4d =", (sint32)row->points);
                    race_text_draw(5, 172, y, text);
                    snprintf(text, sizeof(text), "%5d", (sint32)row->shown_score);
                    race_text_draw(5, 222, y, text);
                }
                else
                    results_draw_text(136, y, "D N F");
                if (race_results.final_page)
                    race_font_set_color(3);
                results_draw_text(272, y, row->final_place);
            }
            y = (uint32)y + 16 + race_results.row_gap;
            if (y >= 177)
                break;
        }
        switch (race_results.phase)
        {
            case 0:
                results_slide(1);
                break;
            case 1:
                if (pad_inputs[0].pressed & 0x4000)
                    for (index = 0; index < (sint32)race_config.vehicle_count; ++index)
                    {
                        race_results.rows[index].shown_score = race_results.rows[index].score;
                    }
                amount = race_results.points_step;
                for (index = 0; index < (sint32)race_config.vehicle_count; ++index)
                {
                    row = &race_results.rows[index];
                    value = row->score;
                    if ((sint32)row->shown_score < (sint32)(value - amount))
                        row->shown_score += amount;
                    else
                        row->shown_score = value;
                }
                completed = 0;
                for (index = 0; index < (sint32)race_config.vehicle_count; ++index)
                {
                    if (race_results.rows[index].shown_score == race_results.rows[index].score)
                        ++completed;
                }
                if (completed == race_config.vehicle_count)
                    race_results.phase = 2;
                break;
            case 2:
                if (pad_inputs[0].pressed & 0x4000)
                {
                    for (index = 0; index < (sint32)race_config.vehicle_count; ++index)
                    {
                        row = &race_results.rows[index];
                        results_format_place(row->final_place, sizeof(row->final_place), row->final_rank + 1, row->final_rank);
                    }
                    race_results.reveal_row = race_config.vehicle_count;
                }
                if (!(race_results.frame & 15))
                {
                    if (race_results.reveal_row < race_config.vehicle_count)
                    {
                        row = &race_results.rows[race_results.reveal_row];
                        results_format_place(row->final_place, sizeof(row->final_place), row->final_rank + 1, row->final_rank);
                        ++race_results.reveal_row;
                    }
                    else
                        race_results.phase = 3;
                }
                break;
            case 3:
                qsortPSX(race_results.rows, race_config.vehicle_count, sizeof(race_results.rows[0]), compare_results_final_rank);
                race_results.phase = 0;
                race_results.scroll_y = 0 - race_config.vehicle_count * 28;
                value = race_config.vehicle_count;
                for (index = 0; index < (sint32)value; ++index)
                {
                    row = &race_results.rows[index];
                    if (game_selection.mode == 3 || game_selection.mode == 7)
                    {
                        if (!row->vehicle)
                        {
                            race_results.place = index;
                            race_results.first_row = index;
                        }
                        if (game_selection.player_count == 2 && row->vehicle == 1)
                            race_results.second_row = index;
                    }
                    else
                    {
                        if (row->rank == race_flow.standings[0].rank)
                        {
                            race_results.place = index;
                            race_results.first_row = index;
                        }
                        if (game_selection.player_count == 2 && row->rank == race_flow.standings[1].rank)
                            race_results.second_row = index;
                    }
                }
                value = race_results.first_row;
                second = race_results.second_row;
                if (game_selection.player_count == 2 && (sint32)second < (sint32)value)
                {
                    race_results.first_row = second;
                    race_results.second_row = value;
                    value = second;
                }
                race_results.final_page = 1;
                race_results.reveal_row = 0;
                race_results.target_y = 116 - value * 28;
                break;
            case 4:
                if (game_selection.mode == 0 && !race_results.first_row && (sint32)race_config.level < 16 && game_selection.player_count != 2)
                    new_record = results_record(high_scores.demolition, 0);
                if (game_selection.mode == 3 && !race_results.first_row && (sint32)race_config.level < 16 && game_selection.player_count != 2)
                    new_record = results_record(high_scores.last_man_standing, 0) | new_record;
                results_continue(labels);
                results_scroll();
                if (pad_inputs[0].pressed & 0x4000)
                {
                    race_results.final_page = 0;
                    done = 1;
                }
                break;
        }
    }
    else if (mode == 1 || mode == 2 || mode == 4)
    {
        race_font_set_color(5);
        results_draw_text(24, 32, labels[1][game_settings.language]);
        results_draw_text(60, 32, labels[2][game_settings.language]);
        results_draw_text(222, 32, labels[4][game_settings.language]);
        for (index = 0; index < (sint32)race_config.vehicle_count; ++index)
        {
            row = &race_results.rows[index];
            if (y >= 56 && y < 176 - race_results.row_gap)
            {
                race_font_set_color(race_results.final_page ? 2 : 3);
                results_format_place(row->initial_place, sizeof(row->initial_place), (uint32)index + 1, index);
                results_draw_text(24, y, row->initial_place);
                race_font_set_color((uint32)index == race_results.first_row || game_selection.player_count == 2 && (uint32)index == race_results.second_row ? 1 : 2);
                results_draw_text(60, y, row->name);
                if (mode != 4 && row->retired == 1)
                    results_draw_text(222, y, "D N F");
                else
                {
                    results_time(text, sizeof(text), row->ticks);
                    race_text_draw(5, 222, y, text);
                }
            }
            y = (uint32)y + 16 + race_results.row_gap;
            if (y >= 177)
                break;
        }
        if (!race_results.phase)
            results_slide(0);
        else
        {
            if (game_selection.mode == 1 && !race_results.first_row && (sint32)race_config.level < 16 && game_selection.player_count != 2)
                new_record = results_record(high_scores.chase, 1);
            if (game_selection.mode == 2 && !race_results.first_row && (sint32)race_config.level < 15 && game_selection.player_count != 2)
                new_record = results_record(high_scores.chicken, 1) | new_record;
            if (game_selection.mode == 4 && !race_results.first_row && (sint32)race_config.level < 16 && game_selection.player_count != 2)
                new_record = results_record(high_scores.suicide, 1) | new_record;
            results_scroll();
            results_continue(labels);
            if (pad_inputs[0].pressed & 0x4000)
                done = 1;
        }
    }
    if (new_record == 1 && (sint32)race_results.frame % 16 < 8)
        results_draw_text(200, 16, labels[5][game_settings.language]);
    return done;
}
