#ifndef DR_HD_H
#define DR_HD_H

#include "xport.h"
#include "psx.h"
#include "data.h"
#include "model.h"

void hd_vehicle_source(MODEL_MESH body, MODEL_MESH left, MODEL_MESH right);
void hd_vehicle_changed(uint32 player);
void hd_vehicle_outside(uint32 player, MODEL_MESH model);
void hd_panels(uint32 player, MODEL_MESH *panels);
void hd_panel(uint32 player, uint32 side, MODEL_MESH model);
void hd_panel_materials(uint32 player, MODEL_MESH model);
void hd_vehicle_materials(uint32 player, MODEL_MESH body);
void hd_vehicle(uint32 player, MODEL_MESH original);
void hd_mesh(MODEL_MESH model);
void hd_prop(const void *owner, MODEL_MESH model);
void hd_distant_props(void);
struct SKY_MODEL;
void hd_sky(const struct SKY_MODEL *model, uint16 visibility, sint32 height);
void hd_car_quad(const SVECTOR *vertices, const POLY_FT4 *texture, uint32 rgb, sint32 shadow);
void hd_trails(void);
void hd_wheels(uint32 player);
void hd_preview_wheels(void);
void hd_onboard(uint32 player, MODEL_MESH model);
void hd_needle(float angle, float x, float y);
void hd_menu_reset(void);
void hd_menu_position(uint32 index, uint32 axis, float position);
void hd_menu_packets(uint32 index, const void *packet, uint32 bytes);
void hd_flag(float x, float y, uint32 phase);
void hd_popup(uint32 serial, float x, float y, float rounded_y);
void hd_health(float height, float a, float b, float top, float bottom);
void flare_light_direction(void);
void hd_sun_direction(const SVECTOR *direction);
void hd_shadow(uint32 player);

void hd_world_begin(void);
sint32 hd_circuit_ready(void);
void hd_world_section(uint32 slot, sint32 section, const STREAM_BUFFER *source, uint32 count);
void hd_world_end(void);
void hd_world_free(void);

void hd_sun_probe(const sint16 *scale, sint32 ghosts, sint32 overlay);
void hd_reset_motion(void);
void hd_forget(const void *start, uint32 bytes);
void hd_loading_start(void);
void hd_loading_disc(POLY_FT4 *packet);
void hd_loading_stop(void);
void hd_pose(const void *identity, sint32 dx, sint32 dy, sint32 dz);
void hd_face(const void *packet, const SVECTOR *vertices, const SVECTOR *fourth);
void hd_begin_view(void);

typedef enum FRAME_KIND
{
    FRAME_MENU,
    FRAME_SINGLE,
    FRAME_SPLIT,
    FRAME_PAUSE,
    FRAME_RESULTS,
    FRAME_LOADING
} FRAME_KIND;

typedef struct FRAME_CLOCK
{
    uint64 field;
    uint32 fields, steps, scene;
    FRAME_KIND kind;
} FRAME_CLOCK;

void frame_clock_init(FRAME_CLOCK *clock, FRAME_KIND kind);
void frame_clock_reset(FRAME_CLOCK *clock);
sint32 frame_step(FRAME_CLOCK *clock, uint32 scene);
void frame_step_end(void);
void frame_clock_close(void);
void frame_pause_end(void);
void hd_view_buffer(uint32 buffer);
void hd_pause_environment(void);
void hd_capture_begin(const uint32 *tail);
void hd_capture_end(void);

#endif
