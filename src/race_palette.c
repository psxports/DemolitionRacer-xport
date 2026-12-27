#include "game.h"
#include "psx_gpu.h"
#include <stdlib.h>
#include <string.h>

VEHICLE_PALETTE_ORIGIN vehicle_palette_origin;

enum
{
    VEHICLE_LOGO_COUNT = 48,
    LOGO_DIRECTORY_BYTES = 2048,
    LOGO_TIM_BYTES = 2848
};

typedef struct VEHICLE_LOGO
{
    uint16 palette[256];
    uint16 pixels[48][24];
} VEHICLE_LOGO;

typedef struct LOGO_TIM
{
    TIM_HEADER header;
    uint16 palette[256];
    TIM_BLOCK_HEADER image;
    uint16 pixels[48][24];
} LOGO_TIM;

typedef char LOGO_TIM_SIZE_CHECK[sizeof(LOGO_TIM) == LOGO_TIM_BYTES ? 1 : -1];

static VEHICLE_LOGO *vehicle_logos;

void vehicle_load_logos(void)
{
    FUNCTION_MARKER(0x80018278, "SLUS_009.69");
    static const char path[] = "CARS\\LOGOS.DAT";
    uint32 size = data_file_size(path, 1);
    uint8 *file;
    uint32 i;
    XASSERT(!(vehicle_logos) && size == LOGO_DIRECTORY_BYTES + VEHICLE_LOGO_COUNT * LOGO_TIM_BYTES);
    file = malloc(size);
    vehicle_logos = malloc(VEHICLE_LOGO_COUNT * sizeof(*vehicle_logos));
    XASSERT(file && vehicle_logos);
    {
        sint32 loaded = data_file_read(path, file, size) == size;
        XASSERT(loaded);
    }
    for (i = 0; i < VEHICLE_LOGO_COUNT; ++i)
    {
        const RESOURCE_ENTRY *entry = (const RESOURCE_ENTRY *)file + i;
        VEHICLE_LOGO *logo = &vehicle_logos[i];
        LOGO_TIM tim;
        XASSERT(entry->length == sizeof(tim) && entry->offset <= size - LOGO_DIRECTORY_BYTES - sizeof(tim));
        memcpy(&tim, file + LOGO_DIRECTORY_BYTES + entry->offset, sizeof(tim));
        XASSERT(tim.header.magic == 16 && tim.header.mode == 9 && tim.header.block.bytes == 524 && tim.header.block.width == 256 && tim.header.block.height == 1 && tim.image.bytes == 2316 && tim.image.width == 24 && tim.image.height == 48);
        memcpy(logo->palette, tim.palette, sizeof(logo->palette));
        memcpy(logo->pixels, tim.pixels, sizeof(logo->pixels));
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
    XASSERT(vehicle_logos && selection < VEHICLE_LOGO_COUNT);
    return vehicle_logos + selection;
}

void vehicle_preview_logo(uint32 selection)
{
    FUNCTION_MARKER(0x80090E9C, "PRES.BIN");
    const VEHICLE_LOGO *logo = vehicle_logo_at(selection);
    const TEXTURE_RECORD *texture = texture_lookup("TMPLOGO");
    uint32 clut;
    sint16 destination_x, destination_y;
    PSX_RECT rectangle;
    texture_lookup("Hicar");
    clut = texture->clut;
    rectangle.y = (sint16)(clut >> 6);
    rectangle.w = 256;
    rectangle.h = 1;
    rectangle.x = (sint16)((clut - ((clut >> 6) << 6)) << 4);
    {
        sint32 loaded = gpu_load_image_span(&rectangle, logo->palette, sizeof(logo->palette)) >= 0;
        XASSERT(loaded);
    }
    destination_x = rectangle.x;
    destination_y = rectangle.y;
    rectangle.w = 64;
    rectangle.h = 1;
    rectangle.y = (sint16)vehicle_palette_origin.y;
    rectangle.x = (sint16)vehicle_palette_origin.x;
    MoveImage(&rectangle, destination_x, destination_y);
    DrawSync(0);
    rectangle.x = (sint16)((texture->u >> 1) + ((uint32)texture->tpage << 6 & 0x3FF));
    rectangle.y = (sint16)(texture->v + ((uint32)texture->tpage << 4 & 0x100) + ((uint32)texture->tpage >> 2 & 0x200));
    rectangle.w = (sint16)(texture->w >> 1);
    rectangle.h = texture->h;
    {
        sint32 loaded = gpu_load_image_span(&rectangle, logo->pixels, sizeof(logo->pixels)) >= 0;
        XASSERT(loaded);
    }
    DrawSync(0);
}

static void vehicle_logo_position(uint32 index, uint16 *x, uint16 *y)
{
    uint32 row;
    if ((sint32)index < 4)
    {
        *x = 576;
        row = index;
    }
    else if ((sint32)index < 8)
    {
        *x = 600;
        row = index - 4;
    }
    else if ((sint32)index < 12)
    {
        *x = 640;
        row = index - 8;
    }
    else
    {
        *x = 664;
        row = index - 12;
    }
    *y = (uint16)(row * 48);
}

static void vehicle_upload_skin(uint32 index, const VEHICLE_LOGO *logo)
{
    FUNCTION_MARKER(0x800182D8, "SLUS_009.69");
    uint32 page;
    uint16 x, y;
    PSX_RECT palette_rect = {528, (sint16)(vehicle_palette_origin.y + index), 48, 1};
    PSX_RECT image_rect = {0, 0, 24, 48};
    {
        sint32 loaded = gpu_load_image_span(&palette_rect, logo->palette + 208, 48 * sizeof(uint16)) >= 0;
        XASSERT(loaded);
    }
    vehicle_logo_position(index, &x, &y);
    image_rect.x = (sint16)x;
    image_rect.y = (sint16)y;
    {
        sint32 loaded = gpu_load_image_span(&image_rect, logo->pixels, sizeof(logo->pixels)) >= 0;
        XASSERT(loaded);
    }
    page = y >> 4 & 16 | (x & 0x3FFu) >> 6 | 128 | (y & 0x200u) << 2;
    vehicle_appearance[index].tpage = (uint16)page;
    vehicle_appearance[index].u = (uint16)((x & 63u) << 1);
    vehicle_appearance[index].v = (uint16)(y & 255);
}

static void vehicle_copy_palette(uint32 offset, uint16 clut)
{
    FUNCTION_MARKER(0x8001993C, "SLUS_009.69");
    PSX_RECT source = {(sint16)((clut & 63u) << 4), (sint16)((sint16)clut >> 6), 256, 1};
    PSX_RECT destination = {(sint16)vehicle_palette_origin.x, (sint16)(vehicle_palette_origin.y + offset), 256, 1};
    uint32 pixels[128];
    StoreImage(&source, pixels);
    LoadImagePSX(&destination, pixels);
}

void vehicle_init_materials(uint32 flags)
{
    FUNCTION_MARKER(0x800197B8, "SLUS_009.69");
    const TEXTURE_RECORD *texture = texture_lookup("carclut");
    uint32 index;
    uint16 clut;
    vehicle_palette_origin.x = (sint32)(sint16)texture->x;
    vehicle_palette_origin.y = (sint32)(sint16)texture->y;
    texture = texture_lookup("Hicar");
    clut = texture->clut;
    texture_lookup("Locar");
    if ((flags & 32) != 0)
        vehicle_load_logos();
    for (index = 0; (sint32)index < (sint32)race_config.vehicle_count; ++index)
    {
        vehicle_copy_palette(index, clut);
        if ((flags & 32) != 0)
            vehicle_upload_skin(index, vehicle_logo_at(race_roster[index].logo));
        vehicle_update_materials(index, flags);
    }
    if ((flags & 32) != 0)
        vehicle_release_logos();
}

uint32 vehicle_upload_paint(uint32 clut_offset, const uint8 *first_color, const uint8 *second_color)
{
    FUNCTION_MARKER(0x80019A3C, "SLUS_009.69");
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
                r = (red * (32 - i)) >> 3;
                g = (green * (32 - i)) >> 3;
                b = (blue * (32 - i)) >> 3;
            }
            else
            {
                r = red_sum / 24;
                g = green_sum / 24;
                b = blue_sum / 24;
            }
            pixels[palette * 32 + i] = (uint16)((b << 10) + (g << 5) + 0x8000 + r);
            red_sum += red;
            green_sum += green;
            blue_sum += blue;
        }
    }
    return gpu_load_image_span(&rect, pixels, sizeof(pixels));
}

uint32 vehicle_upload_lights(uint32 clut_offset, uint32 color_bits)
{
    FUNCTION_MARKER(0x80019C6C, "SLUS_009.69");
    static const uint8 starts[8][3] = {
        {15, 15, 15},
        {31, 31, 31},
        {15, 3,  4 },
        {27, 3,  0 },
        {15, 3,  4 },
        {31, 9,  10},
        {20, 20, 19},
        {31, 31, 31},
    };
    static const uint8 ends[8][3] = {
        {3,  3,  3 },
        {25, 25, 25},
        {4,  2,  0 },
        {14, 2,  0 },
        {4,  2,  0 },
        {26, 0,  0 },
        {5,  5,  4 },
        {15, 15, 14},
    };
    PSX_RECT rect = {(sint16)(vehicle_palette_origin.x + 128), (sint16)(vehicle_palette_origin.y + clut_offset), 64, 1};
    uint16 pixels[64];
    uint32 color, entry = 0;
    for (color = 0; color < 8; ++color)
    {
        uint32 index = (color_bits >> color & 1u) + 2 * (color / 2);
        const uint8 *start = starts[index], *end = ends[index];
        sint32 red = 8 * start[0], green = 8 * start[1], blue = 8 * start[2];
        sint32 dr = end[0] - start[0], dg = end[1] - start[1], db = end[2] - start[2];
        uint32 step;
        for (step = 0; step < 8; ++step)
        {
            pixels[entry++] = (uint16)(((uint32)(uint16)(blue >> 3) << 10) + ((uint32)(green >> 3) << 5) + (red >> 3));
            red += dr;
            green += dg;
            blue += db;
        }
    }
    return gpu_load_image_span(&rect, pixels, sizeof(pixels));
}
