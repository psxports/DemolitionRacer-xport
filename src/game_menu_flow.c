#include <stdlib.h>
#include <string.h>

#include "draft_signatures.h"

MENU_FLOW menu_flow;
MENU_COMMAND_HISTORY menu_commands;
uint8 menu_last_sel[32];

static void copy_name(char *destination, const char *source)
{
    uint32 first, second;
    memcpy(&first, source, 4u);
    memcpy(&second, source + 4, 4u);
    memcpy(destination, &first, 4u);
    memcpy(destination + 4, &second, 4u);
}

static void advance_single(void)
{
    FUNCTION_MARKER(0x8009F5D0u, "PRES.BIN");
    uint32 phase = menu_flow.action, player;
    if (phase == 7u)
    {
        player = game_selection.vehicle;
        game_selection.player_count = 1u;
        menu_flow.race_requested = 1u;
        race_paints[0] = vehicle_paints[0] + player;
        race_paints[1] = vehicle_paints[1] + player;
        return;
    }
    switch (menu_flow.step)
    {
        case 0u:
            phase = menu_flow.action;
            if (phase == 3u)
            {
                menu_flow.scr = 17u;
                menu_open(17u);
                menu_flow.step = 4u;
                menu_flow.next_scr = ~0u;
            }
            else if (phase == 1u)
            {
                menu_flow.track_grp = (sint32)game_selection.mode < 3 ? 1u : 2u;
                menu_flow.scr = 3u;
                menu_open(3u);
                menu_flow.next_scr = ~0u;
                menu_flow.step = 1u;
            }
            break;
        case 1u:
            phase = menu_flow.action;
            if (phase == 3u)
            {
                menu_flow.scr = 7u;
                menu_open(7u);
                menu_flow.next_scr = ~0u;
                menu_flow.step = 0u;
            }
            else
            {
                menu_flow.scr = 4u;
                menu_open(4u);
                menu_flow.next_scr = ~0u;
                menu_flow.step = 2u;
            }
            break;
        case 2u:
            phase = menu_flow.action;
            if (phase == 3u)
            {
                menu_flow.scr = 3u;
                menu_open(3u);
                menu_flow.next_scr = ~0u;
                menu_flow.step = 1u;
            }
            else if (phase == 2u)
            {
                player = game_selection.vehicle;
                menu_flow.scr = 9u;
                menu_flow.paint_context = 0u;
                paint_edit = vehicle_paints[0] + player;
                menu_open(9u);
                menu_flow.next_scr = ~0u;
                menu_flow.step = 3u;
            }
            break;
        case 3u:
            phase = menu_flow.action;
            if (phase == 3u || phase == 1u)
            {
                menu_flow.scr = 4u;
                menu_open(4u);
                menu_flow.next_scr = ~0u;
                menu_flow.step = 2u;
                phase = menu_flow.action;
            }
            goto finish_name;
        case 4u:
            phase = menu_flow.action;
        finish_name:
            if (phase == 3u)
            {
                if ((sint32)active_name_edit->cursor > 0)
                    copy_name(player_names[0], player_name_edits[0].text);
                menu_flow.route = 0u;
                menu_flow.scr = 0u;
                menu_open(0u);
                menu_flow.next_scr = ~0u;
            }
            else if (phase == 1u)
            {
                copy_name(player_names[0], player_name_edits[0].text);
                menu_flow.scr = 7u;
                menu_open(7u);
                menu_flow.step = 0u;
                menu_flow.next_scr = ~0u;
            }
            break;
        default:
            break;
    }
}

static void advance_split(void)
{
    FUNCTION_MARKER(0x8009F948u, "PRES.BIN");
    uint32 phase = menu_flow.action, player;
    if (phase == 7u)
    {
        game_selection.player_count = 1u;
        menu_flow.race_requested = 1u;
        return;
    }
    switch (menu_flow.step)
    {
        case 0u:
            phase = menu_flow.action;
            if (phase == 3u)
            {
                menu_flow.name_target = 1u;
                goto name_entry;
            }
            menu_flow.track_grp = game_selection.mode - 3u < 2u ? 2u : 1u;
            menu_flow.scr = 3u;
            menu_open(3u);
            menu_flow.next_scr = ~0u;
            menu_flow.step = 1u;
            break;
        case 1u:
            phase = menu_flow.action;
            if (phase == 3u)
                goto opening;
            goto cars;
        case 2u:
            phase = menu_flow.action;
            if (phase == 3u)
            {
                menu_flow.scr = 3u;
                menu_open(3u);
                menu_flow.next_scr = ~0u;
                menu_flow.step = 1u;
            }
            else
                goto first_car;
            break;
        case 3u:
            phase = menu_flow.action;
            if (phase == 3u)
            {
            cars:
                menu_flow.scr = 16u;
                menu_open(16u);
                menu_flow.next_scr = ~0u;
                menu_flow.step = 2u;
            }
            else
            {
                player = game_selection.vehicle;
                menu_flow.scr = 9u;
                menu_flow.paint_context = 3u;
                paint_edit = vehicle_paints[1] + player;
                menu_open(9u);
                menu_flow.next_scr = ~0u;
                menu_flow.step = 4u;
            }
            break;
        case 4u:
            phase = menu_flow.action;
            if (phase == 3u)
            {
            first_car:
                player = game_selection.vehicle;
                menu_flow.paint_context = 2u;
                menu_flow.scr = 9u;
                paint_edit = vehicle_paints[0] + player;
                menu_open(9u);
                menu_flow.next_scr = ~0u;
                menu_flow.step = 3u;
            }
            else
            {
                player = game_selection.vehicle;
                game_selection.player_count = 2u;
                menu_flow.race_requested = 1u;
                race_paints[0] = vehicle_paints[0] + player;
                race_paints[1] = vehicle_paints[1] + player;
            }
            break;
        case 5u:
            phase = menu_flow.action;
            if (phase == 3u)
                goto opening;
            menu_flow.scr = 16u;
            menu_open(16u);
            menu_flow.next_scr = ~0u;
            menu_flow.step = 6u;
            break;
        case 6u:
            phase = menu_flow.action;
            if (phase == 3u)
            {
                if ((sint32)active_name_edit->cursor > 0)
                    copy_name(player_names[0], player_name_edits[0].text);
                menu_flow.route = 0u;
                menu_flow.scr = 0u;
                menu_open(0u);
                menu_flow.next_scr = ~0u;
            }
            else if (phase == 1u)
            {
                copy_name(player_names[0], player_name_edits[0].text);
                menu_flow.name_target = phase;
            name_entry:
                menu_flow.scr = 17u;
                menu_open(17u);
                menu_flow.next_scr = ~0u;
                menu_flow.step = 7u;
            }
            break;
        case 7u:
            phase = menu_flow.action;
            if (phase == 3u)
            {
                if ((sint32)active_name_edit->cursor > 0)
                    copy_name(player_names[1], player_name_edits[1].text);
                menu_flow.step = 6u;
                menu_flow.name_target = 0u;
                menu_flow.scr = 17u;
                menu_open(17u);
                menu_flow.next_scr = ~0u;
            }
            else if (phase == 1u)
            {
                copy_name(player_names[1], player_name_edits[1].text);
            opening:
                menu_flow.scr = 15u;
                menu_open(15u);
                menu_flow.next_scr = ~0u;
                menu_flow.step = 0u;
            }
            break;
        default:
            break;
    }
}

static void advance_league(void)
{
    FUNCTION_MARKER(0x8009F1F0u, "PRES.BIN");
    uint32 phase = menu_flow.action, player, type, route_idx;
    MENU_OBJECT_DESC *descriptor;
    if (phase == 7u)
    {
        player = game_selection.vehicle;
        type = game_selection.mode;
        game_selection.player_count = 1u;
        menu_flow.race_requested = 1u;
        race_paints[0] = vehicle_paints[0] + player;
        race_paints[1] = vehicle_paints[1] + player;
        route_idx = (type << 4) + league_session.stage;
        if (route_idx >= sizeof(track_routes))
            abort();
        game_selection.track = track_routes[route_idx];
        return;
    }
    switch (menu_flow.step)
    {
        case 0u:
            phase = menu_flow.action;
            if (phase == 3u)
            {
                menu_flow.scr = 0u;
                menu_open(0u);
                menu_flow.next_scr = ~0u;
                menu_flow.route = 0u;
            }
            else if (phase == 1u)
            {
                descriptor = menu_objects.node[menu_nav.object_ref[menu_nav.sel] - 1u].desc;
                if (descriptor->content.text_ref == 0x800A65F4u)
                {
                    menu_flow.name_target = 2u;
                    menu_flow.scr = 17u;
                    menu_open(17u);
                    menu_flow.next_scr = ~0u;
                    menu_flow.step = phase;
                }
            }
            break;
        case 1u:
            phase = menu_flow.action;
            if (phase == 3u)
            {
                if ((sint32)active_name_edit->cursor > 0)
                    copy_name(player_names[0], player_name_edits[0].text);
                menu_flow.scr = 11u;
                menu_open(11u);
                menu_flow.next_scr = ~0u;
                menu_flow.step = 0u;
            }
            else if (phase == 1u)
            {
                copy_name(player_names[0], player_name_edits[0].text);
                goto cross_menu;
            }
            break;
        case 2u:
            phase = menu_flow.action;
            if (phase == 3u)
            {
                menu_flow.name_target = 2u;
                menu_flow.scr = 17u;
                menu_open(17u);
                menu_flow.next_scr = ~0u;
                menu_flow.step = 1u;
            }
            else if (phase == 1u)
            {
                draft_agent1_missing_diagnostic("%s", (const char *)psx_addr(0x800A9B7Cu, 1u));
                goto car_menu;
            }
            break;
        case 3u:
            phase = menu_flow.action;
            if (phase == 3u)
            {
            cross_menu:
                menu_flow.scr = 12u;
                menu_open(12u);
                menu_flow.next_scr = ~0u;
                menu_flow.step = 2u;
            }
            else if (phase == 1u)
            {
                draft_agent1_missing_diagnostic("%s", (const char *)psx_addr(0x800A9B8Cu, 1u));
            }
            else if (phase == 2u)
            {
                draft_agent1_missing_diagnostic("%s", (const char *)psx_addr(0x800A9B9Cu, 1u));
                player = game_selection.vehicle;
                menu_flow.scr = 9u;
                menu_flow.paint_context = 0u;
                paint_edit = vehicle_paints[0] + player;
                menu_open(9u);
                menu_flow.next_scr = ~0u;
                menu_flow.step = 4u;
            }
            break;
        case 4u:
            phase = menu_flow.action;
            if (phase == 3u || phase == 1u)
            {
            car_menu:
                menu_flow.scr = 4u;
                menu_open(4u);
                menu_flow.next_scr = ~0u;
                menu_flow.step = 3u;
            }
            break;
        default:
            break;
    }
}

void menu_advance(void)
{
    FUNCTION_MARKER(0x8009FE34u, "PRES.BIN");
    uint32 state = menu_flow.route, object, next;
    if (!state)
    {
        /* TODO: Close the original null-navigation low-memory observation */
        object = menu_nav.object_ref[menu_nav.sel] ? menu_objects.node[menu_nav.object_ref[menu_nav.sel] - 1u].desc->content.text_ref : r_u32(r_u32(0u) + 4u);
        if (object == 0x800A25D4u || object == 0x800A2658u)
        {
            if (object == 0x800A25D4u)
                menu_flow.name_target = 2u;
            else
                menu_flow.name_target = 0u;
            menu_flow.scr = 17u;
            menu_open(17u);
            menu_flow.next_scr = 0xFFFFFFFFu;
            menu_flow.step = object == 0x800A25D4u ? 4u : 6u;
            menu_flow.route = object == 0x800A25D4u ? 1u : 2u;
        }
        else if (object == 0x800A2770u || object == 0x800A26D4u)
        {
            next = object == 0x800A2770u ? 2u : 11u;
            menu_flow.scr = next;
            menu_open(next);
            menu_flow.next_scr = 0xFFFFFFFFu;
            menu_flow.step = 0u;
            menu_flow.route = object == 0x800A2770u ? 4u : 3u;
        }
    }
    else if (state == 4u)
    {
        if (menu_flow.action == 7u)
        {
            game_selection.player_count = 1u;
            menu_flow.race_requested = 1u;
        }
        else
        {
            next = menu_flow.next_scr;
            menu_flow.scr = next;
            menu_open(next);
            next = menu_flow.scr;
            menu_flow.next_scr = 0xFFFFFFFFu;
            if (!next)
                menu_flow.route = 0u;
        }
    }
    else if (state == 1u)
    {
        game_selection.player_count = 1u;
        advance_single();
    }
    else if (state == 2u)
    {
        game_selection.player_count = 2u;
        advance_split();
    }
    else if (state == 3u)
    {
        game_selection.player_count = 1u;
        advance_league();
    }
}

void menu_record_commands(void)
{
    FUNCTION_MARKER(0x8009279Cu, "PRES.BIN");
    uint32 buttons = pad_inputs[0].pressed;
    uint32 command = 0u;
    if (buttons & 0x4000u)
        command = 1u;
    else if (buttons & 0x1000u)
        command = 4u;
    else if (buttons & 0x8000u)
        command = 2u;
    else if (buttons & 0x2000u)
        command = 3u;
    if (command != 0u)
    {
        menu_commands.command[menu_commands.next] = (uint8)command;
        menu_commands.next = menu_commands.next + 1u;
    }
    menu_commands.next &= 15u;
}

void menu_check_unlock_sequence(void)
{
    FUNCTION_MARKER(0x80092854u, "PRES.BIN");
    uint32 start;
    for (start = 0u; start < 8u; ++start)
    {
        if (menu_commands.command[start & 15u] != 1u)
            continue;
        if (menu_commands.command[(start + 1u) & 15u] != 1u)
            continue;
        if (menu_commands.command[(start + 2u) & 15u] != 2u)
            continue;
        if (menu_commands.command[(start + 3u) & 15u] != 2u)
            continue;
        if (menu_commands.command[(start + 4u) & 15u] != 4u)
            continue;
        if (menu_commands.command[(start + 5u) & 15u] != 4u)
            continue;
        if (menu_commands.command[(start + 6u) & 15u] != 3u)
            continue;
        if (menu_commands.command[(start + 7u) & 15u] != 3u)
            continue;
        progress_unlock_all();
        break;
    }
}
