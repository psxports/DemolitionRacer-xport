#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "draft_signatures.h"
#include "psx_gpu.h"

HUD_COUNTER hud_counter;
HUD_WRONG_WAY hud_wrong_way;

void hud_draw_counter(uint32 player)
{
    FUNCTION_MARKER(0x800A6E8Cu, "GAME.BIN");
    const TEXTURE_RECORD *texture;
    uint32 index;
    POLY_FT4 *packet;
    sint16 digits;
    if (!cheats.flags[CHEAT_COUNTER])
        return;
    if (frame_state.buffer_index >= 2u || sizeof(POLY_FT4) != 40u ||
        !gpu_register_packet_range(hud_counter.digit, sizeof(hud_counter.digit)))
        abort();
    digits = (sint16)(uint16)vehicle_track[(((player) - 0x80066D14u) / 952u)].section;
    texture = texture_lookup("Numbers");
    for (index = 0u; index < 3u; ++index)
    {
        sint32 quotient = digits / 10;
        sint32 offset = (sint16)(digits - quotient * 10) * 8;
        uint32 left = 160u - index * 8u;
        uint32 right = 168u - index * 8u;
        packet = hud_counter.digit + frame_state.buffer_index + index * 2u;
        setPolyFT4(packet);
        packet->p[0].uv.u = (uint8)(texture->u + offset);
        packet->p[0].uv.v = texture->v;
        packet->p[1].uv.u = (uint8)(texture->u + offset + 7);
        packet->p[1].uv.v = texture->v;
        packet->p[2].uv.u = (uint8)(texture->u + offset);
        packet->p[2].uv.v = (uint8)(texture->v + texture->h);
        packet->p[3].uv.u = (uint8)(texture->u + offset + 7);
        packet->p[0].xy.x = (uint16)left;
        packet->p[0].xy.y = 216u;
        packet->p[1].xy.x = (uint16)right;
        packet->p[1].xy.y = 216u;
        packet->p[2].xy.x = (uint16)left;
        packet->p[3].uv.v = (uint8)(texture->v + texture->h);
        packet->p[3].xy.x = (uint16)right;
        packet->p[2].xy.y = (uint16)(texture->h + 216u);
        packet->p[3].xy.y = (uint16)(texture->h + 216u);
        packet->p[1].attr = texture->tpage;
        packet->p[0].attr = texture->clut;
        packet->rgbc.code |= 3u;
        AddPrim(frame_state.current->ot + 1u, packet);
        digits = (sint16)quotient;
    }
}

extern sint32 draft_agent3_missing_800437EC(uint32 angle);
extern sint32 draft_agent3_missing_8004388C(uint32 angle);

static uint32 hud_div(uint32 numerator, uint32 denominator)
{
    if (!denominator)
        xport_mips_break(7u);
    if (numerator == 0x80000000u && denominator == 0xFFFFFFFFu)
        xport_mips_break(6u);
    return (uint32)((sint32)numerator / (sint32)denominator);
}

static sint32 hud_high(uint32 left, uint32 right)
{
    int64_t product = (int64_t)(sint32)left * (sint32)right;
    return (sint32)(product >> 32);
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

void hud_draw_speed(uint32 player)
{
    FUNCTION_MARKER(0x800A60C8u, "GAME.BIN");
    uint32 value = (uint32)(sint32)vehicle_drive[(player - 0x80066D14u) / 952u].rpm + 200u;
    const HUD_POINT *pair;
    uint32 angle, frame;
    POLY_F3 *color, *shadow;
    const TEXTURE_RECORD *texture;
    POLY_FT4 *packet;
    uint32 index;
    sint32 cx, cy, sine, cosine, x, y, thin_x, thin_y, speed;
    value *= 2850u;
    angle = hud_div(value, (uint32)(sint32)vehicle_drive[(player - 0x80066D14u) / 952u].spec->max_rpm);
    pair = &hud_layout->needle[frame_state.buffer_index];
    cx = pair->x;
    cy = pair->y;
    for (index = 0u; index < 2u; ++index)
    {
        uint32 length = index ? 14u : 29u;
        uint32 sin_product;
        sine = draft_agent3_missing_8004388C(angle + index * 2048u);
        cosine = draft_agent3_missing_800437EC(angle + index * 2048u);
        frame = frame_state.buffer_index + index * 2u;
        color = hud_speed_packets.needle + frame;
        shadow = hud_speed_packets.shadow + frame;
        x = (sint32)((uint32)cx - (uint32)hud_trunc_shift((uint32)cosine * length, 12u));
        sin_product = (uint32)sine * length;
        y = (sint32)((uint32)cy - (uint32)((hud_high(sin_product, 0x2AAAAAABu) >> 10) - ((sint32)sin_product >> 31)));
        color->p[0].x = shadow->p[0].x = (uint16)x;
        color->p[0].y = shadow->p[0].y = (uint16)y;
        thin_x = hud_trunc_shift((uint32)sine * 3u, 12u);
        thin_y = hud_trunc_shift((uint32)cosine, 11u);
        color->p[1].x = shadow->p[1].x = (uint16)((uint32)cx + thin_x);
        color->p[1].y = shadow->p[1].y = (uint16)((uint32)cy - thin_y);
        color->p[2].x = shadow->p[2].x = (uint16)((uint32)cx - thin_x);
        color->p[2].y = shadow->p[2].y = (uint16)((uint32)cy + thin_y);
        shadow->p[0].y = (sint16)((uint16)shadow->p[0].y + 2u);
        shadow->p[1].y = (sint16)((uint16)shadow->p[1].y + 2u);
        shadow->p[2].y = (sint16)((uint16)shadow->p[2].y + 2u);
        hud_link(color, 1u);
        hud_link(shadow, 2u);
    }
    speed = vehicle_motion[(player - 0x80066D14u) / 952u].rear_speed >> 8;
    if (speed < 0)
        speed = 0;
    if (race_options.metric_speed)
    {
        value = ((uint32)speed << 8) + 389u;
        speed = (sint32)((uint32)((sint32)((uint32)hud_high(value, 0xA8791709u) + value) >> 9) - (uint32)((sint32)value >> 31));
    }
    else
    {
        value = ((uint32)speed << 8) + 626u;
        speed = (sint32)((uint32)((sint32)((uint32)hud_high(value, 0xD161543Fu) + value) >> 10) - (uint32)((sint32)value >> 31));
    }
    texture = hud_textures.gear;
    frame = frame_state.buffer_index;
    value = texture->u + vehicle_drive[(player - 0x80066D14u) / 952u].gear * 13u;
    hud_speed_packets.gear[frame].p[2].uv.u = hud_speed_packets.gear[frame].p[0].uv.u = (uint8)value;
    texture = hud_textures.gear;
    frame = frame_state.buffer_index;
    value = texture->u + vehicle_drive[(player - 0x80066D14u) / 952u].gear * 13u + 12u;
    hud_speed_packets.gear[frame].p[3].uv.u = hud_speed_packets.gear[frame].p[1].uv.u = (uint8)value;
    hud_link(hud_speed_packets.gear + frame_state.buffer_index, 1u);
    for (index = 0u; index < 3u; ++index)
    {
        sint32 quotient, digit;
        if (!speed && index)
            break;
        quotient = speed / 10;
        digit = speed - quotient * 10;
        texture = hud_textures.numbers;
        packet = hud_speed_packets.digit + frame_state.buffer_index + index * 2u;
        setUV4(packet, texture->u + (uint32)digit * 8u, texture->v,
            texture->u + (uint32)digit * 8u + 7u, texture->v,
            texture->u + (uint32)digit * 8u, texture->v + texture->h,
            texture->u + (uint32)digit * 8u + 7u, texture->v + texture->h);
        hud_link(packet, 1u);
        speed = quotient;
    }
    frame = frame_state.buffer_index;
    hud_link(hud_speed_packets.unit + frame, 1u);
    hud_link(hud_speed_packets.pad + frame, 1u);
    hud_link(hud_speed_packets.dial + frame, 1u);
}

void hud_draw_time(uint32 freeze)
{
    FUNCTION_MARKER(0x800A5BC4u, "GAME.BIN");
    uint32 frequency = frame_state.nominal_rate;
    uint32 half = (uint32)((sint32)(frequency + (frequency >> 31)) >> 1);
    uint32 full = frequency * half, frame = frame_state.buffer_index;
    const HUD_LAYOUT *layout = hud_layout;
    uint32 clock, minutes, seconds, fractions, remain, mode, index;
    POLY_FT4 *packet;
    POLY_F4 *background;
    const TEXTURE_RECORD *texture;
    sint32 timer_y = layout->time[frame].y;
    sint32 label_y = layout->time_label[frame].y;
    char text[64];
    if (!freeze)
        race_clock.elapsed += 1u;
    mode = game_selection.mode;
    if (mode == 3u || mode == 7u)
        return;
    if (!race_flow.finish_state && !race_flow.standings[0].finished && mode != 4u)
        race_flow.standings[0].finish_ticks = (uint16)race_clock.elapsed;
    clock = race_clock.elapsed;
    minutes = hud_div(clock, full);
    remain = clock - minutes * full;
    seconds = hud_div(remain, half);
    remain -= seconds * half;
    fractions = hud_div(remain * 100u, half);
    snprintf(text, sizeof(text), ((sint32)minutes < 10 ? "0%d:" : "%d:"), (sint32)minutes);
    snprintf(text + 3u, sizeof(text) - 3u, ((sint32)seconds < 10 ? "0%d:" : "%d:"), (sint32)seconds);
    snprintf(text + 6u, sizeof(text) - 6u, ((sint32)fractions < 10 ? "0%d" : "%d"), (sint32)fractions);
    for (index = 0u; index < 8u; ++index)
    {
        uint32 offset = ((uint32)(uint8)text[index] - 48u) * 8u;
        packet = hud_timer.digit + frame_state.buffer_index + index * 2u;
        texture = hud_textures.numbers;
        packet->p[1].xy.y = packet->p[0].xy.y = (uint16)timer_y;
        packet->p[3].xy.y = packet->p[2].xy.y = (uint16)(timer_y + 8);
        setUV4(packet, texture->u + offset, texture->v,
            texture->u + offset + 7u, texture->v,
            texture->u + offset, texture->v + texture->h,
            texture->u + offset + 7u, texture->v + texture->h);
        AddPrim(frame_state.current->ot + 1u, packet);
    }
    frame = frame_state.buffer_index;
    for (index = 0u; index < 4u; ++index)
    {
        packet = hud_timer.label + frame + index * 2u;
        packet->p[1].xy.y = packet->p[0].xy.y = (uint16)label_y;
        packet->p[3].xy.y = packet->p[2].xy.y = (uint16)(label_y + 8);
        AddPrim(frame_state.current->ot + 1u, packet);
    }
    background = hud_backdrop + HUD_BG_TIME + frame_state.buffer_index;
    background->p[1].y = background->p[0].y = (uint16)(timer_y - 2);
    background->p[3].y = background->p[2].y = (uint16)(timer_y + 10);
    AddPrim(frame_state.current->ot + 1u, background);
}

uint32 game_800B5790(uint32 track);

uint32 game_800B5904(uint32 player)
{
    uint32 yaw = (uint32)((sint32)vehicle_angles[(player - 0x80066D14u) / 952u][1] >> 8);
    uint32 heading = game_800B5790((uint32)(sint32)(sint16)(uint16)vehicle_track[(((player) - 0x80066D14u) / 952u)].section);
    return ((yaw - heading + 2048u) & 4095u) - 2048u;
}

void hud_draw_wrong_way(uint32 player)
{
    FUNCTION_MARKER(0x800A7940u, "GAME.BIN");
    uint32 port = vehicle_motion[(player - 0x80066D14u) / 952u].owner, yaw, caution = 0u;
    sint32 segment = (sint16)(uint16)vehicle_track[(((player) - 0x80066D14u) / 952u)].section;
    sint32 x = 150, y = 120;
    if (race_config.track_kind == 1u)
        return;
    yaw = game_800B5904(player);
    if (game_selection.mode == 2u)
    {
        caution = yaw + 1023u < 2047u;
        if ((sint32)hud_wrong_way.prev_section[port] < segment)
            hud_wrong_way.count[port] += 1u;
        if (segment < (sint32)hud_wrong_way.prev_section[port])
            hud_wrong_way.count[port] = 0u;
    }
    else
    {
        caution = yaw + 1024u >= 2048u;
        if (segment < (sint32)hud_wrong_way.prev_section[port])
            hud_wrong_way.count[port] += 1u;
        if ((sint32)hud_wrong_way.prev_section[port] < segment)
            hud_wrong_way.count[port] = 0u;
    }
    hud_wrong_way.phase[port] += 1u;
    if (game_selection.player_count == 2u && !race_config.split_vertical)
        y = 48;
    else if (game_selection.player_count == 2u)
        x = 32;
    if (caution && (sint32)hud_wrong_way.count[port] >= 3)
    {
        sint32 phase = (sint32)hud_wrong_way.phase[port] % 32;
        if (phase >= 9)
        {
            const char *text;
            race_font_set_color(3u);
            if (game_settings.language >= 5u)
                abort();
            text = hud_labels[game_settings.language].wrong_way;
            race_text_draw(5u, x, y, text);
        }
    }
    hud_wrong_way.prev_section[port] = (uint32)segment;
}


void game_800A7098(uint32 player)
{
    uint32 mode;
    if (race_flow.attract_active)
    {
        hud_start.released = 1u;
        return;
    }
    hud_draw_counter(player);
    hud_start_draw(0u);
    if (race_flow.replay_active || race_flow.finish_state)
        return;
    hud_draw_speed(player);
    if (hud_start.released != 1u)
        return;
    mode = game_selection.mode;
    switch (mode)
    {
        case 1u:
            if (!vehicle_motion[(player - 0x80066D14u) / 952u].owner && !race_flow.finish_state)
                hud_draw_wrong_way(player);
            hud_draw_position((player - 0x80066D14u) / 952u, 0u, 0u);
            hud_draw_time(0u);
            hud_draw_laps(player, 0u);
            hud_draw_lap_times(player, 0u);
            hud_draw_health((player - 0x80066D14u) / 952u, 0u);
            break;
        case 2u:
            if (!vehicle_motion[(player - 0x80066D14u) / 952u].owner && !race_flow.finish_state)
                hud_draw_wrong_way(player);
            hud_draw_time(0u);
            hud_draw_position((player - 0x80066D14u) / 952u, 0u, 0u);
            hud_draw_laps(player, 0u);
            hud_draw_lap_times(player, 0u);
            hud_draw_health((player - 0x80066D14u) / 952u, 0u);
            break;
        case 0u:
        case 8u:
        case 9u:
        case 10u:
        case 11u:
            if (!vehicle_motion[(player - 0x80066D14u) / 952u].owner && !race_flow.finish_state)
                hud_draw_wrong_way(player);
            hud_draw_position((player - 0x80066D14u) / 952u, 0u, 0u);
            hud_draw_points((player - 0x80066D14u) / 952u, 0u);
            hud_draw_laps(player, 0u);
            hud_draw_health((player - 0x80066D14u) / 952u, 0u);
            break;
        case 3u:
        case 7u:
            hud_draw_position((player - 0x80066D14u) / 952u, 0u, 1u);
            hud_draw_points((player - 0x80066D14u) / 952u, 0u);
            hud_draw_health((player - 0x80066D14u) / 952u, 0u);
            hud_draw_time(0u);
            break;
        case 4u:
            if (!vehicle_motion[(player - 0x80066D14u) / 952u].owner && !race_flow.finish_state)
                hud_draw_wrong_way(player);
            hud_draw_position((player - 0x80066D14u) / 952u, 0u, 1u);
            hud_draw_time(0u);
            hud_draw_health((player - 0x80066D14u) / 952u, 0u);
            break;
        default:
            break;
    }
}

void hud_draw_speed_compact(uint32 player)
{
    uint32 value;
    const TEXTURE_RECORD *texture;
    uint32 frame, index;
    POLY_FT4 *packet;
    sint32 speed;
    FUNCTION_MARKER(0x800A69D4u, "GAME.BIN");
    speed = vehicle_motion[(player - 0x80066D14u) / 952u].rear_speed >> 8;
    if (speed < 0)
        speed = 0;
    if (race_options.metric_speed)
    {
        value = ((uint32)speed << 8) + 389u;
        speed = (sint32)((uint32)((sint32)((uint32)hud_high(value, 0xA8791709u) + value) >> 9) - (uint32)((sint32)value >> 31));
    }
    else
    {
        value = ((uint32)speed << 8) + 626u;
        speed = (sint32)((uint32)((sint32)((uint32)hud_high(value, 0xD161543Fu) + value) >> 10) - (uint32)((sint32)value >> 31));
    }
    texture = hud_textures.gear;
    frame = frame_state.buffer_index;
    value = texture->u + vehicle_drive[(player - 0x80066D14u) / 952u].gear * 13u;
    hud_speed_packets.gear[frame].p[2].uv.u = hud_speed_packets.gear[frame].p[0].uv.u = (uint8)value;
    texture = hud_textures.gear;
    frame = frame_state.buffer_index;
    value = texture->u + vehicle_drive[(player - 0x80066D14u) / 952u].gear * 13u + 12u;
    hud_speed_packets.gear[frame].p[3].uv.u = hud_speed_packets.gear[frame].p[1].uv.u = (uint8)value;
    hud_link(hud_speed_packets.gear + frame_state.buffer_index, 1u);
    for (index = 0u; index < 3u; ++index)
    {
        sint32 quotient, digit;
        if (!speed && index)
            break;
        quotient = speed / 10;
        digit = speed - quotient * 10;
        texture = hud_textures.numbers;
        packet = hud_speed_packets.digit + frame_state.buffer_index + index * 2u;
        setUV4(packet, texture->u + (uint32)digit * 8u, texture->v,
            texture->u + (uint32)digit * 8u + 7u, texture->v,
            texture->u + (uint32)digit * 8u, texture->v + texture->h,
            texture->u + (uint32)digit * 8u + 7u, texture->v + texture->h);
        hud_link(packet, 1u);
        speed = quotient;
    }
    frame = frame_state.buffer_index;
    hud_link(hud_speed_packets.unit + frame, 1u);
    hud_link(hud_speed_packets.pad + frame, 1u);
}

void game_800A730C(uint32 player, uint32 port)
{
    uint32 mode;
    FUNCTION_MARKER(0x800A730Cu, "GAME.BIN");
    hud_draw_counter(player);
    if (race_flow.replay_active || race_flow.finish_state || hud_start.released != 1u)
        return;
    hud_draw_speed_compact(player);
    mode = game_selection.mode;
    if (mode > 6u)
        return;
    if (mode == 3u || mode == 4u)
    {
        hud_draw_position((player - 0x80066D14u) / 952u, port, 1u);
        if (mode == 3u)
            hud_draw_points((player - 0x80066D14u) / 952u, port);
        hud_draw_health((player - 0x80066D14u) / 952u, port);
        hud_draw_time(mode == 3u ? 0u : port);
        return;
    }
    if (vehicle_motion[(player - 0x80066D14u) / 952u].owner < 2u && !race_flow.finish_state)
        hud_draw_wrong_way(player);
    if (mode == 1u || mode == 2u)
        hud_draw_time(mode == 1u ? port : 0u);
    hud_draw_position((player - 0x80066D14u) / 952u, port, 0u);
    if (mode != 1u && mode != 2u)
        hud_draw_points((player - 0x80066D14u) / 952u, port);
    hud_draw_laps(player, port);
    hud_draw_health((player - 0x80066D14u) / 952u, port);
    if (race_flow.standings[(player - 0x80066D14u) / 952u].finished)
    {
        const char *text;
        if (game_settings.language >= 5u)
            abort();
        text = hud_labels[game_settings.language].message_count;
        uint32 count = (uint32)strlen(text), index;
        for (index = 0u; index < count; ++index)
            hud_link(hud_panel_packets.message + frame_state.buffer_index + index * 2u, 1u);
    }
}
