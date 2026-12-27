#ifndef GAME_MODEL_H
#define GAME_MODEL_H

#include "xport.h"

/* Three packed signed coordinates in the model resource header */
typedef struct MODEL_POINT
{
    sint32 x, y, z;
} MODEL_POINT;

typedef struct MODEL_HEADER
{
    uint32 signature;
    /* TODO: Close both halfword roles in the detail-selection word */
    uint32 lod_word;
    sint16 radius;
    sint16 renderer;
    sint16 ot_bias;
    uint16 vertex_count;
    MODEL_POINT pos;
    MODEL_POINT center;
    /* TODO: Establish the role of the original word at byte 40 */
    uint32 reserved;
    uint32 vertices_offset;
    uint32 groups_offset;
    uint32 packet_offset[2];
} MODEL_HEADER;

typedef struct MODEL_MESH
{
    uint8 *data;
    uint32 bytes;
} MODEL_MESH;

typedef char MODEL_POINT_SIZE_CHECK[sizeof(MODEL_POINT) == 12 ? 1 : -1];
typedef char MODEL_HEADER_SIZE_CHECK[sizeof(MODEL_HEADER) == 60 ? 1 : -1];

#endif
