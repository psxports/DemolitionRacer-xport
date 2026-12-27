#include "game.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#define TEXT_GP 0x80064A10u

static uint32 race_text_width(const FONT_METRIC *font, const unsigned char *text)
{
    uint32 line = 0, maximum = 0;
    while (*text)
    {
        uint32 character = *text++;
        if (character == 10)
        {
            if ((sint32)maximum < (sint32)line)
                maximum = line;
            line = 0;
        }
        else
            line += ((const uint8 *)&race_fonts)[(uint32)(font - race_fonts.row) * sizeof(FONT_METRIC) + 16u + (uint8)(character - 32)] + (character == 32 ? 0 : 1);
    }
    if ((sint32)maximum < (sint32)line)
        maximum = line;
    return maximum;
}

uint32 race_text_draw(uint32 font, sint32 x, sint32 y, const char *text)
{
    FUNCTION_MARKER(0x80020AB8, "SLUS_009.69");
    const FONT_METRIC *descriptor = (font & 15) < 7 ? race_fonts.row + (font & 15) : NULL;
    uint32 length;
    uint32 result;
    uint32 cursor = x;
    uint32 index;
    XASSERT(descriptor);
    length = (uint32)strlen(text);
    result = length;
    if (font != race_font_cache.font)
    {
        const TEXTURE_RECORD *texture;
        race_font_cache.font = font;
        race_font_cache.height = descriptor->cell_h;
        texture = race_fonts.textures[font & 15];
        race_font_cache.u = texture->u;
        race_font_cache.v = texture->v;
        race_font_cache.columns = descriptor->columns;
        race_font_cache.tpage = texture->tpage;
        result = texture->clut;
        race_font_cache.clut = result;
        race_font_cache.cell_width = descriptor->cell_w;
    }
    for (index = 0; (sint32)index < (sint32)length; ++index)
    {
        uint32 character = (uint8)text[index];
        uint32 glyph = (uint8)(character - 32);
        if (character == 13 || character == 125)
        {
            uint32 width = race_text_width(descriptor, (const unsigned char *)text + index + 1);
            cursor = (character == 13 ? race_font.tab_stop : (uint32)x) - ((uint32)((sint32)(width + (width >> 31)) >> 1) << 1);
        }
        else if (character == 9)
            cursor = race_font.tab_stop;
        else if (character == 10)
        {
            cursor = x;
            y = (uint32)y + descriptor->cell_h;
        }
        else if (character == 32)
            cursor += ((const uint8 *)&race_fonts)[(uint32)(descriptor - race_fonts.row) * sizeof(FONT_METRIC) + 16u + glyph];
        else
        {
            uint32 columns = race_font_cache.columns;
            uint32 width;
            uint32 height;
            POLY_FT4 *packet;
            uint32 u;
            uint32 v;
            XASSERT(columns);
            width = ((const uint8 *)&race_fonts)[(uint32)(descriptor - race_fonts.row) * sizeof(FONT_METRIC) + 16u + glyph];
            height = race_font_cache.height;
            XASSERT(race_font.index < 1000);
            packet = &race_font_pool[race_font.index];
            u = race_font_cache.u + glyph % columns * race_font_cache.cell_width;
            v = race_font_cache.v + glyph / columns * height;
            for (uint32 vertex = 0; vertex < 4; ++vertex)
            {
                POINT_T *point = &packet->p[vertex];
                uint32 dx = (vertex & 1) ? width : 0;
                uint32 dy = (vertex & 2) ? height : 0;
                point->xy.x = (sint16)(cursor + dx);
                point->xy.y = (sint16)(y + dy);
                point->uv.u = (uint8)(u + dx);
                point->uv.v = (uint8)(v + dy);
            }
            packet->p[1].attr = (uint16)race_font_cache.tpage;
            packet->p[0].attr = (uint16)race_font_cache.clut;
            packet->rgbc.r = (uint8)race_font.color[0];
            packet->rgbc.g = (uint8)(race_font.color[0] >> 8);
            packet->rgbc.b = (uint8)(race_font.color[0] >> 16);
            cursor += 1 + width;
            ++race_font.index;
            ++race_font.used;
            AddPrim(frame_state.current->ot, packet);
        }
        result = index + 1 < length ? 1 : 0;
    }
    return result;
}
