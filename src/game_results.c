#include <stdlib.h>
#include <string.h>

#include "draft_signatures.h"

#define R32(a) (*(uint32 *)psx_addr((a), 4))
#define R16(a) (*(uint16 *)psx_addr((a), 2))
#define R8(a) (*(uint8 *)psx_addr((a), 1))

extern uint32 sub_8001DE6C(void);
extern uint32 draft_agent3_missing_8003D914(uint32 mode);

static sint32 results_half(uint32 value)
{
    return (sint32)(value + (value >> 31)) >> 1;
}

uint32 sub_8002ABE4(void)
{
    static const uint32 packets[4] = {0x80078838, 0x80078970, 0x800788A0, 0x80078908};
    uint32 offset = frame_state.buffer_index * 52;
    uint8 *ot_address = (uint8 *)frame_state.current->ot;
    uint32 index;
    uint32 packet;
    uint8 *table;
    uint32 result = 0;
    for (index = 0; index < 4; ++index)
    {
        packet = packets[index] + offset;
        table = ot_address;
        R32(packet) = (R32(packet) & 0xFF000000) | (xport_load_le32(table) & 0xFFFFFF);
        table = ot_address;
        result = (xport_load_le32(table) & 0xFF000000) | (packet & 0xFFFFFF);
        xport_store_le32(table, result);
    }
    return result;
}

uint32 sub_80024D60(uint32 font, uint32 initial_selection)
{
    uint32 messages[5], index, text, width, origin;
    for (index = 0; index < 5; ++index)
        messages[index] = R32(0x80011100 + index * 4);
    if (R8(0x80064EDC))
    {
        R8(0x80064EDD) = (uint8)initial_selection;
        R8(0x80064EDC) = 0;
    }
    race_font_set_color(2);
    font &= 0xFF;
    width = race_text_measure(font, (const char *)psx_addr(messages[game_settings.language], 1u));
    text = messages[game_settings.language];
    race_text_draw(font, results_half(320 - width), 120, (const char *)psx_addr(text, 1));
    race_font_set_color(0);
    if (!R8(0x80064EDD))
        race_font_set_color(1);
    width = race_text_measure(font, (const char *)psx_addr(R32(0x8005A200 + game_settings.language * 4), 1u));
    text = R32(0x8005A200 + game_settings.language * 4);
    origin = (uint32)results_half(320 - width) - (uint32)results_half(width);
    race_text_draw(font, (sint32)(origin - 4), 132, (const char *)psx_addr(text, 1));
    race_font_set_color(0);
    if (R8(0x80064EDD) == 1)
        race_font_set_color(1);
    text = R32(0x8005A214 + game_settings.language * 4);
    race_text_draw(font, (sint32)(origin + width + 4), 132, (const char *)psx_addr(text, 1));
    /* Original 8002181C calls are empty */
    if (pad_inputs[0].pressed & 0x80)
    {
        if (R8(0x80064EDD))
            --R8(0x80064EDD);
        pad_inputs[0].pressed = 0;
    }
    if (pad_inputs[0].pressed & 0x20)
    {
        if (!R8(0x80064EDD))
            ++R8(0x80064EDD);
        pad_inputs[0].pressed = 0;
    }
    if (pad_inputs[0].pressed & 0x4000)
    {
        uint32 selection = R8(0x80064EDD);
        R8(0x80064EDC) = 1;
        pad_inputs[0].pressed = 0;
        return selection + 1;
    }
    return 0;
}

uint32 sub_80028390(void)
{
    uint32 route_idx;
    static const uint32 messages[3] = {0x8005A40C, 0x8005A3F8, 0x8005A434};
    uint32 index, text, width, selection;
    for (index = 0; index < 3; ++index)
    {
        race_font_set_color(R32(0x80065024) == index ? 1 : 2);
        width = race_text_measure(5, (const char *)psx_addr(R32(messages[index] + game_settings.language * 4), 1u));
        text = R32(messages[index] + game_settings.language * 4);
        race_text_draw(5, results_half(320 - width), 85 + (sint32)index * 12, (const char *)psx_addr(text, 1));
    }
    if (R32(0x80064BEC) != 1)
        return 0;
    if ((pad_inputs[0].pressed & 0x10) && (sint32)R32(0x80065024) > 0)
        --R32(0x80065024);
    if ((pad_inputs[0].pressed & 0x40) && (sint32)R32(0x80065024) < 2)
        ++R32(0x80065024);
    if (!(pad_inputs[0].pressed & 0x4000))
        return 0;
    selection = R32(0x80065024);
    if (selection == 0 && R32(0x80064E5C) == 1)
    {
        route_idx = 1u + (game_selection.mode << 4) + league_session.stage;
        if (route_idx >= sizeof(track_routes))
            abort();
        league_progress.valid = track_routes[route_idx] == 255 ? 0 : 1;
        league_session.save_stage = league_session.stage + (R32(0x80064ED4) == 1 ? 1 : 0);
        league_transfer_snapshot(0);
        R32(0x80064E68) = 12;
    }
    else if (selection == 1 && R32(0x80064E5C) == 1)
    {
        R32(0x80064E68) = 6;
        R32(0x80065020) = 1;
    }
    else if (selection == 2)
        return 1;
    return 0;
}

uint32 sub_8002AD28(void)
{
    uint32 route_idx;
    PSX_RECT image_rect = {0, 0, 320, 256};
    PSX_RECT background_rect = {704, 0, 320, 256};
    char path[64];
    uint32 buffer, special = 0, value, result, saved = 0;
    sint32 random, divisor;
    frame_select_next_buffer();
    frame_begin_draw();
    frame_select_next_buffer();
    frame_begin_draw();
    buffer = resource_heap_alloc_guest(0x28800);
    R32(0x80065324) = buffer;
    VSync(0);
    DrawSync(0);
    draft_agent3_missing_8003D914(0);
    frame_set_display_mode(0);
    frame_state.buffers[0].display.screen.x = (uint16)game_settings.scr_x;
    frame_state.buffers[1].display.screen.x = (uint16)game_settings.scr_x;
    frame_state.buffers[0].display.screen.y = (uint16)game_settings.scr_y;
    frame_state.buffers[1].display.screen.y = (uint16)game_settings.scr_y;
    frame_select_next_buffer();
    frame_submit_environment();
    /* Original formatter receives the fixed PRES\\RESULTS.TIM literal */
    strcpy(path, (const char *)psx_addr(0x80011134, 1));
    sub_8004225C(path, buffer, 0x28800);
    R32(0x80065218) = frame_state.buffer_index;
    LoadImagePSX(&image_rect, (uint32 *)psx_addr(buffer + 20, 320 * 256 * 2));
    image_rect.y = 256;
    LoadImagePSX(&image_rect, (uint32 *)psx_addr(buffer + 20, 320 * 256 * 2));
    DrawSync(0);
    image_rect.y = 0;
    MoveImage(&image_rect, 704, 0);
    DrawSync(0);
    VSync(0);
    draft_agent3_missing_8003D914(1);
    random = (sint32)randPSX();
    divisor = (sint32)music_track_count;
    if (!divisor)
        xport_mips_break(7);
    if (divisor == -1 && (uint32)random == 0x80000000)
        xport_mips_break(6);
    music_play_track((uint32)(random % divisor));
    if (race_flow.replay_active == 1)
        R32(0x80065074) = 3;
    while (R32(0x80065074) != 666)
    {
        pads_sample();
        race_font_packets_begin();
        frame_select_next_buffer();
        frame_begin_draw();
        VSync(0);
        frame_submit_environment();
        if (R32(0x80064BD8))
            MoveImage(&background_rect, 0, (sint32)(frame_state.buffer_index << 8));
        switch (R32(0x80065074))
        {
            case 0:
                sub_800294BC();
                R32(0x80065074) = 1;
                /* Fall through */
            case 1:
                sub_8002ABE4();
                value = sub_800254DC();
                if (value == 1)
                    R32(0x80065074) = game_selection.player_count == 2 ? 4 : 3;
                else if (value == 2)
                    R32(0x80065074) = 666;
                break;
            case 3:
                value = sub_800286BC();
                if (!saved && !race_flow.replay_active && !race_flow.attract_active)
                {
                    /* Capture league continuation after qualification and unlocks */
                    if (game_selection.mode >= 7 && game_selection.mode < 12)
                    {
                        route_idx = 1u + (game_selection.mode << 4) + league_session.stage;
                        if (route_idx >= sizeof(track_routes))
                            abort();
                        league_progress.valid = track_routes[route_idx] == 255 ? 0 : 1;
                        league_session.save_stage = league_session.stage + (R32(0x80064ED4) == 1 ? 1 : 0);
                        league_transfer_snapshot(0);
                    }
                    if (save_write() != 1)
                        draft_agent1_missing_diagnostic("Unable to save race progress\n");
                    saved = 1;
                }
                switch (value)
                {
                    case 1:
                        if (!R32(0x80064ED4))
                            race_flow.repeat_requested = 1;
                        R32(0x80065074) = 666;
                        break;
                    case 2:
                    case 13:
                        race_flow.replay_requested = 1;
                        R32(0x80065074) = 666;
                        break;
                    case 3:
                    case 14:
                        R32(0x80064EC4) = 1;
                        R32(0x80065074) = 1;
                        break;
                    case 5:
                        R32(0x80065074) = 7;
                        break;
                    case 11:
                        R32(0x80065074) = 666;
                        break;
                    case 12:
                        race_flow.repeat_requested = 1;
                        R32(0x80065074) = 666;
                        break;
                }
                break;
            case 4:
                if (sub_800272F0() == 1)
                    R32(0x80065074) = 3;
                break;
            case 7:
                value = sub_80024D60(5, 1);
                if (value == 1)
                {
                    special = 1;
                    if (R32(0x80064BE0) == 0xFFFFFFFF)
                        R32(0x80064BE0) = game_selection.mode + 100;
                    R32(0x80065074) = 666;
                }
                else if (value == 2)
                    R32(0x80065074) = 3;
                break;
        }
        music_poll();
        DrawSync(0);
        frame_submit_ordering_table();
        value = R32(0x80065074);
        ++R32(0x80064EBC);
        if (value == 666)
            break;
    }
    sub_8001DE6C();
    if (special)
        sub_8002BC5C(0x8005A624);
    if (race_flow.replay_requested != 1 && race_flow.repeat_requested != 1 && !special && (sint32)game_selection.mode >= 7)
    {
        value = league_session.stage + 1;
        league_session.stage = value;
        route_idx = (game_selection.mode << 4) + value;
        if (route_idx >= sizeof(track_routes))
            abort();
        value = track_routes[route_idx];
        if (value == 255)
        {
            if (R32(0x800656B8) == 1)
                sub_8002BC5C(0x8005A508);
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
    R32(0x80065074) = 0;
    R32(0x800656B4) = result;
    return result;
}
