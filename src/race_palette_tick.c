#include "game.h"
#include "psx_gpu.h"
#include <stdlib.h>

uint32 vehicle_reset_visibility(void)
{
    FUNCTION_MARKER(0x80017D38, "SLUS_009.69");
    uint32 count = race_config.vehicle_count, index = 0;
    if ((sint32)count <= 0)
        return count;
    do
    {
        vehicle_appearance[index].visible = 0;
        ++index;
        count = race_config.vehicle_count;
    } while ((sint32)index < (sint32)count);
    return 0;
}

typedef struct SURFACE_PALETTE
{
    XY high[4], low;
    uint32 high_ticks, low_ticks;
    uint32 pixel;
} SURFACE_PALETTE;

static SURFACE_PALETTE surface_palette;

static XY vehicle_texture_origin(const TEXTURE_RECORD *texture)
{
    XY origin;
    origin.x = (sint16)((texture->u >> 1) + ((uint32)texture->tpage << 6 & 1023));
    origin.y = (sint16)(texture->v + ((uint32)texture->tpage << 4 & 256) + ((uint32)texture->tpage >> 2 & 512));
    return origin;
}

void vehicle_init_surface_palette(void)
{
    FUNCTION_MARKER(0x800BCB60, "GAME.BIN");
    static const char names[4][8] = {"hicar", "hicar2", "hicar3", "hicar4"};
    static const uint32 start[3] = {62, 41, 5};
    static const uint32 end[3] = {150, 107, 32};
    uint16 colors[16];
    uint32 i, channel;
    surface_palette.high_ticks = 0;
    surface_palette.low_ticks = 0;
    for (i = 0; i < 16; ++i)
    {
        uint32 components[3];
        for (channel = 0; channel < 3; ++channel)
        {
            uint32 first = start[channel];
            uint32 product = (end[channel] - first) * i;
            components[channel] = first + (sint32)product / 16;
        }
        colors[i] = (uint16)(components[0] >> 3 & 31 | (components[1] >> 3 & 31) << 5 | components[2] << 7 & 0x7c00);
    }
    for (i = 0; (sint32)i < (sint32)race_config.vehicle_count; ++i)
    {
        PSX_RECT rectangle;
        rectangle.x = (sint16)(vehicle_palette_origin.x + 192);
        rectangle.y = (sint16)(vehicle_palette_origin.y + i);
        rectangle.w = 16;
        rectangle.h = 1;
        {
            sint32 loaded = gpu_load_image_span(&rectangle, colors, sizeof(colors)) >= 0;
            XASSERT(loaded);
        }
        DrawSync(0);
    }
    for (i = 0; i < 4; ++i)
    {
        surface_palette.high[i] = vehicle_texture_origin(texture_lookup(names[i]));
    }
    surface_palette.low = vehicle_texture_origin(texture_lookup("locar"));
}

static sint32 palette_random_remainder(sint32 divisor)
{
    return randPSX() % divisor;
}

static sint32 palette_power_four(sint32 value, sint32 divisor)
{
    uint32 result = value * (uint32)value;
    result *= value;
    result *= value;
    return (sint32)result / divisor;
}

static void palette_pixel(sint32 x, sint32 y)
{
    PSX_RECT rectangle;
    rectangle.x = (sint16)x;
    rectangle.y = (sint16)y;
    rectangle.w = 1;
    rectangle.h = 1;
    LoadImagePSX(&rectangle, &surface_palette.pixel);
}

static void palette_high_pixels(sint32 x, sint32 y)
{
    uint32 i;
    for (i = 0; i < 4; ++i)
    {
        palette_pixel((uint16)surface_palette.high[i].x + x, (uint16)surface_palette.high[i].y + y);
    }
}

static void palette_low_pixels(sint32 x, sint32 y)
{
    palette_pixel(x, y);
    palette_pixel(x + 32, y);
    palette_pixel(x, y + 128);
    palette_pixel(x + 32, y + 128);
}

static void palette_random_color(void)
{
    uint32 value = palette_random_remainder(16) + 192;
    surface_palette.pixel = (uint16)(value + ((uint32)(sint16)value << 8));
}

static void palette_update_high(void)
{
    FUNCTION_MARKER(0x800BCDD8, "GAME.BIN");
    sint32 x, y;
    if ((sint32)surface_palette.high_ticks > 1024)
        return;
    surface_palette.high_ticks += 1;
    palette_random_color();
    x = 47 - palette_power_four(palette_random_remainder(64), 1048576);
    palette_high_pixels(x, palette_random_remainder(192));
    x = palette_random_remainder(64);
    y = 255 - palette_power_four(palette_random_remainder(64), 262144);
    palette_high_pixels(x, y);
    x = 64 - palette_power_four(palette_random_remainder(64), 1048576);
    y = palette_random_remainder(64) + 127;
    palette_high_pixels(x, y);
}

static void palette_update_low(void)
{
    FUNCTION_MARKER(0x800BD104, "GAME.BIN");
    sint32 x, y, base_x, base_y;
    if ((sint32)surface_palette.low_ticks > 256)
        return;
    surface_palette.low_ticks += 1;
    palette_random_color();
    x = palette_random_remainder(64);
    base_x = surface_palette.low.x;
    x = base_x + 24 - palette_power_four(x, 2097152);
    y = palette_random_remainder(96) + surface_palette.low.y - 1;
    palette_low_pixels(x, y);
    x = palette_random_remainder(32) + surface_palette.low.x - 1;
    y = palette_random_remainder(64);
    base_y = surface_palette.low.y;
    y = base_y + 127 - palette_power_four(y, 524288);
    palette_low_pixels(x, y);
    x = palette_random_remainder(64);
    base_x = surface_palette.low.x;
    x = base_x + 32 - palette_power_four(x, 2097152);
    y = palette_random_remainder(32) + surface_palette.low.y + 63;
    palette_low_pixels(x, y);
}

void vehicle_update_surface_pixels(void)
{
    FUNCTION_MARKER(0x800BD4B8, "GAME.BIN");
    sint32 speed = vehicle_motion[0].rear_speed >> 8;
    uint32 type;
    if (speed < 0)
        speed = -speed;
    if (speed < 100)
        return;
    type = track_surface_type(&vehicle_track[0]);
    if (type == 4 || type == 8)
    {
        palette_update_high();
        palette_update_low();
    }
}
