#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "game.h"

RACE_FONT_SET race_fonts;

const RACE_FONT_SET race_font_defaults = {
    {{0x80064D68, 8, 8, 31, 0, 0, {0}, 0, {0}}, {0x80064D60, 24, 24, 10, 4, 0, {0}, 0, {0}}, {0x80064D58, 24, 24, 10, 0, 0, {0}, 0, {0}}, {0x80064D68, 8, 8, 32, 0, 0, {0}, 0, {0}}, {0x80064D68, 8, 8, 32, 0, 0, {0}, 0, {0}}, {0x80064D50, 12, 12, 21, 0, 0, {0}, 0, {0}}, {0x80064D68, 12, 12, 21, 0, 0, {0}, 0, {0}}},
    {{-2508, 2048, -2508, 0}, {-2508, 2048, 2508, 0}, {2508, 2048, -2508, 0}},
    {{-2048, -2048, 4096, 0}, {2048, -2048, 4096, 0}, {-2048, 2048, 4096, 0}, {2048, 2048, 4096, 0}},
    {0x80064DB0, 0x80064DAC, 0x80064DA8, 0x80064DA4, 0x80064DA0, 0x80064DC0, 0x80064DBC, 0x80064DC0, 0x80064DB4, 0x80064DC0, 0x800105C4, 0x800105B4, 0x80064DC4, 0x800105B4, 0x800105B4, 0x800105B4, 0x80010658, 0x8001063C}
};

FONT_PALETTE menu_font_palette;

const FONT_PALETTE menu_font_palette_defaults = {
    {{0x00808080, 0x00808080, 0x00808080, 0x00808080}, {0x00808080, 0x00808080, 0x00808080, 0x00808080}, {0x00008080, 0x00008080, 0x00808080, 0x00808080}, {0x00000080, 0x00000080, 0x00404080, 0x00404080}, {0x00808080, 0x00808080, 0x00808080, 0x00808080}, {0x00D00000, 0x00D00000, 0x00A06060, 0x00A06060}, {0x0000A0A0, 0x0000A0A0, 0x00A0A0A0, 0x00A0A0A0}, {0x00003838, 0x00003838, 0x00383838, 0x00383838}, {0x00802020, 0x00202020, 0x00202020, 0x00202020}}
};

MENU_FONT_SET menu_fonts;

const MENU_FONT_SET menu_font_defaults = {
    {{0x800A2394, 12, 12, 21, 0, -5, {0}, 0, {0}}, {0x800A238C, 24, 24, 10, 0, -9, {0}, 0, {0}}, {0x800A2380, 20, 20, 12, 0, -4, {0}, 0, {0}}},
    "subtitle",
    "title",
    "tiny",
    {{{-2508, 2048, -2508, 0}, {-2508, 2048, 2508, 0}, {2508, 2048, -2508, 0}}, {2048, 0, 0, 0}, {{-2048, -2048, 4096, 0}, {2048, -2048, 4096, 0}, {-2048, 2048, 4096, 0}, {2048, 2048, 4096, 0}}, 0, 0},
    {4096, 4096, 4096, 0, 4096, 512, 4096}
};

/* Use the shared GTE normal and color operation */
static void menu_font_shade_normal(const SVECTOR *normal, uint32 color, uint32 *destination)
{
    *destination = gte_normal_color_col(normal, color);
}

/* Full PRES CFG 800939C0 through 80093CBC */
void menu_font_update_lighting(void)
{
    FUNCTION_MARKER(0x800939C0, "PRES.BIN");
    MATRIX matrix = {0};
    uint16 angle;
    uint32 index;
    matrix.m[0][0] = matrix.m[1][1] = matrix.m[2][2] = 4096;
    light_set_vector(0, menu_fonts.context.light[0], 110, 0, 0);
    light_set_vector(1, menu_fonts.context.light[1], 110, 0, 110);
    light_set_vector(2, menu_fonts.context.light[2], 0, 0, 110);
    light_set_ambient(90, 50, 50);
    angle = (uint16)(menu_fonts.context.angle[0] + 16);
    menu_fonts.context.angle[0] = angle;
    RotMatrixX((sint16)angle, &matrix);
    RotMatrixY((sint16)menu_fonts.context.angle[1], &matrix);
    angle = (uint16)(menu_fonts.context.angle[2] + 32);
    menu_fonts.context.angle[2] = angle;
    RotMatrixZ((sint16)angle, &matrix);
    SetRotMatrix(&matrix);
    /* The original explicitly sends the first three matrix words to TRX, TRY and TRZ */
    {
        uint32 translation[3];
        memcpy(translation, &matrix, 12);
        xport_gte_write_control(5, translation[0]);
        xport_gte_write_control(6, translation[1]);
        xport_gte_write_control(7, translation[2]);
    }
    light_apply_object(&matrix);
    for (index = 0; index < 4; ++index)
    {
        menu_font_shade_normal(menu_fonts.context.normal + index, menu_font_palette.style[0][index], menu_font_palette.style[1] + index);
    }
    light_set_ambient(90, 90, 50);
    light_apply_object(&matrix);
    for (index = 0; index < 4; ++index)
    {
        menu_font_shade_normal(menu_fonts.context.normal + index, menu_font_palette.style[2][index], menu_font_palette.style[6] + index);
    }
    light_set_ambient(50, 50, 100);
    light_apply_object(&matrix);
    light_set_vector(0, menu_fonts.context.light[0], 0, 50, 50);
    light_set_vector(1, menu_fonts.context.light[1], 0, 0, 110);
    for (index = 0; index < 4; ++index)
    {
        menu_font_shade_normal(menu_fonts.context.normal + index, menu_font_palette.style[0][index], menu_font_palette.style[4] + index);
    }
    light_set_ambient(50, 50, 50);
}

/* SLUS 80020488 and PRES 80092A50 differ by one pixel of advance */
static void font_measure_advances(FONT_METRIC *font, const uint8 *pixels, uint32 stride, uint32 bytes, uint32 spacing)
{
    uint32 glyph;
    XASSERT(font->columns && font->cell_w);
    for (glyph = 0; glyph < 128; ++glyph)
    {
        uint32 start = glyph % font->columns * (font->cell_w >> 1) + glyph / font->columns * font->cell_h * stride;
        uint32 column;
        if (start >= bytes)
            continue;
        for (column = font->cell_w - 1; column > 0; --column)
        {
            uint32 row;
            sint32 occupied = 0;
            uint32 offset = start + column / 2;
            for (row = 0; row < font->cell_h && offset < bytes; ++row, offset += stride)
            {
                uint8 pixel = pixels[offset];
                occupied = (column & 1) ? (pixel & 15) : (pixel >> 4);
                if (occupied)
                    break;
            }
            if (occupied)
                break;
        }
        font->advance[glyph] = (uint8)(column + spacing - font->trim);
    }
    font->advance[0] = (uint8)(font->cell_w >> 1);
}

static PSX_RECT font_img_rect(const TEXTURE_RECORD *texture, uint32 width, sint32 height)
{
    PSX_RECT rectangle;
    rectangle.x = (sint16)((texture->u >> 2) + ((uint32)texture->tpage << 6 & 1023));
    rectangle.y = (sint16)(texture->v + ((uint32)texture->tpage << 4 & 256) + ((uint32)texture->tpage >> 2 & 512));
    rectangle.w = (sint16)(width / 4);
    rectangle.h = (sint16)height;
    return rectangle;
}

uint32 race_font_metrics_init(void)
{
    FUNCTION_MARKER(0x8002060C, "SLUS_009.69");
    uint32 font;
    XASSERT(sizeof(FONT_METRIC) == 144u && offsetof(FONT_METRIC, texture_code) == 12u && offsetof(FONT_METRIC, advance) == 16u && sizeof(SVECTOR) == 8u && offsetof(RACE_FONT_SET, textures) == 1136u && offsetof(RACE_FONT_SET, light) == 1008u && offsetof(RACE_FONT_SET, normal) == 1032u && offsetof(RACE_FONT_SET, prompt_ref_prefix) == 1064u);
    for (font = 0; font < 7; ++font)
    {
        FONT_METRIC *base = race_fonts.row + font;
        static const char names[7][8] = {"small2", "subtit", "title", "small2", "small2", "info", "small2"};
        const TEXTURE_RECORD *texture = texture_lookup(names[font]);
        uint32 width = texture->w + 3 & 0xFFFC;
        uint32 bytes = (width >> 1) * texture->h;
        PSX_RECT rectangle = font_img_rect(texture, width, texture->h);
        uint8 *pixels;
        race_fonts.textures[font] = texture;
        base->texture_code = texture_catalog.data_ref + (uint32)(texture - texture_catalog.records) * (uint32)sizeof(TEXTURE_RECORD);
        if (!strcmp(names[font], "info"))
            texture_upload_4bit_tim("PRES\\INFO.TIM", &rectangle);
        pixels = resource_heap_alloc(bytes);
        StoreImage(&rectangle, (uint32 *)pixels);
        DrawSync(0);
        font_measure_advances(base, pixels, width >> 1, bytes, 1);
        resource_heap_release(pixels);
    }
    return 0;
}

uint32 race_text_measure(uint32 font, const char *text)
{
    FUNCTION_MARKER(0x80020A14, "SLUS_009.69");
    uint32 total = 0, index = 0;
    const FONT_METRIC *base = font < 7 ? race_fonts.row + font : NULL;
    XASSERT(base);
    while ((sint32)index < (sint32)strlen(text))
    {
        uint32 character = (uint8)text[index] - 32u & 255u;
        ++index;
        total += ((const uint8 *)&race_fonts)[(uint32)(base - race_fonts.row) * sizeof(FONT_METRIC) + character + 16u];
    }
    return total + index;
}

void menu_font_metrics_init(void)
{
    FUNCTION_MARKER(0x80092BD4, "PRES.BIN");
    uint32 font;
    const char *names[] = {menu_fonts.tiny_name, menu_fonts.title_name, menu_fonts.subtitle_name};
    XASSERT(sizeof(MENU_FONT_CONTEXT) == 72u && sizeof(SVECTOR) == 8u && offsetof(MENU_FONT_CONTEXT, angle) == 24u && offsetof(MENU_FONT_CONTEXT, normal) == 32u && offsetof(MENU_FONT_CONTEXT, normal_pad) == 64u && offsetof(MENU_FONT_CONTEXT, active_pad) == 68u && sizeof(FONT_METRIC) == 144u && offsetof(FONT_METRIC, texture_code) == 12u && offsetof(FONT_METRIC, advance) == 16u && offsetof(MENU_FONT_SET, textures) == 560u && offsetof(MENU_FONT_SET, context) == 460u && offsetof(MENU_FONT_SET, curve_prefix) == 532u);
    for (font = 0; font < 3; ++font)
    {
        FONT_METRIC *descriptor = menu_fonts.row + font;
        const TEXTURE_RECORD *texture = texture_lookup(names[font]);
        uint32 width = texture->w + 3 & 0xFFFC;
        uint32 bytes = (width >> 1) * texture->h;
        PSX_RECT rectangle = font_img_rect(texture, width, texture->h);
        uint8 *pixels;
        menu_fonts.textures[font] = texture;
        descriptor->texture_code = texture_catalog.data_ref + (uint32)(texture - texture_catalog.records) * (uint32)sizeof(TEXTURE_RECORD);
        pixels = resource_heap_alloc(bytes);
        StoreImage(&rectangle, (uint32 *)pixels);
        DrawSync(0);
        font_measure_advances(descriptor, pixels, width >> 1, bytes, 0);
        resource_heap_release(pixels);
    }
}

uint32 menu_text_half_width(uint32 identifier, const char *text)
{
    FUNCTION_MARKER(0x80092E20, "PRES.BIN");
    const FONT_METRIC *font = (identifier & 15) < 3 ? menu_fonts.row + (identifier & 15) : NULL;
    uint32 length = (uint32)strlen(text);
    uint32 line = 0, maximum = 0;
    const char *end = text + length;
    XASSERT(font);
    if ((sint32)length > 0)
    {
        do
        {
            uint32 character = (uint8)*text;
            uint32 glyph = character - 32;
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
                if ((sint32)maximum < (sint32)line)
                    maximum = line;
                line = 0;
            }
            else if (character == 32)
                line += ((const uint8 *)&menu_fonts)[(uint32)(font - menu_fonts.row) * sizeof(FONT_METRIC) + (glyph & 255) + 16u];
            else
                line += 1 + ((const uint8 *)&menu_fonts)[(uint32)(font - menu_fonts.row) * sizeof(FONT_METRIC) + (glyph & 255) + 16u];
            ++text;
        } while (text < end);
    }
    if ((sint32)maximum < (sint32)line)
        maximum = line;
    return (uint32)((sint32)(maximum + (maximum >> 31)) >> 1);
}

uint32 menu_text_measure(uint32 font, const char *text)
{
    FUNCTION_MARKER(0x80092F64, "PRES.BIN");
    const FONT_METRIC *descriptor = font < 3 ? menu_fonts.row + font : NULL;
    uint32 width = 0, index = 0;
    XASSERT(descriptor);
    while ((sint32)index < (sint32)strlen(text))
    {
        uint32 character = (uint8)text[index] - 32u & 255u;
        width += ((const uint8 *)&menu_fonts)[(uint32)(descriptor - menu_fonts.row) * sizeof(FONT_METRIC) + 16u + character];
        ++index;
    }
    return width;
}
