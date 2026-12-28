#include <stdlib.h>
#include <string.h>

#include "game.h"

RACE_RESULTS race_results;
const uint32 results_multiplier[16] = {25, 22, 20, 17, 15, 12, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1};
const char *const results_press[5] = {"PRESS", "APPUYER", "PRESIONAR", "DRuCKEN", "PREMI"};

static sint32 results_half(uint32 value)
{
    return (sint32)(value + (value >> 31)) >> 1;
}

static uint32 results_confirm_exit(uint32 font, uint32 initial_selection)
{
    FUNCTION_MARKER(0x80024D60, "SLUS_009.69");
    static const char *const messages[5] = {"ARE YOU SURE ?", "ETES-VOUS SkR ?", "rESTtS SEGURO?", "SIND SIE SICHER?", "SEI SICURO?"};
    const char *text;
    uint32 width, origin;
    if (race_results.reset_confirm)
    {
        race_results.confirm_choice = (uint8)initial_selection;
        race_results.reset_confirm = 0;
    }
    race_font_set_color(2);
    font &= 0xFF;
    width = race_text_measure(font, messages[game_settings.language]);
    text = messages[game_settings.language];
    race_text_draw(font, results_half(320 - width), 120, text);
    race_font_set_color(0);
    if (!race_results.confirm_choice)
        race_font_set_color(1);
    width = race_text_measure(font, card_yes[game_settings.language]);
    text = card_yes[game_settings.language];
    origin = results_half(320 - width) - (uint32)results_half(width);
    race_text_draw(font, (sint32)(origin - 4), 132, text);
    race_font_set_color(0);
    if (race_results.confirm_choice == 1)
        race_font_set_color(1);
    text = card_no[game_settings.language];
    race_text_draw(font, (sint32)(origin + width + 4), 132, text);
    /* Original 8002181C calls are empty */
    if (pad_inputs[0].pressed & 0x80)
    {
        if (race_results.confirm_choice)
            --race_results.confirm_choice;
        pad_inputs[0].pressed = 0;
    }
    if (pad_inputs[0].pressed & 0x20)
    {
        if (!race_results.confirm_choice)
            ++race_results.confirm_choice;
        pad_inputs[0].pressed = 0;
    }
    if (pad_inputs[0].pressed & 0x4000)
    {
        uint32 selection = race_results.confirm_choice;
        race_results.reset_confirm = 1;
        pad_inputs[0].pressed = 0;
        return selection + 1;
    }
    return 0;
}

uint32 results_run(void)
{
    FUNCTION_MARKER(0x8002AD28, "SLUS_009.69");
    uint32 route_idx;
    PSX_RECT image_rect = {0, 0, 320, 256};
    PSX_RECT background_rect = {704, 0, 320, 256};
    static const char path[] = "PRES\\RESULTS.TIM";
    uint8 *buffer;
    uint32 special = 0, value, result, saved = 0;
    sint32 random, divisor;
    frame_select_next_buffer();
    frame_begin_draw();
    frame_select_next_buffer();
    frame_begin_draw();
    buffer = resource_heap_alloc(0x28800);
    VSync(0);
    DrawSync(0);
    SetDispMask(0);
    frame_set_display_mode(0);
    frame_state.buffers[0].display.screen.x = (uint16)game_settings.scr_x;
    frame_state.buffers[1].display.screen.x = (uint16)game_settings.scr_x;
    frame_state.buffers[0].display.screen.y = (uint16)game_settings.scr_y;
    frame_state.buffers[1].display.screen.y = (uint16)game_settings.scr_y;
    frame_select_next_buffer();
    frame_submit_environment();
    {
        sint32 loaded = data_file_read(path, buffer, 0x28800) >= 163860;
        XASSERT(loaded);
    }
    frame_state.loading_page = frame_state.buffer_index;
    LoadImagePSX(&image_rect, (uint32 *)(buffer + 20));
    image_rect.y = 256;
    LoadImagePSX(&image_rect, (uint32 *)(buffer + 20));
    DrawSync(0);
    image_rect.y = 0;
    MoveImage(&image_rect, 704, 0);
    DrawSync(0);
    VSync(0);
    SetDispMask(1);
    random = randPSX();
    divisor = music_track_count;
    if (!divisor)
        xport_mips_break(7);
    if (divisor == -1 && (uint32)random == 0x80000000)
        xport_mips_break(6);
    music_play_track((uint32)(random % divisor));
    if (race_flow.replay_active == 1)
        race_results.screen = 3;
    FRAME_CLOCK clock;
    frame_clock_init(&clock, FRAME_RESULTS);
    while (race_results.screen != 666)
    {
        if (!frame_step(&clock, race_results.screen))
            continue;
        pads_sample();
        race_font_packets_begin();
        frame_select_next_buffer();
        frame_begin_draw();
        frame_submit_environment();
        if (menu_session.show_results_background)
            MoveImage(&background_rect, 0, (sint32)(frame_state.buffer_index << 8));
        switch (race_results.screen)
        {
            case 0:
                results_initialize();
                race_results.screen = 1;
                /* Fall through */
            case 1:
                results_draw_gradients();
                value = results_draw_standings();
                if (value == 1)
                    race_results.screen = game_selection.player_count == 2 ? 4 : 3;
                else if (value == 2)
                    race_results.screen = 666;
                break;
            case 3:
                value = results_menu();
                if (!saved && !race_flow.replay_active && !race_flow.attract_active)
                {
                    /* Capture league continuation after qualification and unlocks */
                    if (game_selection.mode >= 7 && game_selection.mode < 12)
                    {
                        route_idx = 1 + (game_selection.mode << 4) + league_session.stage;
                        XASSERT(route_idx < sizeof(track_routes));
                        league_progress.valid = track_routes[route_idx] == 255 ? 0 : 1;
                        league_session.save_stage = league_session.stage + (race_results.qualified == 1 ? 1 : 0);
                        league_transfer_snapshot(0);
                    }
                    (void)save_write();
                    saved = 1;
                }
                switch (value)
                {
                    case 1:
                        if (!race_results.qualified)
                            race_flow.repeat_requested = 1;
                        race_results.screen = 666;
                        break;
                    case 2:
                    case 13:
                        race_flow.replay_requested = 1;
                        race_results.screen = 666;
                        break;
                    case 3:
                    case 14:
                        race_results.final_page = 1;
                        race_results.screen = 1;
                        break;
                    case 5:
                        race_results.screen = 7;
                        break;
                    case 11:
                        race_results.screen = 666;
                        break;
                    case 12:
                        race_flow.repeat_requested = 1;
                        race_results.screen = 666;
                        break;
                }
                break;
            case 4:
                if (results_two_player() == 1)
                    race_results.screen = 3;
                break;
            case 7:
                value = results_confirm_exit(5, 1);
                if (value == 1)
                {
                    special = 1;
                    if (menu_session.unlock_notice == 0xFFFFFFFF)
                        menu_session.unlock_notice = game_selection.mode + 100;
                    race_results.screen = 666;
                }
                else if (value == 2)
                    race_results.screen = 3;
                break;
        }
        music_poll();
        DrawSync(0);
        frame_submit_ordering_table();
        frame_step_end();
        value = race_results.screen;
        ++race_results.frame;
        if (value == 666)
            break;
    }
    frame_clock_close();
    music_fade_out();
#if !defined(AP_WEB)
    if (special)
        (void)xport_fmv_play_range("DATA/LOSE.STR", 223u, 0);
#endif
    if (race_flow.replay_requested != 1 && race_flow.repeat_requested != 1 && !special && (sint32)game_selection.mode >= 7)
    {
        league_session.stage += 1;
        route_idx = (game_selection.mode << 4) + league_session.stage;
        XASSERT(route_idx < sizeof(track_routes));
        value = track_routes[route_idx];
        if (value == 255)
        {
#if !defined(AP_WEB)
            if (race_results.league_won == 1)
                (void)xport_fmv_play_range("DATA/WIN.STR", 229u, 0);
#endif
        }
        else
        {
            race_config.requested_level = value + 1;
            race_config.level = value + 1;
            game_selection.track = value;
            race_flow.repeat_requested = 1;
        }
    }
    result = race_flow.result;
    race_results.screen = 0;
    race_results.result = result;
    return result;
}
