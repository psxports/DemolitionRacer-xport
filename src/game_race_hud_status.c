#include <stdlib.h>

#include "draft_signatures.h"

const HUD_START hud_start_defaults = {
    0u, 0u, 0u, {0u, 0u}, {0u, 0u}, 0u,
    {30u, 60u, 90u, 120u, 150u}
};
HUD_START hud_start;

static const uint8 start_sound[6] = {255u, 255u, 32u, 32u, 31u, 255u};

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
    AddPrim(frame_state.current->ot + 1u, packet);
}

void hud_start_draw(uint32 port)
{
    FUNCTION_MARKER(0x800A23CCu, "GAME.BIN");
    uint32 elapsed, phase = 1u;
    const TEXTURE_RECORD *texture;
    uint32 width, height, x, y, buffer, index, n, multiple;
    if ((sint32)r_u32(0x80064CB0u) > 0 || hud_start.done == 1u)
        return;
    if (port >= 2u || frame_state.buffer_index >= 2u)
        abort();
    if (!hud_start.start_tick)
        hud_start.start_tick = race_clock.tick;
    elapsed = race_clock.tick - hud_start.start_tick;
    if ((uint32)(sint32)(sint16)hud_start.phase_ticks[0] < elapsed)
    {
        while (phase < 5u)
        {
            uint32 passed = (uint32)(sint32)(sint16)hud_start.phase_ticks[phase] < elapsed;
            ++phase;
            if (!passed)
                break;
        }
    }
    multiple = race_config.split_active;
    texture = hud_textures.go;
    width = multiple ? (race_config.split_vertical ? 160u : 320u) : 320u;
    height = multiple ? (race_config.split_vertical ? 256u : 128u) : 256u;
    x = hud_center(width, texture->w);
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
        /* Original unsigned-byte load never equals the negative-one sentinel */
        if (sound != 0xFFFFFFFFu)
            sub_8001E858(sound, 0xFFFFFFFFu, 4096u, 0u, 4096u);
    }
    buffer = frame_state.buffer_index;
    index = port * 12u + buffer * 6u;
    switch (phase)
    {
        case 2u:
            hud_status_color(index + 2u, 130u, 20u, 20u);
            break;
        case 3u:
            hud_status_color(index + 1u, 130u, 20u, 20u);
            break;
        case 4u:
            hud_status_color(index, 130u, 20u, 20u);
            hud_status_color(index + 3u, 50u, 240u, 50u);
            hud_status_color(index + 4u, 50u, 240u, 50u);
            hud_status_color(index + 5u, 50u, 240u, 50u);
            hud_start.released = 1u;
            break;
        case 5u:
            hud_start.done = 1u;
            break;
        default:
            break;
    }
    texture = hud_textures.go;
    x = hud_start.x[multiple ? port : 0u];
    y = hud_start.y[multiple ? port : 0u];
    hud_status_quad(hud_start.go + buffer + (multiple ? port * 2u : 0u), x, y, texture->w, texture->h);
    texture = hud_textures.lighton;
    index = buffer * 6u + (multiple ? port * 12u : 0u);
    for (n = 0u; n < 3u; ++n)
        hud_status_quad(hud_start.light + index + n, x + 6u + n * 19u, y + 4u, texture->w, texture->h);
    for (n = 3u; n < 6u; ++n)
        hud_status_quad(hud_start.light + index + n, x + 6u + (n - 3u) * 19u, y + 20u, texture->w, texture->h);
    for (n = 0u; n < 6u; ++n)
        hud_status_link(hud_start.light + index + n);
    hud_status_link(hud_start.go + buffer + (multiple ? port * 2u : 0u));
}
