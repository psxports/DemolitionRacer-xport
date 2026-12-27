#include <stdlib.h>
#include <string.h>

#include "game.h"
#include "psx_gpu.h"

FONT_PACKET_STATE race_font;
FONT_PACKET_STATE menu_font;
FONT_PACKET_CACHE race_font_cache;

static const FONT_PALETTE race_font_palette = {
    {{0x00808080, 0x00808080, 0x00808080, 0x00808080}, {0x00702070, 0x00808080, 0x00808080, 0x00808080}, {0x00008080, 0x00008080, 0x0040A0A0, 0x0040A0A0}, {0x00202070, 0x00000080, 0x00404080, 0x00404080}, {0x00000080, 0x00008000, 0x00800080, 0x00808080}, {0x00208020, 0x00208020, 0x00004000, 0x00004000}, {0x00008080, 0x00008080, 0x0040A0A0, 0x0040A0A0}, {0x00202020, 0x00202020, 0x00202020, 0x00202020}, {0x00802020, 0x00202020, 0x00202020, 0x00202020}}
};

POLY_FT4 race_font_pool[1000];
static POLY_GT4 menu_font_pool[1000];

uint32 race_font_packets_init(void)
{
    FUNCTION_MARKER(0x80020890, "SLUS_009.69");
    uint32 index;
    race_font_metrics_init();
    {
        sint32 registered = gpu_register_packet_range(race_font_pool, sizeof(race_font_pool));
        XASSERT(registered);
    }
    for (index = 0; index < 1000; ++index)
    {
        setlen(&race_font_pool[index], 9);
        race_font_pool[index].rgbc.code = 0x2E;
    }
    return 0;
}

void menu_font_packets_init(void)
{
    FUNCTION_MARKER(0x80092D7C, "PRES.BIN");
    uint32 index;
    menu_font_metrics_init();
    {
        sint32 registered = gpu_register_packet_range(menu_font_pool, sizeof(menu_font_pool));
        XASSERT(registered);
    }
    for (index = 0; index < 1000; ++index)
    {
        setlen(&menu_font_pool[index], 12);
        menu_font_pool[index].p[0].rgbc.code = 0x3E;
    }
}

uint32 race_font_packets_begin(void)
{
    FUNCTION_MARKER(0x800208E4, "SLUS_009.69");
    uint32 result = frame_state.buffer_index * 500;
    race_font.used = 0;
    race_font.index = result;
    return result;
}

void menu_font_packets_begin(void)
{
    FUNCTION_MARKER(0x80092DD4, "PRES.BIN");
    uint32 buffer = frame_state.buffer_index;
    menu_font.used = 0;
    menu_font.index = buffer * 500;
    menu_font_update_lighting();
}

uint32 race_font_set_color(uint32 index)
{
    FUNCTION_MARKER(0x80021430, "SLUS_009.69");
    const uint32 *base;
    uint32 b, c, result;
    XASSERT(index < 9);
    base = race_font_palette.style[index];
    b = base[1];
    c = base[2];
    race_font.color[0] = base[0];
    race_font.color[1] = b;
    race_font.color[2] = c;
    result = base[3];
    race_font.color[3] = result;
    return result;
}

void menu_font_set_color(uint32 style)
{
    FUNCTION_MARKER(0x80093910, "PRES.BIN");
    const uint32 *source;
    uint32 second, third;
    XASSERT(style < 9);
    source = menu_font_palette.style[style];
    second = source[1];
    third = source[2];
    menu_font.color[0] = source[0];
    menu_font.color[1] = second;
    menu_font.color[2] = third;
    menu_font.color[3] = source[3];
}

static uint32 pres_font_columns(const FONT_METRIC *descriptor)
{
    uint32 columns = descriptor->columns;
    XASSERT(columns);
    return columns;
}

/* Full PRES CFG 80093008 through 800935B4 */
void menu_text_draw(uint32 font, sint32 x, sint32 y, const char *text)
{
    FUNCTION_MARKER(0x80093008, "PRES.BIN");
    uint32 origin = x;
    uint32 cursor;
    uint32 baseline = y;
    const FONT_METRIC *descriptor = (font & 15) < 3 ? menu_fonts.row + (font & 15) : NULL;
    uint32 index;
    uint32 length;
    XASSERT(descriptor);
    if (font & 0x80)
        origin -= menu_text_half_width(font, text);
    cursor = origin;
    length = (uint32)strlen(text);
    for (index = 0; (sint32)index < (sint32)length; ++index)
    {
        uint32 character = (uint8)text[index];
        uint32 glyph = character - 32;
        POLY_GT4 *packet;
        uint32 width;
        const TEXTURE_RECORD *texture;
        if (character == '$')
            glyph = 84;
        if (character == '%')
            glyph = 85;
        if (character == '^')
            glyph = 86;
        if (character == '&')
            glyph = 87;
        if (character == 10)
        {
            cursor = origin;
            baseline += descriptor->cell_h;
            continue;
        }
        if (character == 13)
        {
            uint32 remaining = menu_text_half_width(font, text + index + 1) * 2;
            cursor = menu_font.tab_stop - remaining;
            continue;
        }
        if (character == '}')
        {
            uint32 remaining = menu_text_half_width(font, text + index + 1) * 2;
            cursor = origin - remaining;
            continue;
        }
        if (character == 9)
        {
            cursor = menu_font.tab_stop;
            continue;
        }
        if (character == 32)
        {
            cursor += ((const uint8 *)&menu_fonts)[(uint32)(descriptor - menu_fonts.row) * sizeof(FONT_METRIC) + 16u + (glyph & 255)];
            continue;
        }
        glyph &= 255;
        width = ((const uint8 *)&menu_fonts)[(uint32)(descriptor - menu_fonts.row) * sizeof(FONT_METRIC) + 16u + glyph];
        XASSERT(menu_font.index < 1000);
        packet = &menu_font_pool[menu_font.index];
        uint32 cell_width = descriptor->trim + width;
        uint32 height = descriptor->cell_h;
        uint32 columns = pres_font_columns(descriptor);
        texture = menu_fonts.textures[font & 15];
        uint32 u = texture->u + descriptor->cell_w * (glyph % columns);
        uint32 v = texture->v + height * (glyph / columns);
        for (uint32 vertex = 0; vertex < 4; ++vertex)
        {
            POINT_CT *point = &packet->p[vertex];
            uint32 dx = (vertex & 1) ? cell_width : 0;
            uint32 dy = (vertex & 2) ? height : 0;
            point->xy.x = (sint16)(cursor + dx);
            point->xy.y = (sint16)(baseline + dy);
            point->uv.u = (uint8)(u + dx);
            point->uv.v = (uint8)(v + dy);
            point->rgbc.r = (uint8)menu_font.color[vertex];
            point->rgbc.g = (uint8)(menu_font.color[vertex] >> 8);
            point->rgbc.b = (uint8)(menu_font.color[vertex] >> 16);
        }
        packet->p[1].attr = texture->tpage;
        packet->p[0].attr = texture->clut;
        cursor += 1 + width;
        ++menu_font.index;
        ++menu_font.used;
        AddPrim(frame_state.current->ot, packet);
    }
}
