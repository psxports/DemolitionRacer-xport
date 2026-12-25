#include "draft_signatures.h"
#include <stdlib.h>
#include <string.h>

enum
{
    DEFORM_GROUPS = 13,
    DEFORM_VERTICES = 300,
    DEFORM_LINKS = 4095
};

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

void vehicle_clear_deformation(void)
{
    memset(deformation, 0, sizeof(deformation));
}

static void invalid_deformation(void)
{
    xport_message_error("Demolition Racer: vehicle data", "Invalid deformation records");
    abort();
}

void vehicle_build_deformation(const VEHICLE_ASSET *asset, uint32 side, MODEL_MESH model)
{
    DEFORM_MODEL *shape = &deformation[side];
    uint32 model_bytes = model.bytes;
    uint32 group, count = 0u, vertex_offset;
    const uint8 *vertices;
    const uint8 *mesh;
    if (model_bytes < 60u)
        invalid_deformation();
    mesh = model.data;
    shape->vertex_count = xport_load_le16(mesh + 14u);
    vertex_offset = xport_load_le32(mesh + 44u);
    if (shape->vertex_count >= DEFORM_VERTICES || vertex_offset > model_bytes ||
        shape->vertex_count * 8u > model_bytes - vertex_offset)
        invalid_deformation();
    vertices = mesh + vertex_offset;
    memset(shape->heads, 0, sizeof(shape->heads));
    for (group = 0u; group < DEFORM_GROUPS; ++group)
    {
        uint32 index = side * DEFORM_GROUPS + group;
        const uint8 *input = asset->deformation[index];
        const uint8 *end = asset->deformation[index + 1u];
        if (end < input || (end - input) % 8u || (end - input) / 8u > DEFORM_LINKS - count)
            invalid_deformation();
        shape->group_start[group] = count;
        while (input < end)
        {
            DEFORM_LINK *link = &shape->links[count++];
            DEFORM_LINK *head;
            const uint8 *vertex;
            link->region = (uint8)group;
            link->vertex = xport_load_le16(input + 6u);
            if (link->vertex >= shape->vertex_count)
                invalid_deformation();
            vertex = vertices + link->vertex * 8u;
            link->origin[0] = (sint16)xport_load_le16(vertex);
            link->origin[1] = (sint16)xport_load_le16(vertex + 2u);
            link->origin[2] = (sint16)xport_load_le16(vertex + 4u);
            link->delta.vx = (sint16)xport_load_le16(input);
            link->delta.vy = (sint16)xport_load_le16(input + 2u);
            link->delta.vz = (sint16)xport_load_le16(input + 4u);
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
            input += 8u;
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
    FUNCTION_MARKER(0x800351B8u, "SLUS_009.69");
    const DEFORM_MODEL *shape = &deformation[side];
    uint32 index;
    for (index = shape->group_start[group]; index < shape->group_start[group + 1u]; ++index)
    {
        deform_vertex(&shape->links[index], vertices, weights);
    }
}

void vehicle_deform_model(uint32 side, SVECTOR *vertices, const sint16 *weights)
{
    FUNCTION_MARKER(0x80035308u, "SLUS_009.69");
    const DEFORM_MODEL *shape = &deformation[side];
    uint32 index;
    for (index = 0u; index < shape->vertex_count; ++index)
    {
        if (shape->heads[index])
            deform_vertex(shape->heads[index], vertices, weights);
    }
}
