#include "race_scene_packets.h"

static void gt_child(SceneSubdivisionHeader *h, uint32 level, uint32 quad, SceneSubdivisionVertex *a, SceneSubdivisionVertex *b, SceneSubdivisionVertex *c, SceneSubdivisionVertex *d, sint16 e0, sint16 e1, sint16 e2, sint16 e3)
{
    SceneSubdivisionFace child = {
        {a,  b,  c,  d },
        {e0, e1, e2, e3}
    };
    if (quad)
        scene_subdivide_gt4(h, &child, level);
    else
        scene_subdivide_gt3(h, &child, level);
}

uint32 scene_subdivide_gt3(SceneSubdivisionHeader *h, SceneSubdivisionFace *f, uint32 level)
{
    FUNCTION_MARKER(0x80044B68, "SLUS_009.69");
    uint32 mask = 0, rotation, mode, i;
    SceneSubdivisionVertex midpoint[3], *a, *b, *c;
    sint16 e2, d0, d1, d2;
    if (f->vertices[0]->clip & f->vertices[1]->clip & f->vertices[2]->clip)
        return 0;
    ++level;
    if ((sint32)level < 3)
        for (i = 0; i < 3; ++i)
        {
            if (((sint32)((uint32)(f->vertices[i]->depth + f->vertices[(i + 1) % 3]->depth) * (uint32)f->edges[i])) < scene_packets.subdivision_threshold)
                mask |= 1u << i;
        }
    rotation = scene_triangle_rules[mask].rotation;
    if (rotation == 1 || rotation == 2)
    {
        SceneSubdivisionFace original = *f;
        for (i = 0; i < 3; ++i)
        {
            f->vertices[i] = original.vertices[(i + rotation) % 3];
            f->edges[i] = original.edges[(i + rotation) % 3];
        }
    }
    mode = scene_triangle_rules[mask].mode;
    if (!mode)
    {
        if ((sint32)level < 2)
            return 1;
        scene_emit_gt3(h, f->vertices);
        return 0;
    }
    if (mode > 3)
        return 0;
    a = f->vertices[0];
    b = f->vertices[1];
    c = f->vertices[2];
    scene_midpoint_gt(&midpoint[0], a, b);
    e2 = f->edges[2];
    d0 = (sint16)(f->edges[0] * 2);
    d1 = (sint16)(f->edges[1] * 2);
    d2 = (sint16)(e2 * 2);
    if (mode == 1)
    {
        gt_child(h, level, 0, a, &midpoint[0], c, 0, d0, e2, e2, 0);
        gt_child(h, level, 0, c, &midpoint[0], b, 0, e2, d0, f->edges[1], 0);
    }
    else
    {
        scene_midpoint_gt(&midpoint[1], b, c);
        if (mode == 2)
        {
            gt_child(h, level, 1, a, &midpoint[0], c, &midpoint[1], d0, d2, d1, e2);
            gt_child(h, level, 0, &midpoint[0], b, &midpoint[1], 0, d0, d1, d2, 0);
        }
        else
        {
            scene_midpoint_gt(&midpoint[2], c, a);
            gt_child(h, level, 1, c, &midpoint[2], &midpoint[1], &midpoint[0], d2, d0, d2, d1);
            gt_child(h, level, 0, a, &midpoint[0], &midpoint[2], 0, d0, d0, d2, 0);
            gt_child(h, level, 0, b, &midpoint[1], &midpoint[0], 0, d1, d2, d0, 0);
        }
    }
    return 0;
}

uint32 scene_subdivide_gt4(SceneSubdivisionHeader *h, SceneSubdivisionFace *f, uint32 level)
{
    FUNCTION_MARKER(0x80044F70, "SLUS_009.69");
    uint32 mask = 0, rotation, mode, i;
    const uint32 cycle[4] = {0, 1, 3, 2};
    SceneSubdivisionVertex m[5], *a, *b, *c, *d;
    sint16 e1, e2, e3, d0, d1, d2, d3;
    if (f->vertices[0]->clip & f->vertices[1]->clip & f->vertices[2]->clip & f->vertices[3]->clip)
        return 0;
    ++level;
    if ((sint32)level < 3)
        for (i = 0; i < 4; ++i)
        {
            if (((sint32)((uint32)(f->vertices[cycle[i]]->depth + f->vertices[cycle[i + 1 & 3]]->depth) * (uint32)f->edges[i])) < scene_packets.subdivision_threshold)
                mask |= 1u << i;
        }
    rotation = scene_quad_rules[mask].rotation;
    if (rotation > 0 && rotation < 4)
    {
        SceneSubdivisionFace original = *f;
        for (i = 0; i < 4; ++i)
        {
            f->vertices[cycle[i]] = original.vertices[cycle[i + rotation & 3]];
            f->edges[i] = original.edges[i + rotation & 3];
        }
    }
    mode = scene_quad_rules[mask].mode;
    if (!mode)
    {
        if ((sint32)level < 2)
            return 1;
        scene_emit_gt4(h, f->vertices);
        return 0;
    }
    if (mode > 5)
        return 0;
    a = f->vertices[0];
    b = f->vertices[1];
    c = f->vertices[2];
    d = f->vertices[3];
    scene_midpoint_gt(&m[0], a, b);
    e1 = f->edges[1];
    e2 = f->edges[2];
    e3 = f->edges[3];
    d0 = (sint16)(f->edges[0] * 2);
    d1 = (sint16)(e1 * 2);
    d2 = (sint16)(e2 * 2);
    d3 = (sint16)(e3 * 2);
    switch (mode)
    {
        case 1u:
            gt_child(h, level, 1, a, &m[0], c, d, d0, e1, e2, e3);
            gt_child(h, level, 0, &m[0], b, d, 0, d0, f->edges[1], e1, 0);
            break;
        case 2u:
            scene_midpoint_gt(&m[1], b, d);
            gt_child(h, level, 1, a, &m[0], c, &m[1], d0, d0, e3, e3);
            gt_child(h, level, 0, &m[0], b, &m[1], 0, d0, d1, d0, 0);
            gt_child(h, level, 0, &m[1], d, c, 0, d1, f->edges[2], e3, 0);
            break;
        case 3u:
            scene_midpoint_gt(&m[1], d, c);
            gt_child(h, level, 1, a, &m[0], c, &m[1], d0, e3, d2, e3);
            gt_child(h, level, 1, d, &m[1], b, &m[0], d2, e3, d0, f->edges[1]);
            break;
        case 4u:
            scene_midpoint_gt(&m[1], b, d);
            scene_midpoint_gt(&m[2], d, c);
            gt_child(h, level, 1, a, &m[0], c, &m[2], d0, e3, d2, e3);
            gt_child(h, level, 1, b, &m[1], &m[0], &m[2], d1, d2, e3, d0);
            gt_child(h, level, 0, &m[1], d, &m[2], 0, d1, d2, d2, 0);
            break;
        case 5u:
            scene_midpoint_gt(&m[1], b, d);
            scene_midpoint_gt(&m[2], d, c);
            scene_midpoint_gt(&m[3], c, a);
            scene_midpoint_gt(&m[4], &m[0], &m[2]);
            gt_child(h, level, 1, a, &m[0], &m[3], &m[4], d0, d1, d0, d3);
            gt_child(h, level, 1, b, &m[1], &m[0], &m[4], d1, d2, d1, d0);
            gt_child(h, level, 1, c, &m[3], &m[2], &m[4], d3, d0, d3, d2);
            gt_child(h, level, 1, d, &m[2], &m[1], &m[4], d2, d3, d2, d1);
            break;
    }
    return 0;
}
