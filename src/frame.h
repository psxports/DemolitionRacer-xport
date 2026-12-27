#ifndef GAME_FRAME_H
#define GAME_FRAME_H

#include "xport.h"
#include "psx.h"

typedef struct FRAME_BUFFER
{
    DRAWENV draw;
    DISPENV display;
    uint32 *ot;
} FRAME_BUFFER;

typedef struct FRAME_STATE
{
    uint32 buffer_index;
    FRAME_BUFFER buffers[2];
    FRAME_BUFFER *current;
    uint32 ot_entries;
    uint32 viewport_width;
    uint32 viewport_height;
    uint32 environment_submits;
    uint32 nominal_rate;
    uint32 loading_page;
    uint16 disc_phase;
    POLY_FT4 disc_packet;
} FRAME_STATE;

typedef struct PROJECTION_STATE
{
    uint32 video_standard;
    uint32 ot_depth_shift;
    uint32 display_mode;
    uint32 far_clip;
    uint32 distance;
    uint32 center_x;
    uint32 center_y;
    uint32 vertical_factor;
    uint32 horizontal_factor;
    uint32 scale;
    uint32 coordinate_shift;
    uint32 visible_depth;
    uint32 packet_depth_limit;
    uint32 horizontal_scale;
    uint32 vertical_scale;
    sint16 clip_normal[2][3];
} PROJECTION_STATE;

void loading_screen_show(const char *path);
void loading_screen_clear(void);

extern PROJECTION_STATE projection_state;

extern FRAME_STATE frame_state;

void frame_select_next_buffer(void);
void frame_init_ordering_tables(uint32 ordering_table_entries);
void frame_begin_draw(void);
uint32 frame_tail_link(void);
uint32 frame_submit_environment(void);
void frame_submit_ordering_table(void);
void frame_submit_buffer(uint32 buffer);

void projection_set_ot_depth_shift(uint32 value);
uint32 frame_set_display_mode(uint32 mode);
uint32 projection_set_distance(uint32 projection);
uint32 projection_set_far_clip(uint32 value);
uint32 projection_set_center(uint32 x, uint32 y, uint32 incoming_v0);
uint32 projection_update_frustum(void);

#endif
