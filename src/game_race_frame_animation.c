#include "draft_signatures.h"

void effect_prepare_quad(const RACE_EFFECT *node)
{
    FUNCTION_MARKER(0x800A81F0u, "GAME.BIN");
    QUAD_FRAME *frame = node->detail.quad.frame;
    const TEXTURE_RECORD *texture;
    uint32 bank, u, v, right, bottom;
    if (race_effects.generation != (uint32)(sint32)frame->generation)
        frame->texture = texture_lookup(frame->name);
    texture = frame->texture;
    u = texture->u;
    v = texture->v;
    right = u + texture->w - 1u;
    bottom = v + texture->h - 1u;
    for (bank = 0; bank < 2u; ++bank)
    {
        POLY_FT4 *packet = &node->packets[bank];
        setPolyFT4(packet);
        setSemiTrans(packet, 1);
        setRGB0(packet, node->color[0], node->color[1], node->color[2]);
        setUV4(packet, u, v, right, v, u, bottom, right, bottom);
        packet->p[0].attr = texture->clut;
        packet->p[1].attr = (uint16)((texture->tpage & 0xFF9Fu) | ((frame->blend & 3u) << 5));
    }
}

static sint16 animation_coordinate(uint32 value, uint32 camera)
{
    if ((sint32)value < 0)
        value += 255u;
    return (sint16)((uint32)((sint32)value >> 8) - camera);
}

void effect_draw_line(const RACE_EFFECT *node)
{
    FUNCTION_MARKER(0x800A8DD8u, "GAME.BIN");
    LINE_G2 *packet = &node->detail.line.packets[frame_state.buffer_index];
    uint32 axis;
    SVECTOR first, second;
    sint32 screen, flags, depth;
    sint16 a[3], b[3];
    for (axis = 0u; axis < 3u; ++axis)
    {
        a[axis] = animation_coordinate(node->position[axis], (uint32)geometry.view_rot.t[axis]);
    }
    first.vx = a[0];
    first.vy = a[1];
    first.vz = a[2];
    first.pad = 0;
    gte_project_full_depth(&first, &screen, &flags);
    for (axis = 0u; axis < 3u; ++axis)
    {
        b[axis] = animation_coordinate(node->detail.line.previous_position[axis], (uint32)geometry.view_rot.t[axis]);
    }
    second.vx = b[0];
    second.vy = b[1];
    second.vz = b[2];
    second.pad = 0;
    if ((uint32)flags & 0x01C66000u)
        return;
    packet->p[0].xy.x = (sint16)screen;
    packet->p[0].xy.y = (sint16)((uint32)screen >> 16);
    depth = gte_project_full_depth(&second, &screen, &flags);
    if ((uint32)flags & 0x01C66000u)
        return;
    packet->p[1].xy.x = (sint16)screen;
    packet->p[1].xy.y = (sint16)((uint32)screen >> 16);
    depth >>= 2;
    if (depth <= 0 || depth >= (sint32)frame_state.ot_entries)
        return;
    AddPrim(frame_state.current->ot + depth, packet);
}
