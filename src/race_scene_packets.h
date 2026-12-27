#ifndef GAME_RACE_SCENE_PACKETS_H
#define GAME_RACE_SCENE_PACKETS_H
#include "game.h"

void scene_validate_packed(MODEL_MESH model);
void scene_draw_translated_mesh(MODEL_MESH model);
void scene_draw_detail(MODEL_MESH model);
void scene_draw_distant(MODEL_MESH model);
void scene_draw_transformed(MODEL_MESH model);
void scene_packet_far_core(MODEL_MESH model, sint32 dx, sint32 dy, sint32 dz);
void arena_draw_visible_model(MODEL_MESH object, sint32 maximum);

typedef struct SCENE_SUBDIVISION_RULE
{
    uint8 mode, rotation;
} SCENE_SUBDIVISION_RULE;

extern const SCENE_SUBDIVISION_RULE scene_triangle_rules[8];
extern const SCENE_SUBDIVISION_RULE scene_quad_rules[16];

typedef struct SceneSubdivisionVertex
{
    sint16 x, y, z, clip;
    uint32 color;
    sint16 depth, uv;
} SceneSubdivisionVertex;

typedef struct SceneSubdivisionHeader
{
    uint8 *ordering;
    uint32 color;
    uint16 tpage, clut;
} SceneSubdivisionHeader;

typedef struct SceneSubdivisionFace
{
    SceneSubdivisionVertex *vertices[4];
    sint16 edges[4];
} SceneSubdivisionFace;

uint32 scene_subdivide_ft3(SceneSubdivisionHeader *, SceneSubdivisionFace *, uint32);
uint32 scene_subdivide_ft4(SceneSubdivisionHeader *, SceneSubdivisionFace *, uint32);
uint32 scene_subdivide_gt3(SceneSubdivisionHeader *, SceneSubdivisionFace *, uint32);
uint32 scene_subdivide_gt4(SceneSubdivisionHeader *, SceneSubdivisionFace *, uint32);
void scene_load_subdivision_vertex(uint32 index, const SceneSubdivisionVertex *vertex);
uint32 scene_link_subdivision(void *packet, uint8 *ordering, uint32 depth, uint32 bytes);
uint32 scene_emit_ft3(const SceneSubdivisionHeader *, SceneSubdivisionVertex *const *);
uint32 scene_emit_ft4(const SceneSubdivisionHeader *, SceneSubdivisionVertex *const *);
uint32 scene_midpoint_ft(SceneSubdivisionVertex *, const SceneSubdivisionVertex *, const SceneSubdivisionVertex *);
uint32 scene_emit_gt3(const SceneSubdivisionHeader *, SceneSubdivisionVertex *const *);
uint32 scene_emit_gt4(const SceneSubdivisionHeader *, SceneSubdivisionVertex *const *);
uint32 scene_midpoint_gt(SceneSubdivisionVertex *, const SceneSubdivisionVertex *, const SceneSubdivisionVertex *);
#endif
