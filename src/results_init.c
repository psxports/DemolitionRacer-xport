#include "game.h"
#include "psx_gpu.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

static int compare_results_rank(const void *first, const void *second)
{
    FUNCTION_MARKER(0x80025348, "SLUS_009.69");
    sint32 a = ((const RESULT_ROW *)first)->rank;
    sint32 b = ((const RESULT_ROW *)second)->rank;
    return a < b ? -1 : a != b;
}

static int compare_results_score(const void *first, const void *second)
{
    FUNCTION_MARKER(0x80025370, "SLUS_009.69");
    sint32 a = ((const RESULT_ROW *)first)->score;
    sint32 b = ((const RESULT_ROW *)second)->score;
    return b < a ? -1 : a != b;
}

static int compare_league_points(const void *first, const void *second)
{
    FUNCTION_MARKER(0x80025398, "SLUS_009.69");
    sint32 a = ((const LEAGUE_ENTRY *)first)->total_points;
    sint32 b = ((const LEAGUE_ENTRY *)second)->total_points;
    return b < a ? -1 : a != b;
}

static int compare_results_fastest(const void *first, const void *second)
{
    FUNCTION_MARKER(0x800253C0, "SLUS_009.69");
    sint32 a = ((const RESULT_ROW *)first)->ticks;
    sint32 b = ((const RESULT_ROW *)second)->ticks;
    return a < b ? -1 : a != b;
}

static int compare_results_survival(const void *first, const void *second)
{
    FUNCTION_MARKER(0x800253E8, "SLUS_009.69");
    sint32 a = ((const RESULT_ROW *)first)->ticks;
    sint32 b = ((const RESULT_ROW *)second)->ticks;
    return b < a ? -1 : a != b;
}

static RESULT_ROW score_order[16];

static void results_player_names(void)
{
    strcpy(race_results.rows[0].name, player_names[0]);
    if (game_selection.player_count == 2)
        strcpy(race_results.rows[1].name, player_names[1]);
}

static POLY_GT4 results_gradients[2][4];

static void results_gradient(POLY_GT4 *packet, sint16 top, sint16 bottom, uint8 first, uint8 second)
{
    uint32 index;
    setPolyGT4(packet);
    setUV4(packet, 0, 0, 0, 0, 0, 0, 0, 0);
    for (index = 0; index < 4; ++index)
    {
        uint8 shade = index < 2 ? first : second;
        packet->p[index].xy.x = (index & 1) ? 320 : 0;
        packet->p[index].xy.y = index < 2 ? top : bottom;
        packet->p[index].rgbc.r = shade;
        packet->p[index].rgbc.g = shade;
        packet->p[index].rgbc.b = shade;
    }
    setSemiTrans(packet, 1);
    packet->p[1].attr = GetTPage(2, 2, 960, 256);
}

void results_draw_gradients(void)
{
    FUNCTION_MARKER(0x8002ABE4, "SLUS_009.69");
    uint32 index;
    {
        sint32 registered = gpu_register_packet_range(results_gradients, sizeof(results_gradients));
        XASSERT(registered);
    }
    for (index = 0; index < 4; ++index)
    {
        AddPrim(frame_state.current->ot, &results_gradients[frame_state.buffer_index][index]);
    }
}

uint32 race_result_points(uint32 vehicle)
{
    uint32 points = race_flow.standings[vehicle].points;
    sint32 bonus = race_flow.standings[vehicle].pending_points;
    if (bonus > 0)
        points += bonus;
    return points;
}

static void results_copy_rows(uint32 identity_by_index)
{
    sint32 index;
    for (index = 0; index < (sint32)race_config.vehicle_count; ++index)
    {
        const RESULT_ROW *row = &race_results.rows[index];
        score_order[index] = *row;
        if (identity_by_index)
        {
            if (row->vehicle == 0)
            {
                race_results.first_row = index;
                race_results.first_score = row->score;
            }
            if (game_selection.player_count == 2 && row->vehicle == 1)
            {
                race_results.second_row = index;
                race_results.second_score = row->score;
            }
        }
        else
        {
            if (race_flow.standings[0].rank == row->rank)
                race_results.first_row = index;
            if (game_selection.player_count == 2 && race_flow.standings[1].rank == row->rank)
                race_results.second_row = index;
        }
    }
}

static void results_order_players(uint32 reverse)
{
    uint32 first;
    if (game_selection.player_count != 2)
        return;
    first = race_results.first_row;
    if (reverse ? (sint32)first < (sint32)race_results.second_row : (sint32)race_results.second_row < (sint32)first)
    {
        race_results.first_row = race_results.second_row;
        race_results.second_row = first;
    }
}

static void results_point_order(void)
{
    sint32 index;
    uint32 count = race_config.vehicle_count;
    qsortPSX(score_order, count, sizeof(score_order[0]), compare_results_score);
    for (index = 0; index < (sint32)count; ++index)
    {
        race_results.rows[score_order[index].rank].final_rank = index;
    }
}

uint32 results_initialize(void)
{
    FUNCTION_MARKER(0x800294BC, "SLUS_009.69");
    PSX_RECT pixel_rect = {960, 256, 1, 1};
    uint32 pixel = 0xC210;
    static const uint32 league_points[16] = {20, 15, 10, 8, 6, 4, 3, 1, 0, 0, 0, 0, 0, 0, 0, 0};
    RESULT_ROW *row;
    uint32 buffer, mode, scale, addition, value, running, rank, league, result;
    sint32 index;
    menu_session.show_results_background = 1;
    LoadImagePSX(&pixel_rect, &pixel);
    DrawSync(0);
    memset(race_results.rows, 0, sizeof(race_results.rows));
    memset(score_order, 0, sizeof(score_order));
    for (buffer = 0; buffer < 2; ++buffer)
    {
        results_gradient(&results_gradients[buffer][2], 56, 68, 240, 176);
        results_gradient(&results_gradients[buffer][0], 68, 80, 176, 0);
        results_gradient(&results_gradients[buffer][1], 152, 164, 0, 176);
        results_gradient(&results_gradients[buffer][3], 164, 176, 176, 240);
    }
    scale = level_info.results[race_config.primary_vehicle].scale;
    addition = level_info.results[race_config.primary_vehicle].addition;
    mode = game_selection.mode;
    race_results.final_page = 0;
    switch (mode)
    {
        case 0:
        case 5:
        case 6:
        case 8:
        case 9:
        case 10:
        case 11:
            XASSERT((sint32)mode < 8 || race_config.vehicle_count <= 16);
            for (index = 0; index < (sint32)race_config.vehicle_count; ++index)
            {
                row = &race_results.rows[index];
                row->vehicle = (uint8)index;
                rank = race_flow.standings[index].rank;
                row->rank = rank;
                results_format_place(row->initial_place, sizeof(row->initial_place), rank + 1, rank);
                strcpy(row->name, race_roster[index].name);
                if ((sint32)game_selection.mode >= 8)
                {
                    league_session.entries[index].id = (uint8)index;
                    strcpy(league_session.entries[index].name, race_roster[index].name);
                }
                row->final_rank = 0xFFFFFFFF;
                row->score = 0;
                row->shown_score = 0;
                strcpy(row->final_place, "???");
                row->retired = 0;
                if (vehicle_damage[index].flags & 1)
                {
                    row->retired = 1;
                    value = 0xFFFFFFFF;
                }
                else
                {
                    row->multiplier = results_multiplier[row->rank];
                    value = race_result_points(index);
                    if ((sint32)race_config.last_local_player < index && game_selection.mode != 5)
                    {
                        value = (uint32)((sint32)((sint32)(value * scale) / 4096 + addition) / 5) * 5;
                    }
                    row->points = value;
                    value *= row->multiplier;
                }
                row->score = value;
            }
            results_player_names();
            if ((sint32)game_selection.mode >= 8)
                strcpy(league_session.entries[0].name, race_results.rows[0].name);
            qsortPSX(race_results.rows, race_config.vehicle_count, sizeof(race_results.rows[0]), compare_results_rank);
            results_copy_rows(0);
            results_order_players(0);
            results_point_order();
            if ((sint32)game_selection.mode >= 8)
            {
                for (index = 0; index < (sint32)race_config.vehicle_count; ++index)
                {
                    value = league_points[index];
                    league = score_order[index].vehicle;
                    league_session.entries[league].last_points = value;
                    league_session.entries[league].total_points += value;
                    league_session.standings[league] = league_session.entries[league];
                }
                qsortPSX(league_session.standings, race_config.vehicle_count, sizeof(*league_session.standings), compare_league_points);
            }
            race_results.league_won = league_session.standings[0].id == 0;
            break;
        case 1:
        case 2:
            race_results.final_page = 1;
            for (index = 0; index < (sint32)race_config.vehicle_count; ++index)
            {
                row = &race_results.rows[index];
                strcpy(row->name, race_roster[index].name);
                row->rank = race_flow.standings[index].rank;
                row->ticks = race_flow.standings[index].finish_ticks;
                row->finished = race_flow.standings[index].finished;
                if (vehicle_damage[index].flags & 1)
                    row->retired = 1;
            }
            results_player_names();
            qsortPSX(race_results.rows, race_config.vehicle_count, sizeof(race_results.rows[0]), compare_results_rank);
            running = race_results.rows[0].ticks;
            if (!running)
            {
                running = race_flow.standings[0].finish_ticks;
                if (game_selection.player_count == 2 && race_flow.standings[1].finish_ticks < running)
                    running = race_flow.standings[1].finish_ticks;
            }
            for (index = 0; index < (sint32)race_config.vehicle_count; ++index)
            {
                row = &race_results.rows[index];
                if (row->retired == 1)
                {
                    running = row->ticks;
                    row->ticks = 0x7FFFFFFF;
                }
                else if (row->finished)
                    running = row->ticks;
                else
                {
                    running += 1 + randPSX() % 100;
                    row->ticks = running;
                }
            }
            qsortPSX(race_results.rows, race_config.vehicle_count, sizeof(race_results.rows[0]), compare_results_fastest);
            results_copy_rows(0);
            results_order_players(0);
            break;
        case 3:
        case 7:
            for (index = 0; index < (sint32)race_config.vehicle_count; ++index)
            {
                row = &race_results.rows[index];
                row->vehicle = (uint8)index;
                strcpy(row->name, race_roster[index].name);
                row->ticks = race_flow.standings[index].finish_ticks;
                if (vehicle_damage[index].flags & 1)
                    row->retired = 1;
                row->points = race_result_points(index);
            }
            results_player_names();
            qsortPSX(race_results.rows, race_config.vehicle_count, sizeof(race_results.rows[0]), compare_results_fastest);
            running = race_results.rows[0].ticks;
            for (index = 0; index < (sint32)race_config.vehicle_count; ++index)
            {
                row = &race_results.rows[index];
                if (row->retired == 1)
                    running = row->ticks;
            }
            for (index = 0; index < (sint32)race_config.vehicle_count; ++index)
            {
                row = &race_results.rows[index];
                if (row->retired == 1)
                    running = row->ticks;
                else
                {
                    running += 1 + randPSX() % 100;
                    row->ticks = running;
                }
            }
            qsortPSX(race_results.rows, race_config.vehicle_count, sizeof(race_results.rows[0]), compare_results_survival);
            for (index = 0; index < (sint32)race_config.vehicle_count; ++index)
            {
                row = &race_results.rows[index];
                row->rank = index;
                results_format_place(row->initial_place, sizeof(row->initial_place), (uint32)index + 1, index);
                row->multiplier = results_multiplier[(uint32)index];
                row->score = row->points * results_multiplier[(uint32)index];
            }
            results_copy_rows(1);
            results_order_players(game_selection.mode != 3);
            results_point_order();
            break;
        case 4:
            race_results.final_page = 1;
            for (index = 0; index < (sint32)race_config.vehicle_count; ++index)
            {
                row = &race_results.rows[index];
                strcpy(row->name, race_roster[index].name);
                row->ticks = race_flow.standings[index].finish_ticks;
                if (vehicle_damage[index].flags & 1)
                    row->retired = 1;
            }
            results_player_names();
            qsortPSX(race_results.rows, race_config.vehicle_count, sizeof(race_results.rows[0]), compare_results_fastest);
            running = 0;
            for (index = 0; index < (sint32)race_config.vehicle_count; ++index)
            {
                row = &race_results.rows[index];
                if (row->retired == 1 && (sint32)running < (sint32)row->ticks)
                    running = row->ticks;
            }
            for (index = 0; index < (sint32)race_config.vehicle_count; ++index)
            {
                row = &race_results.rows[index];
                if (row->retired != 1)
                {
                    running += 1 + randPSX() % 100;
                    row->ticks = running;
                }
            }
            qsortPSX(race_results.rows, race_config.vehicle_count, sizeof(race_results.rows[0]), compare_results_fastest);
            value = race_flow.standings[0].finish_ticks;
            for (index = 0; index < (sint32)race_config.vehicle_count; ++index)
            {
                row = &race_results.rows[index];
                if (value == row->ticks)
                    race_results.first_row = index;
                if (game_selection.player_count == 2 && race_flow.standings[1].finish_ticks == row->ticks)
                    race_results.second_row = index;
            }
            results_order_players(0);
            break;
    }
    race_results.row_gap = 12;
    race_results.phase = 0;
    race_results.scroll_y = 0 - race_config.vehicle_count * 28;
    result = 116 - race_results.first_row * 28;
    race_results.target_y = result;
    return result;
}
