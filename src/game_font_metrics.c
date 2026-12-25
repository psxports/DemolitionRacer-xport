#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "draft_signatures.h"

uint32 draft_agent3_missing_8003D9AC(uint32 mode);

RACE_FONT_SET race_fonts;

const RACE_FONT_SET race_font_defaults = {
    {{0x80064D68u, 8u, 8u, 31u, 0u, 0, {0}, 0u, {0}},
     {0x80064D60u, 24u, 24u, 10u, 4u, 0, {0}, 0u, {0}},
     {0x80064D58u, 24u, 24u, 10u, 0u, 0, {0}, 0u, {0}},
     {0x80064D68u, 8u, 8u, 32u, 0u, 0, {0}, 0u, {0}},
     {0x80064D68u, 8u, 8u, 32u, 0u, 0, {0}, 0u, {0}},
     {0x80064D50u, 12u, 12u, 21u, 0u, 0, {0}, 0u, {0}},
     {0x80064D68u, 12u, 12u, 21u, 0u, 0, {0}, 0u, {0}}},
    {{-2508, 2048, -2508, 0}, {-2508, 2048, 2508, 0}, {2508, 2048, -2508, 0}},
    {{-2048, -2048, 4096, 0}, {2048, -2048, 4096, 0}, {-2048, 2048, 4096, 0}, {2048, 2048, 4096, 0}},
    {0x80064DB0u, 0x80064DACu, 0x80064DA8u, 0x80064DA4u, 0x80064DA0u, 0x80064DC0u, 0x80064DBCu, 0x80064DC0u, 0x80064DB4u, 0x80064DC0u, 0x800105C4u, 0x800105B4u, 0x80064DC4u, 0x800105B4u, 0x800105B4u, 0x800105B4u, 0x80010658u, 0x8001063Cu}};

FONT_PALETTE menu_font_palette;

const FONT_PALETTE menu_font_palette_defaults = {
    {{0x00808080u, 0x00808080u, 0x00808080u, 0x00808080u},
     {0x00808080u, 0x00808080u, 0x00808080u, 0x00808080u},
     {0x00008080u, 0x00008080u, 0x00808080u, 0x00808080u},
     {0x00000080u, 0x00000080u, 0x00404080u, 0x00404080u},
     {0x00808080u, 0x00808080u, 0x00808080u, 0x00808080u},
     {0x00D00000u, 0x00D00000u, 0x00A06060u, 0x00A06060u},
     {0x0000A0A0u, 0x0000A0A0u, 0x00A0A0A0u, 0x00A0A0A0u},
     {0x00003838u, 0x00003838u, 0x00383838u, 0x00383838u},
     {0x00802020u, 0x00202020u, 0x00202020u, 0x00202020u}}};

MENU_FONT_SET menu_fonts;

const MENU_FONT_SET menu_font_defaults = {
    {{0x800A2394u, 12u, 12u, 21u, 0u, -5, {0}, 0u, {0}},
     {0x800A238Cu, 24u, 24u, 10u, 0u, -9, {0}, 0u, {0}},
     {0x800A2380u, 20u, 20u, 12u, 0u, -4, {0}, 0u, {0}}},
    "subtitle",
    "title",
    "tiny",
    {{{-2508, 2048, -2508, 0}, {-2508, 2048, 2508, 0}, {2508, 2048, -2508, 0}},
     {2048, 0, 0, 0},
     {{-2048, -2048, 4096, 0}, {2048, -2048, 4096, 0}, {-2048, 2048, 4096, 0}, {2048, 2048, 4096, 0}},
     0u,
     0u},
    {4096u, 4096u, 4096u, 0u, 4096u, 512u, 4096u}};

/* Use the shared GTE normal and color operation */
static void menu_font_shade_normal(const SVECTOR *normal, uint32 color, uint32 *destination)
{
    *destination = gte_normal_color_col(normal, color);
}

/* Full PRES CFG 800939C0 through 80093CBC */
void menu_font_update_lighting(void)
{
    FUNCTION_MARKER(0x800939C0u, "PRES.BIN");
    MATRIX matrix = {0};
    uint16 angle;
    uint32 index;
    matrix.m[0][0] = matrix.m[1][1] = matrix.m[2][2] = 4096;
    light_set_vector(0u, menu_fonts.context.light[0], 110u, 0u, 0u);
    light_set_vector(1u, menu_fonts.context.light[1], 110u, 0u, 110u);
    light_set_vector(2u, menu_fonts.context.light[2], 0u, 0u, 110u);
    sub_8003C0B4(90u, 50u, 50u);
    angle = (uint16)(menu_fonts.context.angle[0] + 16u);
    menu_fonts.context.angle[0] = angle;
    RotMatrixX((sint16)angle, &matrix);
    RotMatrixY((sint16)menu_fonts.context.angle[1], &matrix);
    angle = (uint16)(menu_fonts.context.angle[2] + 32u);
    menu_fonts.context.angle[2] = angle;
    RotMatrixZ((sint16)angle, &matrix);
    SetRotMatrix(&matrix);
    /* The original explicitly sends the first three matrix words to TRX, TRY and TRZ */
    {
        uint32 translation[3];
        memcpy(translation, &matrix, 12u);
        xport_gte_write_control(5u, translation[0]);
        xport_gte_write_control(6u, translation[1]);
        xport_gte_write_control(7u, translation[2]);
    }
    light_apply_object(&matrix);
    for (index = 0u; index < 4u; ++index)
    {
        menu_font_shade_normal(menu_fonts.context.normal + index, menu_font_palette.style[0u][index], menu_font_palette.style[1u] + index);
    }
    sub_8003C0B4(90u, 90u, 50u);
    light_apply_object(&matrix);
    for (index = 0u; index < 4u; ++index)
    {
        menu_font_shade_normal(menu_fonts.context.normal + index, menu_font_palette.style[2u][index], menu_font_palette.style[6u] + index);
    }
    sub_8003C0B4(50u, 50u, 100u);
    light_apply_object(&matrix);
    light_set_vector(0u, menu_fonts.context.light[0], 0u, 50u, 50u);
    light_set_vector(1u, menu_fonts.context.light[1], 0u, 0u, 110u);
    for (index = 0u; index < 4u; ++index)
    {
        menu_font_shade_normal(menu_fonts.context.normal + index, menu_font_palette.style[0u][index], menu_font_palette.style[4u] + index);
    }
    sub_8003C0B4(50u, 50u, 50u);
}

/* SLUS 80020488 and PRES 80092A50 differ by one pixel of advance */
static void font_measure_advances(FONT_METRIC *font, const uint8 *pixels, uint32 stride, uint32 bytes, uint32 spacing)
{
    uint32 glyph;
    if (!font->columns || !font->cell_w)
        abort();
    for (glyph = 0u; glyph < 128u; ++glyph)
    {
        uint32 start = (glyph % font->columns) * (font->cell_w >> 1) +
                       (glyph / font->columns) * font->cell_h * stride;
        uint32 column;
        if (start >= bytes)
            continue;
        for (column = font->cell_w - 1u; column > 0u; --column)
        {
            uint32 row;
            sint32 occupied = 0;
            uint32 offset = start + column / 2u;
            for (row = 0u; row < font->cell_h && offset < bytes; ++row, offset += stride)
            {
                uint8 pixel = pixels[offset];
                occupied = (column & 1u) ? (pixel & 15u) : (pixel >> 4);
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
    uint32 page = texture->tpage;
    rectangle.x = (sint16)((texture->u >> 2) + ((page << 6) & 1023u));
    rectangle.y = (sint16)(texture->v + ((page << 4) & 256u) + ((page >> 2) & 512u));
    rectangle.w = (sint16)(width / 4u);
    rectangle.h = (sint16)height;
    return rectangle;
}

uint32 race_font_metrics_init(void)
{
    FUNCTION_MARKER(0x8002060Cu, "SLUS_009.69");
    uint32 font;
    if (sizeof(FONT_METRIC) != 144u || offsetof(FONT_METRIC, texture_code) != 12u || offsetof(FONT_METRIC, advance) != 16u ||
        sizeof(SVECTOR) != 8u || offsetof(RACE_FONT_SET, textures) != 1136u ||
        offsetof(RACE_FONT_SET, light) != 1008u || offsetof(RACE_FONT_SET, normal) != 1032u ||
        offsetof(RACE_FONT_SET, prompt_ref_prefix) != 1064u)
        abort();
    for (font = 0u; font < 7u; ++font)
    {
        FONT_METRIC *base = race_fonts.row + font;
        static const char names[7][8] = {"small2", "subtit", "title", "small2", "small2", "info", "small2"};
        const TEXTURE_RECORD *texture = texture_lookup(names[font]);
        uint32 width = (texture->w + 3u) & 0xFFFCu;
        uint32 bytes = (width >> 1) * texture->h;
        PSX_RECT rectangle = font_img_rect(texture, width, texture->h);
        uint32 allocation;
        uint8 *pixels;
        race_fonts.textures[font] = texture;
        base->texture_code = texture_catalog.data_ref + (uint32)(texture - texture_catalog.records) * (uint32)sizeof(TEXTURE_RECORD);
        if (!strcmp(names[font], "info"))
            texture_upload_4bit_tim("PRES\\INFO.TIM", &rectangle);
        allocation = resource_heap_alloc_guest(bytes);
        pixels = psx_addr(allocation, bytes);
        StoreImage(&rectangle, (uint32 *)pixels);
        DrawSync(0);
        font_measure_advances(base, pixels, width >> 1, bytes, 1u);
        resource_heap_release_guest(allocation);
    }
    return 0u;
}

uint32 race_text_measure(uint32 font, const char *text)
{
    FUNCTION_MARKER(0x80020A14u, "SLUS_009.69");
    uint32 total = 0u, index = 0u;
    const FONT_METRIC *base = font < 7u ? race_fonts.row + font : NULL;
    if (!base)
        abort();
    while ((sint32)index < (sint32)strlen(text))
    {
        uint32 character = ((uint8)text[index] - 32u) & 255u;
        ++index;
        total += ((const uint8 *)&race_fonts)[(uint32)(base - race_fonts.row) * sizeof(FONT_METRIC) + character + 16u];
    }
    return total + index;
}

void menu_font_metrics_init(void)
{
    FUNCTION_MARKER(0x80092BD4u, "PRES.BIN");
    uint32 font;
    const char *names[] = {menu_fonts.tiny_name, menu_fonts.title_name, menu_fonts.subtitle_name};
    if (sizeof(MENU_FONT_CONTEXT) != 72u || sizeof(SVECTOR) != 8u ||
        offsetof(MENU_FONT_CONTEXT, angle) != 24u || offsetof(MENU_FONT_CONTEXT, normal) != 32u ||
        offsetof(MENU_FONT_CONTEXT, normal_pad) != 64u || offsetof(MENU_FONT_CONTEXT, active_pad) != 68u ||
        sizeof(FONT_METRIC) != 144u || offsetof(FONT_METRIC, texture_code) != 12u || offsetof(FONT_METRIC, advance) != 16u ||
        offsetof(MENU_FONT_SET, textures) != 560u || offsetof(MENU_FONT_SET, context) != 460u || offsetof(MENU_FONT_SET, curve_prefix) != 532u)
        abort();
    for (font = 0u; font < 3u; ++font)
    {
        FONT_METRIC *descriptor = menu_fonts.row + font;
        const TEXTURE_RECORD *texture = texture_lookup(names[font]);
        uint32 width = (texture->w + 3u) & 0xFFFCu;
        uint32 bytes = (width >> 1) * texture->h;
        PSX_RECT rectangle = font_img_rect(texture, width, texture->h);
        uint32 allocation;
        uint8 *pixels;
        menu_fonts.textures[font] = texture;
        descriptor->texture_code = texture_catalog.data_ref + (uint32)(texture - texture_catalog.records) * (uint32)sizeof(TEXTURE_RECORD);
        allocation = resource_heap_alloc_guest(bytes);
        pixels = psx_addr(allocation, bytes);
        StoreImage(&rectangle, (uint32 *)pixels);
        draft_agent3_missing_8003D9AC(0u);
        font_measure_advances(descriptor, pixels, width >> 1, bytes, 0u);
        resource_heap_release_guest(allocation);
    }
}

uint32 menu_text_half_width(uint32 identifier, const char *text)
{
    FUNCTION_MARKER(0x80092E20u, "PRES.BIN");
    const FONT_METRIC *font = (identifier & 15u) < 3u ? menu_fonts.row + (identifier & 15u) : NULL;
    uint32 length = (uint32)strlen(text);
    uint32 line = 0u, maximum = 0u;
    const char *end = text + length;
    if (!font)
        abort();
    if ((sint32)length > 0)
    {
        do
        {
            uint32 character = (uint8)*text;
            uint32 glyph = character - 32u;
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
                if ((sint32)maximum < (sint32)line)
                    maximum = line;
                line = 0u;
            }
            else if (character == 32u)
                line += ((const uint8 *)&menu_fonts)[(uint32)(font - menu_fonts.row) * sizeof(FONT_METRIC) + (glyph & 255u) + 16u];
            else
                line += 1u + ((const uint8 *)&menu_fonts)[(uint32)(font - menu_fonts.row) * sizeof(FONT_METRIC) + (glyph & 255u) + 16u];
            ++text;
        } while (text < end);
    }
    if ((sint32)maximum < (sint32)line)
        maximum = line;
    return (uint32)((sint32)(maximum + (maximum >> 31)) >> 1);
}

uint32 menu_text_measure(uint32 font, const char *text)
{
    FUNCTION_MARKER(0x80092F64u, "PRES.BIN");
    const FONT_METRIC *descriptor = font < 3u ? menu_fonts.row + font : NULL;
    uint32 width = 0u, index = 0u;
    if (!descriptor)
        abort();
    while ((sint32)index < (sint32)(uint32)strlen(text))
    {
        uint32 character = ((uint8)text[index] - 32u) & 255u;
        width += ((const uint8 *)&menu_fonts)[(uint32)(descriptor - menu_fonts.row) * sizeof(FONT_METRIC) + 16u + character];
        ++index;
    }
    return width;
}
