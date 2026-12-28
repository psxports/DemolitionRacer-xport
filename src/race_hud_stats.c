#include <stdio.h>
#include <stdlib.h>

#include "game.h"

/* Negative remainders retain RGB bytes observed before the original palette */
static const uint8 hud_powerup_colors[19][3] = {
    {76,  185, 8  },
    {60,  185, 8  },
    {44,  185, 8  },
    {32,  185, 8  },
    {180, 185, 8  },
    {160, 185, 8  },
    {140, 185, 8  },
    {120, 185, 8  },
    {104, 185, 8  },
    {128, 128, 128},
    {128, 128, 128},
    {128, 128, 128},
    {128, 128, 128},
    {80,  128, 128},
    {32,  32,  128},
    {32,  32,  128},
    {32,  32,  128},
    {32,  32,  128},
    {128, 80,  128},
};

HUD_LAP_FLASH hud_lap_flash;
uint32 hud_health_flash_tick;

static sint32 stats_div(uint32 n, uint32 d)
{
    if (!d)
        xport_mips_break(7);
    if (n == 0x80000000 && d == 0xFFFFFFFF)
        xport_mips_break(6);
    return (sint32)n / (sint32)d;
}

static void stats_link(uint8 *ot_address, POLY_FT4 *packet)
{
    AddPrim((uint32 *)ot_address + 1, packet);
}

static void stats_color(POLY_FT4 *packet, uint8 r, uint8 g, uint8 b)
{
    setRGB0(packet, r, g, b);
}

static void stats_quad(POLY_FT4 *packet, const TEXTURE_RECORD *const *texture_slot, sint32 x, sint32 y, sint32 width, sint32 height, sint32 u, sint32 v)
{
    setXY4(packet, x, y, x + width, y, x, y + height, x + width, y + height);
    setUV4(packet, (*texture_slot)->u + u, (*texture_slot)->v + v, (*texture_slot)->u + u + width, (*texture_slot)->v + v, (*texture_slot)->u + u, (*texture_slot)->v + v + height, (*texture_slot)->u + u + width, (*texture_slot)->v + v + height);
}

void hud_draw_laps(uint32 vehicle, uint32 port)
{
    FUNCTION_MARKER(0x800A37B8, "GAME.BIN");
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
                    r = g = b = 128;
                else
                {
                    r = 224;
                    g = b = (flash & 1) ? 0 : 224;
                    countdown = 8;
                }
            }
            else
            {
                uint32 distance;
                if (game_selection.mode == 2)
                    distance = level_info.start_section - race_config.lap_count * track_world.lap_period - (vehicle_track[vehicle].progress);
                else
                    distance = level_info.start_section + race_config.lap_count * track_world.lap_period - (vehicle_track[vehicle].max_progress);
                if ((sint32)distance > (sint32)track_world.lap_period / 2)
                    countdown = 8;
                else
                    countdown = (sint32)distance > (sint32)track_world.lap_period / 4 ? 4 : 2;
                r = 224;
                g = b = (flash & 1) ? 0 : 224;
            }
            bank = port;
            for (i = port; (sint32)i < (sint32)(port + 2 - race_config.last_local_player); ++i)
            {
                uint32 j;
                XASSERT(bank < 2);
                stats_color(hud_panel_packets.lap_limit + bank, r, g, b);
                stats_color(hud_panel_packets.lap + bank, r, g, b);
                stats_color(hud_panel_packets.lap_separator + bank, r, g, b);
                if (flash < 0)
                    for (j = 0; j < 9; ++j)
                    {
                        stats_color(hud_panel_packets.final_lap_label + bank + j * 2, r, g, b);
                    }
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
    for (i = 0; i < 3; ++i)
    {
        stats_link(ot_address, hud_panel_packets.lap_label + bank + i * 2);
    }
    bank = frame_state.buffer_index;
    ot_address = (uint8 *)frame_state.current->ot;
    AddPrim((uint32 *)ot_address + 1, hud_backdrop + HUD_BG_LAP + bank);
    if (flash < 0)
        for (i = 0; i < 9; ++i)
        {
            stats_link(ot_address, hud_panel_packets.final_lap_label + bank + i * 2);
        }
}

static void stats_atlas(uint8 c, sint32 *u, sint32 *v)
{
    if (c >= 98)
    {
        *u = (c - 97) * 8;
        *v = 16;
    }
    else if (c >= 65)
    {
        *u = (c - 64) * 8;
        *v = 8;
    }
    else
    {
        *u = c * 8;
        *v = 0;
    }
}

void hud_draw_lap_times(uint32 vehicle, uint32 port)
{
    FUNCTION_MARKER(0x800A3C5C, "GAME.BIN");
    RACE_STANDING *standing = &race_flow.standings[vehicle];
    sint32 lap = (sint16)standing->lap_index, index;
    uint32 accumulated = 0;
    uint32 rate;
    uint32 half;
    XASSERT((uint32)lap < LAP_HISTORY_SIZE);
    for (index = lap - 1; index >= 0; --index)
    {
        accumulated += standing->lap_ticks[index];
    }
    standing->lap_ticks[lap] = (uint16)(race_clock.elapsed - accumulated);
    rate = frame_state.nominal_rate;
    half = (sint32)rate / 2;
    for (index = 0; index < (sint32)race_config.lap_count; ++index)
    {
        char text[32];
        uint32 ticks = standing->lap_ticks[index];
        uint32 glyph;
        uint32 frame;
        const HUD_POINT *data;
        sint32 x, y;
        if (ticks)
        {
            sint32 minute = stats_div(ticks, rate * half);
            uint32 remainder = ticks - minute * rate * half;
            sint32 second = stats_div(remainder, half), hundredth;
            remainder -= second * half;
            hundredth = stats_div(remainder * 100, half);
            snprintf(text, sizeof(text), (minute < 10 ? "0%d:" : "%d:"), minute);
            snprintf(text + 3, sizeof(text) - 3, (second < 10 ? "0%d:" : "%d:"), second);
            snprintf(text + 6, sizeof(text) - 6, (hundredth < 10 ? "0%d" : "%d"), hundredth);
        }
        else
            snprintf(text, sizeof(text), "%s", "--:--:--");
        frame = frame_state.buffer_index;
        XASSERT(frame < 2 && (uint32)index < 5);
        data = &hud_layout->lap_times[frame];
        x = data->x;
        y = data->y + index * 8;
        for (glyph = 0; glyph < 8; ++glyph)
        {
            frame = frame_state.buffer_index;
            POLY_FT4 *packet = hud_stats_packets.lap_times + frame * 5 + glyph * 10 + (uint32)index;
            sint32 u, v;
            stats_atlas((uint8)text[glyph], &u, &v);
            if (text[glyph] == ':' || text[glyph] == '1')
                u -= 2;
            x += 6;
            stats_quad(packet, &hud_textures.small2, x, y, 6, 8, u, v);
            AddPrim(frame_state.current->ot + 1, packet);
        }
    }
}

static sint32 stats_lerp(sint32 first, sint32 second, sint32 percent)
{
    return (sint32)((uint32)first + (uint32)((sint32)(((uint32)second - (uint32)first) * (uint32)percent) / 100));
}

void hud_draw_health(uint32 vehicle, uint32 port)
{
    FUNCTION_MARKER(0x800A4230, "GAME.BIN");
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
    if (vehicle_damage[vehicle].flags & 1)
        return;
    current = vehicle_damage[vehicle].total;
    maximum = vehicle_damage[vehicle].limit;
    health = 100 - stats_div(current * 100u, maximum);
    texture = hud_textures.car;
    offset = (sint32)((uint32)health * (uint32)(texture->h - 1)) / 100;
    previous = vehicle_damage[vehicle].displayed;
    float previous_health = 1.f - (float)previous / maximum;
    bottom = hud_stats_packets.health + HUD_HEALTH_BOTTOM + frame;
    top = hud_stats_packets.health + HUD_HEALTH_TOP + frame;
    width = texture->w - 1;
    if (previous != current)
    {
        sint32 previous_offset, step;
        health = 100 - stats_div(previous * 100u, maximum);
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
    hd_health((float)texture->h, 1.f - (float)current / maximum, delta ? previous_health : 1.f - (float)current / maximum, (float)remaining, (float)(remaining + delta));
    stats_quad(bottom, &hud_textures.car, x, y, width, remaining, 0, 0);
    stats_quad(top, &hud_textures.car, x, y + remaining + delta, width, offset, 0, remaining + delta);
    if (delta > 0)
        stats_quad(difference, &hud_textures.car, x, y + remaining, width, delta, 0, remaining);
    if (vehicle_damage[vehicle].flags & 64)
    {
        sint32 elapsed = vehicle_damage[vehicle].shield_until - race_clock.tick;
        const uint8 *color = hud_powerup_colors[elapsed % 10 + 9];
        setRGB0(bottom, color[0], color[1], color[2]);
        setRGB0(top, color[0], color[1], color[2]);
        if (delta > 0)
            setRGB0(difference, color[0], color[1], color[2]);
    }
    else if (health < 15)
    {
        sint32 amplitude = stats_div((current * 4u - maximum * 3u) * 100, maximum);
        sint32 period = (sint16)stats_lerp(20, 4, amplitude);
        uint32 time = race_clock.tick;
        uint32 brightness;
        if (!(time < hud_health_flash_tick + period))
            hud_health_flash_tick = time;
        if (!period)
            xport_mips_break(7);
        brightness = ((time - hud_health_flash_tick) << 7) / period;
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
        AddPrim((uint32 *)ot_address + 1, top);
        AddPrim((uint32 *)ot_address + 1, bottom);
        if (delta > 0)
            AddPrim((uint32 *)ot_address + 1, difference);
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
    for (glyph = 0; glyph < 3; ++glyph)
    {
        POLY_FT4 *packet = hud_stats_packets.health_text + frame_state.buffer_index + glyph * 2;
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
        AddPrim(frame_state.current->ot + 1, packet);
        x += advance;
    }
}
