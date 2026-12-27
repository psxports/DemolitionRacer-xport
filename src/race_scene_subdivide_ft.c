#include "race_scene_packets.h"

static sint16 twice(sint16 x)
{
    return (sint16)(x * 2u);
}

static void face_set(SceneSubdivisionFace *f, SceneSubdivisionVertex *a, SceneSubdivisionVertex *b, SceneSubdivisionVertex *c, SceneSubdivisionVertex *d, sint16 e0, sint16 e1, sint16 e2, sint16 e3)
{
    f->vertices[0] = a;
    f->vertices[1] = b;
    f->vertices[2] = c;
    f->vertices[3] = d;
    f->edges[0] = e0;
    f->edges[1] = e1;
    f->edges[2] = e2;
    f->edges[3] = e3;
}

static int edge_near(SceneSubdivisionVertex *a, SceneSubdivisionVertex *b, sint16 edge)
{
    return (sint32)(((uint32)a->depth + (uint32)b->depth) * (uint32)edge) < scene_packets.subdivision_threshold;
}

uint32 scene_subdivide_ft3(SceneSubdivisionHeader *h, SceneSubdivisionFace *f, uint32 level)
{
    FUNCTION_MARKER(0x80044024, "SLUS_009.69");
    uint32 mask = 0, rotation, type, n = level + 1;
    SceneSubdivisionFace c;
    SceneSubdivisionVertex a, b, d;
    sint16 e0, e1, e2;
    SceneSubdivisionFace old;
    if ((uint16)(f->vertices[0]->clip & f->vertices[1]->clip & f->vertices[2]->clip))
        return 0;
    if ((sint32)n < 3)
    {
        if (edge_near(f->vertices[0], f->vertices[1], f->edges[0]))
            mask |= 1;
        if (edge_near(f->vertices[1], f->vertices[2], f->edges[1]))
            mask |= 2;
        if (edge_near(f->vertices[2], f->vertices[0], f->edges[2]))
            mask |= 4;
    }
    rotation = scene_triangle_rules[mask].rotation;
    old = *f;
    if (rotation == 1)
        face_set(f, old.vertices[1], old.vertices[2], old.vertices[0], 0, old.edges[1], old.edges[2], old.edges[0], 0);
    else if (rotation == 2)
        face_set(f, old.vertices[2], old.vertices[0], old.vertices[1], 0, old.edges[2], old.edges[0], old.edges[1], 0);
    type = scene_triangle_rules[mask].mode;
    if (type == 0)
    {
        if ((sint32)n < 2)
            return 1;
        scene_emit_ft3(h, f->vertices);
        return 0;
    }
    if (type > 3)
        return 0;
    scene_midpoint_ft(&a, f->vertices[0], f->vertices[1]);
    if (type == 1)
    {
        e0 = twice(f->edges[0]);
        e2 = f->edges[2];
        face_set(&c, f->vertices[0], &a, f->vertices[2], 0, e0, e2, f->edges[2], 0);
        scene_subdivide_ft3(h, &c, n);
        face_set(&c, f->vertices[2], &a, f->vertices[1], 0, e2, e0, f->edges[1], 0);
        scene_subdivide_ft3(h, &c, n);
        return 0;
    }
    scene_midpoint_ft(&b, f->vertices[1], f->vertices[2]);
    if (type == 3)
        scene_midpoint_ft(&d, f->vertices[2], f->vertices[0]);
    e0 = twice(f->edges[0]);
    e1 = twice(f->edges[1]);
    e2 = twice(f->edges[2]);
    if (type == 2)
    {
        face_set(&c, f->vertices[0], &a, f->vertices[2], &b, e0, e2, e1, f->edges[2]);
        scene_subdivide_ft4(h, &c, n);
        face_set(&c, &a, f->vertices[1], &b, 0, e0, e1, e2, 0);
        scene_subdivide_ft3(h, &c, n);
    }
    else
    {
        face_set(&c, f->vertices[2], &d, &b, &a, e2, e0, e2, e1);
        scene_subdivide_ft4(h, &c, n);
        face_set(&c, f->vertices[0], &a, &d, 0, e0, e0, e2, 0);
        scene_subdivide_ft3(h, &c, n);
        face_set(&c, f->vertices[1], &b, &a, 0, e1, e2, e0, 0);
        scene_subdivide_ft3(h, &c, n);
    }
    return 0;
}

uint32 scene_subdivide_ft4(SceneSubdivisionHeader *h, SceneSubdivisionFace *f, uint32 level)
{
    FUNCTION_MARKER(0x8004442C, "SLUS_009.69");
    uint32 mask = 0, rotation, type, n = level + 1;
    SceneSubdivisionFace c, old;
    SceneSubdivisionVertex a, b, d, e, g;
    sint16 e0, e1, e2, e3;
    if ((uint16)(f->vertices[0]->clip & f->vertices[1]->clip & f->vertices[2]->clip & f->vertices[3]->clip))
        return 0;
    if ((sint32)n < 3)
    {
        if (edge_near(f->vertices[0], f->vertices[1], f->edges[0]))
            mask |= 1;
        if (edge_near(f->vertices[1], f->vertices[3], f->edges[1]))
            mask |= 2;
        if (edge_near(f->vertices[3], f->vertices[2], f->edges[2]))
            mask |= 4;
        if (edge_near(f->vertices[2], f->vertices[0], f->edges[3]))
            mask |= 8;
    }
    rotation = scene_quad_rules[mask].rotation;
    old = *f;
    if (rotation == 1)
        face_set(f, old.vertices[1], old.vertices[3], old.vertices[0], old.vertices[2], old.edges[1], old.edges[2], old.edges[3], old.edges[0]);
    else if (rotation == 2)
        face_set(f, old.vertices[3], old.vertices[2], old.vertices[1], old.vertices[0], old.edges[2], old.edges[3], old.edges[0], old.edges[1]);
    else if (rotation == 3)
        face_set(f, old.vertices[2], old.vertices[0], old.vertices[3], old.vertices[1], old.edges[3], old.edges[0], old.edges[1], old.edges[2]);
    type = scene_quad_rules[mask].mode;
    if (type == 0)
    {
        if ((sint32)n < 2)
            return 1;
        scene_emit_ft4(h, f->vertices);
        return 0;
    }
    if (type > 5)
        return 0;
    scene_midpoint_ft(&a, f->vertices[0], f->vertices[1]);
    if (type == 1)
    {
        e1 = f->edges[1];
        e0 = twice(f->edges[0]);
        face_set(&c, f->vertices[0], &a, f->vertices[2], f->vertices[3], e0, e1, f->edges[2], f->edges[3]);
        scene_subdivide_ft4(h, &c, n);
        face_set(&c, &a, f->vertices[1], f->vertices[3], 0, e0, f->edges[1], e1, 0);
        scene_subdivide_ft3(h, &c, n);
        return 0;
    }
    if (type == 3)
        scene_midpoint_ft(&b, f->vertices[3], f->vertices[2]);
    else
        scene_midpoint_ft(&b, f->vertices[1], f->vertices[3]);
    if (type >= 4)
        scene_midpoint_ft(&d, f->vertices[3], f->vertices[2]);
    if (type == 5)
    {
        scene_midpoint_ft(&e, f->vertices[2], f->vertices[0]);
        scene_midpoint_ft(&g, &a, &d);
    }
    e0 = twice(f->edges[0]);
    e1 = twice(f->edges[1]);
    e2 = twice(f->edges[2]);
    e3 = f->edges[3];
    if (type == 2)
    {
        face_set(&c, f->vertices[0], &a, f->vertices[2], &b, e0, e0, e3, f->edges[3]);
        scene_subdivide_ft4(h, &c, n);
        face_set(&c, &a, f->vertices[1], &b, 0, e0, e1, e0, 0);
        scene_subdivide_ft3(h, &c, n);
        face_set(&c, &b, f->vertices[3], f->vertices[2], 0, e1, f->edges[2], e3, 0);
        scene_subdivide_ft3(h, &c, n);
    }
    else if (type == 3)
    {
        face_set(&c, f->vertices[0], &a, f->vertices[2], &b, e0, e3, e2, f->edges[3]);
        scene_subdivide_ft4(h, &c, n);
        face_set(&c, f->vertices[3], &b, f->vertices[1], &a, e2, e3, e0, f->edges[1]);
        scene_subdivide_ft4(h, &c, n);
    }
    else if (type == 4)
    {
        face_set(&c, f->vertices[0], &a, f->vertices[2], &d, e0, e3, e2, f->edges[3]);
        scene_subdivide_ft4(h, &c, n);
        face_set(&c, f->vertices[1], &b, &a, &d, e1, e2, e3, e0);
        scene_subdivide_ft4(h, &c, n);
        face_set(&c, &b, f->vertices[3], &d, 0, e1, e2, e2, 0);
        scene_subdivide_ft3(h, &c, n);
    }
    else
    {
        e3 = twice(e3);
        face_set(&c, f->vertices[0], &a, &e, &g, e0, e1, e0, e3);
        scene_subdivide_ft4(h, &c, n);
        face_set(&c, f->vertices[1], &b, &a, &g, e1, e2, e1, e0);
        scene_subdivide_ft4(h, &c, n);
        face_set(&c, f->vertices[2], &e, &d, &g, e3, e0, e3, e2);
        scene_subdivide_ft4(h, &c, n);
        face_set(&c, f->vertices[3], &d, &b, &g, e2, e3, e2, e1);
        scene_subdivide_ft4(h, &c, n);
    }
    return 0;
}
