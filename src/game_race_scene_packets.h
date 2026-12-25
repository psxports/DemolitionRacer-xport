#ifndef DR_SCENE_PACKETS_H
#define DR_SCENE_PACKETS_H
#include "draft_signatures.h"

void scene_validate_packed(MODEL_MESH model);
void scene_draw_translated_mesh(MODEL_MESH model);
void scene_draw_detail(MODEL_MESH model);
void scene_draw_distant(MODEL_MESH model);
void scene_draw_transformed(MODEL_MESH model);
void scene_packet_far_core(MODEL_MESH model, sint32 dx, sint32 dy, sint32 dz);
void arena_draw_visible_model(MODEL_MESH object, sint32 maximum);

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

uint32 scene_80044024(SceneSubdivisionHeader *, SceneSubdivisionFace *, uint32);
uint32 scene_8004442C(SceneSubdivisionHeader *, SceneSubdivisionFace *, uint32);
uint32 scene_80051BC0(const SceneSubdivisionHeader *, SceneSubdivisionVertex *const *);
uint32 scene_80051C90(const SceneSubdivisionHeader *, SceneSubdivisionVertex *const *);
uint32 scene_80051F60(SceneSubdivisionVertex *, const SceneSubdivisionVertex *, const SceneSubdivisionVertex *);
uint32 scene_80051D7C(const SceneSubdivisionHeader *, SceneSubdivisionVertex *const *);
uint32 scene_80051E5C(const SceneSubdivisionHeader *, SceneSubdivisionVertex *const *);
uint32 scene_8005203C(SceneSubdivisionVertex *, const SceneSubdivisionVertex *, const SceneSubdivisionVertex *);
#endif
