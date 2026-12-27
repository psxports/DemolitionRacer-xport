#include "game.h"
#include <stdlib.h>
#include <string.h>

enum
{
    DEFORM_GROUPS = 13,
    DEFORM_VERTICES = 300,
    DEFORM_LINKS = 4095
};

typedef struct DEFORM_RECORD
{
    sint16 x, y, z;
    uint16 vertex;
} DEFORM_RECORD;

typedef char DEFORM_RECORD_SIZE_CHECK[sizeof(DEFORM_RECORD) == 8 ? 1 : -1];

typedef struct DEFORM_LINK
{
    struct DEFORM_LINK *next;
    SVECTOR delta;
    sint16 origin[3];
    uint16 vertex;
    uint8 region;
} DEFORM_LINK;

typedef struct DEFORM_MODEL
{
    DEFORM_LINK *heads[DEFORM_VERTICES];
    DEFORM_LINK links[DEFORM_LINKS];
    uint32 group_start[DEFORM_GROUPS + 1];
    uint32 vertex_count;
} DEFORM_MODEL;

static DEFORM_MODEL deformation[2];

void vehicle_build_deformation(const VEHICLE_ASSET *asset, uint32 side, MODEL_MESH model)
{
    DEFORM_MODEL *shape = &deformation[side];
    uint32 model_bytes = model.bytes;
    uint32 group, count = 0;
    const MODEL_HEADER *header = (const MODEL_HEADER *)model.data;
    XASSERT(model_bytes >= sizeof(*header));
    shape->vertex_count = header->vertex_count;
    XASSERT(shape->vertex_count < DEFORM_VERTICES && header->vertices_offset <= model_bytes && shape->vertex_count * sizeof(SVECTOR) <= model_bytes - header->vertices_offset);
    const SVECTOR *vertices = (const SVECTOR *)(model.data + header->vertices_offset);
    memset(shape->heads, 0, sizeof(shape->heads));
    for (group = 0; group < DEFORM_GROUPS; ++group)
    {
        uint32 index = side * DEFORM_GROUPS + group;
        const uint8 *input = asset->deformation[index];
        const uint8 *end = asset->deformation[index + 1];
        XASSERT(end >= input && !((end - input) % sizeof(DEFORM_RECORD)) && (end - input) / sizeof(DEFORM_RECORD) <= DEFORM_LINKS - count);
        shape->group_start[group] = count;
        while (input < end)
        {
            DEFORM_LINK *link = &shape->links[count++];
            DEFORM_LINK *head;
            DEFORM_RECORD record;
            memcpy(&record, input, sizeof(record));
            link->region = (uint8)group;
            link->vertex = record.vertex;
            XASSERT(link->vertex < shape->vertex_count);
            const SVECTOR *vertex = &vertices[link->vertex];
            link->origin[0] = vertex->vx;
            link->origin[1] = vertex->vy;
            link->origin[2] = vertex->vz;
            link->delta.vx = record.x;
            link->delta.vy = record.y;
            link->delta.vz = record.z;
            link->delta.pad = 0;
            head = shape->heads[link->vertex];
            if (head)
            {
                link->next = head->next;
                head->next = link;
            }
            else
            {
                shape->heads[link->vertex] = link;
                link->next = link;
            }
            input += sizeof(record);
        }
    }
    shape->group_start[DEFORM_GROUPS] = count;
}

static void deform_vertex(const DEFORM_LINK *first, SVECTOR *vertices, const sint16 *weights)
{
    const DEFORM_LINK *link;
    VECTOR accumulated;
    SVECTOR *destination = vertices + first->vertex;
    gte_gpf0(&first->delta, weights[first->region], &accumulated);
    for (link = first->next; link != first; link = link->next)
    {
        gte_gpl0(&link->delta, weights[link->region], &accumulated);
    }
    destination->vx = (sint16)(first->origin[0] + (accumulated.vx >> 10));
    destination->vy = (sint16)(first->origin[1] + (accumulated.vy >> 10));
    destination->vz = (sint16)(first->origin[2] + (accumulated.vz >> 10));
}

void vehicle_deform_group(uint32 side, uint32 group, SVECTOR *vertices, const sint16 *weights)
{
    FUNCTION_MARKER(0x800351B8, "SLUS_009.69");
    const DEFORM_MODEL *shape = &deformation[side];
    uint32 index;
    for (index = shape->group_start[group]; index < shape->group_start[group + 1]; ++index)
    {
        deform_vertex(&shape->links[index], vertices, weights);
    }
}

void vehicle_deform_model(uint32 side, SVECTOR *vertices, const sint16 *weights)
{
    FUNCTION_MARKER(0x80035308, "SLUS_009.69");
    const DEFORM_MODEL *shape = &deformation[side];
    uint32 index;
    for (index = 0; index < shape->vertex_count; ++index)
    {
        if (shape->heads[index])
            deform_vertex(shape->heads[index], vertices, weights);
    }
}
