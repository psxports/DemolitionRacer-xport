#include <stdio.h>
#include <stdlib.h>

#include "draft_signatures.h"

/* Negative remainders retain RGB bytes observed before the original palette */
static const uint8 hud_powerup_colors[19][3] = {
    {76u, 185u, 8u},
    {60u, 185u, 8u},
    {44u, 185u, 8u},
    {32u, 185u, 8u},
    {180u, 185u, 8u},
    {160u, 185u, 8u},
    {140u, 185u, 8u},
    {120u, 185u, 8u},
    {104u, 185u, 8u},
    {128u, 128u, 128u},
    {128u, 128u, 128u},
    {128u, 128u, 128u},
    {128u, 128u, 128u},
    {80u, 128u, 128u},
    {32u, 32u, 128u},
    {32u, 32u, 128u},
    {32u, 32u, 128u},
    {32u, 32u, 128u},
    {128u, 80u, 128u}
};

HUD_LAP_FLASH hud_lap_flash;
uint32 hud_health_flash_tick;

#define R32(a) (*(uint32 *)psx_addr((a), 4u))
#define R16(a) (*(uint16 *)psx_addr((a), 2u))
#define R8(a) (*(uint8 *)psx_addr((a), 1u))

static sint32 stats_div(uint32 n, uint32 d)
{
    if (!d)
        xport_mips_break(7u);
    if (n == 0x80000000u && d == 0xFFFFFFFFu)
        xport_mips_break(6u);
    return (sint32)n / (sint32)d;
}

static void stats_link(uint8 *ot_address, POLY_FT4 *packet)
{
    AddPrim((uint32 *)ot_address + 1u, packet);
}

static void stats_color(POLY_FT4 *packet, uint8 r, uint8 g, uint8 b)
{
    setRGB0(packet, r, g, b);
}

static void stats_quad(POLY_FT4 *packet, const TEXTURE_RECORD *const *texture_slot, sint32 x, sint32 y, sint32 width, sint32 height, sint32 u, sint32 v)
{
    setXY4(packet, x, y, x + width, y, x, y + height, x + width, y + height);
    setUV4(packet, (*texture_slot)->u + u, (*texture_slot)->v + v,
        (*texture_slot)->u + u + width, (*texture_slot)->v + v,
        (*texture_slot)->u + u, (*texture_slot)->v + v + height,
        (*texture_slot)->u + u + width, (*texture_slot)->v + v + height);
}

void hud_draw_laps(uint32 object, uint32 port)
{
    FUNCTION_MARKER(0x800A37B8u, "GAME.BIN");
    sint32 flash = (sint16)hud_lap_flash.count[port];
    uint32 bank;
    uint8 *ot_address;
    uint32 i;
    if (flash)
    {
        sint32 countdown = (sint16)hud_lap_flash.ticks[port] - 1;
        if (!countdown)
        {
            uint8 r, g, b;
            --flash;
            if (flash >= 0)
            {
                if (!flash)
                    r = g = b = 128u;
                else
                {
                    r = 224u;
                    g = b = (flash & 1) ? 0u : 224u;
                    countdown = 8;
                }
            }
            else
            {
                uint32 length = track_world.lap_period;
                uint32 distance;
                if (game_selection.mode == 2u)
                    distance = level_info.start_section - race_config.lap_count * length - (uint32)(sint32)(sint16)(uint16)vehicle_track[(((object) - 0x80066D14u) / 952u)].progress;
                else
                    distance = level_info.start_section + race_config.lap_count * length - (uint32)(sint32)(sint16)(uint16)vehicle_track[(((object) - 0x80066D14u) / 952u)].max_progress;
                if ((sint32)distance > (sint32)length / 2)
                    countdown = 8;
                else
                    countdown = (sint32)distance > (sint32)length / 4 ? 4 : 2;
                r = 224u;
                g = b = (flash & 1) ? 0u : 224u;
            }
            bank = port;
            for (i = port; (sint32)i < (sint32)(port + 2u - race_config.last_local_player); ++i)
            {
                uint32 j;
                if (bank >= 2u)
                    abort();
                stats_color(hud_panel_packets.lap_limit + bank, r, g, b);
                stats_color(hud_panel_packets.lap + bank, r, g, b);
                stats_color(hud_panel_packets.lap_separator + bank, r, g, b);
                if (flash < 0)
                    for (j = 0; j < 9u; ++j)
                        stats_color(hud_panel_packets.final_lap_label + bank + j * 2u, r, g, b);
                ++bank;
            }
        }
        hud_lap_flash.count[port] = (uint16)flash;
        hud_lap_flash.ticks[port] = (uint16)countdown;
    }
    bank = frame_state.buffer_index;
    ot_address = (uint8 *)frame_state.current->ot;
    stats_link(ot_address, hud_panel_packets.lap_limit + bank);
    stats_link(ot_address, hud_panel_packets.lap + bank);
    stats_link(ot_address, hud_panel_packets.lap_separator + bank);
    for (i = 0; i < 3u; ++i)
        stats_link(ot_address, hud_panel_packets.lap_label + bank + i * 2u);
    bank = frame_state.buffer_index;
    ot_address = (uint8 *)frame_state.current->ot;
    AddPrim((uint32 *)ot_address + 1u, hud_backdrop + HUD_BG_LAP + bank);
    if (flash < 0)
        for (i = 0; i < 9u; ++i)
            stats_link(ot_address, hud_panel_packets.final_lap_label + bank + i * 2u);
}

static void stats_atlas(uint8 c, sint32 *u, sint32 *v)
{
    if (c >= 98u)
    {
        *u = ((sint32)c - 97) * 8;
        *v = 16;
    }
    else if (c >= 65u)
    {
        *u = ((sint32)c - 64) * 8;
        *v = 8;
    }
    else
    {
        *u = c * 8;
        *v = 0;
    }
}

void hud_draw_lap_times(uint32 object, uint32 port)
{
    FUNCTION_MARKER(0x800A3C5Cu, "GAME.BIN");
    sint32 lap = (sint16)R16(object + 928u), index;
    uint32 accumulated = 0u;
    uint32 rate;
    uint32 half;
    for (index = lap - 1; index >= 0; --index)
        accumulated += R16(object + 912u + (uint32)index * 2u);
    lap = (sint16)R16(object + 928u);
    R16(object + 912u + (uint32)lap * 2u) = (uint16)(race_clock.elapsed - accumulated);
    rate = frame_state.nominal_rate;
    half = (uint32)((sint32)rate / 2);
    for (index = 0; index < (sint32)race_config.lap_count; ++index)
    {
        char text[32];
        uint32 ticks = R16(object + 912u + (uint32)index * 2u);
        uint32 glyph;
        uint32 frame;
        const HUD_POINT *data;
        sint32 x, y;
        if (ticks)
        {
            sint32 minute = stats_div(ticks, rate * half);
            uint32 remainder = ticks - (uint32)minute * rate * half;
            sint32 second = stats_div(remainder, half), hundredth;
            remainder -= (uint32)second * half;
            hundredth = stats_div(remainder * 100u, half);
            snprintf(text, sizeof(text), (minute < 10 ? "0%d:" : "%d:"), minute);
            snprintf(text + 3, sizeof(text) - 3u, (second < 10 ? "0%d:" : "%d:"), second);
            snprintf(text + 6, sizeof(text) - 6u, (hundredth < 10 ? "0%d" : "%d"), hundredth);
        }
        else
            snprintf(text, sizeof(text), "%s", "--:--:--");
        frame = frame_state.buffer_index;
        if (frame >= 2u || (uint32)index >= 5u)
            abort();
        data = &hud_layout->lap_times[frame];
        x = data->x;
        y = data->y + index * 8;
        for (glyph = 0; glyph < 8u; ++glyph)
        {
            frame = frame_state.buffer_index;
            POLY_FT4 *packet = hud_stats_packets.lap_times + frame * 5u + glyph * 10u + (uint32)index;
            sint32 u, v;
            stats_atlas((uint8)text[glyph], &u, &v);
            if (text[glyph] == ':' || text[glyph] == '1')
                u -= 2;
            x += 6;
            stats_quad(packet, &hud_textures.small2, x, y, 6, 8, u, v);
            AddPrim(frame_state.current->ot + 1u, packet);
        }
    }
}

static sint32 stats_lerp(sint32 first, sint32 second, sint32 percent)
{
    uint32 product = ((uint32)second - (uint32)first) * (uint32)percent;
    return (sint32)((uint32)first + (uint32)((sint32)product / 100));
}

void hud_draw_health(uint32 vehicle, uint32 port)
{
    FUNCTION_MARKER(0x800A4230u, "GAME.BIN");
    uint32 frame = frame_state.buffer_index;
    const HUD_POINT *data = &hud_layout->health[frame];
    sint32 x = data->x, y = data->y;
    sint32 current, maximum, health, previous, offset, delta = 0, width, remaining;
    const TEXTURE_RECORD *texture;
    POLY_FT4 *bottom;
    POLY_FT4 *top;
    POLY_FT4 *difference = NULL;
    uint32 glyph;
    char text[32] = {0};
    if (vehicle_damage[vehicle].flags & 1u)
        return;
    current = vehicle_damage[vehicle].total;
    maximum = vehicle_damage[vehicle].limit;
    health = 100 - stats_div((uint32)current * 100u, (uint32)maximum);
    texture = hud_textures.car;
    offset = (sint32)((uint32)health * (uint32)(texture->h - 1)) / 100;
    previous = vehicle_damage[vehicle].displayed;
    bottom = hud_stats_packets.health + HUD_HEALTH_BOTTOM + frame;
    top = hud_stats_packets.health + HUD_HEALTH_TOP + frame;
    width = texture->w - 1;
    if (previous != current)
    {
        sint32 previous_offset, step;
        health = 100 - stats_div((uint32)previous * 100u, (uint32)maximum);
        previous_offset = (sint32)((uint32)health * (uint32)(texture->h - 1)) / 100;
        if (previous_offset != offset)
        {
            difference = hud_stats_packets.health + HUD_HEALTH_DELTA + frame;
            if (previous_offset < offset)
            {
                delta = offset - previous_offset;
                offset = previous_offset;
                setRGB0(difference, 0u, 128u, 0u);
            }
            else
            {
                delta = previous_offset - offset;
                setRGB0(difference, 128u, 64u, 0u);
            }
        }
        step = maximum / 128;
        if (current < previous)
        {
            previous -= step;
            if (previous < current)
                previous = current;
        }
        else
        {
            previous += step;
            if (previous > current)
                previous = current;
        }
        vehicle_damage[vehicle].displayed = (sint16)previous;
    }
    remaining = hud_textures.car->h - offset - delta;
    stats_quad(bottom, &hud_textures.car, x, y, width, remaining, 0, 0);
    stats_quad(top, &hud_textures.car, x, y + remaining + delta, width, offset, 0, remaining + delta);
    if (delta > 0)
        stats_quad(difference, &hud_textures.car, x, y + remaining, width, delta, 0, remaining);
    if (vehicle_damage[vehicle].flags & 64u)
    {
        sint32 elapsed = (sint32)(vehicle_damage[vehicle].shield_until - race_clock.tick);
        const uint8 *color = hud_powerup_colors[elapsed % 10 + 9];
        setRGB0(bottom, color[0], color[1], color[2]);
        setRGB0(top, color[0], color[1], color[2]);
        if (delta > 0)
            setRGB0(difference, color[0], color[1], color[2]);
    }
    else if (health < 15)
    {
        sint32 amplitude = stats_div(((uint32)current * 4u - (uint32)maximum * 3u) * 100u, (uint32)maximum);
        sint32 period = (sint16)stats_lerp(20, 4, amplitude);
        uint32 time = race_clock.tick;
        uint32 brightness;
        if (!(time < hud_health_flash_tick + (uint32)period))
            hud_health_flash_tick = time;
        if (!period)
            xport_mips_break(7u);
        brightness = ((time - hud_health_flash_tick) << 7) / (uint32)period;
        setRGB0(top, (uint8)brightness, (uint8)brightness, (uint8)brightness);
        setRGB0(bottom, (uint8)brightness, 0u, 0u);
        if (delta > 0)
        {
            if (difference->rgbc.r)
            {
                difference->rgbc.r = (uint8)brightness;
                difference->rgbc.g = (uint8)((sint32)brightness >> 1);
            }
            else
                difference->rgbc.g = (uint8)brightness;
        }
    }
    else
    {
        setRGB0(bottom, 128u, 0u, 0u);
        setRGB0(top, 128u, 128u, 128u);
    }
    {
        uint8 *ot_address = (uint8 *)frame_state.current->ot;
        AddPrim((uint32 *)ot_address + 1u, top);
        AddPrim((uint32 *)ot_address + 1u, bottom);
        if (delta > 0)
            AddPrim((uint32 *)ot_address + 1u, difference);
    }
    snprintf(text, sizeof(text), "%d", health);
    frame = frame_state.buffer_index;
    data = &hud_layout->health_text[frame];
    x = data->x;
    y = data->y;
    if (health < 10)
        x += 6;
    else if (health < 100)
        x += 3;
    for (glyph = 0; glyph < 3u; ++glyph)
    {
        POLY_FT4 *packet = hud_stats_packets.health_text + frame_state.buffer_index + glyph * 2u;
        sint32 u, v, advance = 6;
        uint8 c = (uint8)text[glyph];
        stats_atlas(c, &u, &v);
        if (c == 'I')
        {
            advance = 5;
            --u;
        }
        else if (c == '1' || c == ':')
        {
            advance = 5;
            u -= 2;
        }
        else if (c == ' ')
            advance = 4;
        stats_quad(packet, &hud_textures.small2, x, y, advance, 8, u, v);
        AddPrim(frame_state.current->ot + 1u, packet);
        x += advance;
    }
}
