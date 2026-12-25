#include "draft_signatures.h"

static uint32 race_player_viewport(uint32 buffer, uint32 player)
{
    uint32 vertical = race_config.split_vertical, width = vertical ? 160u : 320u;
    uint32 height = vertical ? 240u : 120u;
    uint32 x = vertical ? player * 160u : 0u;
    uint32 y = (buffer << 8u) | (vertical ? 0u : player * 120u);
    SetDefDrawEnv(&frame_state.buffers[buffer].draw, (sint32)x, (sint32)y, (sint32)width, (sint32)height);
    w_u32(0x80065240u, width);
    w_u32(0x8006524Cu, height);
    w_u32(0x8006522Cu, 0u);
    w_u32(0x80065230u, 0u);
    frame_state.viewport_width = width;
    frame_state.viewport_height = height;
    return projection_set_center(width / 2u, height / 2u, width);
}

uint32 sub_8001BAC0(uint32 buffer)
{
    FUNCTION_MARKER(0x8001BAC0u, "SLUS_009.69");
    return race_player_viewport(buffer, 0u);
}

uint32 sub_8001BBB4(uint32 buffer)
{
    FUNCTION_MARKER(0x8001BBB4u, "SLUS_009.69");
    return race_player_viewport(buffer, 1u);
}
