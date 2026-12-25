#ifndef GAME_PACKETS_H
#define GAME_PACKETS_H

#include "xport.h"
#include "psx.h"
#include "game_model.h"

enum { FRAGMENT_CAPACITY = 64 };

typedef struct SCENE_FRAGMENT
{
    struct SCENE_FRAGMENT *next;
    uint32 (*packets)[13];
    uint32 displacement[3], origin[3], age;
    sint32 floor_height;
    sint16 rotation[3], spin[3], velocity[3], vertices[4][4];
    uint8 ticks, kind;
} SCENE_FRAGMENT;

typedef struct FRAGMENT_POOL
{
    SCENE_FRAGMENT nodes[FRAGMENT_CAPACITY];
    SCENE_FRAGMENT *available, *active;
    uint32 packets[FRAGMENT_CAPACITY][2][13];
} FRAGMENT_POOL;

extern FRAGMENT_POOL fragments;
void fragments_init(void);
void fragments_update_and_draw(void);

typedef struct SCENE_PACKET_ARENA
{
    uint8 *bank[2];
    uint8 *cursor;
    uint32 capacity;
    uint32 remaining;
    uint32 reserved;
    uint32 peak;
    uint32 last_used;
} SCENE_PACKET_ARENA;

extern SCENE_PACKET_ARENA scene_packets;

uint32 scene_packets_init(uint32 bytes);
uint32 scene_packets_begin(void);
uint32 scene_packets_track_usage(void);

enum { RACE_EFFECT_CAPACITY = 128 };

typedef struct VEHICLE_EFFECT_MOUNTS
{
    SVECTOR smoke;
    SVECTOR fire[5];
    uint32 light_offset[2];
} VEHICLE_EFFECT_MOUNTS;

extern const VEHICLE_EFFECT_MOUNTS vehicle_effect_mounts[8];

void vehicle_emit_debris(uint32 player, uint32 force);
void vehicle_emit_destruction(uint32 player);
void vehicle_update_fire(uint32 player);

typedef struct EFFECT_FRAME
{
    char name[9];
    uint8 color[4], color_step[3];
    uint8 ticks, next, width, height;
    sint8 step[3];
    uint8 blend;
    const struct TEXTURE_RECORD *texture;
} EFFECT_FRAME;

typedef struct EFFECT_FRAMES
{
    EFFECT_FRAME fire[4];
    EFFECT_FRAME smoke[1];
    EFFECT_FRAME heavy_smoke[1];
    EFFECT_FRAME burn[3];
    EFFECT_FRAME metal_one[8];
    EFFECT_FRAME metal_two[8];
    EFFECT_FRAME surface[9];
    EFFECT_FRAME explosion[8];
    EFFECT_FRAME blast_smoke[1];
    EFFECT_FRAME brake[1];
    EFFECT_FRAME level_smoke[1];
} EFFECT_FRAMES;

typedef struct TIMED_EFFECT TIMED_EFFECT;
typedef void (*EFFECT_CALLBACK)(TIMED_EFFECT *effect);

struct TIMED_EFFECT
{
    EFFECT_CALLBACK callback;
    uint32 position[3];
    uint16 velocity[3], acceleration[3];
    uint16 remaining, interval;
};

typedef struct QUAD_FRAME
{
    char name[9];
    sint16 generation;
    const struct TEXTURE_RECORD *texture;
    uint8 color[4], color_step[3], ticks, blend;
    struct QUAD_FRAME *next;
} QUAD_FRAME;

typedef struct RACE_EFFECT
{
    struct RACE_EFFECT *next, *previous;
    union
    {
        TIMED_EFFECT timer;
        struct
        {
            QUAD_FRAME *frame;
            sint16 offsets[3][3];
        } quad;
        struct
        {
            uint32 previous_position[3];
            LINE_G2 *packets;
        } line;
    } detail;
    POLY_FT4 *packets;
    uint16 lifetime;
    uint8 kind, flags;
    uint32 position[3];
    EFFECT_FRAME *frames;
    uint16 velocity[3], acceleration[3];
    uint16 dimensions_angle[3];
    uint8 color[4], ticks, frame_index;
} RACE_EFFECT;

typedef struct EFFECT_POOL
{
    EFFECT_FRAMES frames;
    EFFECT_FRAME debris[4][8];
    POLY_FT4 sprites[RACE_EFFECT_CAPACITY][2];
    LINE_G2 lines[RACE_EFFECT_CAPACITY][2];
    RACE_EFFECT nodes[RACE_EFFECT_CAPACITY];
    RACE_EFFECT *active, *available;
    RACE_EFFECT *following[16][5], *lights[16][2];
    sint8 damage_stage[16];
    uint32 damage_deadline[16], last_collision_tick;
    uint16 light_origin[2][3];
    uint32 generation, active_count, free_count;
} EFFECT_POOL;

extern EFFECT_POOL race_effects;

void effects_reset(void);
void effects_init(void);
void vehicle_emit_surface_sprites(uint32 object, uint32 effect, uint32 mask);
void vehicle_effects_init(void);
void vehicle_position_lights(uint32 player);
void effects_advance_damage(void);
void effect_update_sprite(RACE_EFFECT *effect);
void effect_prepare_packets(const RACE_EFFECT *effect);
void effect_init_sprite(RACE_EFFECT *node, EFFECT_FRAME *frames, const SVECTOR *velocity, const SVECTOR *acceleration);
RACE_EFFECT *effect_spawn_sprite(EFFECT_FRAME *frames, const VECTOR *position, const SVECTOR *velocity, const SVECTOR *acceleration, uint16 lifetime);
RACE_EFFECT *effect_acquire(uint8 kind, uint16 lifetime);
void effect_release(RACE_EFFECT *effect);
void effect_draw_sprite(const RACE_EFFECT *effect);
RACE_EFFECT *effect_spawn_timed(const uint32 position[3], const uint16 velocity[3], const uint16 acceleration[3], EFFECT_CALLBACK callback, uint16 interval, uint16 lifetime);
void effect_prepare_quad(const RACE_EFFECT *node);
void effect_draw_quad(const RACE_EFFECT *node);
void effect_draw_line(const RACE_EFFECT *node);
void effects_update_and_draw(void);
void effects_draw_second_view(void);

typedef struct SURFACE_EMITTER
{
    uint8 owner;
    uint8 attachment;
    uint8 active;
    uint8 segment;
    uint8 width;
    uint8 target_alpha;
    uint8 alpha;
} SURFACE_EMITTER;

enum { TRAIL_CAPACITY = 80 };

typedef struct TRAIL_SEGMENT
{
    SVECTOR edge[4];
    uint8 flags, alpha;
    uint16 age;
    uint32 position[3], angle, dx, dz;
    sint32 next, previous;
} TRAIL_SEGMENT;

typedef struct SURFACE_EFFECTS
{
    SURFACE_EMITTER emitter[8];
    TRAIL_SEGMENT segments[TRAIL_CAPACITY];
    POLY_FT4 packets[TRAIL_CAPACITY][2];
    uint32 next_slot;
    uint32 wheel_bank;
} SURFACE_EFFECTS;

extern SURFACE_EFFECTS surface_effects;

void surface_trails_init(void);
void surface_update_trails(void);
void surface_draw_trails(void);
void vehicle_front_wheelspin(uint32 object, uint32 flags);
void vehicle_rear_wheelspin(uint32 object, uint32 flags);
uint32 surface_find_segment(void);

typedef struct CAR_PART_GEOMETRY
{
    SVECTOR edge[2][4];
    SVECTOR seam[2][2];
    SVECTOR hinge[2];
} CAR_PART_GEOMETRY;

typedef struct VEHICLE_PANEL_PACKETS
{
    POLY_FT4 first[2];
    POLY_FT4 second[2];
} VEHICLE_PANEL_PACKETS;

extern VEHICLE_PANEL_PACKETS vehicle_panel_packets[2][16];
extern CAR_PART_GEOMETRY car_part_geometry;

uint32 car_parts_init_geometry(void);

typedef struct CAR_PART_SOUND
{
    uint8 upper[2];
    uint8 lower[2];
} CAR_PART_SOUND;

extern CAR_PART_SOUND car_part_sounds[2];

uint32 car_parts_update_all(void);

typedef struct CAR_PART_SPEC
{
    sint16 half_width;
    sint16 origin_y;
    sint16 origin_z;
    sint16 height;
    sint16 depth;
    sint16 rest_angle;
    sint16 min_angle;
} CAR_PART_SPEC;

extern CAR_PART_SPEC car_part_specs[2];

void vehicle_read_geometry(const uint8 *source, uint32 source_bytes);

enum
{
    DAMAGE_UV_REGION_COUNT = 13,
    DAMAGE_UV_RECT_COUNT
};

typedef struct DAMAGE_UV_RECT
{
    uint8 left;
    uint8 top;
    uint8 right;
    uint8 bottom;
} DAMAGE_UV_RECT;

extern DAMAGE_UV_RECT damage_uv_rects[DAMAGE_UV_RECT_COUNT];

uint32 damage_hits_regions(uint32 mask, sint32 x, sint32 y, sint32 side);
sint32 damage_find_region(sint32 x, sint32 y, sint32 bank);

typedef struct WHEEL_TILE
{
    uint16 tpage, clut;
    uint8 u, v;
} WHEEL_TILE;

extern SVECTOR wheel_tread_vertices[16][18];
extern POLY_F4 wheel_tread_packets[2][16][4][8];
extern WHEEL_TILE wheel_tiles[4];
extern POLY_FT4 wheel_packets[2][16][4][2];
extern const SVECTOR wheel_normals[4];

void vehicle_init_wheel_packets(void);
void vehicle_draw_wheels(uint32 object_index);
void vehicle_draw_simple_wheels(uint32 player);

typedef struct WHEEL_GEOMETRY
{
    SVECTOR mount[4];
    sint16 radius;
    sint16 half_width;
} WHEEL_GEOMETRY;

extern WHEEL_GEOMETRY wheel_geometry;

void wheel_mesh_init(uint32 index, const WHEEL_GEOMETRY *wheel);

typedef struct VEHICLE_BOUNDS
{
    sint16 radius;
    sint16 lower_height;
    uint16 reserved; /* TODO Identify the loaded metadata halfword at offset136 */
} VEHICLE_BOUNDS;

extern VEHICLE_BOUNDS vehicle_bounds;

uint32 vehicle_update_bounds(MODEL_MESH model);

enum
{
    VEHICLE_COLLISION_POINT_COUNT = 8,
    VEHICLE_EFFECT_ORIGIN_COUNT = 4
};

extern SVECTOR vehicle_collision_points[VEHICLE_COLLISION_POINT_COUNT];
extern SVECTOR vehicle_effect_origins[VEHICLE_EFFECT_ORIGIN_COUNT];

#endif
