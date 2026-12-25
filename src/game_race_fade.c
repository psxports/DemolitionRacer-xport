#include <stdlib.h>

#include "draft_signatures.h"
#include "psx_gpu.h"

RACE_FADE race_fade;

extern uint32 sub_8001DE6C(void);

uint32 race_fade_init(void)
{
    FUNCTION_MARKER(0x80012D58u, "SLUS_009.69");
    PSX_RECT rectangle = {960, 256, 1, 1};
    uint32 pixel = 0xC210u, bank, index;
    LoadImagePSX(&rectangle, &pixel);
    DrawSync(0);
    if (sizeof(POLY_FT4) != 40u || !gpu_register_packet_range(race_fade.packet, sizeof(race_fade.packet)))
        abort();
    for (bank = 0u; bank < 2u; ++bank)
    {
        for (index = 0u; index < 2u; ++index)
        {
            POLY_FT4 *packet = race_fade.packet + bank + index * 2u;
            setPolyFT4(packet);
            setUV4(packet, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u);
            setRGB0(packet, 128u, 128u, 128u);
            setSemiTrans(packet, 1);
            packet->p[1].attr = GetTPage(2, 1, 960, 256);
        }
    }
    return 0u;
}

uint32 race_fade_draw(uint32 player)
{
    FUNCTION_MARKER(0x80012E90u, "SLUS_009.69");
    POLY_FT4 *packet;
    uint32 width;
    uint32 height;
    if (!race_flow.fade_requested)
        return 0u;
    if (player >= 2u || frame_state.buffer_index >= 2u)
        abort();
    if (!player)
    {
        if (!race_fade.active)
        {
            race_fade.level = 0u;
            race_fade.active = 1u;
            race_fade.done = 0u;
        }
        if ((sint32)race_fade.level < 255)
            race_fade.level = race_fade.level + 5u;
        else
        {
            race_fade.active = 0u;
            race_fade.done = 1u;
            sub_8001DE6C();
        }
    }
    if (game_selection.player_count == 1u)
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
            width = 160u;
            height = 256u;
        }
        else
        {
            width = 320u;
            height = 128u;
        }
        packet = race_fade.packet + 2u * player + frame_state.buffer_index;
        setXY4(packet, 0u, 0u, width, 0u, 0u, height, width, height);
        setRGB0(packet, (uint8)race_fade.level, (uint8)race_fade.level, (uint8)race_fade.level);
        packet = race_fade.packet + 2u * player + frame_state.buffer_index;
    }
    AddPrim(frame_state.current->ot, packet);
    return race_fade.done;
}
