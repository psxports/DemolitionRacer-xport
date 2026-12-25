#include "draft_signatures.h"

/* Complete GAME overlay MIPS; no complete pseudocode export is available */
static void pause_link_packet(POLY_FT4 *packet)
{
    AddPrim(frame_state.current->ot + 2u, packet);
}

static void pause_quad_position(POLY_FT4 *packet, uint32 x, uint32 y, uint32 width, uint32 height)
{
    setXY4(packet, x, y, x + width + 65535u, y, x, y + height + 65535u, x + width + 65535u, y + height + 65535u);
}

static void pause_volume_bar(sint32 x, sint32 y, const uint32 *volume, POLY_FT4 *backgrounds, POLY_FT4 *fills)
{
    uint32 index;
    for (index = 0u; index < 8u; ++index)
    {
        uint32 slot = index * 2u + frame_state.buffer_index;
        POLY_FT4 *fill = fills + slot, *background = backgrounds + slot;
        sint32 amount = (sint32)*volume / 512;
        uint32 segment_x;
        const TEXTURE_RECORD *texture, *fill_texture;
        setRGB0(fill,
            (sint32)index < amount ? 128u : 16u,
            (sint32)index < amount ? 208u : 96u,
            (sint32)index < amount ? 128u : 16u);
        texture = pause_screen.bar_back;
        fill_texture = pause_screen.bar_fill;
        segment_x = (uint32)x + index * texture->w;
        pause_quad_position(fill, segment_x + 2u, (uint32)y + 3u, fill_texture->w, fill_texture->h);
        pause_quad_position(background, segment_x, (uint32)y, texture->w, texture->h);
        pause_link_packet(fill);
        pause_link_packet(background);
    }
}

void pause_draw_sfx_bar(sint32 x, sint32 y)
{
    FUNCTION_MARKER(0x800B96E0u, "GAME.BIN");
    pause_volume_bar(x, y, &game_settings.sfx_volume, pause_screen.packet + PAUSE_SFX_BACK, pause_screen.packet + PAUSE_SFX_FILL);
}

void pause_draw_music_bar(sint32 x, sint32 y)
{
    FUNCTION_MARKER(0x800B9A8Cu, "GAME.BIN");
    pause_volume_bar(x, y, &game_settings.music_volume, pause_screen.packet + PAUSE_MUSIC_BACK, pause_screen.packet + PAUSE_MUSIC_FILL);
}

static sint32 pause_half(uint32 value)
{
    return (sint32)(value + (value >> 31)) >> 1;
}

static void pause_center_text(uint32 messages, sint32 y, sint32 highlighted)
{
    uint32 text = r_u32(messages + game_settings.language * 4u);
    uint32 width = race_text_measure(5u, (const char *)psx_addr(text, 1u));
    race_font_set_color(0u);
    if (highlighted)
        race_font_set_color(3u);
    race_text_draw(5u, pause_half(320u - width), y, (const char *)psx_addr(text, 1u));
}

void pause_update(uint32 port)
{
    const uint16 *buttons = &pad_inputs[port].pressed;
    FUNCTION_MARKER(0x800B9E38u, "GAME.BIN");
    if (!pause_screen.confirm)
    {
        const TEXTURE_RECORD *texture = pause_screen.panel;
        sint32 top = pause_half(240u - texture->h);
        uint32 text, width;
        sint32 value;
        race_font_set_color(2u);
        text = r_u32(0x800BFAF4u + game_settings.language * 4u);
        width = race_text_measure(5u, (const char *)psx_addr(text, 1u));
        race_text_draw(5u, pause_half(320u - width), top + 6, (const char *)psx_addr(text, 1u));
        if (pause_screen.detached[0] || pause_screen.detached[1])
        {
            race_font_set_color(3u);
            text = r_u32(0x800BFBA8u + game_settings.language * 4u);
            width = race_text_measure(5u, (const char *)psx_addr(text, 1u));
            race_text_draw(5u, pause_half(320u - width), top + 54, (const char *)psx_addr(text, 1u));
        }
        else
        {
            pause_center_text(0x800BFB08u, top + 18, pause_screen.sel == 0u);
            pause_center_text(0x800BFB1Cu, top + 30, pause_screen.sel == 1u);
            texture = pause_screen.panel;
            pause_draw_sfx_bar(pause_half(320u - texture->w) + 16, top + 44);
            pause_center_text(0x800BFB30u, top + 52, pause_screen.sel == 2u);
            texture = pause_screen.panel;
            pause_draw_music_bar(pause_half(320u - texture->w) + 16, top + 66);
            pause_center_text(0x800BFB44u, top + 74, pause_screen.sel == 3u);
            pause_center_text(0x800BFB58u, top + 86, pause_screen.sel == 4u);
            if ((*buttons & 0x10u) && (sint32)pause_screen.sel > 0)
                pause_screen.sel = pause_screen.sel - 1u;
            if ((*buttons & 0x40u) && (sint32)pause_screen.sel < 4)
                pause_screen.sel = pause_screen.sel + 1u;
            if ((*buttons & 0x80u) && pause_screen.sel == 1u && ((sint32)game_settings.sfx_volume) > 0)
                (game_settings.sfx_volume = game_settings.sfx_volume - 512u);
            if ((*buttons & 0x20u) && pause_screen.sel == 1u && ((sint32)game_settings.sfx_volume) < 4096)
                (game_settings.sfx_volume = game_settings.sfx_volume + 512u);
            if ((*buttons & 0x80u) && pause_screen.sel == 2u && ((sint32)game_settings.music_volume) > 0)
                (game_settings.music_volume = game_settings.music_volume - 512u);
            if ((*buttons & 0x20u) && pause_screen.sel == 2u && ((sint32)game_settings.music_volume) < 4096)
                (game_settings.music_volume = game_settings.music_volume + 512u);
            value = ((sint32)game_settings.music_volume);
            (game_settings.music_volume = value < 0 ? 0u : value > 4096 ? 4096u : (uint32)value);
            value = ((sint32)game_settings.sfx_volume);
            (game_settings.sfx_volume = value < 0 ? 0u : value > 4096 ? 4096u : (uint32)value);
            music_update_volume();
        }
    }
    else
    {
        uint32 text, width;
        pause_center_text(0x800BFB6Cu, 110, 0);
        text = r_u32(0x800BFB80u + game_settings.language * 4u);
        width = race_text_measure(5u, (const char *)psx_addr(text, 1u));
        race_font_set_color(0u);
        if (!pause_screen.sel)
            race_font_set_color(3u);
        race_text_draw(5u, (sint32)(158u - width), 122, (const char *)psx_addr(text, 1u));
        text = r_u32(0x800BFB94u + game_settings.language * 4u);
        race_font_set_color(0u);
        if (pause_screen.sel == 1u)
            race_font_set_color(3u);
        race_text_draw(5u, 162, 122, (const char *)psx_addr(text, 1u));
        if ((*buttons & 0x80u) && pause_screen.sel == 1u)
            pause_screen.sel = 0u;
        if ((*buttons & 0x20u) && !pause_screen.sel)
            pause_screen.sel = 1u;
    }
    pause_link_packet(pause_screen.packet + PAUSE_PANEL + frame_state.buffer_index);
}
