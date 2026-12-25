#include "draft_signatures.h"
#include "psx_gpu.h"

uint32 draft_agent3_missing_8003D9AC(uint32 mode);
uint32 draft_agent3_missing_8003DE98(uint32 *ordering_table, uint32 entries);
uint32 draft_agent1_missing_add_primitives(uint32 *ordering_table, uint32 primitive);
uint32 draft_agent2_missing_draw_otag_result(uint32 *ordering_table);

FRAME_STATE frame_state;

static uint32 frame_ot_pool[2][0x1201];

uint32 frame_select_next_buffer(void)
{
    FUNCTION_MARKER(0x800399D4u, "SLUS_009.69");
    uint32 next = frame_state.buffer_index ^ 1u;
    frame_state.buffer_index = next;
    frame_state.current = frame_state.buffers + next;
    /* Preserve the legacy dispatcher result until its return interface migrates */
    return 0x80081A38u;
}

uint32 frame_init_ordering_tables(uint32 ordering_table_entries)
{
    FUNCTION_MARKER(0x80039690u, "SLUS_009.69");
    draft_agent3_missing_8003D9AC(0u);
    if (ordering_table_entries != 0x1101u && ordering_table_entries != 0x1201u)
        abort();
    if (!gpu_register_packet_range(frame_ot_pool, sizeof(frame_ot_pool)))
        abort();
    frame_state.ot_entries = ordering_table_entries;
    frame_state.buffers[0].ot = frame_ot_pool[0];
    draft_agent3_missing_8003DE98(frame_state.buffers[0].ot, frame_state.ot_entries);
    frame_state.buffers[1].ot = frame_ot_pool[1];
    return draft_agent3_missing_8003DE98(frame_state.buffers[1].ot, frame_state.ot_entries);
}

uint32 frame_begin_draw(void)
{
    FUNCTION_MARKER(0x80039908u, "SLUS_009.69");
    return draft_agent1_missing_add_primitives(frame_state.current->ot, frame_state.ot_entries);
}

uint32 frame_submit_environment(void)
{
    FUNCTION_MARKER(0x80039934u, "SLUS_009.69");
    uint32 result;
    DrawSync(0);
    PutDrawEnv(&frame_state.current->draw);
    PutDispEnv(&frame_state.current->display);
    result = frame_state.environment_submits + 1u;
    frame_state.environment_submits = result;
    return result;
}

uint32 frame_submit_ordering_table(void)
{
    FUNCTION_MARKER(0x80039A10u, "SLUS_009.69");
    uint32 *table;
    uint32 entries;
    DrawSync(0);
    table = frame_state.current->ot;
    entries = frame_state.ot_entries;
    return draft_agent2_missing_draw_otag_result(table + entries - 1u);
}

void frame_submit_buffer(uint32 buffer)
{
    FUNCTION_MARKER(0x8003997Cu, "SLUS_009.69");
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

static const DISPLAY_MODE display_modes[2][4] =
{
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
    FUNCTION_MARKER(0x8003970Cu, "SLUS_009.69");
    projection_state.ot_depth_shift = value;
}

uint32 frame_set_display_mode(uint32 mode)
{
    uint32 video_mode, i, width, height, incoming_v0;
    const DISPLAY_MODE *table;
    sint32 x, y, w, h;
    uint16 value;
    FUNCTION_MARKER(0x80039718u, "SLUS_009.69");
    video_mode = projection_state.video_standard;
    projection_state.scale = 0x1000u;
    if (video_mode != 0u)
    {
        table = &display_modes[1][mode];
        frame_state.nominal_rate = 50u;
        sub_8004F39C(1u);
    }
    else
    {
        table = &display_modes[0][mode];
        frame_state.nominal_rate = 60u;
    }
    x = (sint16)(uint16)table->draw_x;
    y = (sint16)(uint16)table->draw_y;
    w = (sint16)(uint16)table->draw_width;
    h = (sint16)(uint16)table->draw_height;
    SetDefDrawEnv(&frame_state.buffers[0].draw, x, y, w, h);
    x = (sint16)(uint16)table->other_x;
    y = (sint16)(uint16)table->other_y;
    w = (sint16)(uint16)table->draw_width;
    h = (sint16)(uint16)table->draw_height;
    SetDefDrawEnv(&frame_state.buffers[1].draw, x, y, w, h);
    x = (sint16)(uint16)table->other_x;
    y = (sint16)(uint16)table->other_y;
    w = (sint16)(uint16)table->display_width;
    h = (sint16)(uint16)table->display_height;
    SetDefDispEnv(&frame_state.buffers[0].display, x, y, w, h);
    x = (sint16)(uint16)table->draw_x;
    y = (sint16)(uint16)table->draw_y;
    w = (sint16)(uint16)table->display_width;
    h = (sint16)(uint16)table->display_height;
    SetDefDispEnv(&frame_state.buffers[1].display, x, y, w, h);
    width = (uint32)(sint32)(sint16)(uint16)table->draw_width;
    height = (uint32)(sint32)(sint16)(uint16)table->draw_height;
    x = (sint16)(uint16)table->horizontal_factor;
    y = (sint16)(uint16)table->vertical_factor;
    frame_state.viewport_width = width;
    frame_state.viewport_height = height;
    projection_state.horizontal_factor = (uint32)x;
    projection_state.vertical_factor = (uint32)y;
    for (i = 0u; i < 2u; ++i)
    {
        value = (uint16)table->clear_background;
        frame_state.buffers[i].draw.isbg = (uint8)value;
        frame_state.buffers[i].draw.r0 = 0u;
        frame_state.buffers[i].draw.g0 = 0u;
        frame_state.buffers[i].draw.b0 = 0u;
        value = (uint16)table->dither;
        frame_state.buffers[i].draw.dtd = (uint8)value;
        value = (uint16)table->screen_x;
        frame_state.buffers[i].display.screen.x = (sint16)(uint16)(value);
        value = (uint16)table->screen_y;
        frame_state.buffers[i].display.screen.y = (sint16)(uint16)(value);
        value = (uint16)table->screen_width;
        frame_state.buffers[i].display.screen.w = (sint16)(uint16)(value);
        value = (uint16)table->draw_height;
        frame_state.buffers[i].display.screen.h = (sint16)(uint16)(value);
    }
    width = frame_state.viewport_width;
    height = frame_state.viewport_height;
    projection_state.display_mode = mode;
    incoming_v0 = height >> 31;
    projection_set_center((uint32)((sint32)width / 2), (uint32)((sint32)height / 2), incoming_v0);
    return projection_update_frustum();
}

uint32 projection_set_distance(uint32 projection)
{
    FUNCTION_MARKER(0x8003BF48u, "SLUS_009.69");
    sub_8004FABC(projection);
    projection_state.distance = projection;
    return projection_update_frustum();
}

uint32 projection_set_far_clip(uint32 value)
{
    FUNCTION_MARKER(0x8003BF7Cu, "SLUS_009.69");
    uint32 result = projection_state.coordinate_shift + 2u;
    projection_state.far_clip = value;
    projection_state.packet_depth_limit = (uint32)((sint32)value >> (result & 31u));
    return result;
}

uint32 projection_set_center(uint32 x, uint32 y, uint32 incoming_v0)
{
    FUNCTION_MARKER(0x8003BF0Cu, "SLUS_009.69");
    sub_8004FACC(x, y);
    projection_state.center_x = x;
    projection_state.center_y = y;
    return incoming_v0;
}

uint32 projection_update_frustum(void)
{
    FUNCTION_MARKER(0x8003BC1Cu, "SLUS_009.69");
    uint32 width_word = frame_state.viewport_width;
    uint32 width_scale = projection_state.horizontal_factor;
    uint32 product = width_word * width_scale;
    uint32 scale;
    uint32 width_adjusted, height_adjusted;
    uint32 width, height, lens, lens_square, square;
    uint32 denominator, numerator, first, second, divisor, projected_first, projected_second;
    if ((sint32)product < 0)
        product += 0xFFFu;
    scale = projection_state.scale;
    width_adjusted = (uint32)((sint32)product >> 12) * scale;
    if ((sint32)width_adjusted < 0)
        width_adjusted += 0xFFFu;
    product = frame_state.viewport_height;
    product *= projection_state.vertical_factor;
    width = (uint32)((sint32)width_adjusted >> 12);
    if ((sint32)product < 0)
        product += 0xFFFu;
    height_adjusted = (uint32)((sint32)product >> 12) * scale;
    square = width * width;
    if ((sint32)height_adjusted < 0)
        height_adjusted += 0xFFFu;
    lens = projection_state.distance;
    height = (uint32)((sint32)height_adjusted >> 12);
    if ((sint32)square < 0)
        square += 3u;
    lens_square = lens * lens;
    denominator = sub_8003B674((uint32)((sint32)square >> 2) + lens_square);
    lens <<= 12;
    divisor = denominator;
    if (divisor == 0u)
        xport_mips_break(7u);
    if (divisor == 0xFFFFFFFFu && lens == 0x80000000u)
        xport_mips_break(6u);
    first = (uint32)((sint32)lens / (sint32)divisor);
    numerator = 0u - ((uint32)((sint32)(width + (width_adjusted >> 31)) >> 1) << 12);
    if (divisor == 0u)
        xport_mips_break(7u);
    if (divisor == 0xFFFFFFFFu && numerator == 0x80000000u)
        xport_mips_break(6u);
    second = (uint32)((sint32)numerator / (sint32)divisor);
    divisor = projection_state.scale;
    numerator = first << 12;
    if (divisor == 0u)
        xport_mips_break(7u);
    if (divisor == 0xFFFFFFFFu && numerator == 0x80000000u)
        xport_mips_break(6u);
    projected_first = (uint32)((sint32)numerator / (sint32)divisor);
    numerator = second << 12;
    if (divisor == 0u)
        xport_mips_break(7u);
    if (divisor == 0xFFFFFFFFu && numerator == 0x80000000u)
        xport_mips_break(6u);
    projected_second = (uint32)((sint32)numerator / (sint32)divisor);
    square = height * height;
    projection_state.clip_normal[0][1] = (sint16)(uint16)(0u);
    projection_state.clip_normal[0][0] = (sint16)(uint16)((uint16)projected_first);
    projection_state.clip_normal[0][2] = (sint16)(uint16)((uint16)projected_second);
    if ((sint32)square < 0)
        square += 3u;
    denominator = sub_8003B674((uint32)((sint32)square >> 2) + lens_square);
    divisor = denominator;
    if (divisor == 0u)
        xport_mips_break(7u);
    if (divisor == 0xFFFFFFFFu && lens == 0x80000000u)
        xport_mips_break(6u);
    first = (uint32)((sint32)lens / (sint32)divisor);
    numerator = 0u - ((uint32)((sint32)(height + (height_adjusted >> 31)) >> 1) << 12);
    if (divisor == 0u)
        xport_mips_break(7u);
    if (divisor == 0xFFFFFFFFu && numerator == 0x80000000u)
        xport_mips_break(6u);
    second = (uint32)((sint32)numerator / (sint32)divisor);
    divisor = projection_state.scale;
    numerator = first << 12;
    if (divisor == 0u)
        xport_mips_break(7u);
    if (divisor == 0xFFFFFFFFu && numerator == 0x80000000u)
        xport_mips_break(6u);
    projected_first = (uint32)((sint32)numerator / (sint32)divisor);
    numerator = second << 12;
    if (divisor == 0u)
        xport_mips_break(7u);
    if (divisor == 0xFFFFFFFFu && numerator == 0x80000000u)
        xport_mips_break(6u);
    projected_second = (uint32)((sint32)numerator / (sint32)divisor);
    projection_state.clip_normal[1][0] = (sint16)(uint16)(0u);
    projection_state.clip_normal[1][1] = (sint16)(uint16)((uint16)projected_first);
    projection_state.clip_normal[1][2] = (sint16)(uint16)((uint16)projected_second);
    return projected_second;
}
