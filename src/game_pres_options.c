#include "draft_signatures.h"

const SOUND_MENU sound_menu_defaults = {8u, 8u, 11u};
SOUND_MENU sound_menu;

extern void menu_text_draw(uint32 font, sint32 x, sint32 y, const char *text);

static MENU_OBJECT_DESC *pres_option_pointer(uint32 index)
{
    return menu_objects.node[index].desc;
}

static void pres_option_screen_positions(void)
{
    uint32 index = menu_nav.grp[0];
    uint32 x = 0u - game_settings.scr_x, y = 0u - game_settings.scr_y;
    uint32 horizontal = ((x + 255u) & 0xffffu) | 0x20000u;
    uint32 vertical = ((y + 120u) & 0xffffu) | 0x20000u;
    pres_option_pointer(index)->pos[0] = (x + 304u) & 0xffffu;
    pres_option_pointer(index)->pos[1] = vertical;
    pres_option_pointer(index + 1u)->pos[0] = ((x + 207u) & 0xffffu) | 0x10000u;
    pres_option_pointer(index + 1u)->pos[1] = vertical;
    pres_option_pointer(index + 2u)->pos[0] = horizontal;
    pres_option_pointer(index + 2u)->pos[1] = ((y + 88u) & 0xffffu) | 0x10000u;
    pres_option_pointer(index + 3u)->pos[0] = horizontal;
    pres_option_pointer(index + 3u)->pos[1] = (y + 152u) & 0xffffu;
}

void pres_800964DC(void)
{
    pres_option_screen_positions();
}

void pres_80096608(uint32 object)
{
    if (pad_inputs[0].pressed & 0x1000u)
    {
        sub_8001D01C(3u);
        menu_flow.action = 3u;
        menu_flow.next_scr = 2u;
        return;
    }
    if (menu_flow.transition_ticks)
        return;
    if ((pad_inputs[0].buttons & 0x80u) && (sint32)game_settings.scr_x > 0)
        (game_settings.scr_x = game_settings.scr_x - 1u);
    if ((pad_inputs[0].buttons & 0x20u) && (sint32)game_settings.scr_x < 24)
        (game_settings.scr_x = game_settings.scr_x + 1u);
    if ((pad_inputs[0].buttons & 0x10u) && (sint32)game_settings.scr_y > 0)
        (game_settings.scr_y = game_settings.scr_y - 1u);
    if ((pad_inputs[0].buttons & 0x40u) && (sint32)game_settings.scr_y < 24)
        (game_settings.scr_y = game_settings.scr_y + 1u);
    pres_option_screen_positions();
}

static void pres_option_volume_bar(uint32 base, uint32 index, sint32 volume)
{
    uint32 object_idx = base + index;
    if ((sint32)index < volume)
    {
        menu_objects.node[object_idx].pulse_ticks = (uint16)index;
        menu_objects.node[object_idx].pulse = 1u;
    }
    else
    {
        menu_objects.node[object_idx].pulse_ticks = 0u;
        menu_objects.node[object_idx].pulse = 0u;
    }
    menu_objects.node[object_idx].color[0] = 0u;
    menu_objects.node[object_idx].color[1] = 16u;
    menu_objects.node[object_idx].color[2] = 0u;
}

void sound_menu_init(void)
{
    FUNCTION_MARKER(0x8009686Cu, "PRES.BIN");
    uint32 index;
    sound_menu.sfx_steps = (uint32)((sint32)game_settings.sfx_volume / 256);
    sound_menu.music_steps = (uint32)((sint32)game_settings.music_volume / 256);
    for (index = 0u; index < 16u; ++index)
    {
        pres_option_volume_bar(menu_nav.grp[0], index, (sint32)sound_menu.sfx_steps);
        pres_option_volume_bar(menu_nav.grp[1], index, (sint32)sound_menu.music_steps);
    }
}

static void pres_option_volume_raise(uint32 *count_value, const uint32 *group_first)
{
    sint32 count = (sint32)*count_value;
    if (count < 16)
    {
        uint32 index = *group_first + (uint32)count;
        menu_objects.node[index].pulse = 1u;
        *count_value = *count_value + 1u;
    }
}

static void pres_option_volume_lower(uint32 *count_value, const uint32 *group_first)
{
    sint32 count = (sint32)*count_value;
    if (count > 0)
    {
        uint32 index = *group_first + (uint32)count - 1u;
        menu_objects.node[index].pulse = 0xffffu;
        *count_value = *count_value - 1u;
    }
}

void sound_menu_input(uint32 object)
{
    FUNCTION_MARKER(0x80096AD4u, "PRES.BIN");
    uint32 track;
    if (pad_inputs[0].pressed & 0x1000u)
    {
        sub_8001D01C(3u);
        menu_flow.action = 3u;
        menu_flow.next_scr = 2u;
    }
    if (pad_inputs[0].pressed & 0x20u)
    {
        sub_8001D01C(2u);
        if (object == 0x800A4A2Cu && (sint32)sound_menu.sfx_steps < 16)
            pres_option_volume_raise(&sound_menu.sfx_steps, &menu_nav.grp[0]);
        else if (object == 0x800A4AB0u && (sint32)sound_menu.music_steps < 16)
            pres_option_volume_raise(&sound_menu.music_steps, &menu_nav.grp[1]);
        else if (object == 0x800A4B34u && (sint32)sound_menu.track < (sint32)(music_track_count - 1u))
            sound_menu.track = sound_menu.track + 1u;
    }
    if (pad_inputs[0].pressed & 0x80u)
    {
        sub_8001D01C(2u);
        if (object == 0x800A4A2Cu && (sint32)sound_menu.sfx_steps > 0)
            pres_option_volume_lower(&sound_menu.sfx_steps, &menu_nav.grp[0]);
        else if (object == 0x800A4AB0u && (sint32)sound_menu.music_steps > 0)
            pres_option_volume_lower(&sound_menu.music_steps, &menu_nav.grp[1]);
        else if (object == 0x800A4B34u && (sint32)sound_menu.track > 0)
            sound_menu.track = sound_menu.track - 1u;
    }
    if (pad_inputs[0].pressed & 0x4000u)
    {
        sub_8001D01C(0u);
        if (object == 0x800A4B34u && sound_menu.track != music.track)
            music_play_track(sound_menu.track);
    }
    track = sound_menu.track;
    menu_text_draw(2u, 264, 133, music_tracks[track].title);
    track = sound_menu.track;
    menu_text_draw(2u, 264, 157, music_tracks[track].artist);
    (game_settings.music_volume = sound_menu.music_steps << 8);
    music_update_volume();
    (game_settings.sfx_volume = sound_menu.sfx_steps << 8);
}
