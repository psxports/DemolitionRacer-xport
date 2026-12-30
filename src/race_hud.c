#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game.h"
#include "psx_gpu.h"

HUD_COUNTER hud_counter;
HUD_WRONG_WAY hud_wrong_way;

static void hud_draw_counter(uint32 vehicle)
{
    FUNCTION_MARKER(0x800A6E8C, "GAME.BIN");
    const TEXTURE_RECORD *texture;
    uint32 index;
    POLY_FT4 *packet;
    sint16 digits;
    if (!cheats.flags[CHEAT_COUNTER])
        return;
    {
        sint32 registered = frame_state.buffer_index < 2 && sizeof(POLY_FT4) == 40u && gpu_register_packet_range(hud_counter.digit, sizeof(hud_counter.digit));
        XASSERT(registered);
    }
    digits = vehicle_track[vehicle].section;
    texture = texture_lookup("Numbers");
    for (index = 0; index < 3; ++index)
    {
        sint32 quotient = digits / 10;
        sint32 offset = (sint16)(digits - quotient * 10) * 8;
        uint32 left = 160 - index * 8;
        uint32 right = 168 - index * 8;
        packet = hud_counter.digit + frame_state.buffer_index + index * 2;
        setPolyFT4(packet);
        packet->p[0].uv.u = (uint8)(texture->u + offset);
        packet->p[0].uv.v = texture->v;
        packet->p[1].uv.u = (uint8)(texture->u + offset + 7);
        packet->p[1].uv.v = texture->v;
        packet->p[2].uv.u = (uint8)(texture->u + offset);
        packet->p[2].uv.v = (uint8)(texture->v + texture->h);
        packet->p[3].uv.u = (uint8)(texture->u + offset + 7);
        packet->p[0].xy.x = (uint16)left;
        packet->p[0].xy.y = 216;
        packet->p[1].xy.x = (uint16)right;
        packet->p[1].xy.y = 216;
        packet->p[2].xy.x = (uint16)left;
        packet->p[3].uv.v = (uint8)(texture->v + texture->h);
        packet->p[3].xy.x = (uint16)right;
        packet->p[2].xy.y = (uint16)(texture->h + 216);
        packet->p[3].xy.y = (uint16)(texture->h + 216);
        packet->p[1].attr = texture->tpage;
        packet->p[0].attr = texture->clut;
        packet->rgbc.code |= 3;
        AddPrim(frame_state.current->ot + 1, packet);
        digits = (sint16)quotient;
    }
}

static uint32 hud_div(uint32 numerator, uint32 denominator)
{
    if (!denominator)
        xport_mips_break(7);
    if (numerator == 0x80000000 && denominator == 0xFFFFFFFF)
        xport_mips_break(6);
    return (uint32)((sint32)numerator / (sint32)denominator);
}

static sint32 hud_high(uint32 left, uint32 right)
{
    return (sint32)(((sint64)(sint32)left * (sint32)right) >> 32);
}

static sint32 hud_trunc_shift(uint32 value, uint32 bits)
{
    if ((sint32)value < 0)
        value += (1u << bits) - 1u;
    return (sint32)value >> bits;
}

static void hud_link(void *packet, uint32 level)
{
    AddPrim(frame_state.current->ot + level, packet);
}

static void hud_draw_speed(uint32 vehicle)
{
    FUNCTION_MARKER(0x800A60C8, "GAME.BIN");
    uint32 value = vehicle_drive[vehicle].rpm + 200;
    const HUD_POINT *pair;
    uint32 angle, frame;
    POLY_F3 *color, *shadow;
    const TEXTURE_RECORD *texture;
    POLY_FT4 *packet;
    uint32 index;
    sint32 cx, cy, s, c, x, y, thin_x, thin_y, speed;
    value *= 2850;
    angle = hud_div(value, vehicle_drive[vehicle].spec->max_rpm);
    pair = &hud_layout->needle[frame_state.buffer_index];
    cx = pair->x;
    cy = pair->y;
    hd_needle((vehicle_drive[vehicle].rpm + 200.f) * 2850.f / vehicle_drive[vehicle].spec->max_rpm, (float)cx, (float)cy);
    for (index = 0; index < 2; ++index)
    {
        uint32 length = index ? 14 : 29;
        uint32 sin_product;
        s = rsin((sint32)(angle + index * 2048));
        c = rcos((sint32)(angle + index * 2048));
        frame = frame_state.buffer_index + index * 2;
        color = hud_speed_packets.needle + frame;
        shadow = hud_speed_packets.shadow + frame;
        x = (uint32)cx - (uint32)hud_trunc_shift(c * length, 12);
        sin_product = s * length;
        y = (uint32)cy - (uint32)((hud_high(sin_product, 0x2AAAAAAB) >> 10) - ((sint32)sin_product >> 31));
        color->p[0].x = shadow->p[0].x = (uint16)x;
        color->p[0].y = shadow->p[0].y = (uint16)y;
        thin_x = hud_trunc_shift(s * 3u, 12);
        thin_y = hud_trunc_shift(c, 11);
        color->p[1].x = shadow->p[1].x = (uint16)((uint32)cx + thin_x);
        color->p[1].y = shadow->p[1].y = (uint16)((uint32)cy - thin_y);
        color->p[2].x = shadow->p[2].x = (uint16)((uint32)cx - thin_x);
        color->p[2].y = shadow->p[2].y = (uint16)((uint32)cy + thin_y);
        shadow->p[0].y = (sint16)((uint16)shadow->p[0].y + 2u);
        shadow->p[1].y = (sint16)((uint16)shadow->p[1].y + 2u);
        shadow->p[2].y = (sint16)((uint16)shadow->p[2].y + 2u);
        hud_link(color, 1);
        hud_link(shadow, 2);
    }
    speed = vehicle_motion[vehicle].rear_speed >> 8;
    if (speed < 0)
        speed = 0;
    if (race_options.metric_speed)
    {
        value = ((uint32)speed << 8) + 389;
        speed = (uint32)((sint32)(hud_high(value, 0xA8791709) + value) >> 9) - (uint32)((sint32)value >> 31);
    }
    else
    {
        value = ((uint32)speed << 8) + 626;
        speed = (uint32)((sint32)(hud_high(value, 0xD161543F) + value) >> 10) - (uint32)((sint32)value >> 31);
    }
    texture = hud_textures.gear;
    frame = frame_state.buffer_index;
    value = texture->u + vehicle_drive[vehicle].gear * 13;
    hud_speed_packets.gear[frame].p[2].uv.u = hud_speed_packets.gear[frame].p[0].uv.u = (uint8)value;
    texture = hud_textures.gear;
    frame = frame_state.buffer_index;
    value = texture->u + vehicle_drive[vehicle].gear * 13 + 12;
    hud_speed_packets.gear[frame].p[3].uv.u = hud_speed_packets.gear[frame].p[1].uv.u = (uint8)value;
    hud_link(hud_speed_packets.gear + frame_state.buffer_index, 1);
    for (index = 0; index < 3; ++index)
    {
        sint32 quotient, digit;
        if (!speed && index)
            break;
        quotient = speed / 10;
        digit = speed - quotient * 10;
        texture = hud_textures.numbers;
        packet = hud_speed_packets.digit + frame_state.buffer_index + index * 2;
        setUV4(packet, texture->u + (uint32)digit * 8u, texture->v, texture->u + (uint32)digit * 8u + 7u, texture->v, texture->u + (uint32)digit * 8u, texture->v + texture->h, texture->u + (uint32)digit * 8u + 7u, texture->v + texture->h);
        hud_link(packet, 1);
        speed = quotient;
    }
    frame = frame_state.buffer_index;
    hud_link(hud_speed_packets.unit + frame, 1);
    hud_link(hud_speed_packets.pad + frame, 1);
    hud_link(hud_speed_packets.dial + frame, 1);
}

static void hud_draw_time(uint32 freeze)
{
    FUNCTION_MARKER(0x800A5BC4, "GAME.BIN");
    uint32 half = (sint32)(frame_state.nominal_rate + (frame_state.nominal_rate >> 31)) >> 1;
    uint32 full = frame_state.nominal_rate * half, frame = frame_state.buffer_index;
    const HUD_LAYOUT *layout = hud_layout;
    uint32 clock, minutes, seconds, fractions, remain, index;
    POLY_FT4 *packet;
    POLY_F4 *background;
    const TEXTURE_RECORD *texture;
    sint32 timer_y = layout->time[frame].y;
    sint32 label_y = layout->time_label[frame].y;
    char text[64];
    if (!freeze)
        race_clock.elapsed += 1;
    if (game_selection.mode == 3 || game_selection.mode == 7)
        return;
    if (!race_flow.finish_state && !race_flow.standings[0].finished && game_selection.mode != 4)
        race_flow.standings[0].finish_ticks = (uint16)race_clock.elapsed;
    clock = race_clock.elapsed;
    minutes = hud_div(clock, full);
    remain = clock - minutes * full;
    seconds = hud_div(remain, half);
    remain -= seconds * half;
    fractions = hud_div(remain * 100, half);
    snprintf(text, sizeof(text), ((sint32)minutes < 10 ? "0%d:" : "%d:"), (sint32)minutes);
    snprintf(text + 3, sizeof(text) - 3, ((sint32)seconds < 10 ? "0%d:" : "%d:"), (sint32)seconds);
    snprintf(text + 6, sizeof(text) - 6, ((sint32)fractions < 10 ? "0%d" : "%d"), (sint32)fractions);
    for (index = 0; index < 8; ++index)
    {
        uint32 offset = ((uint32)(uint8)text[index] - 48u) * 8u;
        packet = hud_timer.digit + frame_state.buffer_index + index * 2;
        texture = hud_textures.numbers;
        packet->p[1].xy.y = packet->p[0].xy.y = (uint16)timer_y;
        packet->p[3].xy.y = packet->p[2].xy.y = (uint16)(timer_y + 8);
        setUV4(packet, texture->u + offset, texture->v, texture->u + offset + 7u, texture->v, texture->u + offset, texture->v + texture->h, texture->u + offset + 7u, texture->v + texture->h);
        AddPrim(frame_state.current->ot + 1, packet);
    }
    frame = frame_state.buffer_index;
    for (index = 0; index < 4; ++index)
    {
        packet = hud_timer.label + frame + index * 2;
        packet->p[1].xy.y = packet->p[0].xy.y = (uint16)label_y;
        packet->p[3].xy.y = packet->p[2].xy.y = (uint16)(label_y + 8);
        AddPrim(frame_state.current->ot + 1, packet);
    }
    background = hud_backdrop + HUD_BG_TIME + frame_state.buffer_index;
    background->p[1].y = background->p[0].y = (uint16)(timer_y - 2);
    background->p[3].y = background->p[2].y = (uint16)(timer_y + 10);
    AddPrim(frame_state.current->ot + 1, background);
}

static uint32 hud_relative_heading(uint32 vehicle)
{
    FUNCTION_MARKER(0x800B5904, "GAME.BIN");
    uint32 yaw = vehicle_angles[vehicle].y >> 8;
    return (yaw - track_heading((uint32)vehicle_track[vehicle].section) + 2048 & 4095) - 2048;
}

static void hud_draw_wrong_way(uint32 vehicle)
{
    FUNCTION_MARKER(0x800A7940, "GAME.BIN");
    uint32 port = online_active() ? 0 : vehicle_motion[vehicle].owner, yaw, caution = 0;
    sint32 segment = vehicle_track[vehicle].section;
    sint32 x = 150, y = 120;
    if (race_config.track_kind == 1)
        return;
    yaw = hud_relative_heading(vehicle);
    if (game_selection.mode == 2)
    {
        caution = yaw + 1023 < 2047;
        if ((sint32)hud_wrong_way.prev_section[port] < segment)
            hud_wrong_way.count[port] += 1;
        if (segment < (sint32)hud_wrong_way.prev_section[port])
            hud_wrong_way.count[port] = 0;
    }
    else
    {
        caution = yaw + 1024 >= 2048;
        if (segment < (sint32)hud_wrong_way.prev_section[port])
            hud_wrong_way.count[port] += 1;
        if ((sint32)hud_wrong_way.prev_section[port] < segment)
            hud_wrong_way.count[port] = 0;
    }
    hud_wrong_way.phase[port] += 1;
    if (game_selection.player_count == 2 && !race_config.split_vertical)
        y = 48;
    else if (game_selection.player_count == 2)
        x = 32;
    if (caution && (sint32)hud_wrong_way.count[port] >= 3)
    {
        if ((sint32)hud_wrong_way.phase[port] % 32 >= 9)
        {
            const char *text;
            race_font_set_color(3);
            XASSERT(game_settings.language < 5);
            text = hud_labels[game_settings.language].wrong_way;
            race_text_draw(5, x, y, text);
        }
    }
    hud_wrong_way.prev_section[port] = segment;
}

void hud_draw_single(uint32 vehicle)
{
    FUNCTION_MARKER(0x800A7098, "GAME.BIN");
    if (race_flow.attract_active)
    {
        hud_start.released = 1;
        return;
    }
    hud_draw_counter(vehicle);
    hud_start_draw(0);
    if (race_flow.replay_active || race_flow.finish_state)
        return;
    hud_draw_speed(vehicle);
    if (hud_start.released != 1)
        return;
    switch ((game_selection.mode))
    {
        case 1u:
            if ((online_active() || !vehicle_motion[vehicle].owner) && !race_flow.finish_state)
                hud_draw_wrong_way(vehicle);
            hud_draw_position(vehicle, 0, 0);
            hud_draw_time(0);
            hud_draw_laps(vehicle, 0);
            hud_draw_lap_times(vehicle, 0);
            hud_draw_health(vehicle, 0);
            break;
        case 2u:
            if ((online_active() || !vehicle_motion[vehicle].owner) && !race_flow.finish_state)
                hud_draw_wrong_way(vehicle);
            hud_draw_time(0);
            hud_draw_position(vehicle, 0, 0);
            hud_draw_laps(vehicle, 0);
            hud_draw_lap_times(vehicle, 0);
            hud_draw_health(vehicle, 0);
            break;
        case 0u:
        case 8u:
        case 9u:
        case 10u:
        case 11u:
            if ((online_active() || !vehicle_motion[vehicle].owner) && !race_flow.finish_state)
                hud_draw_wrong_way(vehicle);
            hud_draw_position(vehicle, 0, 0);
            hud_draw_points(vehicle, 0);
            hud_draw_laps(vehicle, 0);
            hud_draw_health(vehicle, 0);
            break;
        case 3u:
        case 7u:
            hud_draw_position(vehicle, 0, 1);
            hud_draw_points(vehicle, 0);
            hud_draw_health(vehicle, 0);
            hud_draw_time(0);
            break;
        case 4u:
            if ((online_active() || !vehicle_motion[vehicle].owner) && !race_flow.finish_state)
                hud_draw_wrong_way(vehicle);
            hud_draw_position(vehicle, 0, 1);
            hud_draw_time(0);
            hud_draw_health(vehicle, 0);
            break;
        default:
            break;
    }
}

static void hud_draw_speed_compact(uint32 vehicle)
{
    uint32 value;
    const TEXTURE_RECORD *texture;
    uint32 frame, index;
    POLY_FT4 *packet;
    sint32 speed;
    FUNCTION_MARKER(0x800A69D4, "GAME.BIN");
    speed = vehicle_motion[vehicle].rear_speed >> 8;
    if (speed < 0)
        speed = 0;
    if (race_options.metric_speed)
    {
        value = ((uint32)speed << 8) + 389;
        speed = (uint32)((sint32)(hud_high(value, 0xA8791709) + value) >> 9) - (uint32)((sint32)value >> 31);
    }
    else
    {
        value = ((uint32)speed << 8) + 626;
        speed = (uint32)((sint32)(hud_high(value, 0xD161543F) + value) >> 10) - (uint32)((sint32)value >> 31);
    }
    texture = hud_textures.gear;
    frame = frame_state.buffer_index;
    value = texture->u + vehicle_drive[vehicle].gear * 13;
    hud_speed_packets.gear[frame].p[2].uv.u = hud_speed_packets.gear[frame].p[0].uv.u = (uint8)value;
    texture = hud_textures.gear;
    frame = frame_state.buffer_index;
    value = texture->u + vehicle_drive[vehicle].gear * 13 + 12;
    hud_speed_packets.gear[frame].p[3].uv.u = hud_speed_packets.gear[frame].p[1].uv.u = (uint8)value;
    hud_link(hud_speed_packets.gear + frame_state.buffer_index, 1);
    for (index = 0; index < 3; ++index)
    {
        sint32 quotient, digit;
        if (!speed && index)
            break;
        quotient = speed / 10;
        digit = speed - quotient * 10;
        texture = hud_textures.numbers;
        packet = hud_speed_packets.digit + frame_state.buffer_index + index * 2;
        setUV4(packet, texture->u + (uint32)digit * 8u, texture->v, texture->u + (uint32)digit * 8u + 7u, texture->v, texture->u + (uint32)digit * 8u, texture->v + texture->h, texture->u + (uint32)digit * 8u + 7u, texture->v + texture->h);
        hud_link(packet, 1);
        speed = quotient;
    }
    frame = frame_state.buffer_index;
    hud_link(hud_speed_packets.unit + frame, 1);
    hud_link(hud_speed_packets.pad + frame, 1);
}

void hud_draw_split(uint32 vehicle, uint32 port)
{
    FUNCTION_MARKER(0x800A730C, "GAME.BIN");
    uint32 mode;
    hud_draw_counter(vehicle);
    if (race_flow.replay_active || race_flow.finish_state || hud_start.released != 1)
        return;
    hud_draw_speed_compact(vehicle);
    mode = game_selection.mode;
    if (mode > 6)
        return;
    if (mode == 3 || mode == 4)
    {
        hud_draw_position(vehicle, port, 1);
        if (mode == 3)
            hud_draw_points(vehicle, port);
        hud_draw_health(vehicle, port);
        hud_draw_time(mode == 3 ? 0 : port);
        return;
    }
    if (vehicle_motion[vehicle].owner < 2 && !race_flow.finish_state)
        hud_draw_wrong_way(vehicle);
    if (mode == 1 || mode == 2)
        hud_draw_time(mode == 1 ? port : 0);
    hud_draw_position(vehicle, port, 0);
    if (mode != 1 && mode != 2)
        hud_draw_points(vehicle, port);
    hud_draw_laps(vehicle, port);
    hud_draw_health(vehicle, port);
    if (race_flow.standings[vehicle].finished)
    {
        const char *text;
        XASSERT(game_settings.language < 5);
        text = hud_labels[game_settings.language].message_count;
        uint32 count = (uint32)strlen(text), index;
        for (index = 0; index < count; ++index)
        {
            hud_link(hud_panel_packets.message + frame_state.buffer_index + index * 2, 1);
        }
    }
}
