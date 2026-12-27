#include <stdlib.h>

#include "game.h"
#include "psx_gpu.h"

FINISH_SKULL finish_skull;

uint32 finish_skull_init(void)
{
    FUNCTION_MARKER(0x800131C8, "SLUS_009.69");
    uint32 index, x, y, tile = 0;
    {
        sint32 registered = sizeof(POLY_FT4) == 40u && gpu_register_packet_range(finish_skull.packet, sizeof(finish_skull.packet));
        XASSERT(registered);
    }
    finish_skull.progress = 0;
    finish_skull.tex = texture_lookup("SKULL");
    for (index = 0; index < 2u * FINISH_SKULL_TILE_COUNT; ++index)
    {
        POLY_FT4 *packet = finish_skull.packet + index;
        const TEXTURE_RECORD *texture = finish_skull.tex;
        uint32 bottom;
        setPolyFT4(packet);
        setUV3(packet, texture->u, texture->v, (uint8)(texture->u + texture->w), texture->v, texture->u, (uint8)(texture->v + texture->h));
        /* Keep the interleaved UV and color store order */
        packet->p[3].uv.u = (uint8)(texture->u + texture->w);
        bottom = texture->v + texture->h;
        setRGB0(packet, 128u, 128u, 128u);
        packet->p[3].uv.v = (uint8)bottom;
        packet->p[1].attr = texture->tpage;
        packet->p[0].attr = texture->clut;
    }
    for (y = 0; y < 256; y += 64)
    {
        for (x = 0; x < 320; x += 64, ++tile)
        {
            finish_skull.origin[tile][0] = (uint16)x;
            finish_skull.origin[tile][1] = (uint16)y;
        }
    }
    return 0;
}

void finish_skull_draw(void)
{
    FUNCTION_MARKER(0x80013364, "SLUS_009.69");
    POLY_FT4 *packet;
    uint32 i;
    const TEXTURE_RECORD *texture;
    if (!race_flow.finish_state)
        return;
    if (game_selection.player_count == 2)
    {
        race_flow.fade_requested = 1;
        return;
    }
    if (race_flow.finish_state == 2 && race_flow.finish_hold_ticks)
    {
        race_flow.finish_hold_ticks -= 1;
        return;
    }
    if ((sint32)finish_skull.progress < 64)
        finish_skull.progress += 2;
    else if (pad_inputs[0].pressed & 0x4000)
        race_flow.exit_single = 1;
    else
    {
        uint32 timer = race_flow.finish_input_ticks - 1;
        race_flow.finish_input_ticks = timer;
        if (timer == 0xFFFFFFFF)
            race_flow.exit_single = 1;
    }
    XASSERT(frame_state.buffer_index < 2);
    packet = finish_skull.packet + frame_state.buffer_index * FINISH_SKULL_TILE_COUNT;
    for (i = 0; i < FINISH_SKULL_TILE_COUNT; ++i, ++packet)
    {
        uint32 x = finish_skull.origin[i][0];
        uint32 y = finish_skull.origin[i][1];
        uint32 u0;
        uint32 u1;
        uint32 v0;
        uint32 v1;
        uint32 x0;
        uint32 x1;
        texture = finish_skull.tex;
        v0 = texture->v;
        v1 = v0 + texture->h;
        if (i & 1)
        {
            u0 = texture->u;
            u1 = u0 + finish_skull.progress;
            x0 = x + 64 - finish_skull.progress;
            x1 = x + 64;
        }
        else
        {
            u0 = texture->u - (finish_skull.progress - 64);
            u1 = texture->u + 64;
            x0 = x;
            x1 = x + finish_skull.progress;
        }
        setUV4(packet, u0, v0, u1, v0, u0, v1, u1, v1);
        setXY4(packet, x0, y, x1, y, x0, y + 64u, x1, y + 64u);
        AddPrim(frame_state.current->ot, packet);
    }
}
