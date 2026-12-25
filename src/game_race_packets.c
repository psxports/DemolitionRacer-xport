#include "draft_signatures.h"
#include "psx_gpu.h"
#include <stdlib.h>
#include <string.h>

/* Original JR RA and NOP leaf */
void game_800B3630(void)
{
}

void game_800BB4FC(void)
{
    uint32 i;
    for (i = 0; i < 5u; ++i)
        memset(psx_addr(0x800C8930u + i * 36u, 36u), 0, 36u);
    w_u16(0x800C89E4u, 0u);
}

EFFECT_POOL race_effects;

void effects_init(void)
{
    FUNCTION_MARKER(0x800A7CA8u, "GAME.BIN");
    uint32 i;
    if (sizeof(POLY_FT4) != 40u || sizeof(LINE_G2) != 20u ||
        !gpu_register_packet_range(race_effects.sprites, sizeof(race_effects.sprites)) ||
        !gpu_register_packet_range(race_effects.lines, sizeof(race_effects.lines)))
        abort();
    race_effects.active = NULL;
    race_effects.available = race_effects.nodes;
    race_effects.active_count = 0u;
    race_effects.free_count = RACE_EFFECT_CAPACITY;
    memset(race_effects.lights, 0, sizeof(race_effects.lights));
    memset(race_effects.following, 0, sizeof(race_effects.following));
    for (i = 0; i < RACE_EFFECT_CAPACITY; ++i)
    {
        RACE_EFFECT *node = &race_effects.nodes[i];
        node->packets = race_effects.sprites[i];
        node->previous = NULL;
        node->next = i + 1u < RACE_EFFECT_CAPACITY ? node + 1 : NULL;
    }
    ++race_effects.generation;
}

RACE_EFFECT *effect_acquire(uint8 kind, uint16 lifetime)
{
    RACE_EFFECT *node = race_effects.available;
    if (!node)
        return NULL;
    race_effects.available = node->next;
    node->previous = NULL;
    node->next = race_effects.active;
    if (node->next)
        node->next->previous = node;
    race_effects.active = node;
    ++race_effects.active_count;
    --race_effects.free_count;
    if (kind == 5u)
        node->detail.line.packets = race_effects.lines[node - race_effects.nodes];
    node->kind = kind;
    node->lifetime = lifetime;
    node->flags = 0u;
    return node;
}

void effect_release(RACE_EFFECT *node)
{
    if (node->previous)
        node->previous->next = node->next;
    else
        race_effects.active = node->next;
    if (node->next)
        node->next->previous = node->previous;
    node->previous = NULL;
    node->next = race_effects.available;
    race_effects.available = node;
    --race_effects.active_count;
    ++race_effects.free_count;
}

COLLISION_GRID collision_grid;

void collision_grid_init(void)
{
    FUNCTION_MARKER(0x800910F0u, "GAME.BIN");
    uint32 i;
    memset(collision_grid.entries, 0, sizeof(collision_grid.entries));
    memset(collision_grid.heads, 255, sizeof(collision_grid.heads));
    collision_grid.object_base = race_config.vehicle_count;
    collision_grid.count = collision_grid.object_base + SCENE_OBJECT_CAPACITY;
    XASSERT(collision_grid.count <= COLLISION_ENTRIES);
    if (collision_grid.object_base > COLLISION_ENTRIES - SCENE_OBJECT_CAPACITY)
        abort();
    for (i = 0; i < collision_grid.count; ++i)
    {
        collision_grid.entries[i].is_object = (uint8)(i >= collision_grid.object_base);
        collision_grid.entries[i].next = 255u;
    }
}

void surface_trails_init(void)
{
    FUNCTION_MARKER(0x800B0068u, "GAME.BIN");
    const TEXTURE_RECORD *texture = texture_lookup("Skid01");
    uint32 i, bank, u = texture->u, v = texture->v;
    uint32 right = u + texture->w - 1u, bottom = v + texture->h - 1u;
    if (sizeof(POLY_FT4) != 40u || !gpu_register_packet_range(surface_effects.packets, sizeof(surface_effects.packets)))
        abort();
    surface_effects.next_slot = 0u;
    for (i = 0; i < 8u; ++i)
    {
        surface_effects.emitter[7u - i].active = 0u;
    }
    for (i = 0; i < TRAIL_CAPACITY; ++i)
    {
        TRAIL_SEGMENT *segment = &surface_effects.segments[i];
        segment->flags = 0;
        setVector(&segment->edge[0], -300, 0, 300);
        setVector(&segment->edge[1], 300, 0, 300);
        setVector(&segment->edge[2], -300, 0, -300);
        setVector(&segment->edge[3], 800, 0, -300);
        for (bank = 0; bank < 2u; ++bank)
        {
            POLY_FT4 *packet = &surface_effects.packets[i][bank];
            setPolyFT4(packet);
            setSemiTrans(packet, 1);
            setRGB0(packet, 26u, 26u, 26u);
            setUV4(packet, u, v, right, v, u, bottom, right, bottom);
            packet->p[1].attr = texture->tpage;
            packet->p[0].attr = texture->clut;
        }
        segment->next = -1;
        segment->previous = -1;
        segment->dx = ~0u;
        segment->dz = ~0u;
    }
}
