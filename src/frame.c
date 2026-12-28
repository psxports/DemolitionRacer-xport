#include "game.h"
#include "psx_gpu.h"
#include <stdlib.h>

FRAME_STATE frame_state;

static void loading_disc_draw(void)
{
    FUNCTION_MARKER(0x8002B4B0, "SLUS_009.69");
    POLY_FT4 *packet = &frame_state.disc_packet;
    PSX_RECT rectangle = {256, (sint16)((frame_state.loading_page << 8) + 180), 63, 63};
    sint32 c, s, phase;
    MoveImage(&rectangle, 256, (sint32)((frame_state.loading_page ^ 1) << 8 | 0xB4));
    DrawSync(0);
    frame_state.disc_phase = (uint16)(frame_state.disc_phase + 64);
    phase = (sint16)frame_state.disc_phase;
    c = rcos(phase);
    s = rsin(phase);
    packet->p[0].xy.x = (sint16)((sint32)((uint32)-21 * (uint32)c + 21u * s) / 4096 + 277);
    packet->p[0].xy.y = (sint16)((sint32)((uint32)-21 * (uint32)s - 21u * c) / 4096 + 201);
    packet->p[1].xy.x = (sint16)((sint32)(21u * c + 21u * s) / 4096 + 277);
    packet->p[1].xy.y = (sint16)((sint32)(21u * s - 21u * c) / 4096 + 201);
    packet->p[2].xy.x = (sint16)((sint32)((uint32)-21 * (uint32)c - 21u * s) / 4096 + 277);
    packet->p[2].xy.y = (sint16)((sint32)((uint32)-21 * (uint32)s + 21u * c) / 4096 + 201);
    packet->p[3].xy.x = (sint16)((sint32)(21u * c - 21u * s) / 4096 + 277);
    packet->p[3].xy.y = (sint16)((sint32)(21u * s + 21u * c) / 4096 + 201);
    DrawSync(0);
    hd_loading_disc(packet);
    DrawSync(0);
}

static void loading_disc_vblank(void)
{
    FUNCTION_MARKER(0x8002B6AC, "SLUS_009.69");
    loading_disc_draw();
}

static void loading_disc_init(void)
{
    FUNCTION_MARKER(0x8002B6CC, "SLUS_009.69");
    static const char path[] = "PRES\\CD.TIM";
    POLY_FT4 *packet = &frame_state.disc_packet;
    uint32 image[10240u / sizeof(uint32)];
    uint32 page = frame_state.loading_page << 8;
    PSX_RECT rectangle = {0, (sint16)(page + 128), 64, 64};
    frame_state.buffer_index = 0;
    {
        sint32 loaded = data_file_read(path, image, sizeof(image)) >= 8212;
        XASSERT(loaded);
    }
    LoadImagePSX(&rectangle, image + 5);
    DrawSync(0);
    setPolyFT4(packet);
    setUV4(packet, 0, 128, 63, 128, 0, 191, 63, 191);
    setXY4(packet, 256, 180, 319, 180, 256, 243, 319, 243);
    setRGB0(packet, 128, 128, 128);
    packet->p[1].attr = (uint16)((page & 256) >> 4 | 256 | (page & 512) << 2);
    psx_bios_vsync_callback(loading_disc_vblank);
}

void loading_screen_clear(void)
{
    FUNCTION_MARKER(0x8002B840, "SLUS_009.69");
    PSX_RECT rectangle = {0, 0, 320, 512};
    psx_bios_vsync_callback(NULL);
    hd_loading_stop();
    ClearImage(&rectangle, 0, 0, 0);
}

void loading_screen_show(const char *path)
{
    uint32 vertical, horizontal, index;
    uint16 value;
    uint32 *buffer = malloc(0x28800);
    XASSERT(buffer);
    PSX_RECT rectangle;
    FUNCTION_MARKER(0x8002B88C, "SLUS_009.69");
    VSync(0);
    DrawSync(0);
    SetDispMask(0);
    frame_set_display_mode(0);
    frame_select_next_buffer();
    vertical = game_settings.scr_y;
    horizontal = game_settings.scr_x;
    index = frame_state.buffer_index;
    frame_state.buffers[0].display.screen.y = (sint16)vertical;
    frame_state.buffers[1].display.screen.y = (sint16)vertical;
    frame_state.buffers[0].display.screen.x = (sint16)horizontal;
    frame_state.buffers[1].display.screen.x = (sint16)horizontal;
    value = frame_state.buffers[index ^ 1].draw.clip.y;
    frame_state.current->draw.clip.y = (sint16)value;
    value = frame_state.buffers[index ^ 1].draw.ofs[1];
    frame_state.current->draw.ofs[1] = (sint16)value;
    frame_submit_environment();
    {
        sint32 loaded = data_file_read(path, buffer, 0x28800) >= 163860;
        XASSERT(loaded);
    }
    index = frame_state.buffer_index;
    rectangle.w = 320;
    rectangle.h = 256;
    rectangle.x = 0;
    rectangle.y = 0;
    frame_state.loading_page = index;
    LoadImagePSX(&rectangle, buffer + 5);
    rectangle.w = 320;
    rectangle.h = 256;
    rectangle.x = 0;
    rectangle.y = 256;
    LoadImagePSX(&rectangle, buffer + 5);
    DrawSync(0);
    VSync(0);
    free(buffer);
    SetDispMask(1);
    hd_loading_start();
    loading_disc_init();
}

static uint32 frame_ot_pool[2][0x1201];

/* copy two VRAM pixels in place before the final four NOPs */
static uint32 frame_tail[5] = {0, 0x80000000, 0, 0, 0x00010002};

uint32 frame_tail_link(void)
{
    return gpu_packet_link((uintptr)frame_tail);
}

static void frame_clear_ordering_table(uint32 *table, uint32 entries)
{
    FUNCTION_MARKER(0x8003DE98, "SLUS_009.69");
    ClearOTagR(table, (sint32)entries);
    table[0] = frame_tail_link();
}

void frame_select_next_buffer(void)
{
    FUNCTION_MARKER(0x800399D4, "SLUS_009.69");
    uint32 next = frame_state.buffer_index ^ 1;
    frame_state.buffer_index = next;
    frame_state.current = frame_state.buffers + next;
}

void frame_init_ordering_tables(uint32 ordering_table_entries)
{
    FUNCTION_MARKER(0x80039690, "SLUS_009.69");
    DrawSync(0);
    XASSERT(ordering_table_entries == 0x1101 || ordering_table_entries == 0x1201);
    {
        sint32 registered = gpu_register_packet_range(frame_ot_pool, sizeof(frame_ot_pool));
        XASSERT(registered);
    }
    {
        sint32 registered = gpu_register_packet_range(frame_tail, sizeof(frame_tail)) && gpu_register_packet_range((void *)gpu_dma_nop_terminator, sizeof(gpu_dma_nop_terminator));
        XASSERT(registered);
    }
    frame_tail[0] = 0x04000000 | gpu_packet_link((uintptr)gpu_dma_nop_terminator);
    frame_state.ot_entries = ordering_table_entries;
    frame_state.buffers[0].ot = frame_ot_pool[0];
    frame_clear_ordering_table(frame_state.buffers[0].ot, frame_state.ot_entries);
    frame_state.buffers[1].ot = frame_ot_pool[1];
    frame_clear_ordering_table(frame_state.buffers[1].ot, frame_state.ot_entries);
}

void frame_begin_draw(void)
{
    FUNCTION_MARKER(0x80039908, "SLUS_009.69");
    hd_begin_view();
    frame_clear_ordering_table(frame_state.current->ot, frame_state.ot_entries);
}

uint32 frame_submit_environment(void)
{
    FUNCTION_MARKER(0x80039934, "SLUS_009.69");
    uint32 result;
    DrawSync(0);
    PutDrawEnv(&frame_state.current->draw);
    PutDispEnv(&frame_state.current->display);
    result = frame_state.environment_submits + 1;
    frame_state.environment_submits = result;
    return result;
}

void frame_submit_ordering_table(void)
{
    FUNCTION_MARKER(0x80039A10, "SLUS_009.69");
    DrawSync(0);
    hd_capture_begin(frame_tail);
    DrawOTag(frame_state.current->ot + frame_state.ot_entries - 1);
    hd_capture_end();
    {
        sint32 valid = !(gpu_linked_submit_failed()) && !(gpu_transfer_observation_failed());
        XASSERT(valid);
    }
}

void frame_submit_buffer(uint32 buffer)
{
    FUNCTION_MARKER(0x8003997C, "SLUS_009.69");
    hd_view_buffer(buffer);
    PutDrawEnv(&frame_state.buffers[buffer].draw);
    PutDispEnv(&frame_state.buffers[buffer].display);
}

typedef struct DISPLAY_MODE
{
    sint16 draw_x;
    sint16 draw_y;
    sint16 other_x;
    sint16 other_y;
    sint16 draw_width;
    sint16 draw_height;
    sint16 display_width;
    sint16 display_height;
    sint16 screen_x;
    sint16 screen_y;
    sint16 screen_width;
    sint16 horizontal_factor;
    sint16 vertical_factor;
    sint16 clear_background;
    sint16 dither;
} DISPLAY_MODE;

static const DISPLAY_MODE display_modes[2][4] = {
    {
     {0, 8, 0, 264, 320, 240, 320, 240, 5, 0, 256, 4096, 3600, 0, 0},
     {0, 8, 0, 264, 640, 240, 640, 240, 5, 0, 256, 8192, 3600, 0, 0},
     {0, 8, 0, 264, 512, 240, 512, 240, 5, 0, 256, 6554, 3600, 0, 0},
     {0, 8, 0, 264, 512, 240, 512, 240, 5, 0, 256, 6554, 3600, 1, 0},
     },
    {
     {0, 0, 0, 256, 320, 256, 320, 256, 0, 0, 256, 4096, 4096, 0, 0},
     {0, 0, 0, 256, 640, 256, 640, 256, 0, 0, 256, 8192, 4096, 0, 0},
     {0, 0, 0, 256, 512, 256, 512, 256, 0, 0, 256, 6554, 4096, 0, 0},
     {0, 0, 0, 256, 512, 256, 512, 256, 0, 0, 256, 6554, 4096, 1, 0},
     },
};

PROJECTION_STATE projection_state;

void projection_set_ot_depth_shift(uint32 value)
{
    FUNCTION_MARKER(0x8003970C, "SLUS_009.69");
    projection_state.ot_depth_shift = value;
}

uint32 frame_set_display_mode(uint32 mode)
{
    uint32 i, width, height;
    const DISPLAY_MODE *table;
    sint32 x, y, w, h;
    uint16 value;
    FUNCTION_MARKER(0x80039718, "SLUS_009.69");
    projection_state.scale = 0x1000;
    if (projection_state.video_standard != 0)
    {
        table = &display_modes[1][mode];
        frame_state.nominal_rate = 50;
        SetVideoMode(1);
    }
    else
    {
        table = &display_modes[0][mode];
        frame_state.nominal_rate = 60;
    }
    x = table->draw_x;
    y = table->draw_y;
    w = table->draw_width;
    h = table->draw_height;
    SetDefDrawEnv(&frame_state.buffers[0].draw, x, y, w, h);
    x = table->other_x;
    y = table->other_y;
    w = table->draw_width;
    h = table->draw_height;
    SetDefDrawEnv(&frame_state.buffers[1].draw, x, y, w, h);
    x = table->other_x;
    y = table->other_y;
    w = table->display_width;
    h = table->display_height;
    SetDefDispEnv(&frame_state.buffers[0].display, x, y, w, h);
    x = table->draw_x;
    y = table->draw_y;
    w = table->display_width;
    h = table->display_height;
    SetDefDispEnv(&frame_state.buffers[1].display, x, y, w, h);
    height = (sint32)table->draw_height;
    x = table->horizontal_factor;
    y = table->vertical_factor;
    frame_state.viewport_width = ((sint32)table->draw_width);
    frame_state.viewport_height = height;
    projection_state.horizontal_factor = x;
    projection_state.vertical_factor = y;
    for (i = 0; i < 2; ++i)
    {
        value = table->clear_background;
        frame_state.buffers[i].draw.isbg = (uint8)value;
        frame_state.buffers[i].draw.r0 = 0;
        frame_state.buffers[i].draw.g0 = 0;
        frame_state.buffers[i].draw.b0 = 0;
        value = table->dither;
        frame_state.buffers[i].draw.dtd = (uint8)value;
        value = table->screen_x;
        frame_state.buffers[i].display.screen.x = (sint16)value;
        value = table->screen_y;
        frame_state.buffers[i].display.screen.y = (sint16)value;
        value = table->screen_width;
        frame_state.buffers[i].display.screen.w = (sint16)value;
        value = table->draw_height;
        frame_state.buffers[i].display.screen.h = (sint16)value;
    }
    width = frame_state.viewport_width;
    height = frame_state.viewport_height;
    projection_state.display_mode = mode;
    projection_set_center((uint32)((sint32)width / 2), (uint32)((sint32)height / 2), height >> 31);
    return projection_update_frustum();
}

uint32 projection_set_distance(uint32 projection)
{
    FUNCTION_MARKER(0x8003BF48, "SLUS_009.69");
    SetGeomScreen((sint32)projection);
    projection_state.distance = projection;
    return projection_update_frustum();
}

uint32 projection_set_far_clip(uint32 value)
{
    FUNCTION_MARKER(0x8003BF7C, "SLUS_009.69");
    uint32 result = projection_state.coordinate_shift + 2;
    projection_state.far_clip = value;
    projection_state.packet_depth_limit = (sint32)value >> (result & 31);
    return result;
}

uint32 projection_set_center(uint32 x, uint32 y, uint32 incoming_v0)
{
    FUNCTION_MARKER(0x8003BF0C, "SLUS_009.69");
    SetGeomOffset((sint32)x, (sint32)y);
    projection_state.center_x = x;
    projection_state.center_y = y;
    return incoming_v0;
}

uint32 projection_update_frustum(void)
{
    FUNCTION_MARKER(0x8003BC1C, "SLUS_009.69");
    uint32 product = frame_state.viewport_width * projection_state.horizontal_factor;
    uint32 scale;
    uint32 width_adjusted, height_adjusted;
    uint32 width, height, lens, lens_square, square;
    uint32 denominator, numerator, first, second, divisor, projected_first, projected_second;
    if ((sint32)product < 0)
        product += 0xFFF;
    scale = projection_state.scale;
    width_adjusted = ((sint32)product >> 12) * scale;
    if ((sint32)width_adjusted < 0)
        width_adjusted += 0xFFF;
    product = frame_state.viewport_height;
    product *= projection_state.vertical_factor;
    width = (sint32)width_adjusted >> 12;
    if ((sint32)product < 0)
        product += 0xFFF;
    height_adjusted = ((sint32)product >> 12) * scale;
    square = width * width;
    if ((sint32)height_adjusted < 0)
        height_adjusted += 0xFFF;
    lens = projection_state.distance;
    height = (sint32)height_adjusted >> 12;
    if ((sint32)square < 0)
        square += 3;
    lens_square = lens * lens;
    denominator = integer_square_root(((sint32)square >> 2) + lens_square);
    lens <<= 12;
    divisor = denominator;
    if (divisor == 0)
        xport_mips_break(7);
    if (divisor == 0xFFFFFFFF && lens == 0x80000000)
        xport_mips_break(6);
    first = (sint32)lens / (sint32)divisor;
    numerator = 0u - ((uint32)((sint32)(width + (width_adjusted >> 31)) >> 1) << 12);
    if (divisor == 0)
        xport_mips_break(7);
    if (divisor == 0xFFFFFFFF && numerator == 0x80000000)
        xport_mips_break(6);
    second = (sint32)numerator / (sint32)divisor;
    divisor = projection_state.scale;
    numerator = first << 12;
    if (divisor == 0)
        xport_mips_break(7);
    if (divisor == 0xFFFFFFFF && numerator == 0x80000000)
        xport_mips_break(6);
    projected_first = (sint32)numerator / (sint32)divisor;
    numerator = second << 12;
    if (divisor == 0)
        xport_mips_break(7);
    if (divisor == 0xFFFFFFFF && numerator == 0x80000000)
        xport_mips_break(6);
    square = height * height;
    projection_state.clip_normal[0][1] = ((uint16)0);
    projection_state.clip_normal[0][0] = (sint16)projected_first;
    projection_state.clip_normal[0][2] = (sint16)((sint32)numerator / (sint32)divisor);
    if ((sint32)square < 0)
        square += 3;
    divisor = integer_square_root(((sint32)square >> 2) + lens_square);
    if (divisor == 0)
        xport_mips_break(7);
    if (divisor == 0xFFFFFFFF && lens == 0x80000000)
        xport_mips_break(6);
    first = (sint32)lens / (sint32)divisor;
    numerator = 0u - ((uint32)((sint32)(height + (height_adjusted >> 31)) >> 1) << 12);
    if (divisor == 0)
        xport_mips_break(7);
    if (divisor == 0xFFFFFFFF && numerator == 0x80000000)
        xport_mips_break(6);
    second = (sint32)numerator / (sint32)divisor;
    divisor = projection_state.scale;
    numerator = first << 12;
    if (divisor == 0)
        xport_mips_break(7);
    if (divisor == 0xFFFFFFFF && numerator == 0x80000000)
        xport_mips_break(6);
    projected_first = (sint32)numerator / (sint32)divisor;
    numerator = second << 12;
    if (divisor == 0)
        xport_mips_break(7);
    if (divisor == 0xFFFFFFFF && numerator == 0x80000000)
        xport_mips_break(6);
    projected_second = (sint32)numerator / (sint32)divisor;
    projection_state.clip_normal[1][0] = ((uint16)0);
    projection_state.clip_normal[1][1] = (sint16)projected_first;
    projection_state.clip_normal[1][2] = (sint16)projected_second;
    return projected_second;
}
