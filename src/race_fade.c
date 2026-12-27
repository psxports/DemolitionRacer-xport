#include <stdlib.h>

#include "game.h"
#include "psx_gpu.h"

RACE_FADE race_fade;

uint32 race_fade_init(void)
{
    FUNCTION_MARKER(0x80012D58, "SLUS_009.69");
    PSX_RECT rectangle = {960, 256, 1, 1};
    uint32 pixel = 0xC210, bank, index;
    LoadImagePSX(&rectangle, &pixel);
    DrawSync(0);
    {
        sint32 registered = sizeof(POLY_FT4) == 40u && gpu_register_packet_range(race_fade.packet, sizeof(race_fade.packet));
        XASSERT(registered);
    }
    for (bank = 0; bank < 2; ++bank)
    {
        for (index = 0; index < 2; ++index)
        {
            POLY_FT4 *packet = race_fade.packet + bank + index * 2;
            setPolyFT4(packet);
            setUV4(packet, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u);
            setRGB0(packet, 128u, 128u, 128u);
            setSemiTrans(packet, 1);
            packet->p[1].attr = GetTPage(2, 1, 960, 256);
        }
    }
    return 0;
}

uint32 race_fade_draw(uint32 player)
{
    FUNCTION_MARKER(0x80012E90, "SLUS_009.69");
    POLY_FT4 *packet;
    uint32 width;
    uint32 height;
    if (!race_flow.fade_requested)
        return 0;
    XASSERT(player < 2 && frame_state.buffer_index < 2);
    if (!player)
    {
        if (!race_fade.active)
        {
            race_fade.level = 0;
            race_fade.active = 1;
            race_fade.done = 0;
        }
        if ((sint32)race_fade.level < 255)
            race_fade.level += 5;
        else
        {
            race_fade.active = 0;
            race_fade.done = 1;
            music_fade_out();
        }
    }
    if (game_selection.player_count == 1)
    {
        packet = race_fade.packet + frame_state.buffer_index;
        packet->rgbc.r = (uint8)race_fade.level;
        packet->p[2].xy.y = 256;
        packet->p[3].xy.y = 256;
        packet->p[0].xy.x = 0;
        packet->p[0].xy.y = 0;
        packet->p[1].xy.x = 320;
        packet->p[1].xy.y = 0;
        packet->p[2].xy.x = 0;
        packet->p[3].xy.x = 320;
        packet->rgbc.g = (uint8)race_fade.level;
        packet->rgbc.b = (uint8)race_fade.level;
        packet = race_fade.packet + frame_state.buffer_index;
    }
    else
    {
        if (race_config.split_vertical)
        {
            width = 160;
            height = 256;
        }
        else
        {
            width = 320;
            height = 128;
        }
        packet = race_fade.packet + 2 * player + frame_state.buffer_index;
        setXY4(packet, 0u, 0u, width, 0u, 0u, height, width, height);
        setRGB0(packet, (uint8)race_fade.level, (uint8)race_fade.level, (uint8)race_fade.level);
        packet = race_fade.packet + 2 * player + frame_state.buffer_index;
    }
    AddPrim(frame_state.current->ot, packet);
    return race_fade.done;
}
