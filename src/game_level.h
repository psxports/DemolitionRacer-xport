#ifndef GAME_LEVEL_H
#define GAME_LEVEL_H

#include "psx.h"
#include "game_model.h"

typedef struct LEVEL_REVERB_ZONE
{
    sint16 first_section;
    sint16 last_section;
    sint16 depth;
} LEVEL_REVERB_ZONE;

typedef struct LEVEL_HEALTH
{
    uint16 local;
    uint16 opponent;
} LEVEL_HEALTH;

typedef struct LEVEL_RESULT_RULE
{
    uint16 scale;
    uint16 addition;
} LEVEL_RESULT_RULE;

typedef struct LEVEL_ROUTE_EVENT
{
    sint16 section;
    uint16 right;
} LEVEL_ROUTE_EVENT;

typedef struct LEVEL_FOG
{
    SVECTOR far_color;
    SVECTOR color;
} LEVEL_FOG;

typedef struct LEVEL_LIGHT
{
    sint16 first_section;
    sint16 last_section;
    sint16 direction[3];
    sint16 section_origin;
    uint16 point_height;
    uint8 scale[3];
    uint8 ambient[3];
    uint8 kind;
    uint8 step;
    uint8 point_mode;
    uint8 falloff;
} LEVEL_LIGHT;

typedef struct LEVEL_INFO
{
    uint32 start_section;
    uint32 start_lateral;
    uint32 start_side;
    LEVEL_FOG fog[4];
    /* entry zero decodes the real predecessor at metadata offset168 */
    LEVEL_LIGHT lighting[51];
    LEVEL_ROUTE_EVENT route_event[5][8];
    LEVEL_REVERB_ZONE reverb[30];
    LEVEL_HEALTH health[8];
    LEVEL_RESULT_RULE results[8];
    uint16 damage_threshold[4];
} LEVEL_INFO;

extern LEVEL_INFO level_info;
extern uint32 fog_palette[256];
extern uint8 vehicle_light_zone[16];

void level_init_lighting(const uint8 *metadata);
void vehicle_apply_lighting(uint32 vehicle);

uint32 fog_build_palette(const SVECTOR *far_input, const SVECTOR *color_input);

typedef struct LEVEL_MODEL
{
    MODEL_MESH mesh;
    MODEL_POINT pos;
    SVECTOR angle;
    uint32 phase;
} LEVEL_MODEL;

typedef struct SKY_FACE
{
    const SVECTOR *vertices[4];
    uint8 *packet[2];
} SKY_FACE;

typedef struct SKY_MODEL
{
    MODEL_POINT pos, center;
    sint16 radius;
    SKY_FACE faces[16];
} SKY_MODEL;

void sky_draw(uint32 argument);

typedef struct SCENE_MODEL
{
    const uint8 *data;
    uint32 bytes;
} SCENE_MODEL;

typedef struct LEVEL_MODELS
{
    SCENE_MODEL objects[16];
    SKY_MODEL sky[3][6];
    LEVEL_MODEL pipe[4];
    LEVEL_MODEL sail[3];
    LEVEL_MODEL crane[3];
    LEVEL_MODEL lift[2];
} LEVEL_MODELS;

extern LEVEL_MODELS level_models;

typedef struct LEVEL_WATER
{
    uint32 x, y;
    uint32 ticks, frame;
} LEVEL_WATER;

void level_reset_water(void);

#endif
