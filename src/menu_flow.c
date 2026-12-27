#include <stdlib.h>
#include <string.h>

#include "game.h"

MENU_SESSION menu_session;
MENU_FLOW menu_flow;
MENU_COMMAND_HISTORY menu_commands;
uint8 menu_last_sel[32];

void menu_reset_selections(void)
{
    FUNCTION_MARKER(0x8002B2FC, "SLUS_009.69");
    static const PAINT_GRADIENT initial_gradient = {
        {{255, 255, 255, 0}, {0, 24, 248, 0}},
        {{0, 0, 0, 0},       {0, 0, 0, 0}   }
    };
    memset(menu_last_sel, 0, sizeof(menu_last_sel));
    paint_gradient = initial_gradient;
}

static void copy_name(char *destination, const char *source)
{
    uint32 first, second;
    memcpy(&first, source, 4);
    memcpy(&second, source + 4, 4);
    memcpy(destination, &first, 4);
    memcpy(destination + 4, &second, 4);
}

static void advance_single(void)
{
    FUNCTION_MARKER(0x8009F5D0, "PRES.BIN");
    uint32 phase = menu_flow.action, player;
    if (phase == 7)
    {
        player = game_selection.vehicle;
        game_selection.player_count = 1;
        menu_flow.race_requested = 1;
        race_paints[0] = vehicle_paints[0] + player;
        race_paints[1] = vehicle_paints[1] + player;
        return;
    }
    switch (menu_flow.step)
    {
        case 0u:
            phase = menu_flow.action;
            if (phase == 3)
            {
                menu_flow.scr = 17;
                menu_open(17);
                menu_flow.step = 4;
                menu_flow.next_scr = ~0;
            }
            else if (phase == 1)
            {
                menu_flow.track_grp = (sint32)game_selection.mode < 3 ? 1 : 2;
                menu_flow.scr = 3;
                menu_open(3);
                menu_flow.next_scr = ~0;
                menu_flow.step = 1;
            }
            break;
        case 1u:
            phase = menu_flow.action;
            if (phase == 3)
            {
                menu_flow.scr = 7;
                menu_open(7);
                menu_flow.next_scr = ~0;
                menu_flow.step = 0;
            }
            else
            {
                menu_flow.scr = 4;
                menu_open(4);
                menu_flow.next_scr = ~0;
                menu_flow.step = 2;
            }
            break;
        case 2u:
            phase = menu_flow.action;
            if (phase == 3)
            {
                menu_flow.scr = 3;
                menu_open(3);
                menu_flow.next_scr = ~0;
                menu_flow.step = 1;
            }
            else if (phase == 2)
            {
                player = game_selection.vehicle;
                menu_flow.scr = 9;
                menu_flow.paint_context = 0;
                paint_edit = vehicle_paints[0] + player;
                menu_open(9);
                menu_flow.next_scr = ~0;
                menu_flow.step = 3;
            }
            break;
        case 3u:
            phase = menu_flow.action;
            if (phase == 3 || phase == 1)
            {
                menu_flow.scr = 4;
                menu_open(4);
                menu_flow.next_scr = ~0;
                menu_flow.step = 2;
                phase = menu_flow.action;
            }
            goto finish_name;
        case 4u:
            phase = menu_flow.action;
        finish_name:
            if (phase == 3)
            {
                if ((sint32)active_name_edit->cursor > 0)
                    copy_name(player_names[0], player_name_edits[0].text);
                menu_flow.route = 0;
                menu_flow.scr = 0;
                menu_open(0);
                menu_flow.next_scr = ~0;
            }
            else if (phase == 1)
            {
                copy_name(player_names[0], player_name_edits[0].text);
                menu_flow.scr = 7;
                menu_open(7);
                menu_flow.step = 0;
                menu_flow.next_scr = ~0;
            }
            break;
        default:
            break;
    }
}

static void advance_split(void)
{
    FUNCTION_MARKER(0x8009F948, "PRES.BIN");
    uint32 phase = menu_flow.action, player;
    if (phase == 7)
    {
        game_selection.player_count = 1;
        menu_flow.race_requested = 1;
        return;
    }
    switch (menu_flow.step)
    {
        case 0u:
            phase = menu_flow.action;
            if (phase == 3)
            {
                menu_flow.name_target = 1;
                goto name_entry;
            }
            menu_flow.track_grp = game_selection.mode - 3 < 2 ? 2 : 1;
            menu_flow.scr = 3;
            menu_open(3);
            menu_flow.next_scr = ~0;
            menu_flow.step = 1;
            break;
        case 1u:
            phase = menu_flow.action;
            if (phase == 3)
                goto opening;
            goto cars;
        case 2u:
            phase = menu_flow.action;
            if (phase == 3)
            {
                menu_flow.scr = 3;
                menu_open(3);
                menu_flow.next_scr = ~0;
                menu_flow.step = 1;
            }
            else
                goto first_car;
            break;
        case 3u:
            phase = menu_flow.action;
            if (phase == 3)
            {
            cars:
                menu_flow.scr = 16;
                menu_open(16);
                menu_flow.next_scr = ~0;
                menu_flow.step = 2;
            }
            else
            {
                player = game_selection.vehicle;
                menu_flow.scr = 9;
                menu_flow.paint_context = 3;
                paint_edit = vehicle_paints[1] + player;
                menu_open(9);
                menu_flow.next_scr = ~0;
                menu_flow.step = 4;
            }
            break;
        case 4u:
            phase = menu_flow.action;
            if (phase == 3)
            {
            first_car:
                player = game_selection.vehicle;
                menu_flow.paint_context = 2;
                menu_flow.scr = 9;
                paint_edit = vehicle_paints[0] + player;
                menu_open(9);
                menu_flow.next_scr = ~0;
                menu_flow.step = 3;
            }
            else
            {
                player = game_selection.vehicle;
                game_selection.player_count = 2;
                menu_flow.race_requested = 1;
                race_paints[0] = vehicle_paints[0] + player;
                race_paints[1] = vehicle_paints[1] + player;
            }
            break;
        case 5u:
            phase = menu_flow.action;
            if (phase == 3)
                goto opening;
            menu_flow.scr = 16;
            menu_open(16);
            menu_flow.next_scr = ~0;
            menu_flow.step = 6;
            break;
        case 6u:
            phase = menu_flow.action;
            if (phase == 3)
            {
                if ((sint32)active_name_edit->cursor > 0)
                    copy_name(player_names[0], player_name_edits[0].text);
                menu_flow.route = 0;
                menu_flow.scr = 0;
                menu_open(0);
                menu_flow.next_scr = ~0;
            }
            else if (phase == 1)
            {
                copy_name(player_names[0], player_name_edits[0].text);
                menu_flow.name_target = phase;
            name_entry:
                menu_flow.scr = 17;
                menu_open(17);
                menu_flow.next_scr = ~0;
                menu_flow.step = 7;
            }
            break;
        case 7u:
            phase = menu_flow.action;
            if (phase == 3)
            {
                if ((sint32)active_name_edit->cursor > 0)
                    copy_name(player_names[1], player_name_edits[1].text);
                menu_flow.step = 6;
                menu_flow.name_target = 0;
                menu_flow.scr = 17;
                menu_open(17);
                menu_flow.next_scr = ~0;
            }
            else if (phase == 1)
            {
                copy_name(player_names[1], player_name_edits[1].text);
            opening:
                menu_flow.scr = 15;
                menu_open(15);
                menu_flow.next_scr = ~0;
                menu_flow.step = 0;
            }
            break;
        default:
            break;
    }
}

static void advance_league(void)
{
    FUNCTION_MARKER(0x8009F1F0, "PRES.BIN");
    uint32 phase = menu_flow.action, player, type, route_idx;
    if (phase == 7)
    {
        player = game_selection.vehicle;
        type = game_selection.mode;
        game_selection.player_count = 1;
        menu_flow.race_requested = 1;
        race_paints[0] = vehicle_paints[0] + player;
        race_paints[1] = vehicle_paints[1] + player;
        route_idx = (type << 4) + league_session.stage;
        XASSERT(route_idx < sizeof(track_routes));
        game_selection.track = track_routes[route_idx];
        return;
    }
    switch (menu_flow.step)
    {
        case 0u:
            phase = menu_flow.action;
            if (phase == 3)
            {
                menu_flow.scr = 0;
                menu_open(0);
                menu_flow.next_scr = ~0;
                menu_flow.route = 0;
            }
            else if (phase == 1)
            {
                if (menu_objects.node[menu_nav.object_ref[menu_nav.sel] - 1].desc->content.label == LABEL_LEAGUE_MENU)
                {
                    menu_flow.name_target = 2;
                    menu_flow.scr = 17;
                    menu_open(17);
                    menu_flow.next_scr = ~0;
                    menu_flow.step = phase;
                }
            }
            break;
        case 1u:
            phase = menu_flow.action;
            if (phase == 3)
            {
                if ((sint32)active_name_edit->cursor > 0)
                    copy_name(player_names[0], player_name_edits[0].text);
                menu_flow.scr = 11;
                menu_open(11);
                menu_flow.next_scr = ~0;
                menu_flow.step = 0;
            }
            else if (phase == 1)
            {
                copy_name(player_names[0], player_name_edits[0].text);
                goto cross_menu;
            }
            break;
        case 2u:
            phase = menu_flow.action;
            if (phase == 3)
            {
                menu_flow.name_target = 2;
                menu_flow.scr = 17;
                menu_open(17);
                menu_flow.next_scr = ~0;
                menu_flow.step = 1;
            }
            else if (phase == 1)
            {
                goto car_menu;
            }
            break;
        case 3u:
            phase = menu_flow.action;
            if (phase == 3)
            {
            cross_menu:
                menu_flow.scr = 12;
                menu_open(12);
                menu_flow.next_scr = ~0;
                menu_flow.step = 2;
            }
            else if (phase == 2)
            {
                player = game_selection.vehicle;
                menu_flow.scr = 9;
                menu_flow.paint_context = 0;
                paint_edit = vehicle_paints[0] + player;
                menu_open(9);
                menu_flow.next_scr = ~0;
                menu_flow.step = 4;
            }
            break;
        case 4u:
            phase = menu_flow.action;
            if (phase == 3 || phase == 1)
            {
            car_menu:
                menu_flow.scr = 4;
                menu_open(4);
                menu_flow.next_scr = ~0;
                menu_flow.step = 3;
            }
            break;
        default:
            break;
    }
}

void menu_advance(void)
{
    FUNCTION_MARKER(0x8009FE34, "PRES.BIN");
    MENU_LABEL_ID object;
    if (!menu_flow.route)
    {
        object = menu_nav.object_ref[menu_nav.sel] ? menu_objects.node[menu_nav.object_ref[menu_nav.sel] - 1].desc->content.label : LABEL_NONE;
        if (object == LABEL_SINGLE_RACE || object == LABEL_TWO_PLAYER)
        {
            if (object == LABEL_SINGLE_RACE)
                menu_flow.name_target = 2;
            else
                menu_flow.name_target = 0;
            menu_flow.scr = 17;
            menu_open(17);
            menu_flow.next_scr = 0xFFFFFFFF;
            menu_flow.step = object == LABEL_SINGLE_RACE ? 4 : 6;
            menu_flow.route = object == LABEL_SINGLE_RACE ? 1 : 2;
        }
        else if (object == LABEL_OPTIONS || object == LABEL_LEAGUE)
        {
            menu_flow.scr = (object == LABEL_OPTIONS ? 2 : 11);
            menu_open(menu_flow.scr);
            menu_flow.next_scr = 0xFFFFFFFF;
            menu_flow.step = 0;
            menu_flow.route = object == LABEL_OPTIONS ? 4 : 3;
        }
    }
    else if (menu_flow.route == 4)
    {
        if (menu_flow.action == 7)
        {
            game_selection.player_count = 1;
            menu_flow.race_requested = 1;
        }
        else
        {
            menu_flow.scr = menu_flow.next_scr;
            menu_open(menu_flow.scr);
            menu_flow.next_scr = 0xFFFFFFFF;
            if (!menu_flow.scr)
                menu_flow.route = 0;
        }
    }
    else if (menu_flow.route == 1)
    {
        game_selection.player_count = 1;
        advance_single();
    }
    else if (menu_flow.route == 2)
    {
        game_selection.player_count = 2;
        advance_split();
    }
    else if (menu_flow.route == 3)
    {
        game_selection.player_count = 1;
        advance_league();
    }
}

void menu_record_commands(void)
{
    FUNCTION_MARKER(0x8009279C, "PRES.BIN");
    uint32 command = 0;
    if (pad_inputs[0].pressed & 0x4000)
        command = 1;
    else if (pad_inputs[0].pressed & 0x1000)
        command = 4;
    else if (pad_inputs[0].pressed & 0x8000)
        command = 2;
    else if (pad_inputs[0].pressed & 0x2000)
        command = 3;
    if (command != 0)
    {
        menu_commands.command[menu_commands.next] = (uint8)command;
        menu_commands.next += 1;
    }
    menu_commands.next &= 15;
}

void menu_check_unlock_sequence(void)
{
    FUNCTION_MARKER(0x80092854, "PRES.BIN");
    uint32 start;
    for (start = 0; start < 8; ++start)
    {
        if (menu_commands.command[start & 15] != 1)
            continue;
        if (menu_commands.command[start + 1 & 15] != 1)
            continue;
        if (menu_commands.command[start + 2 & 15] != 2)
            continue;
        if (menu_commands.command[start + 3 & 15] != 2)
            continue;
        if (menu_commands.command[start + 4 & 15] != 4)
            continue;
        if (menu_commands.command[start + 5 & 15] != 4)
            continue;
        if (menu_commands.command[start + 6 & 15] != 3)
            continue;
        if (menu_commands.command[start + 7 & 15] != 3)
            continue;
        progress_unlock_all();
        break;
    }
}
