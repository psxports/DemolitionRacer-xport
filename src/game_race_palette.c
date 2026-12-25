#include "draft_signatures.h"
#include "psx_gpu.h"
#include <stdlib.h>

VEHICLE_PALETTE_ORIGIN vehicle_palette_origin;

enum { VEHICLE_LOGO_COUNT = 48, LOGO_DIRECTORY_BYTES = 2048, LOGO_TIM_BYTES = 2848 };

typedef struct VEHICLE_LOGO
{
    uint16 palette[256];
    uint16 pixels[48][24];
} VEHICLE_LOGO;

static VEHICLE_LOGO *vehicle_logos;

void vehicle_load_logos(void)
{
    FUNCTION_MARKER(0x80018278u, "SLUS_009.69");
    static const char path[] = "CARS\\LOGOS.DAT";
    uint32 size = data_file_size(path, 1u);
    uint8 *file;
    uint32 i;
    if (vehicle_logos || size != LOGO_DIRECTORY_BYTES + VEHICLE_LOGO_COUNT * LOGO_TIM_BYTES)
        abort();
    file = malloc(size);
    vehicle_logos = malloc(VEHICLE_LOGO_COUNT * sizeof(*vehicle_logos));
    if (!file || !vehicle_logos)
        abort();
    draft_agent1_missing_diagnostic("LOADING %s\n", path);
    if (data_file_read(path, file, size) != size)
        abort();
    for (i = 0; i < VEHICLE_LOGO_COUNT; ++i)
    {
        const uint8 *entry = file + i * 8u;
        uint32 offset = xport_load_le32(entry + 4);
        const uint8 *tim;
        VEHICLE_LOGO *logo = vehicle_logos + i;
        uint32 row, column;
        if (xport_load_le32(entry) != LOGO_TIM_BYTES || offset > size - LOGO_DIRECTORY_BYTES - LOGO_TIM_BYTES)
            abort();
        tim = file + LOGO_DIRECTORY_BYTES + offset;
        if (xport_load_le32(tim) != 16u || xport_load_le32(tim + 4) != 9u ||
            xport_load_le32(tim + 8) != 524u || xport_load_le16(tim + 16) != 256u ||
            xport_load_le16(tim + 18) != 1u || xport_load_le32(tim + 532) != 2316u ||
            xport_load_le16(tim + 540) != 24u || xport_load_le16(tim + 542) != 48u)
            abort();
        for (column = 0; column < 256; ++column)
        {
            logo->palette[column] = xport_load_le16(tim + 20 + column * 2u);
        }
        for (row = 0; row < 48; ++row)
        {
            for (column = 0; column < 24; ++column)
            {
                logo->pixels[row][column] = xport_load_le16(tim + 544 + row * 48u + column * 2u);
            }
        }
    }
    free(file);
}

void vehicle_release_logos(void)
{
    free(vehicle_logos);
    vehicle_logos = NULL;
}

static const VEHICLE_LOGO *vehicle_logo_at(uint32 selection)
{
    if (!vehicle_logos || selection >= VEHICLE_LOGO_COUNT)
        abort();
    return vehicle_logos + selection;
}

void vehicle_preview_logo(uint32 selection)
{
    FUNCTION_MARKER(0x80090E9Cu, "PRES.BIN");
    const VEHICLE_LOGO *logo = vehicle_logo_at(selection);
    const TEXTURE_RECORD *texture = texture_lookup("TMPLOGO");
    uint32 clut, page;
    sint16 destination_x, destination_y;
    PSX_RECT rectangle;
    texture_lookup("Hicar");
    clut = texture->clut;
    rectangle.y = (sint16)(clut >> 6u);
    rectangle.w = 256;
    rectangle.h = 1;
    rectangle.x = (sint16)((clut - ((clut >> 6u) << 6u)) << 4u);
    if (gpu_load_image_span(&rectangle, logo->palette, sizeof(logo->palette)) < 0)
        abort();
    destination_x = rectangle.x;
    destination_y = rectangle.y;
    rectangle.w = 64;
    rectangle.h = 1;
    rectangle.y = (sint16)vehicle_palette_origin.y;
    rectangle.x = (sint16)vehicle_palette_origin.x;
    MoveImage(&rectangle, destination_x, destination_y);
    DrawSync(0);
    page = texture->tpage;
    rectangle.x = (sint16)((texture->u >> 1u) + ((page << 6u) & 0x3FFu));
    page = texture->tpage;
    rectangle.y = (sint16)(texture->v + ((page << 4u) & 0x100u) + ((page >> 2u) & 0x200u));
    rectangle.w = (sint16)(texture->w >> 1u);
    rectangle.h = (sint16)texture->h;
    if (gpu_load_image_span(&rectangle, logo->pixels, sizeof(logo->pixels)) < 0)
        abort();
    DrawSync(0);
}

static void vehicle_logo_position(uint32 index, uint16 *x, uint16 *y)
{
    uint32 row;
    if ((sint32)index < 4)
    {
        *x = 576u;
        row = index;
    }
    else if ((sint32)index < 8)
    {
        *x = 600u;
        row = index - 4u;
    }
    else if ((sint32)index < 12)
    {
        *x = 640u;
        row = index - 8u;
    }
    else
    {
        *x = 664u;
        row = index - 12u;
    }
    *y = (uint16)(row * 48u);
}

static void vehicle_upload_skin(uint32 index, const VEHICLE_LOGO *logo)
{
    FUNCTION_MARKER(0x800182D8u, "SLUS_009.69");
    uint32 result, page;
    uint16 x, y;
    PSX_RECT palette_rect = {528, (sint16)(vehicle_palette_origin.y + index), 48, 1};
    PSX_RECT image_rect = {0, 0, 24, 48};
    if (gpu_load_image_span(&palette_rect, logo->palette + 208, 48u * sizeof(uint16)) < 0)
        abort();
    vehicle_logo_position(index, &x, &y);
    image_rect.x = (sint16)x;
    image_rect.y = (sint16)y;
    if (gpu_load_image_span(&image_rect, logo->pixels, sizeof(logo->pixels)) < 0)
        abort();
    result = (y & 0x200u) << 2;
    page = ((y >> 4) & 16u) | ((x & 0x3FFu) >> 6) | 128u | result;
    vehicle_appearance[index].tpage = (uint16)page;
    vehicle_appearance[index].u = (uint16)((x & 63u) << 1);
    vehicle_appearance[index].v = (uint16)(y & 255u);
}

static void vehicle_copy_palette(uint32 offset, uint16 clut)
{
    FUNCTION_MARKER(0x8001993Cu, "SLUS_009.69");
    PSX_RECT source = {(sint16)((clut & 63u) << 4), (sint16)((sint16)clut >> 6), 256, 1};
    PSX_RECT destination = {(sint16)vehicle_palette_origin.x, (sint16)(vehicle_palette_origin.y + offset), 256, 1};
    uint32 pixels[128];
    StoreImage(&source, pixels);
    LoadImagePSX(&destination, pixels);
}

void vehicle_init_materials(uint32 flags)
{
    FUNCTION_MARKER(0x800197B8u, "SLUS_009.69");
    const TEXTURE_RECORD *texture = texture_lookup("carclut");
    uint32 index;
    uint16 clut;
    vehicle_palette_origin.x = (uint32)(sint32)(sint16)texture->x;
    vehicle_palette_origin.y = (uint32)(sint32)(sint16)texture->y;
    texture = texture_lookup("Hicar");
    clut = texture->clut;
    texture_lookup("Locar");
    if ((flags & 32u) != 0u)
        vehicle_load_logos();
    for (index = 0u; (sint32)index < (sint32)race_config.vehicle_count; ++index)
    {
        vehicle_copy_palette(index, clut);
        if ((flags & 32u) != 0u)
            vehicle_upload_skin(index, vehicle_logo_at(race_roster[index].logo));
        vehicle_update_materials(index, flags);
    }
    if ((flags & 32u) != 0u)
        vehicle_release_logos();
}

uint32 vehicle_upload_paint(uint32 clut_offset, const uint8 *first_color, const uint8 *second_color)
{
    FUNCTION_MARKER(0x80019A3Cu, "SLUS_009.69");
    PSX_RECT rect = {(sint16)vehicle_palette_origin.x, (sint16)(vehicle_palette_origin.y + clut_offset), 64, 1};
    uint16 pixels[64];
    uint32 palette, i;
    const uint8 *colors[2] = {first_color, second_color};
    for (palette = 0; palette < 2; ++palette)
    {
        uint32 red = colors[palette][0], green = colors[palette][1], blue = colors[palette][2];
        uint32 red_sum = 0, green_sum = 0, blue_sum = 0;
        for (i = 0; i < 32; ++i)
        {
            uint32 r, g, b;
            if (i >= 25)
            {
                r = red * (32u - i) >> 3;
                g = green * (32u - i) >> 3;
                b = blue * (32u - i) >> 3;
            }
            else
            {
                r = red_sum / 24u;
                g = green_sum / 24u;
                b = blue_sum / 24u;
            }
            pixels[palette * 32u + i] = (uint16)((b << 10) + (g << 5) + 0x8000u + r);
            red_sum += red;
            green_sum += green;
            blue_sum += blue;
        }
    }
    return (uint32)gpu_load_image_span(&rect, pixels, sizeof(pixels));
}

uint32 vehicle_upload_lights(uint32 clut_offset, uint32 color_bits)
{
    FUNCTION_MARKER(0x80019C6Cu, "SLUS_009.69");
    static const uint8 starts[8][3] = {
        {15, 15, 15}, {31, 31, 31}, {15, 3, 4}, {27, 3, 0},
        {15, 3, 4}, {31, 9, 10}, {20, 20, 19}, {31, 31, 31}
    };
    static const uint8 ends[8][3] = {
        {3, 3, 3}, {25, 25, 25}, {4, 2, 0}, {14, 2, 0},
        {4, 2, 0}, {26, 0, 0}, {5, 5, 4}, {15, 15, 14}
    };
    PSX_RECT rect = {(sint16)(vehicle_palette_origin.x + 128u), (sint16)(vehicle_palette_origin.y + clut_offset), 64, 1};
    uint16 pixels[64];
    uint32 color, entry = 0u;
    for (color = 0; color < 8; ++color)
    {
        uint32 index = ((color_bits >> color) & 1u) + 2u * (color / 2u);
        const uint8 *start = starts[index], *end = ends[index];
        sint32 red = 8 * start[0], green = 8 * start[1], blue = 8 * start[2];
        sint32 dr = end[0] - start[0], dg = end[1] - start[1], db = end[2] - start[2];
        uint32 step;
        for (step = 0; step < 8; ++step)
        {
            pixels[entry++] = (uint16)(((uint32)(uint16)(blue >> 3) << 10) + ((uint32)(green >> 3) << 5) + (uint32)(red >> 3));
            red += dr;
            green += dg;
            blue += db;
        }
    }
    return (uint32)gpu_load_image_span(&rect, pixels, sizeof(pixels));
}


static void race_clut_location(const TEXTURE_RECORD *texture, uint32 destination)
{
    uint32 clut = texture->tpage;
    w_u16(destination, (texture->u >> 1) + ((clut << 6) & 1023u));
    w_u16(destination + 2u, texture->v + ((clut << 4) & 256u) + ((clut >> 2) & 512u));
}

void game_800BCB60(void)
{
    static const char names[4][8] = {"hicar", "hicar2", "hicar3", "hicar4"};
    uint32 i, channel;
    w_u32(0x800BFBE0u, 0u);
    w_u32(0x800BFBE4u, 0u);
    for (i = 0; i < 16u; ++i)
    {
        uint32 components[3];
        for (channel = 0; channel < 3u; ++channel)
        {
            uint32 first = r_u32(0x800BFBC8u + channel * 4u);
            uint32 product = (r_u32(0x800BFBD4u + channel * 4u) - first) * i;
            components[channel] = first + (uint32)((sint32)product / 16);
        }
        w_u16(0x800C8B80u + i * 2u, ((components[0] >> 3) & 31u) | ((components[1] >> 3) & 31u) << 5 | ((components[2] << 7) & 0x7c00u));
    }
    for (i = 0; (sint32)i < (sint32)race_config.vehicle_count; ++i)
    {
        PSX_RECT rectangle;
        rectangle.x = (sint16)(vehicle_palette_origin.x + 192u);
        rectangle.y = (sint16)(vehicle_palette_origin.y + i);
        rectangle.w = 16;
        rectangle.h = 1;
        LoadImagePSX(&rectangle, (uint32 *)psx_addr(0x800C8B80u, 32u));
        DrawSync(0);
    }
    for (i = 0; i < 4u; ++i)
    {
        race_clut_location(texture_lookup(names[i]), 0x800C8BA4u + i * 8u);
    }
    race_clut_location(texture_lookup("locar"), 0x800C8BC4u);
}
