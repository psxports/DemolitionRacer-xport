#include "draft_signatures.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#define TEXT_GP 0x80064A10u

static uint32 race_text_width(const FONT_METRIC *font, const unsigned char *text)
{
    uint32 line = 0u, maximum = 0u;
    while (*text)
    {
        uint32 character = *text++;
        if (character == 10u)
        {
            if ((sint32)maximum < (sint32)line)
                maximum = line;
            line = 0u;
        }
        else
            line += ((const uint8 *)&race_fonts)[(uint32)(font - race_fonts.row) * sizeof(FONT_METRIC) + 16u + (uint8)(character - 32u)] + (character == 32u ? 0u : 1u);
    }
    if ((sint32)maximum < (sint32)line)
        maximum = line;
    return maximum;
}

uint32 race_text_draw(uint32 font, sint32 x, sint32 y, const char *text)
{
    FUNCTION_MARKER(0x80020AB8u, "SLUS_009.69");
    const FONT_METRIC *descriptor = (font & 15u) < 7u ? race_fonts.row + (font & 15u) : NULL;
    uint32 length;
    uint32 result;
    uint32 cursor = (uint32)x;
    uint32 index;
    if (!descriptor)
        abort();
    length = (uint32)strlen(text);
    result = length;
    if (font != race_font_cache.font)
    {
        const TEXTURE_RECORD *texture;
        race_font_cache.font = font;
        race_font_cache.height = descriptor->cell_h;
        texture = race_fonts.textures[font & 15u];
        race_font_cache.u = texture->u;
        race_font_cache.v = texture->v;
        race_font_cache.columns = descriptor->columns;
        race_font_cache.tpage = texture->tpage;
        result = texture->clut;
        race_font_cache.clut = result;
        race_font_cache.cell_width = descriptor->cell_w;
    }
    for (index = 0u; (sint32)index < (sint32)length; ++index)
    {
        uint32 character = (uint8)text[index];
        uint32 glyph = (uint8)(character - 32u);
        if (character == 13u || character == 125u)
        {
            uint32 width = race_text_width(descriptor, (const unsigned char *)text + index + 1u);
            uint32 even = (uint32)((sint32)(width + (width >> 31)) >> 1) << 1;
            cursor = (character == 13u ? race_font.tab_stop : (uint32)x) - even;
        }
        else if (character == 9u)
            cursor = race_font.tab_stop;
        else if (character == 10u)
        {
            cursor = (uint32)x;
            y = (sint32)((uint32)y + descriptor->cell_h);
        }
        else if (character == 32u)
            cursor += ((const uint8 *)&race_fonts)[(uint32)(descriptor - race_fonts.row) * sizeof(FONT_METRIC) + 16u + glyph];
        else
        {
            uint32 columns = race_font_cache.columns;
            uint32 width;
            uint32 height;
            uint8 *packet;
            uint32 u;
            uint32 v;
            uint8 *head;
            uint32 old;
            uint32 lower;
            if (!columns)
                abort();
            width = ((const uint8 *)&race_fonts)[(uint32)(descriptor - race_fonts.row) * sizeof(FONT_METRIC) + 16u + glyph];
            height = race_font_cache.height;
            if (race_font.index >= 1000u)
                abort();
            packet = race_font.packets + 40u * race_font.index;
            u = race_font_cache.u + (glyph % columns) * race_font_cache.cell_width;
            v = race_font_cache.v + (glyph / columns) * height;
            xport_store_u8(packet + 12u, (uint8)u);
            xport_store_u8(packet + 13u, (uint8)v);
            xport_store_u8(packet + 20u, (uint8)(u + width));
            xport_store_u8(packet + 21u, (uint8)v);
            xport_store_u8(packet + 28u, (uint8)u);
            lower = (uint32)y + height;
            xport_store_le16(packet + 8u, (uint16)cursor);
            xport_store_le16(packet + 10u, (uint16)y);
            xport_store_le16(packet + 18u, (uint16)y);
            xport_store_le16(packet + 24u, (uint16)cursor);
            xport_store_le16(packet + 26u, (uint16)lower);
            xport_store_le16(packet + 34u, (uint16)lower);
            xport_store_le16(packet + 16u, (uint16)(cursor + width));
            xport_store_le16(packet + 32u, (uint16)(cursor + width));
            xport_store_u8(packet + 29u, (uint8)(v + height));
            xport_store_u8(packet + 36u, (uint8)(u + width));
            xport_store_u8(packet + 37u, (uint8)(v + height));
            xport_store_le16(packet + 22u, (uint16)race_font_cache.tpage);
            xport_store_le16(packet + 14u, (uint16)race_font_cache.clut);
            xport_store_u8(packet + 4u, (uint8)(race_font.color[0] >> 0u));
            xport_store_u8(packet + 5u, (uint8)(race_font.color[0] >> 8u));
            xport_store_u8(packet + 6u, (uint8)(race_font.color[0] >> 16u));
            head = (uint8 *)frame_state.current->ot;
            xport_store_le32(packet, (xport_load_le32(packet) & 0xFF000000u) | (xport_load_le32(head) & 0xFFFFFFu));
            head = (uint8 *)frame_state.current->ot;
            old = xport_load_le32(head);
            cursor += 1u + width;
            race_font.index = race_font.index + 1u;
            race_font.used = race_font.used + 1u;
            xport_store_le32(head, (old & 0xFF000000u) | gpu_packet_link((uintptr_t)packet));
        }
        result = index + 1u < length ? 1u : 0u;
    }
    return result;
}
