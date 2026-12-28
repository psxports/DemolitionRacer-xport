#ifndef GAME_TRACK_H
#define GAME_TRACK_H

#include <stddef.h>

#include "psx.h"
#include "data.h"
#include "model.h"

enum
{
    CIRCUIT_ENTRY_CAPACITY = 377,
    CIRCUIT_SLOT_CAPACITY = 9
};

typedef struct CIRCUIT_SLOT
{
    STREAM_BUFFER buffer;
    sint16 section, track;
    uint8 state;
} CIRCUIT_SLOT;

typedef struct CIRCUIT_STREAM
{
    MODEL_MESH arena_models[CIRCUIT_ENTRY_CAPACITY];
    RNC_RECORD sections[CIRCUIT_ENTRY_CAPACITY];
    uint32 count, slot_count, distance;
    uint16 first[2], last[2];
    CIRCUIT_SLOT slots[2][CIRCUIT_SLOT_CAPACITY];
} CIRCUIT_STREAM;

extern CIRCUIT_STREAM circuit_stream;

void circuit_update_sections(uint32 port, sint32 track, sint32 progress);
MODEL_MESH circuit_model(const STREAM_BUFFER *section, uint32 index);
void circuit_draw_sections(uint32 port);
void arena_draw_models(void);

typedef struct TRACK_SURFACE
{
    sint16 grip, drag;
    uint8 trail_mode, color[3];
} TRACK_SURFACE;

extern const TRACK_SURFACE track_surfaces[32];

enum
{
    WALL_COLLISION_MASS = 1500000,
    PAIR_COLLISION_INERTIA = 500000
};

typedef struct TRACK_EDGE_RULE
{
    uint8 left_mask;
    uint8 right_mask;
    sint8 first_vertex_bias;
    sint8 second_vertex_bias;
    sint8 outer_first_bias;
    sint8 outer_second_bias;
} TRACK_EDGE_RULE;

extern const TRACK_EDGE_RULE track_edge_rules[256];

typedef struct TRACK_ARENA_SECTION
{
    sint32 x;
    sint32 z;
    sint32 angle;
} TRACK_ARENA_SECTION;

typedef struct TRACK_BRANCH
{
    uint16 first_section;
    uint16 last_section;
    uint16 mapped_section;
} TRACK_BRANCH;

/* six-byte branches between the 32-byte header and surface data at byte 224 */
enum
{
    TRACK_BRANCH_LIMIT = (224 - 32) / 6
};

typedef struct TRACK_VERTEX
{
    sint16 coord[3];
} TRACK_VERTEX;

typedef char TRACK_VERTEX_SIZE_CHECK[sizeof(TRACK_VERTEX) == 6 ? 1 : -1];

typedef struct TRACK_SECTION
{
    uint8 type, surface_row, reserved, lanes;
    uint16 first_vertex, second_vertex;
    sint16 link;
    uint16 reserved_word;
    uint32 origin[3];
} TRACK_SECTION;

typedef char TRACK_SECTION_SIZE_CHECK[sizeof(TRACK_SECTION) == 24 ? 1 : -1];

typedef struct TRACK_WORLD
{
    const uint8 *surfaces;
    uint32 surface_bytes;
    uint32 lap_period;
    uint32 section_count;
    TRACK_ARENA_SECTION *arena_sections;
    uint32 arena_section_count;
    TRACK_BRANCH branches[TRACK_BRANCH_LIMIT];
    uint32 branch_count;
    uint32 grid_spacing;
    uint32 grid_width;
    const sint16 *grid_heights;
    uint32 grid_samples;
    const TRACK_VERTEX *vertices;
    uint32 vertex_count;
    uint32 arena_last_section;
    TRACK_SECTION *sections;
} TRACK_WORLD;

extern TRACK_WORLD track_world;

const TRACK_SECTION *track_section(uint32 index);
void ai_lane_position(sint32 segment, uint32 lane, VECTOR *output, sint32 offset);
uint32 track_lateral_distance(uint32 track, uint32 along, uint32 baseline);
uint32 track_heading(uint32 track);
const TRACK_VERTEX *track_vertex(uint32 index);

typedef struct TRACK_LOCATION
{
    sint16 section;
    sint16 next_section;
    sint16 progress;
    sint16 max_progress;
    uint8 lane;
    uint8 reserved; /* TODO Identify byte nine in vehicle and object records */
} TRACK_LOCATION;

/* Temporary mapped object views retain the original ten-byte record */
typedef char TRACK_LOCATION_LAYOUT_CHECK[sizeof(TRACK_LOCATION) == 10 && offsetof(TRACK_LOCATION, section) == 0 && offsetof(TRACK_LOCATION, next_section) == 2 && offsetof(TRACK_LOCATION, progress) == 4 && offsetof(TRACK_LOCATION, max_progress) == 6 && offsetof(TRACK_LOCATION, lane) == 8 && offsetof(TRACK_LOCATION, reserved) == 9 ? 1 : -1];

typedef struct TRACK_SAMPLES
{
    TRACK_LOCATION location[8];
    sint32 height[8];
} TRACK_SAMPLES;

extern TRACK_SAMPLES track_samples;
extern TRACK_LOCATION vehicle_track[16];
extern TRACK_LOCATION vehicle_contacts[16][8];
typedef void (*VEHICLE_CONTACT_UPDATE)(uint32 player);
extern const uint8 vehicle_corner_zone[4];
extern const uint8 vehicle_landing_mask[16];
extern const sint8 vehicle_contact_order[2][8];

void vehicle_resolve_track_contacts(uint32 player, VEHICLE_CONTACT_UPDATE callback, const sint8 *wheels);

typedef struct GRID_SAMPLE
{
    sint32 cell_x;
    sint32 cell_z;
    /* Surface mode reuses x/z for world origins */
    sint32 x;
    sint32 z;
    sint32 height[2][2];
} GRID_SAMPLE;

typedef struct TRACK_GRID_WORKSPACE
{
    GRID_SAMPLE surface;
    GRID_SAMPLE normal;
    GRID_SAMPLE height;
} TRACK_GRID_WORKSPACE;

extern TRACK_GRID_WORKSPACE track_grid_workspace;

void track_grid_edges(const sint32 *position, GRID_SAMPLE *sample, VECTOR *left, VECTOR *right);

uint32 track_surface_type(const TRACK_LOCATION *state);
uint32 track_map_section(uint32 track);
sint32 track_unmap_section(uint32 track);
uint32 track_map_location(TRACK_LOCATION *location);
uint32 track_map_vehicles(void);
uint32 track_place(TRACK_LOCATION *location, sint32 *destination);
uint32 track_find(TRACK_LOCATION *state, const sint32 *position);
uint32 track_height(const TRACK_LOCATION *state, const sint32 *position, sint32 *height_output);
uint32 track_normal(const TRACK_LOCATION *state, const sint32 *position, sint16 *output);
uint32 track_surface(const TRACK_LOCATION *state, const sint32 *position, sint16 *normal_output, uint32 mode);

uint32 track_project_progress(uint32 track, const sint32 position[3]);

uint32 track_section_fraction(const TRACK_LOCATION *state, const sint32 *position);

#endif
