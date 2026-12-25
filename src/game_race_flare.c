#include <stdio.h>
#include <stdlib.h>

#include "draft_signatures.h"
#include "psx_gpu.h"

uint32 draft_agent3_missing_8003D9AC(uint32 mode);

FLARE_STATE flare;

/* GAME.BIN scales at 0x800BF860 and level directions at 0x800BF898 */
static const sint16 flare_scale[8] = {256, 128, 96, 32, -32, -96, -128, -160};
static const SVECTOR flare_direction[30] = {
    {1024, 512, 512, 0},
    {1024, 512, 0, 0},
    {1024, 512, 0, 0},
    {1024, 700, -512, 0},
    {1024, 512, 0, 0},
    {1024, 512, 0, 0},
    {1024, 512, 0, 0},
    {1024, 512, 0, 0},
    {1024, 512, 0, 0},
    {1024, 512, 0, 0},
    {1024, 512, 0, 0},
    {1024, 512, 0, 0},
    {1024, 512, 0, 0},
    {1024, 512, 0, 0},
    {1024, 512, 0, 0},
    {1024, 512, 512, 0},
    {1024, 512, 0, 0},
    {1024, 512, 0, 0},
    {1024, 512, 0, 0},
    {1024, 512, 0, 0},
    {1024, 512, 0, 0},
    {1024, 512, 0, 0},
    {1024, 512, 0, 0},
    {1024, 512, 0, 0},
    {1024, 512, 0, 0},
    {1024, 512, 0, 0},
    {1024, 512, 0, 0},
    {1024, 512, 0, 0},
    {1024, 512, 0, 0},
    {1024, 512, 0, 0},
};

uint32 sub_80043450(uint32 x, uint32 z);
sint32 draft_agent3_missing_800437EC(uint32 angle);
sint32 draft_agent3_missing_8004388C(uint32 angle);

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

static void flare_quad(uint8 *packet, uint32 x, uint32 y, uint32 width, uint32 height)
{
    uint32 left = x - flare_half(width), right = left + width;
    uint32 top = y - flare_half(height), bottom = top + height;
    xport_store_le16(packet + 8u, (uint16)left);
    xport_store_le16(packet + 16u, (uint16)right);
    xport_store_le16(packet + 32u, (uint16)right);
    xport_store_le16(packet + 10u, (uint16)top);
    xport_store_le16(packet + 18u, (uint16)top);
    xport_store_le16(packet + 24u, (uint16)left);
    xport_store_le16(packet + 26u, (uint16)bottom);
    xport_store_le16(packet + 34u, (uint16)bottom);
}



void flare_build(void)
{
    FUNCTION_MARKER(0x800B3924u, "GAME.BIN");
    SVECTOR point;
    MATRIX translation = {0};
    PSX_RECT rectangle;
    sint32 screen, projected_depth, flags;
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
    uint32 cosine;
    uint32 sine;
    uint32 scale;
    uint32 center_x;
    uint32 center_y;
    uint8 *packet;
    uint32 color;
    uint8 *ot_address;
    uint8 *slot;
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
    track = race_config.level - 1u;
    flare.valid[frame] = 0u;
    if (track >= 30u)
        abort();
    point = flare_direction[track];
    ordering_table = flare.ot[frame_state.buffer_index];
    if (r_u8(0x8005CC2Au) >= 2u)
    {
        /* Preserve the original printf-only diagnostic identity */
        (void)xport_guest_call3(r_u32(0x8005CC24u), 0x800122D8u, 0x800C73FCu + frame_state.buffer_index * 8u, 2u);
    }
    ClearOTag(ordering_table, 2);
    w_u32(0x8005CCE8u, 0x0405CCD4u);
    xport_store_le32(ordering_table + 1u, 0x0005CCE8u);
    if (race_flow.finish_state)
        return;
    if (!point.vx && !point.vy && !point.vz)
        return;
    SetRotMatrix(&geometry.view_rot);
    SetTransMatrix(&translation);
    projected_depth = gte_project_full_depth(&point, &screen, &flags);
    if (projected_depth <= 0)
        return;
    x = (uint32)(sint32)(sint16)screen;
    y = (uint32)(sint32)(sint16)((uint32)screen >> 16);
    width = frame_state.viewport_width;
    if ((sint32)x < -12 || (sint32)x >= (sint32)(width + 12u))
        return;
    height = frame_state.viewport_height;
    if ((sint32)y < -12 || (sint32)y >= (sint32)(height + 12u))
        return;
    dx = x - flare_half(width);
    dy = y - flare_half(height);
    distance = race_sqrt(dx * dx + dy * dy);
    angle = sub_80043450(dy, dx) - 512u;
    cosine = (uint32)draft_agent3_missing_800437EC(angle);
    sine = (uint32)draft_agent3_missing_8004388C(angle);
    scale = (uint32)(sint32)flare_scale[0];
    frame = frame_state.buffer_index;
    rectangle.x = 0;
    rectangle.y = 0;
    rectangle.w = 16;
    rectangle.h = 16;
    packet = (uint8 *)flare.sprite[0].packet[frame];
    center_x = flare_half(frame_state.viewport_width) + flare_shift(dx * scale, 8u);
    center_y = flare_half(frame_state.viewport_height) + flare_shift(dy * scale, 8u);
    flare_quad(packet, center_x, center_y, (uint32)(sint32)flare.sprite[0].width, (uint32)(sint32)flare.sprite[0].height);
    ot_address = (uint8 *)frame_state.current->ot;
    slot = (uint8 *)((uintptr_t)(ot_address) + (intptr_t)(sint32)(uint32)((frame_state.ot_entries << 2) - 8u));
    AddPrim(slot, packet);
    flare.valid[frame] = 1u;
    candidate = x - 8u;
    if ((sint32)candidate < 0)
        candidate = 0u;
    if ((sint32)candidate > (sint32)(frame_state.viewport_width - 1u))
        candidate = frame_state.viewport_width - 1u;
    rectangle.x = (sint16)candidate;
    ot_address = (uint8 *)frame_state.current->ot;
    candidate = y - 8u;
    if ((sint32)candidate < 0)
        candidate = 0u;
    if ((sint32)candidate > (sint32)(frame_state.viewport_height - 1u))
        candidate = frame_state.viewport_height - 1u;
    rectangle.y = (sint16)(candidate + (uint32)(sint32)frame_state.current->draw.ofs[1]);
    packet = (uint8 *)flare.move[frame_state.buffer_index];
    SetDrawMove((DR_MOVE *)packet, &rectangle, 624, 0);
    AddPrim((uint8 *)((uintptr_t)((uint8 *)frame_state.current->ot) + (intptr_t)(sint32)(uint32)(8u)), packet);
    frame = frame_state.buffer_index;
    packet = (uint8 *)flare.sprite[8].packet[frame];
    xport_store_u8(packet + 4u, (uint8)flare_half(flare.brightness));
    xport_store_u8(packet + 5u, (uint8)flare_half(flare.brightness));
    xport_store_u8(packet + 6u, (uint8)flare_half(flare.brightness));
    flare_quad(packet, center_x, center_y, (uint32)(sint32)flare.sprite[8].width, (uint32)(sint32)flare.sprite[8].height);
    AddPrim((uint8 *)((uintptr_t)((uint8 *)frame_state.current->ot) + (intptr_t)(sint32)(uint32)(8u)), packet);
    if ((sint32)x < 0 || (sint32)x >= (sint32)frame_state.viewport_width || (sint32)y < 0 || (sint32)y >= (sint32)frame_state.viewport_height)
        return;
    if ((sint32)distance < 64)
    {
        color = 192u - distance * 3u;
        ((uint8 *)flare.overlay[frame_state.buffer_index])[4u] = (uint8)color;
        ((uint8 *)flare.overlay[frame_state.buffer_index])[5u] = (uint8)color;
        ((uint8 *)flare.overlay[frame_state.buffer_index])[6u] = (uint8)color;
        frame = frame_state.buffer_index;
        AddPrim(ordering_table, flare.overlay[frame]);
        AddPrim(ordering_table, flare.mode[frame]);
    }
    color = flare_half(flare.brightness);
    for (index = 1u; index < 8u; ++index)
    {
        scale = (uint32)(sint32)flare_scale[index];
        frame = frame_state.buffer_index;
        sprite = flare.sprite + index;
        packet = (uint8 *)sprite->packet[frame];
        center_x = flare_half(frame_state.viewport_width) + flare_shift(dx * scale, 8u);
        center_y = flare_half(frame_state.viewport_height) + flare_shift(dy * scale, 8u);
        fw = (uint32)(sint32)sprite->width;
        fh = (uint32)(sint32)sprite->height;
        wc = flare_half(fw * cosine);
        ws = flare_half(fw * sine);
        hc = flare_half(fh * cosine);
        hs = flare_half(fh * sine);
        xport_store_le16(packet + 8u, (uint16)(center_x + flare_shift(0u - wc + hs, 12u)));
        xport_store_le16(packet + 10u, (uint16)(center_y + flare_shift(0u - ws - hc, 12u)));
        xport_store_le16(packet + 16u, (uint16)(center_x + flare_shift(wc + hs, 12u)));
        xport_store_le16(packet + 18u, (uint16)(center_y + flare_shift(ws - hc, 12u)));
        xport_store_le16(packet + 24u, (uint16)(center_x + flare_shift(0u - wc - hs, 12u)));
        xport_store_le16(packet + 26u, (uint16)(center_y + flare_shift(0u - ws + hc, 12u)));
        xport_store_le16(packet + 32u, (uint16)(center_x + flare_shift(wc - hs, 12u)));
        xport_store_le16(packet + 34u, (uint16)(center_y + flare_shift(ws + hc, 12u)));
        xport_store_u8(packet + 4u, (uint8)color);
        xport_store_u8(packet + 5u, (uint8)color);
        xport_store_u8(packet + 6u, (uint8)color);
        AddPrim(ordering_table, packet);
    }
}


void flare_init(void)
{
    static const char names[9][8] = {"Sun01", "Flare02", "Flare03", "Flare04", "Flare05", "Flare06", "Flare07", "Flare08", "Sun02"};
    FUNCTION_MARKER(0x800B3640u, "GAME.BIN");
    uint32 buffer, i;
    if (!gpu_register_packet_range(&flare, sizeof(flare)))
        abort();
    for (buffer = 0; buffer < 2u; ++buffer)
    {
        uint8 *p = (uint8 *)flare.overlay[buffer];
        uint32 width = frame_state.viewport_width, height = frame_state.viewport_height;
        xport_store_u8(p + 3u, 5u);
        xport_store_u8(p + 7u, 0x2au);
        xport_store_le16(p + 8u, 0u);
        xport_store_le16(p + 10u, 0u);
        xport_store_le16(p + 12u, width);
        xport_store_le16(p + 14u, 0u);
        xport_store_le16(p + 16u, 0u);
        xport_store_le16(p + 18u, height);
        xport_store_le16(p + 20u, width);
        xport_store_le16(p + 22u, height);
        SetDrawMode1(flare.mode[buffer], 0, 1, 32u);
        for (i = 0; i < 9u; ++i)
        {
            FLARE_SPRITE *record = flare.sprite + i;
            const TEXTURE_RECORD *texture = texture_lookup(names[i]);
            uint32 width_tex = texture->w, height_tex = texture->h;
            uint32 u = texture->u, v = texture->v;
            p = (uint8 *)record->packet[buffer];
            xport_store_u8(p + 3u, 9u);
            xport_store_u8(p + 7u, 0x2eu);
            xport_store_u8(p + 12u, u + 1u);
            xport_store_u8(p + 13u, v + 1u);
            xport_store_u8(p + 20u, u + width_tex - 1u);
            xport_store_u8(p + 21u, v + 1u);
            xport_store_u8(p + 28u, u + 1u);
            xport_store_u8(p + 29u, v + height_tex - 1u);
            xport_store_u8(p + 36u, u + width_tex - 1u);
            xport_store_u8(p + 37u, v + height_tex - 1u);
            xport_store_u8(p + 4u, 128u);
            xport_store_u8(p + 5u, 128u);
            xport_store_u8(p + 6u, 128u);
            xport_store_le16(p + 22u, texture->tpage);
            xport_store_le16(p + 14u, texture->clut);
            record->width = (sint16)(uint16)(width_tex - 2u);
            record->height = (sint16)(uint16)(height_tex - 2u);
        }
    }
}


void flare_sample(void)
{
    FUNCTION_MARKER(0x800B3810u, "GAME.BIN");
    uint32 frame = frame_state.buffer_index, row, column, count = 0u;
    PSX_RECT rectangle;
    rectangle.x = 624;
    rectangle.y = 0;
    rectangle.w = 16;
    rectangle.h = 16;
    if (!flare.valid[frame ^ 1u])
    {
        flare.brightness = 0u;
        return;
    }
    StoreImage(&rectangle, (uint32 *)flare.capture);
    draft_agent3_missing_8003D9AC(0u);
    for (row = 0u; row < 16u; row += 2u)
    {
        for (column = 0u; column < 16u; column += 2u)
        {
            if (flare.capture[row + column * 16u] == 65535u)
                ++count;
        }
    }
    flare.brightness = count * 4u;
    if (count)
        DrawOTag(flare.ot[frame_state.buffer_index]);
}
