#include "game.h"
#include "psx_gpu.h"
#include <stdlib.h>

PAUSE_SCREEN pause_screen;

static void pause_packet(POLY_FT4 *packet, const TEXTURE_RECORD *texture, uint32 x, uint32 y)
{
    uint32 width = texture->w, height = texture->h;
    uint8 u = texture->u, v = texture->v;
    setPolyFT4(packet);
    setRGB0(packet, 128u, 128u, 128u);
    setUV4(packet, u, v, u + width - 1u, v, u, v + height - 1u, u + width - 1u, v + height - 1u);
    setXY4(packet, x, y, x + width + 65535u, y, x, y + height + 65535u, x + width + 65535u, y + height + 65535u);
    packet->p[1].attr = texture->tpage;
    packet->p[0].attr = texture->clut;
}

sint32 pause_run(void)
{
    FUNCTION_MARKER(0x800BA7B4, "GAME.BIN");
    FRAME_CLOCK clock;
    uint32 buffer, index, slot;
    const TEXTURE_RECORD *texture;
    pause_screen.detached[0] = (uint8)(pad_inputs[0].type == 255);
    if (race_config.last_local_player)
        pause_screen.detached[1] = (uint8)(pad_inputs[1].type == 255);
    if (pad_inputs[0].pressed & 8)
        pause_screen.controller = 0;
    else if (pad_inputs[1].pressed & 8 && game_selection.player_count == 2)
        pause_screen.controller = 1;
    else if (pause_screen.detached[0])
        pause_screen.controller = 0;
    else if (pause_screen.detached[1])
        pause_screen.controller = 1;
    else
        return 0;
    frame_step_end();
    frame_state.viewport_width = 320;
    pause_screen.confirm = 0;
    pause_screen.sel = 0;
    pause_screen.active = 1;
    pads_set_rumble(0, 0, 0);
    pads_set_rumble(1, 0, 0);
    audio_pause_voices();
    music_pause();
    if (game_selection.player_count == 2)
    {
        SetDefDrawEnv(&frame_state.buffers[0].draw, 0, 0, 320, 256);
        SetDefDrawEnv(&frame_state.buffers[1].draw, 0, 256, 320, 256);
    }
    pause_screen.panel = texture_lookup("Pause");
    pause_screen.bar_back = texture_lookup("Carve");
    pause_screen.bar_fill = texture_lookup("Light");
    texture = pause_screen.panel;
    {
        sint32 registered = sizeof(POLY_FT4) == 40u && gpu_register_packet_range(pause_screen.packet, sizeof(pause_screen.packet));
        XASSERT(registered);
    }
    for (buffer = 0; buffer < 2; ++buffer)
    {
        pause_packet(pause_screen.packet + PAUSE_PANEL + buffer, texture, (320 - texture->w) / 2, (240 - texture->h) / 2);
    }
    for (index = 0; index < 8; ++index)
    {
        for (buffer = 0; buffer < 2; ++buffer)
        {
            slot = index * 2 + buffer;
            pause_packet(pause_screen.packet + PAUSE_SFX_BACK + slot, pause_screen.bar_back, 0, 0);
            pause_packet(pause_screen.packet + PAUSE_MUSIC_BACK + slot, pause_screen.bar_back, 0, 0);
            pause_packet(pause_screen.packet + PAUSE_SFX_FILL + slot, pause_screen.bar_fill, 0, 0);
            pause_packet(pause_screen.packet + PAUSE_MUSIC_FILL + slot, pause_screen.bar_fill, 0, 0);
        }
    }
    frame_clock_init(&clock, FRAME_PAUSE);
    while (pause_screen.active == 1)
    {
        const uint16 *selected;
        if (!frame_step(&clock, 0))
            continue;
        pads_sample();
        race_font_packets_begin();
        frame_select_next_buffer();
        frame_begin_draw();
        pause_update((uint32)(sint16)pause_screen.controller);
        if (pause_screen.detached[0] && pad_inputs[0].type != 255)
            pause_screen.detached[0] = 0;
        if (pause_screen.detached[1] && pad_inputs[1].type != 255)
            pause_screen.detached[1] = 0;
        pause_screen.detached[0] = (uint8)(pad_inputs[0].type == 255);
        if (pause_screen.poll_second)
            pause_screen.detached[1] = (uint8)(pad_inputs[1].type == 255);
        selected = &pad_inputs[(sint16)pause_screen.controller].pressed;
        if (*selected & 0x4000u)
        {
            if (pause_screen.confirm == 1)
            {
                if (!pause_screen.sel)
                {
                    if (pause_screen.restart)
                    {
                        pause_screen.restart = 0;
                        race_flow.repeat_requested = 1;
                    }
                    pause_screen.active = 0;
                    race_flow.stop_split = 1;
                    race_flow.pause_exit = 1;
                }
                else
                {
                    pause_screen.restart = 0;
                    pause_screen.confirm = 0;
                    if (pause_screen.return_to_exit)
                    {
                        pause_screen.return_to_exit = 0;
                        pause_screen.sel = 4;
                    }
                    else
                        pause_screen.sel = 3;
                }
            }
            else
            {
                if (!pause_screen.sel)
                    pause_screen.active = 0;
                if (pause_screen.sel == 3)
                {
                    pause_screen.restart = 1;
                    pause_screen.confirm = 1;
                    pause_screen.sel = 1;
                }
                if (pause_screen.sel == 4)
                {
                    pause_screen.confirm = 1;
                    pause_screen.sel = 1;
                    race_flow.skip_results = 1;
                    pause_screen.return_to_exit = 1;
                }
            }
        }
        hd_pause_environment();
        frame_submit_ordering_table();
        frame_step_end();
        selected = &pad_inputs[(sint16)pause_screen.controller].pressed;
        if (*selected & 8u)
            pause_screen.active = 0;
    }
    frame_pause_end();
    DrawSync(0);
    audio_resume_voices();
    music_resume();
    pad_inputs[0].pressed = 0;
    pad_inputs[1].pressed = 0;
    pad_inputs[0].buttons = 0;
    pad_inputs[1].buttons = 0;
    if (race_config.last_local_player)
        race_set_split_view(race_config.split_vertical);
    gpu_frame_begin();
    return 1;
}

SpuVolume pause_voice_levels[24];

static sint16 pause_decode_volume(sint16 raw)
{
    uint32 value = (uint16)raw;
    if (value >= 0x4000)
        value -= 0x8000;
    return (sint16)value;
}

static void pause_voice_volume(uint32 voice, sint16 left, sint16 right)
{
    SpuSetVoiceVolume((sint32)voice, (sint16)(left & 0x7FFF), (sint16)(right & 0x7FFF));
}

uint32 audio_pause_voices(void)
{
    FUNCTION_MARKER(0x8001E328, "SLUS_009.69");
    uint32 voice;
    for (voice = 0; voice < 24; ++voice)
    {
        SpuVoiceAttr attr = {0};
        sint32 volume;
        sint16 left, right;
        attr.voice = 1u << voice;
        SpuGetVoiceAttr(&attr);
        left = pause_decode_volume(attr.volume.left);
        right = pause_decode_volume(attr.volume.right);
        volume = game_settings.sfx_volume;
        pause_voice_levels[voice].left = (sint16)(volume >= 17 ? left * 4096 / volume : 0);
        volume = game_settings.sfx_volume;
        pause_voice_levels[voice].right = (sint16)(volume >= 17 ? right * 4096 / volume : 0);
        pause_voice_volume(voice, 0, 0);
    }
    return 0;
}

uint32 audio_resume_voices(void)
{
    FUNCTION_MARKER(0x8001E450, "SLUS_009.69");
    uint32 voice;
    for (voice = 0; voice < 24; ++voice)
    {
        uint32 volume = game_settings.sfx_volume;
        pause_voice_volume(voice, (sint16)(((sint32)(pause_voice_levels[voice].left * volume)) / 4096), (sint16)(((sint32)(pause_voice_levels[voice].right * volume)) / 4096));
    }
    return 0;
}
