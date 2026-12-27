#include "game.h"

const SOUND_MENU sound_menu_defaults = {8, 8, 11};
SOUND_MENU sound_menu;

static MENU_OBJECT_DESC *pres_option_pointer(uint32 index)
{
    return menu_objects.node[index].desc;
}

void screen_menu_init(void)
{
    FUNCTION_MARKER(0x800964DC, "PRES.BIN");
    uint32 index = menu_nav.grp[0];
    uint32 x = 0 - game_settings.scr_x, y = 0 - game_settings.scr_y;
    uint32 horizontal = x + 255 & 0xffff | 0x20000;
    uint32 vertical = y + 120 & 0xffff | 0x20000;
    pres_option_pointer(index)->pos[0] = x + 304 & 0xffff;
    pres_option_pointer(index)->pos[1] = vertical;
    pres_option_pointer(index + 1)->pos[0] = x + 207 & 0xffff | 0x10000;
    pres_option_pointer(index + 1)->pos[1] = vertical;
    pres_option_pointer(index + 2)->pos[0] = horizontal;
    pres_option_pointer(index + 2)->pos[1] = y + 88 & 0xffff | 0x10000;
    pres_option_pointer(index + 3)->pos[0] = horizontal;
    pres_option_pointer(index + 3)->pos[1] = y + 152 & 0xffff;
}

void screen_menu_input(MENU_LABEL_ID object)
{
    FUNCTION_MARKER(0x80096608, "PRES.BIN");
    if (pad_inputs[0].pressed & 0x1000)
    {
        audio_play_menu_sound(3);
        menu_flow.action = 3;
        menu_flow.next_scr = 2;
        return;
    }
    if (menu_flow.transition_ticks)
        return;
    if (pad_inputs[0].buttons & 0x80 && (sint32)game_settings.scr_x > 0)
        game_settings.scr_x -= 1;
    if (pad_inputs[0].buttons & 0x20 && (sint32)game_settings.scr_x < 24)
        game_settings.scr_x += 1;
    if (pad_inputs[0].buttons & 0x10 && (sint32)game_settings.scr_y > 0)
        game_settings.scr_y -= 1;
    if (pad_inputs[0].buttons & 0x40 && (sint32)game_settings.scr_y < 24)
        game_settings.scr_y += 1;
    screen_menu_init();
}

static void pres_option_volume_bar(uint32 base, uint32 index, sint32 volume)
{
    uint32 object_idx = base + index;
    if ((sint32)index < volume)
    {
        menu_objects.node[object_idx].pulse_ticks = (uint16)index;
        menu_objects.node[object_idx].pulse = 1;
    }
    else
    {
        menu_objects.node[object_idx].pulse_ticks = 0;
        menu_objects.node[object_idx].pulse = 0;
    }
    menu_objects.node[object_idx].color[0] = 0;
    menu_objects.node[object_idx].color[1] = 16;
    menu_objects.node[object_idx].color[2] = 0;
}

void sound_menu_init(void)
{
    FUNCTION_MARKER(0x8009686C, "PRES.BIN");
    uint32 index;
    sound_menu.sfx_steps = (sint32)game_settings.sfx_volume / 256;
    sound_menu.music_steps = (sint32)game_settings.music_volume / 256;
    for (index = 0; index < 16; ++index)
    {
        pres_option_volume_bar(menu_nav.grp[0], index, (sint32)sound_menu.sfx_steps);
        pres_option_volume_bar(menu_nav.grp[1], index, (sint32)sound_menu.music_steps);
    }
}

static void pres_option_volume_raise(uint32 *count_value, const uint32 *group_first)
{
    sint32 count = *count_value;
    if (count < 16)
    {
        uint32 index = *group_first + count;
        menu_objects.node[index].pulse = 1;
        *count_value += 1;
    }
}

static void pres_option_volume_lower(uint32 *count_value, const uint32 *group_first)
{
    sint32 count = *count_value;
    if (count > 0)
    {
        uint32 index = *group_first + count - 1u;
        menu_objects.node[index].pulse = 0xffff;
        *count_value -= 1;
    }
}

void sound_menu_input(MENU_LABEL_ID object)
{
    FUNCTION_MARKER(0x80096AD4, "PRES.BIN");
    if (pad_inputs[0].pressed & 0x1000)
    {
        audio_play_menu_sound(3);
        menu_flow.action = 3;
        menu_flow.next_scr = 2;
    }
    if (pad_inputs[0].pressed & 0x20)
    {
        audio_play_menu_sound(2);
        if (object == LABEL_SFX_VOLUME && (sint32)sound_menu.sfx_steps < 16)
            pres_option_volume_raise(&sound_menu.sfx_steps, &menu_nav.grp[0]);
        else if (object == LABEL_MUSIC_VOLUME && (sint32)sound_menu.music_steps < 16)
            pres_option_volume_raise(&sound_menu.music_steps, &menu_nav.grp[1]);
        else if (object == LABEL_CD_TRACK && (sint32)sound_menu.track < (sint32)(music_track_count - 1))
            sound_menu.track += 1;
    }
    if (pad_inputs[0].pressed & 0x80)
    {
        audio_play_menu_sound(2);
        if (object == LABEL_SFX_VOLUME && (sint32)sound_menu.sfx_steps > 0)
            pres_option_volume_lower(&sound_menu.sfx_steps, &menu_nav.grp[0]);
        else if (object == LABEL_MUSIC_VOLUME && (sint32)sound_menu.music_steps > 0)
            pres_option_volume_lower(&sound_menu.music_steps, &menu_nav.grp[1]);
        else if (object == LABEL_CD_TRACK && (sint32)sound_menu.track > 0)
            sound_menu.track -= 1;
    }
    if (pad_inputs[0].pressed & 0x4000)
    {
        audio_play_menu_sound(0);
        if (object == LABEL_CD_TRACK && sound_menu.track != music.track)
            music_play_track(sound_menu.track);
    }
    menu_text_draw(2, 264, 133, music_tracks[sound_menu.track].title);
    menu_text_draw(2, 264, 157, music_tracks[sound_menu.track].artist);
    game_settings.music_volume = sound_menu.music_steps << 8;
    music_update_volume();
    game_settings.sfx_volume = sound_menu.sfx_steps << 8;
}
