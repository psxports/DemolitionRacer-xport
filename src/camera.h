#ifndef GAME_CAMERA_H
#define GAME_CAMERA_H

#include "psx.h"
#include "vectors.h"
#include "track.h"

typedef struct CAMERA_CURVE
{
    GAME_VECTOR origin;
    uint32 coeff[4][3];
} CAMERA_CURVE;

typedef struct CAMERA_INTRO
{
    uint32 time, step, previous_time;
} CAMERA_INTRO;

extern CAMERA_INTRO camera_intro_state;
void camera_build_curve(CAMERA_CURVE *curve, const uint32 points[4][3]);
void camera_evaluate_curve(const CAMERA_CURVE *curve, uint32 time, sint32 camera[3]);

typedef struct CAMERA_PRESET
{
    uint16 onboard;
    uint16 height;
    uint16 distance;
    uint16 look_height;
    SVECTOR offset;
} CAMERA_PRESET;

typedef struct CAMERA_SCRIPT
{
    uint16 mode;
    uint16 first_section;
    uint16 last_section;
    uint16 section;
    uint16 vertex;
    uint16 height;
    uint16 pattern;
    uint16 step;
} CAMERA_SCRIPT;

typedef struct CAMERA_SCRIPTS
{
    CAMERA_SCRIPT row[50];
    uint32 count;
} CAMERA_SCRIPTS;

extern CAMERA_SCRIPTS camera_scripts;

typedef struct RACE_CAMERA
{
    uint32 static_x;
    uint32 static_z;
    uint32 static_height;
    uint32 path_vertex;
    uint32 zoom;
    uint32 path_time;
    uint32 path_step;
    uint32 path_pattern;
    uint32 prev_scale;
    uint32 zoom_distance;
    uint32 script_mode;
    uint32 yaw_q8;
    uint32 rate;
    uint32 static_vertex;
    uint32 distance;
    uint32 lateral_offset;
    uint32 lateral_step;
    uint32 target_height;
    uint32 target_distance;
    uint32 target_look_height;
    uint32 look_height;
    uint32 heading_side;
    uint32 yaw_bias;
    uint32 preset_idx;
    uint32 height;
    uint32 rear_angle;
    uint32 section_idx;
    uint32 onboard;
    uint32 zoom_factor;
    uint32 script_idx;
    uint32 look_angle;
    uint16 yaw;
    GAME_VECTOR pos;
    GAME_VECTOR delta;
    CAMERA_CURVE curve;
    SVECTOR offset;
    TRACK_LOCATION track;
} RACE_CAMERA;

extern RACE_CAMERA race_camera[2];
extern CAMERA_PRESET camera_presets[5];

uint32 camera_apply_preset(const sint16 angles[3], uint32 reset, uint32 player);
uint32 camera_update(uint32 vehicle, uint32 port);
uint32 camera_follow(uint32 vehicle, uint32 update, uint32 port);
uint32 camera_onboard(uint32 vehicle, uint32 port);
uint32 camera_select_script(uint32 vehicle, uint32 port);
uint32 camera_run_script(uint32 vehicle, uint32 port);
uint32 camera_init_scripts(const uint8 *metadata);

#endif
