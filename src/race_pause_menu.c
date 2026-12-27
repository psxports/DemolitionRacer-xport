#include "game.h"

/* Complete GAME overlay MIPS; no complete pseudocode export is available */
static void pause_link_packet(POLY_FT4 *packet)
{
    AddPrim(frame_state.current->ot + 2, packet);
}

static void pause_quad_position(POLY_FT4 *packet, uint32 x, uint32 y, uint32 width, uint32 height)
{
    setXY4(packet, x, y, x + width + 65535u, y, x, y + height + 65535u, x + width + 65535u, y + height + 65535u);
}

static void pause_volume_bar(sint32 x, sint32 y, const uint32 *volume, POLY_FT4 *backgrounds, POLY_FT4 *fills)
{
    uint32 index;
    for (index = 0; index < 8; ++index)
    {
        uint32 slot = index * 2 + frame_state.buffer_index;
        POLY_FT4 *fill = fills + slot, *background = backgrounds + slot;
        sint32 amount = (sint32)*volume / 512;
        uint32 segment_x;
        const TEXTURE_RECORD *texture, *fill_texture;
        setRGB0(fill, (sint32)index < amount ? 128u : 16u, (sint32)index < amount ? 208u : 96u, (sint32)index < amount ? 128u : 16u);
        texture = pause_screen.bar_back;
        fill_texture = pause_screen.bar_fill;
        segment_x = x + index * texture->w;
        pause_quad_position(fill, segment_x + 2, y + 3u, fill_texture->w, fill_texture->h);
        pause_quad_position(background, segment_x, y, texture->w, texture->h);
        pause_link_packet(fill);
        pause_link_packet(background);
    }
}

static void pause_draw_sfx_bar(sint32 x, sint32 y)
{
    FUNCTION_MARKER(0x800B96E0, "GAME.BIN");
    pause_volume_bar(x, y, &game_settings.sfx_volume, pause_screen.packet + PAUSE_SFX_BACK, pause_screen.packet + PAUSE_SFX_FILL);
}

static void pause_draw_music_bar(sint32 x, sint32 y)
{
    FUNCTION_MARKER(0x800B9A8C, "GAME.BIN");
    pause_volume_bar(x, y, &game_settings.music_volume, pause_screen.packet + PAUSE_MUSIC_BACK, pause_screen.packet + PAUSE_MUSIC_FILL);
}

static sint32 pause_half(uint32 value)
{
    return (sint32)(value + (value >> 31)) >> 1;
}

static const char *const pause_text_title[5] = {"PAUSED", "EN PAUSE", "PAUSA", "UNTERBRECHUNG", "PAUSA"};
static const char *const pause_text_resume[5] = {"CONTINUE", "CONTINUER", "CONTINUAR", "WEITER", "CONTINUA"};
static const char *const pause_text_sound[5] = {"SOUND VOLUME", "VOLUME SON", "VOLUMEN SONIDO", "LAUTSTfRKE TON", "VOLUME SONORO"};
static const char *const pause_text_music[5] = {"MUSIC VOLUME", "VOLUME MUSIQUE", "VOLUMEN MxSICA", "LAUTSTfRKE MUSIK", "VOLUME MUSICA"};
static const char *const pause_text_restart[5] = {"RESTART", "REDEMARRER", "REINICIAR", "NEUSTART", "RICOMINCIA"};
static const char *const pause_text_exit[5] = {"EXIT", "QUITTER", "SALIR", "BEENDEN", "ESCI"};
static const char *const pause_text_confirm[5] = {"ARE YOU SURE ?", "ETES-VOUS SkR ?", "rESTtS SEGURO?", "SIND SIE SICHER?", "SEI SICURO?"};
static const char *const pause_text_yes[5] = {"YES", "OUI", "Sv", "JA", "Ss"};
static const char *const pause_text_no[5] = {"NO", "NON", "NO", "NEIN", "NO"};
static const char *const pause_text_controller[5] = {"INSERT CONTROLLER", "INSERER CONTRwLEUR", "INSERTAR MANDOS", "CONTROLLER ANSCHLIESSEN", "COLLEGA IL CONTROLLER"};

static void pause_center_text(const char *const messages[5], sint32 y, sint32 highlighted)
{
    const char *text = messages[game_settings.language];
    uint32 width = race_text_measure(5, text);
    race_font_set_color(0);
    if (highlighted)
        race_font_set_color(3);
    race_text_draw(5, pause_half(320 - width), y, text);
}

void pause_update(uint32 port)
{
    const uint16 *buttons = &pad_inputs[port].pressed;
    FUNCTION_MARKER(0x800B9E38, "GAME.BIN");
    if (!pause_screen.confirm)
    {
        const TEXTURE_RECORD *texture = pause_screen.panel;
        sint32 top = pause_half(240 - texture->h);
        const char *text;
        uint32 width;
        race_font_set_color(2);
        text = pause_text_title[game_settings.language];
        width = race_text_measure(5, text);
        race_text_draw(5, pause_half(320 - width), top + 6, text);
        if (pause_screen.detached[0] || pause_screen.detached[1])
        {
            race_font_set_color(3);
            text = pause_text_controller[game_settings.language];
            width = race_text_measure(5, text);
            race_text_draw(5, pause_half(320 - width), top + 54, text);
        }
        else
        {
            pause_center_text(pause_text_resume, top + 18, pause_screen.sel == 0);
            pause_center_text(pause_text_sound, top + 30, pause_screen.sel == 1);
            texture = pause_screen.panel;
            pause_draw_sfx_bar(pause_half(320 - texture->w) + 16, top + 44);
            pause_center_text(pause_text_music, top + 52, pause_screen.sel == 2);
            texture = pause_screen.panel;
            pause_draw_music_bar(pause_half(320 - texture->w) + 16, top + 66);
            pause_center_text(pause_text_restart, top + 74, pause_screen.sel == 3);
            pause_center_text(pause_text_exit, top + 86, pause_screen.sel == 4);
            if (*buttons & 0x10u && (sint32)pause_screen.sel > 0)
                pause_screen.sel -= 1;
            if (*buttons & 0x40u && (sint32)pause_screen.sel < 4)
                pause_screen.sel += 1;
            if (*buttons & 0x80u && pause_screen.sel == 1 && ((sint32)game_settings.sfx_volume) > 0)
                game_settings.sfx_volume -= 512;
            if (*buttons & 0x20u && pause_screen.sel == 1 && ((sint32)game_settings.sfx_volume) < 4096)
                game_settings.sfx_volume += 512;
            if (*buttons & 0x80u && pause_screen.sel == 2 && ((sint32)game_settings.music_volume) > 0)
                game_settings.music_volume -= 512;
            if (*buttons & 0x20u && pause_screen.sel == 2 && ((sint32)game_settings.music_volume) < 4096)
                game_settings.music_volume += 512;
            game_settings.music_volume = (sint32)game_settings.music_volume < 0 ? 0 : (sint32)game_settings.music_volume > 4096 ? 4096 : game_settings.music_volume;
            game_settings.sfx_volume = (sint32)game_settings.sfx_volume < 0 ? 0 : (sint32)game_settings.sfx_volume > 4096 ? 4096 : game_settings.sfx_volume;
            music_update_volume();
        }
    }
    else
    {
        const char *text;
        uint32 width;
        pause_center_text(pause_text_confirm, 110, 0);
        text = pause_text_yes[game_settings.language];
        width = race_text_measure(5, text);
        race_font_set_color(0);
        if (!pause_screen.sel)
            race_font_set_color(3);
        race_text_draw(5, (sint32)(158 - width), 122, text);
        text = pause_text_no[game_settings.language];
        race_font_set_color(0);
        if (pause_screen.sel == 1)
            race_font_set_color(3);
        race_text_draw(5, 162, 122, text);
        if (*buttons & 0x80u && pause_screen.sel == 1)
            pause_screen.sel = 0;
        if (*buttons & 0x20u && !pause_screen.sel)
            pause_screen.sel = 1;
    }
    pause_link_packet(pause_screen.packet + PAUSE_PANEL + frame_state.buffer_index);
}
