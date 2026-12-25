#include "draft_signatures.h"
#include "psx_gpu.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define R32(a) (*(uint32 *)psx_addr((a), 4u))
#define R16(a) (*(uint16 *)psx_addr((a), 2u))
#define R8(a) (*(uint8 *)psx_addr((a), 1u))
extern uint32 pads_set_rumble(uint32 player, uint32 first, uint32 second);
extern void draft_agent3_missing_8003DD18(const sint16 *, uint32, uint32);
extern uint32 draft_agent3_missing_8003D9AC(uint32);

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

void pause_run(void)
{
    FUNCTION_MARKER(0x800BA7B4u, "GAME.BIN");
    sint16 rectangle[4];
    uint32 buffer, index, slot;
    const TEXTURE_RECORD *texture;
    memcpy(rectangle, psx_addr(0x8008BF08u, 8u), 8u);
    pause_screen.detached[0] = (uint8)(pad_inputs[0].type == 255u);
    if (race_config.last_local_player)
        pause_screen.detached[1] = (uint8)(pad_inputs[1].type == 255u);
    if (pad_inputs[0].pressed & 8u)
        pause_screen.controller = 0u;
    else if ((pad_inputs[1].pressed & 8u) && game_selection.player_count == 2u)
        pause_screen.controller = 1u;
    else if (pause_screen.detached[0])
        pause_screen.controller = 0u;
    else if (pause_screen.detached[1])
        pause_screen.controller = 1u;
    else
        return;
    buffer = frame_state.buffer_index;
    frame_state.viewport_width = 320u;
    rectangle[2] = 320;
    rectangle[1] = (sint16)((buffer ^ 1u) << 8);
    pause_screen.reset_word = 0u;
    pause_screen.confirm = 0u;
    pause_screen.sel = 0u;
    pause_screen.active = 1u;
    draft_agent3_missing_8003DD18(rectangle, 0u, buffer << 8);
    pads_set_rumble(0u, 0u, 0u);
    pads_set_rumble(1u, 0u, 0u);
    audio_pause_voices();
    music_pause();
    if (game_selection.player_count == 2u)
    {
        SetDefDrawEnv(&frame_state.buffers[0].draw, 0, 0, 320, 256);
        SetDefDrawEnv(&frame_state.buffers[1].draw, 0, 256, 320, 256);
    }
    pause_screen.panel = texture_lookup("Pause");
    pause_screen.bar_back = texture_lookup("Carve");
    pause_screen.bar_fill = texture_lookup("Light");
    texture = pause_screen.panel;
    if (sizeof(POLY_FT4) != 40u || !gpu_register_packet_range(pause_screen.packet, sizeof(pause_screen.packet)))
        abort();
    for (buffer = 0u; buffer < 2u; ++buffer)
        pause_packet(pause_screen.packet + PAUSE_PANEL + buffer, texture, (uint32)((320 - (sint32)texture->w) / 2), (uint32)((240 - (sint32)texture->h) / 2));
    for (index = 0u; index < 8u; ++index)
        for (buffer = 0u; buffer < 2u; ++buffer)
        {
            slot = index * 2u + buffer;
            pause_packet(pause_screen.packet + PAUSE_SFX_BACK + slot, pause_screen.bar_back, 0u, 0u);
            pause_packet(pause_screen.packet + PAUSE_MUSIC_BACK + slot, pause_screen.bar_back, 0u, 0u);
            pause_packet(pause_screen.packet + PAUSE_SFX_FILL + slot, pause_screen.bar_fill, 0u, 0u);
            pause_packet(pause_screen.packet + PAUSE_MUSIC_FILL + slot, pause_screen.bar_fill, 0u, 0u);
        }
    while (pause_screen.active == 1u)
    {
        const uint16 *selected;
        pads_sample();
        race_font_packets_begin();
        frame_select_next_buffer();
        frame_begin_draw();
        pause_update((uint32)(sint32)(sint16)pause_screen.controller);
        if (pause_screen.detached[0] && pad_inputs[0].type != 255u)
            pause_screen.detached[0] = 0u;
        if (pause_screen.detached[1] && pad_inputs[1].type != 255u)
            pause_screen.detached[1] = 0u;
        pause_screen.detached[0] = (uint8)(pad_inputs[0].type == 255u);
        if (pause_screen.poll_second)
            pause_screen.detached[1] = (uint8)(pad_inputs[1].type == 255u);
        selected = &pad_inputs[(sint16)pause_screen.controller].pressed;
        if (*selected & 0x4000u)
        {
            uint32 item = pause_screen.sel;
            if (pause_screen.confirm == 1u)
            {
                if (!item)
                {
                    if (pause_screen.restart)
                    {
                        pause_screen.restart = 0u;
                        race_flow.repeat_requested = 1u;
                    }
                    pause_screen.active = 0u;
                    race_flow.stop_split = 1u;
                    race_flow.pause_exit = 1u;
                }
                else
                {
                    pause_screen.restart = 0u;
                    pause_screen.confirm = 0u;
                    if (pause_screen.return_to_exit)
                    {
                        pause_screen.return_to_exit = 0u;
                        pause_screen.sel = 4u;
                    }
                    else
                        pause_screen.sel = 3u;
                }
            }
            else
            {
                if (!item)
                    pause_screen.active = 0u;
                if (item == 3u)
                {
                    pause_screen.restart = 1u;
                    pause_screen.confirm = 1u;
                    pause_screen.sel = 1u;
                }
                if (pause_screen.sel == 4u)
                {
                    pause_screen.confirm = 1u;
                    pause_screen.sel = 1u;
                    R32(0x80064A2Cu) = 1u;
                    pause_screen.return_to_exit = 1u;
                }
            }
        }
        VSync(2);
        frame_submit_environment();
        frame_submit_ordering_table();
        selected = &pad_inputs[(sint16)pause_screen.controller].pressed;
        if (*selected & 8u)
            pause_screen.active = 0u;
    }
    VSync(0);
    draft_agent3_missing_8003D9AC(0u);
    audio_resume_voices();
    music_resume();
    pad_inputs[0].pressed = 0u;
    pad_inputs[1].pressed = 0u;
    pad_inputs[0].buttons = 0u;
    pad_inputs[1].buttons = 0u;
    if (race_config.last_local_player)
        sub_8001B9A4(race_config.split_vertical);
}