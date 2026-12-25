#include "draft_signatures.h"

DAMAGE_UV_RECT damage_uv_rects[DAMAGE_UV_RECT_COUNT];

/* Original signed UV comparisons use strict rectangle interiors */
uint32 damage_hits_regions(uint32 mask, sint32 x, sint32 y, sint32 side)
{
    FUNCTION_MARKER(0x80033554u, "SLUS_009.69");
    uint32 index, selected;
    for (index = 0u; index < DAMAGE_UV_REGION_COUNT; ++index)
    {
        selected = mask & (1u << index);
        if (!selected)
            continue;
        if (side < 0)
            selected <<= 16;
        if (!(selected & 0x1D5F1ABFu))
            continue;
        if ((sint32)damage_uv_rects[index].left < x && (sint32)damage_uv_rects[index].top < y && x < (sint32)damage_uv_rects[index].right && y < (sint32)damage_uv_rects[index].bottom)
            return 1u;
    }
    if ((mask & 1u) && (sint32)damage_uv_rects[DAMAGE_UV_REGION_COUNT].left < x && (sint32)damage_uv_rects[DAMAGE_UV_REGION_COUNT].top < y && x < (sint32)damage_uv_rects[DAMAGE_UV_REGION_COUNT].right)
        return (uint32)(y < (sint32)damage_uv_rects[DAMAGE_UV_REGION_COUNT].bottom);
    return 0u;
}

sint32 damage_find_region(sint32 x, sint32 y, sint32 bank)
{
    FUNCTION_MARKER(0x8003367Cu, "SLUS_009.69");
    uint32 index;
    for (index = 0u; index < DAMAGE_UV_REGION_COUNT; ++index)
    {
        uint32 mask = 1u << index;
        if (bank < 0)
            mask <<= 16;
        if ((mask & 0x1D5F1ABFu) != 0u && (sint32)damage_uv_rects[index].left < x && (sint32)damage_uv_rects[index].top < y && x < (sint32)damage_uv_rects[index].right && y < (sint32)damage_uv_rects[index].bottom)
            return (sint32)index;
    }
    if ((sint32)damage_uv_rects[DAMAGE_UV_REGION_COUNT].left < x && (sint32)damage_uv_rects[DAMAGE_UV_REGION_COUNT].top < y && x < (sint32)damage_uv_rects[DAMAGE_UV_REGION_COUNT].right)
        return y < (sint32)damage_uv_rects[DAMAGE_UV_REGION_COUNT].bottom ? 0 : -1;
    return -1;
}
