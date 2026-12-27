#include "game.h"
#include "race_scene_packets.h"

uint32 scene_emit_ft3(const SceneSubdivisionHeader *header, SceneSubdivisionVertex *const *vertices)
{
    FUNCTION_MARKER(0x80051BC0, "SLUS_009.69");
    POLY_FT3 *packet;
    uint32 depth;
    scene_load_subdivision_vertex(1, vertices[1]);
    scene_load_subdivision_vertex(2, vertices[2]);
    scene_load_subdivision_vertex(0, vertices[0]);
    packet = (POLY_FT3 *)scene_packets.cursor;
    XASSERT(scene_packets.capacity >= sizeof(*packet) && (uintptr)packet - (uintptr)scene_packets.bank[frame_state.buffer_index] <= scene_packets.capacity - sizeof(*packet));
    xport_gte_execute(0x280030);
    packet->p[1].uv.uv = vertices[1]->uv;
    packet->p[0].attr = header->clut;
    packet->rgbc.rgbc = header->color | 0x24000000;
    packet->p[0].xy.xy = xport_gte_read_data(12);
    packet->p[1].xy.xy = xport_gte_read_data(13);
    packet->p[2].xy.xy = xport_gte_read_data(14);
    packet->p[0].uv.uv = vertices[0]->uv;
    xport_gte_execute(0x158002D);
    packet->p[1].attr = header->tpage;
    packet->p[2].uv.uv = vertices[2]->uv;
    depth = xport_gte_read_data(7);
    if ((sint32)depth <= 0)
        return gpu_packet_link((uintptr)header->ordering);
    return scene_link_subdivision(packet, header->ordering, depth, sizeof(*packet));
}

uint32 scene_emit_ft4(const SceneSubdivisionHeader *header, SceneSubdivisionVertex *const *vertices)
{
    FUNCTION_MARKER(0x80051C90, "SLUS_009.69");
    POLY_FT4 *packet;
    uint32 depth;
    scene_load_subdivision_vertex(1, vertices[1]);
    scene_load_subdivision_vertex(2, vertices[2]);
    scene_load_subdivision_vertex(0, vertices[0]);
    packet = (POLY_FT4 *)scene_packets.cursor;
    XASSERT(scene_packets.capacity >= sizeof(*packet) && (uintptr)packet - (uintptr)scene_packets.bank[frame_state.buffer_index] <= scene_packets.capacity - sizeof(*packet));
    xport_gte_execute(0x280030);
    packet->p[1].uv.uv = vertices[1]->uv;
    packet->p[0].attr = header->clut;
    packet->rgbc.rgbc = header->color | 0x2C000000;
    packet->p[0].xy.xy = xport_gte_read_data(12);
    packet->p[1].xy.xy = xport_gte_read_data(13);
    packet->p[2].xy.xy = xport_gte_read_data(14);
    scene_load_subdivision_vertex(0, vertices[3]);
    xport_gte_execute(0x180001);
    packet->p[0].uv.uv = vertices[0]->uv;
    packet->p[1].attr = header->tpage;
    packet->p[2].uv.uv = vertices[2]->uv;
    packet->p[3].uv.uv = vertices[3]->uv;
    xport_gte_execute(0x168002E);
    depth = xport_gte_read_data(7);
    if ((sint32)depth <= 0)
        return gpu_packet_link((uintptr)header->ordering);
    packet->p[3].xy.xy = xport_gte_read_data(14);
    return scene_link_subdivision(packet, header->ordering, depth, sizeof(*packet));
}

uint32 scene_midpoint_ft(SceneSubdivisionVertex *output, const SceneSubdivisionVertex *left, const SceneSubdivisionVertex *right)
{
    FUNCTION_MARKER(0x80051F60, "SLUS_009.69");
    sint16 x = (sint16)((left->x + right->x) >> 1);
    sint16 y = (sint16)((left->y + right->y) >> 1);
    sint16 z = (sint16)((left->z + right->z) >> 1);
    uint32 screen, clip, u;
    sint32 sx, sy, height;
    xport_gte_write_data(0, (uint16)x | (uint32)(uint16)y << 16);
    xport_gte_write_data(1, z);
    output->x = x;
    output->y = y;
    output->z = z;
    xport_gte_execute(0x180001);
    u = ((uint16)left->uv & 255) + ((uint16)right->uv & 255);
    output->depth = (sint16)((left->depth + right->depth) >> 1);
    output->uv = (sint16)(u >> 1 | ((uint32)(((uint16)left->uv >> 8) + ((uint16)right->uv >> 8)) >> 1) << 8);
    screen = xport_gte_read_data(14);
    sx = (sint16)screen;
    sy = (sint16)(screen >> 16);
    height = frame_state.viewport_height;
    clip = sx < 0 ? 1 : 0;
    if (sx >= ((sint32)frame_state.viewport_width))
        clip |= 2;
    if (sy < 0)
        clip |= 4;
    if (sy >= height)
        clip |= 8;
    output->clip = (sint16)clip;
    return sy < height;
}
