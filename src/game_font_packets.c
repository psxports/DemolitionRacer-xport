#include <stdlib.h>
#include <string.h>

#include "draft_signatures.h"
#include "psx_gpu.h"


FONT_PACKET_STATE race_font;
FONT_PACKET_STATE menu_font;
FONT_PACKET_CACHE race_font_cache;

static const FONT_PALETTE race_font_palette = {
    {{0x00808080u, 0x00808080u, 0x00808080u, 0x00808080u},
     {0x00702070u, 0x00808080u, 0x00808080u, 0x00808080u},
     {0x00008080u, 0x00008080u, 0x0040A0A0u, 0x0040A0A0u},
     {0x00202070u, 0x00000080u, 0x00404080u, 0x00404080u},
     {0x00000080u, 0x00008000u, 0x00800080u, 0x00808080u},
     {0x00208020u, 0x00208020u, 0x00004000u, 0x00004000u},
     {0x00008080u, 0x00008080u, 0x0040A0A0u, 0x0040A0A0u},
     {0x00202020u, 0x00202020u, 0x00202020u, 0x00202020u},
     {0x00802020u, 0x00202020u, 0x00202020u, 0x00202020u}}};

static uint32 race_font_pool[1000][10];
static uint32 menu_font_pool[1000][13];

uint32 race_font_packets_init(void)
{
    FUNCTION_MARKER(0x80020890u, "SLUS_009.69");
    uint8 *packets;
    uint32 index;
    race_font_metrics_init();
    if (!gpu_register_packet_range(race_font_pool, sizeof(race_font_pool)))
        abort();
    packets = (uint8 *)race_font_pool;
    race_font.packets = packets;
    for (index = 0u; index < 1000u; ++index)
    {
        xport_store_u8(packets + index * 40u + 3u, 9u);
        xport_store_u8(packets + index * 40u + 7u, 46u);
    }
    return 0u;
}

void menu_font_packets_init(void)
{
    FUNCTION_MARKER(0x80092D7Cu, "PRES.BIN");
    uint8 *packets;
    uint32 index;
    menu_font_metrics_init();
    if (!gpu_register_packet_range(menu_font_pool, sizeof(menu_font_pool)))
        abort();
    packets = (uint8 *)menu_font_pool;
    menu_font.packets = packets;
    for (index = 0u; index < 1000u; ++index)
    {
        xport_store_u8(packets + index * 52u + 3u, 12u);
        xport_store_u8(packets + index * 52u + 7u, 0x3Eu);
    }
}

uint32 race_font_packets_begin(void)
{
    FUNCTION_MARKER(0x800208E4u, "SLUS_009.69");
    uint32 result = frame_state.buffer_index * 500u;
    race_font.used = 0u;
    race_font.index = result;
    return result;
}

void menu_font_packets_begin(void)
{
    FUNCTION_MARKER(0x80092DD4u, "PRES.BIN");
    uint32 buffer = frame_state.buffer_index;
    menu_font.used = 0u;
    menu_font.index = buffer * 500u;
    menu_font_update_lighting();
}

uint32 race_font_set_color(uint32 index)
{
    FUNCTION_MARKER(0x80021430u, "SLUS_009.69");
    const uint32 *base;
    uint32 a, b, c, result;
    if (index >= 9u)
        abort();
    base = race_font_palette.style[index];
    a = base[0];
    b = base[1];
    c = base[2];
    race_font.color[0] = a;
    race_font.color[1] = b;
    race_font.color[2] = c;
    result = base[3];
    race_font.color[3] = result;
    return result;
}

void menu_font_set_color(uint32 style)
{
    FUNCTION_MARKER(0x80093910u, "PRES.BIN");
    const uint32 *source;
    uint32 first, second, third;
    if (style >= 9u)
        abort();
    source = menu_font_palette.style[style];
    first = source[0];
    second = source[1];
    third = source[2];
    menu_font.color[0] = first;
    menu_font.color[1] = second;
    menu_font.color[2] = third;
    menu_font.color[3] = source[3];
}

static uint32 pres_font_columns(const FONT_METRIC *descriptor)
{
    uint32 columns = descriptor->columns;
    if (columns == 0u)
        abort();
    return columns;
}

/* Full PRES CFG 80093008 through 800935B4 */
void menu_text_draw(uint32 font, sint32 x, sint32 y, const char *text)
{
    FUNCTION_MARKER(0x80093008u, "PRES.BIN");
    uint8 *frame_ot = NULL;
    uint32 origin = (uint32)x;
    uint32 cursor;
    uint32 baseline = (uint32)y;
    const FONT_METRIC *descriptor = (font & 15u) < 3u ? menu_fonts.row + (font & 15u) : NULL;
    uint32 index;
    uint32 length;
    if (!descriptor)
        abort();
    if (font & 0x80u)
        origin -= menu_text_half_width(font, text);
    cursor = origin;
    length = (uint32)strlen(text);
    for (index = 0u; (int32_t)index < (int32_t)length; ++index)
    {
        uint32 character = (uint8)text[index];
        uint32 glyph = character - 32u;
        uint8 *packet;
        uint32 width;
        const TEXTURE_RECORD *texture;
        uint32 object;
        uint8 *head;
        uint32 count;
        uint32 tag;
        if (character == '$')
            glyph = 84u;
        if (character == '%')
            glyph = 85u;
        if (character == '^')
            glyph = 86u;
        if (character == '&')
            glyph = 87u;
        if (character == 10u)
        {
            cursor = origin;
            baseline += descriptor->cell_h;
            continue;
        }
        if (character == 13u)
        {
            uint32 remaining = menu_text_half_width(font, text + index + 1u) * 2u;
            cursor = menu_font.tab_stop - remaining;
            continue;
        }
        if (character == '}')
        {
            uint32 remaining = menu_text_half_width(font, text + index + 1u) * 2u;
            cursor = origin - remaining;
            continue;
        }
        if (character == 9u)
        {
            cursor = menu_font.tab_stop;
            continue;
        }
        if (character == 32u)
        {
            cursor += ((const uint8 *)&menu_fonts)[(uint32)(descriptor - menu_fonts.row) * sizeof(FONT_METRIC) + 16u + (glyph & 255u)];
            continue;
        }
        glyph &= 255u;
        width = ((const uint8 *)&menu_fonts)[(uint32)(descriptor - menu_fonts.row) * sizeof(FONT_METRIC) + 16u + glyph];
        if (menu_font.index >= 1000u)
            abort();
        packet = menu_font.packets + menu_font.index * 52u;
        xport_store_le16(packet + 8u, (uint16)cursor);
        xport_store_le16(packet + 10u, (uint16)baseline);
        xport_store_le16(packet + 22u, (uint16)baseline);
        xport_store_le16(packet + 32u, (uint16)cursor);
        xport_store_le16(packet + 20u, (uint16)(cursor + descriptor->trim + width));
        xport_store_le16(packet + 34u, (uint16)(baseline + descriptor->cell_h));
        xport_store_le16(packet + 44u, (uint16)(cursor + descriptor->trim + width));
        xport_store_le16(packet + 46u, (uint16)(baseline + descriptor->cell_h));

        texture = menu_fonts.textures[font & 15u];
        xport_store_u8(packet + 12u, (uint8)(texture->u + descriptor->cell_w * (glyph % pres_font_columns(descriptor))));
        xport_store_u8(packet + 13u, (uint8)(texture->v + descriptor->cell_h * (glyph / pres_font_columns(descriptor))));
        xport_store_u8(packet + 24u, (uint8)(texture->u + descriptor->cell_w * (glyph % pres_font_columns(descriptor)) + descriptor->trim + width));
        xport_store_u8(packet + 25u, (uint8)(texture->v + descriptor->cell_h * (glyph / pres_font_columns(descriptor))));
        xport_store_u8(packet + 36u, (uint8)(texture->u + descriptor->cell_w * (glyph % pres_font_columns(descriptor))));
        {
            uint32 height = descriptor->cell_h;
            xport_store_u8(packet + 37u, (uint8)(height + texture->v + height * (glyph / pres_font_columns(descriptor))));
        }
        xport_store_u8(packet + 48u, (uint8)(texture->u + descriptor->cell_w * (glyph % pres_font_columns(descriptor)) + descriptor->trim + width));
        {
            uint32 height = descriptor->cell_h;
            xport_store_u8(packet + 49u, (uint8)(height + texture->v + height * (glyph / pres_font_columns(descriptor))));
        }
        {
            uint32 vertex;
            uint32 component;
            for (vertex = 0u; vertex < 4u; ++vertex)
                for (component = 0u; component < 3u; ++component)
                    xport_store_u8(packet + 4u + vertex * 12u + component, (uint8)(uint8)(menu_font.color[vertex] >> (component * 8u)));
        }
        xport_store_le16(packet + 26u, texture->tpage);
        frame_ot = (uint8 *)frame_state.current->ot;
        xport_store_le16(packet + 14u, texture->clut);
        head = frame_ot;
        tag = xport_load_le32(packet);
        xport_store_le32(packet, (tag & 0xFF000000u) | (xport_load_le32(head) & 0xFFFFFFu));
        head = frame_ot;
        count = menu_font.index;
        object = menu_font.used;
        cursor += 1u + width;
        tag = xport_load_le32(head);
        menu_font.index = count + 1u;
        menu_font.used = object + 1u;
        xport_store_le32(head, (tag & 0xFF000000u) | gpu_packet_link((uintptr_t)packet));
    }
}
