#include "game.h"
#include "race_scene_packets.h"

uint32 scene_emit_gt3(const SceneSubdivisionHeader *header, SceneSubdivisionVertex *const *vertices)
{
    FUNCTION_MARKER(0x80051D7C, "SLUS_009.69");
    POLY_GT3 *packet;
    uint32 depth;
    scene_load_subdivision_vertex(1, vertices[1]);
    scene_load_subdivision_vertex(2, vertices[2]);
    scene_load_subdivision_vertex(0, vertices[0]);
    packet = (POLY_GT3 *)scene_packets.cursor;
    XASSERT(scene_packets.capacity >= sizeof(*packet) && (uintptr)packet - (uintptr)scene_packets.bank[frame_state.buffer_index] <= scene_packets.capacity - sizeof(*packet));
    xport_gte_execute(0x280030);
    packet->p[1].uv.uv = vertices[1]->uv;
    packet->p[0].attr = header->clut;
    packet->p[0].uv.uv = vertices[0]->uv;
    packet->p[1].attr = header->tpage;
    packet->p[0].rgbc.rgbc = vertices[0]->color | 0x34000000;
    packet->p[1].rgbc.rgbc = vertices[1]->color;
    packet->p[0].xy.xy = xport_gte_read_data(12);
    packet->p[1].xy.xy = xport_gte_read_data(13);
    packet->p[2].xy.xy = xport_gte_read_data(14);
    packet->p[2].rgbc.rgbc = vertices[2]->color;
    xport_gte_execute(0x158002D);
    packet->p[2].uv.uv = vertices[2]->uv;
    depth = xport_gte_read_data(7);
    if ((sint32)depth <= 0)
        return gpu_packet_link((uintptr)header->ordering);
    return scene_link_subdivision(packet, header->ordering, depth, sizeof(*packet));
}

uint32 scene_emit_gt4(const SceneSubdivisionHeader *header, SceneSubdivisionVertex *const *vertices)
{
    FUNCTION_MARKER(0x80051E5C, "SLUS_009.69");
    POLY_GT4 *packet;
    uint32 depth;
    scene_load_subdivision_vertex(1, vertices[1]);
    scene_load_subdivision_vertex(2, vertices[2]);
    scene_load_subdivision_vertex(0, vertices[0]);
    packet = (POLY_GT4 *)scene_packets.cursor;
    XASSERT(scene_packets.capacity >= sizeof(*packet) && (uintptr)packet - (uintptr)scene_packets.bank[frame_state.buffer_index] <= scene_packets.capacity - sizeof(*packet));
    xport_gte_execute(0x280030);
    packet->p[1].uv.uv = vertices[1]->uv;
    packet->p[0].attr = header->clut;
    packet->p[0].rgbc.rgbc = vertices[0]->color | 0x3C000000;
    packet->p[1].rgbc.rgbc = vertices[1]->color;
    packet->p[2].rgbc.rgbc = vertices[2]->color;
    packet->p[3].rgbc.rgbc = vertices[3]->color;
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

uint32 scene_midpoint_gt(SceneSubdivisionVertex *output, const SceneSubdivisionVertex *left, const SceneSubdivisionVertex *right)
{
    FUNCTION_MARKER(0x8005203C, "SLUS_009.69");
    uint8 *destination = (uint8 *)&output->color;
    const uint8 *a = (const uint8 *)&left->color;
    const uint8 *b = (const uint8 *)&right->color;
    uint32 green = ((uint32)a[1] + b[1]) >> 1;
    destination[0] = (uint8)(((uint32)a[0] + b[0]) >> 1);
    destination[1] = (uint8)green;
    destination[2] = (uint8)(((uint32)a[2] + b[2]) >> 1);
    destination[3] = b[3];
    /* Remaining midpoint instructions are identical to the FT leaf */
    return scene_midpoint_ft(output, left, right);
}
