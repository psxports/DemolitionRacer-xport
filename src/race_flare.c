#include <stdio.h>
#include <stdlib.h>

#include "game.h"
#include "psx_gpu.h"

FLARE_STATE flare;

/* GAME.BIN scales at 0x800BF860 and level directions at 0x800BF898 */
static const sint16 flare_scale[8] = {256, 128, 96, 32, -32, -96, -128, -160};
static const SVECTOR flare_direction[30] = {
    {1024, 512, 512,  0},
    {1024, 512, 0,    0},
    {1024, 512, 0,    0},
    {1024, 700, -512, 0},
    {1024, 512, 0,    0},
    {1024, 512, 0,    0},
    {1024, 512, 0,    0},
    {1024, 512, 0,    0},
    {1024, 512, 0,    0},
    {1024, 512, 0,    0},
    {1024, 512, 0,    0},
    {1024, 512, 0,    0},
    {1024, 512, 0,    0},
    {1024, 512, 0,    0},
    {1024, 512, 0,    0},
    {1024, 512, 512,  0},
    {1024, 512, 0,    0},
    {1024, 512, 0,    0},
    {1024, 512, 0,    0},
    {1024, 512, 0,    0},
    {1024, 512, 0,    0},
    {1024, 512, 0,    0},
    {1024, 512, 0,    0},
    {1024, 512, 0,    0},
    {1024, 512, 0,    0},
    {1024, 512, 0,    0},
    {1024, 512, 0,    0},
    {1024, 512, 0,    0},
    {1024, 512, 0,    0},
    {1024, 512, 0,    0},
};

static uint32 flare_shift(uint32 value, uint32 bits)
{
    if ((sint32)value < 0)
        value += (1u << bits) - 1u;
    return (uint32)((sint32)value >> bits);
}

static uint32 flare_half(uint32 value)
{
    return (uint32)((sint32)(value + (value >> 31)) >> 1);
}

static void flare_quad(POLY_FT4 *packet, uint32 x, uint32 y, uint32 width, uint32 height)
{
    uint32 left = x - flare_half(width), right = left + width;
    uint32 top = y - flare_half(height), bottom = top + height;
    packet->p[0].xy.x = (sint16)left;
    packet->p[1].xy.x = (sint16)right;
    packet->p[3].xy.x = (sint16)right;
    packet->p[0].xy.y = (sint16)top;
    packet->p[1].xy.y = (sint16)top;
    packet->p[2].xy.x = (sint16)left;
    packet->p[2].xy.y = (sint16)bottom;
    packet->p[3].xy.y = (sint16)bottom;
}

void flare_light_direction(void)
{
    XASSERT(race_config.level >= 1 && race_config.level <= 30);
    hd_sun_direction(&flare_direction[race_config.level - 1]);
}

void flare_build(void)
{
    FUNCTION_MARKER(0x800B3924, "GAME.BIN");
    SVECTOR point;
    MATRIX translation = {0};
    PSX_RECT rectangle;
    sint32 screen, flags;
    uint32 frame;
    uint32 track;
    uint32 *ordering_table;
    uint32 x;
    uint32 y;
    uint32 width;
    uint32 height;
    uint32 dx;
    uint32 dy;
    uint32 distance;
    uint32 angle;
    uint32 c;
    uint32 s;
    uint32 scale;
    uint32 center_x;
    uint32 center_y;
    POLY_FT4 *packet;
    uint32 color;
    uint32 candidate;
    uint32 index;
    FLARE_SPRITE *sprite;
    uint32 fw;
    uint32 fh;
    uint32 wc;
    uint32 ws;
    uint32 hc;
    uint32 hs;
    frame = frame_state.buffer_index;
    track = race_config.level - 1;
    flare.valid[frame] = 0;
    XASSERT(track < 30);
    point = flare_direction[track];
    ordering_table = flare.ot[frame_state.buffer_index];
    ClearOTag(ordering_table, 2);
    ordering_table[1] = frame_tail_link();
    if (race_flow.finish_state)
        return;
    if (!point.vx && !point.vy && !point.vz)
        return;
    SetRotMatrix(&geometry.view_rot);
    SetTransMatrix(&translation);
    if (gte_project_full_depth(&point, &screen, &flags) <= 0)
        return;
    x = (sint32)(sint16)screen;
    y = (sint32)(sint16)((uint32)screen >> 16);
    width = frame_state.viewport_width;
    if ((sint32)x < -12 || (sint32)x >= (sint32)(width + 12))
        return;
    height = frame_state.viewport_height;
    if ((sint32)y < -12 || (sint32)y >= (sint32)(height + 12))
        return;
    dx = x - flare_half(width);
    dy = y - flare_half(height);
    distance = race_sqrt(dx * dx + dy * dy);
    angle = race_atan2(dy, dx) - 512;
    c = rcos((sint32)angle);
    s = rsin((sint32)angle);
    scale = flare_scale[0];
    frame = frame_state.buffer_index;
    rectangle.x = 0;
    rectangle.y = 0;
    rectangle.w = 16;
    rectangle.h = 16;
    packet = &flare.sprite[0].packet[frame];
    center_x = flare_half(frame_state.viewport_width) + flare_shift(dx * scale, 8);
    center_y = flare_half(frame_state.viewport_height) + flare_shift(dy * scale, 8);
    flare_quad(packet, center_x, center_y, flare.sprite[0].width, flare.sprite[0].height);
    AddPrim(&frame_state.current->ot[frame_state.ot_entries - 2], packet);
    flare.valid[frame] = 1;
    candidate = x - 8;
    if ((sint32)candidate < 0)
        candidate = 0;
    if ((sint32)candidate > (sint32)(frame_state.viewport_width - 1))
        candidate = frame_state.viewport_width - 1;
    rectangle.x = (sint16)candidate;
    candidate = y - 8;
    if ((sint32)candidate < 0)
        candidate = 0;
    if ((sint32)candidate > (sint32)(frame_state.viewport_height - 1))
        candidate = frame_state.viewport_height - 1;
    rectangle.y = (sint16)(candidate + frame_state.current->draw.ofs[1]);
    DR_MOVE *move = &flare.move[frame_state.buffer_index];
    hd_sun_probe(flare_scale, x < frame_state.viewport_width && y < frame_state.viewport_height, (sint32)distance < 64);
    SetDrawMove(move, &rectangle, 624, 0);
    AddPrim(&frame_state.current->ot[2], move);
    frame = frame_state.buffer_index;
    packet = &flare.sprite[8].packet[frame];
    packet->rgbc.r = (uint8)flare_half(flare.brightness);
    packet->rgbc.g = (uint8)flare_half(flare.brightness);
    packet->rgbc.b = (uint8)flare_half(flare.brightness);
    flare_quad(packet, center_x, center_y, flare.sprite[8].width, flare.sprite[8].height);
    AddPrim(&frame_state.current->ot[2], packet);
    if ((sint32)x < 0 || (sint32)x >= (sint32)frame_state.viewport_width || (sint32)y < 0 || (sint32)y >= (sint32)frame_state.viewport_height)
        return;
    if ((sint32)distance < 64)
    {
        color = 192 - distance * 3;
        flare.overlay[frame_state.buffer_index].rgbc.r = (uint8)color;
        flare.overlay[frame_state.buffer_index].rgbc.g = (uint8)color;
        flare.overlay[frame_state.buffer_index].rgbc.b = (uint8)color;
        frame = frame_state.buffer_index;
        AddPrim(ordering_table, &flare.overlay[frame]);
        AddPrim(ordering_table, &flare.mode[frame]);
    }
    color = flare_half(flare.brightness);
    for (index = 1; index < 8; ++index)
    {
        scale = flare_scale[index];
        frame = frame_state.buffer_index;
        sprite = flare.sprite + index;
        packet = &sprite->packet[frame];
        center_x = flare_half(frame_state.viewport_width) + flare_shift(dx * scale, 8);
        center_y = flare_half(frame_state.viewport_height) + flare_shift(dy * scale, 8);
        fw = sprite->width;
        fh = sprite->height;
        wc = flare_half(fw * c);
        ws = flare_half(fw * s);
        hc = flare_half(fh * c);
        hs = flare_half(fh * s);
        packet->p[0].xy.x = (sint16)(center_x + flare_shift(0 - wc + hs, 12));
        packet->p[0].xy.y = (sint16)(center_y + flare_shift(0 - ws - hc, 12));
        packet->p[1].xy.x = (sint16)(center_x + flare_shift(wc + hs, 12));
        packet->p[1].xy.y = (sint16)(center_y + flare_shift(ws - hc, 12));
        packet->p[2].xy.x = (sint16)(center_x + flare_shift(0 - wc - hs, 12));
        packet->p[2].xy.y = (sint16)(center_y + flare_shift(0 - ws + hc, 12));
        packet->p[3].xy.x = (sint16)(center_x + flare_shift(wc - hs, 12));
        packet->p[3].xy.y = (sint16)(center_y + flare_shift(ws + hc, 12));
        packet->rgbc.r = (uint8)color;
        packet->rgbc.g = (uint8)color;
        packet->rgbc.b = (uint8)color;
        AddPrim(ordering_table, packet);
    }
}

void flare_init(void)
{
    static const char names[9][8] = {"Sun01", "Flare02", "Flare03", "Flare04", "Flare05", "Flare06", "Flare07", "Flare08", "Sun02"};
    FUNCTION_MARKER(0x800B3640, "GAME.BIN");
    uint32 buffer, i;
    {
        sint32 registered = gpu_register_packet_range(&flare, sizeof(flare));
        XASSERT(registered);
    }
    for (buffer = 0; buffer < 2; ++buffer)
    {
        POLY_F4 *overlay = &flare.overlay[buffer];
        setlen(overlay, 5);
        overlay->rgbc.code = 0x2a;
        for (uint32 corner = 0; corner < 4; ++corner)
        {
            overlay->p[corner].x = (corner & 1) ? (sint16)frame_state.viewport_width : 0;
            overlay->p[corner].y = (corner & 2) ? (sint16)frame_state.viewport_height : 0;
        }
        SetDrawMode1(&flare.mode[buffer], 0, 1, 32u);
        for (i = 0; i < 9; ++i)
        {
            FLARE_SPRITE *record = flare.sprite + i;
            const TEXTURE_RECORD *texture = texture_lookup(names[i]);
            uint32 width_tex = texture->w, height_tex = texture->h;
            uint32 u = texture->u, v = texture->v;
            POLY_FT4 *packet = &record->packet[buffer];
            setlen(packet, 9);
            packet->rgbc.code = 0x2e;
            for (uint32 corner = 0; corner < 4; ++corner)
            {
                packet->p[corner].uv.u = (uint8)(u + ((corner & 1) ? width_tex - 1 : 1));
                packet->p[corner].uv.v = (uint8)(v + ((corner & 2) ? height_tex - 1 : 1));
            }
            packet->rgbc.r = 128;
            packet->rgbc.g = 128;
            packet->rgbc.b = 128;
            packet->p[1].attr = texture->tpage;
            packet->p[0].attr = texture->clut;
            record->width = (sint16)(width_tex - 2);
            record->height = (sint16)(height_tex - 2);
        }
    }
}

void flare_sample(void)
{
    FUNCTION_MARKER(0x800B3810, "GAME.BIN");
    uint32 frame = frame_state.buffer_index, row, column, count = 0;
    PSX_RECT rectangle;
    rectangle.x = 624;
    rectangle.y = 0;
    rectangle.w = 16;
    rectangle.h = 16;
    if (!flare.valid[frame ^ 1])
    {
        flare.brightness = 0;
        return;
    }
    StoreImage(&rectangle, (uint32 *)flare.capture);
    DrawSync(0);
    for (row = 0; row < 16; row += 2)
    {
        for (column = 0; column < 16; column += 2)
        {
            if (flare.capture[row + column * 16] == 65535)
                ++count;
        }
    }
    flare.brightness = count * 4;
    if (count)
        DrawOTag(flare.ot[frame_state.buffer_index]);
}
