#include <stdlib.h>

#include "game.h"

const HUD_START hud_start_defaults = {
    0,
    0,
    0,
    {0, 0},
    {0, 0},
    0,
    {30, 60, 90, 120, 150}
};
HUD_START hud_start;

static const uint8 start_sound[6] = {255, 255, 32, 32, 31, 255};

static uint32 hud_center(uint32 extent, uint32 size)
{
    uint32 difference = extent - size;
    return (uint32)((sint32)(difference + (difference >> 31)) >> 1);
}

static void hud_status_color(uint32 index, uint8 red, uint8 green, uint8 blue)
{
    POLY_FT4 *packet = hud_start.light + index;
    setRGB0(packet, red, green, blue);
}

static void hud_status_quad(POLY_FT4 *packet, uint32 x, uint32 y, uint32 width, uint32 height)
{
    setXY4(packet, x, y, x + width, y, x, y + height, x + width, y + height);
}

static void hud_status_link(POLY_FT4 *packet)
{
    AddPrim(frame_state.current->ot + 1, packet);
}

void hud_start_draw(uint32 port)
{
    FUNCTION_MARKER(0x800A23CC, "GAME.BIN");
    uint32 elapsed, phase = 1;
    const TEXTURE_RECORD *texture;
    uint32 height, x, y, buffer, index, n, multiple;
    if ((sint32)race_flow.intro_ticks > 0 || hud_start.done == 1)
        return;
    XASSERT(port < 2 && frame_state.buffer_index < 2);
    if (!hud_start.start_tick)
        hud_start.start_tick = race_clock.tick;
    elapsed = race_clock.tick - hud_start.start_tick;
    if ((uint32)(sint16)hud_start.phase_ticks[0] < elapsed)
    {
        while (phase < 5)
        {
            uint32 passed = (uint32)(sint16)hud_start.phase_ticks[phase] < elapsed;
            ++phase;
            if (!passed)
                break;
        }
    }
    multiple = race_config.split_active;
    texture = hud_textures.go;
    height = multiple ? (race_config.split_vertical ? 256 : 128) : 256;
    x = hud_center((multiple ? (race_config.split_vertical ? 160 : 320) : 320), texture->w);
    y = hud_center(height, texture->h);
    hud_start.x[0] = x;
    hud_start.y[0] = y;
    if (multiple)
    {
        hud_start.x[1] = x;
        hud_start.y[1] = y;
    }
    if (phase != hud_start.phase)
    {
        uint32 sound;
        hud_start.phase = (uint8)phase;
        sound = start_sound[phase];
        if (sound != 255)
            audio_play_effect(sound, 0xFFFFFFFF, 4096, 0, 4096);
    }
    buffer = frame_state.buffer_index;
    index = port * 12 + buffer * 6;
    switch (phase)
    {
        case 2u:
            hud_status_color(index + 2, 130, 20, 20);
            break;
        case 3u:
            hud_status_color(index + 1, 130, 20, 20);
            break;
        case 4u:
            hud_status_color(index, 130, 20, 20);
            hud_status_color(index + 3, 50, 240, 50);
            hud_status_color(index + 4, 50, 240, 50);
            hud_status_color(index + 5, 50, 240, 50);
            hud_start.released = 1;
            break;
        case 5u:
            hud_start.done = 1;
            break;
        default:
            break;
    }
    texture = hud_textures.go;
    x = hud_start.x[multiple ? port : 0];
    y = hud_start.y[multiple ? port : 0];
    hud_status_quad(hud_start.go + buffer + (multiple ? port * 2 : 0), x, y, texture->w, texture->h);
    texture = hud_textures.lighton;
    index = buffer * 6 + (multiple ? port * 12 : 0);
    for (n = 0; n < 3; ++n)
    {
        hud_status_quad(hud_start.light + index + n, x + 6 + n * 19, y + 4, texture->w, texture->h);
    }
    for (n = 3; n < 6; ++n)
    {
        hud_status_quad(hud_start.light + index + n, x + 6 + (n - 3) * 19, y + 20, texture->w, texture->h);
    }
    for (n = 0; n < 6; ++n)
    {
        hud_status_link(hud_start.light + index + n);
    }
    hud_status_link(hud_start.go + buffer + (multiple ? port * 2 : 0));
}
