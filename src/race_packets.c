#include "game.h"
#include "psx_gpu.h"
#include <stdlib.h>
#include <string.h>

EFFECT_POOL race_effects;

void effects_init(void)
{
    FUNCTION_MARKER(0x800A7CA8, "GAME.BIN");
    uint32 i;
    {
        sint32 registered = sizeof(POLY_FT4) == 40u && sizeof(LINE_G2) == 20u && gpu_register_packet_range(race_effects.sprites, sizeof(race_effects.sprites)) && gpu_register_packet_range(race_effects.lines, sizeof(race_effects.lines));
        XASSERT(registered);
    }
    race_effects.active = NULL;
    race_effects.available = race_effects.nodes;
    race_effects.active_count = 0;
    race_effects.free_count = RACE_EFFECT_CAPACITY;
    memset(race_effects.lights, 0, sizeof(race_effects.lights));
    memset(race_effects.following, 0, sizeof(race_effects.following));
    for (i = 0; i < RACE_EFFECT_CAPACITY; ++i)
    {
        RACE_EFFECT *node = &race_effects.nodes[i];
        node->packets = race_effects.sprites[i];
        node->previous = NULL;
        node->next = i + 1 < RACE_EFFECT_CAPACITY ? node + 1 : NULL;
    }
    ++race_effects.generation;
}

RACE_EFFECT *effect_acquire(uint8 kind, uint16 lifetime)
{
    RACE_EFFECT *node = race_effects.available;
    if (!node)
        return NULL;
    hd_forget(node, sizeof(*node));
    race_effects.available = node->next;
    node->previous = NULL;
    node->next = race_effects.active;
    if (node->next)
        node->next->previous = node;
    race_effects.active = node;
    ++race_effects.active_count;
    --race_effects.free_count;
    if (kind == 5)
        node->detail.line.packets = race_effects.lines[node - race_effects.nodes];
    node->kind = kind;
    node->lifetime = lifetime;
    node->flags = 0;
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
    FUNCTION_MARKER(0x800910F0, "GAME.BIN");
    uint32 i;
    memset(collision_grid.entries, 0, sizeof(collision_grid.entries));
    memset(collision_grid.heads, 255, sizeof(collision_grid.heads));
    collision_grid.object_base = race_config.vehicle_count;
    collision_grid.count = collision_grid.object_base + SCENE_OBJECT_CAPACITY;
    XASSERT(collision_grid.count <= COLLISION_ENTRIES);
    XASSERT(collision_grid.object_base <= COLLISION_ENTRIES - SCENE_OBJECT_CAPACITY);
    for (i = 0; i < collision_grid.count; ++i)
    {
        collision_grid.entries[i].is_object = (uint8)(i >= collision_grid.object_base);
        collision_grid.entries[i].next = 255;
    }
}

void surface_trails_init(void)
{
    FUNCTION_MARKER(0x800B0068, "GAME.BIN");
    const TEXTURE_RECORD *texture = texture_lookup("Skid01");
    uint32 i, bank, u = texture->u, v = texture->v;
    uint32 right = u + texture->w - 1, bottom = v + texture->h - 1;
    {
        sint32 registered = sizeof(POLY_FT4) == 40u && gpu_register_packet_range(surface_effects.packets, sizeof(surface_effects.packets));
        XASSERT(registered);
    }
    surface_effects.next_slot = 0;
    for (i = 0; i < 8; ++i)
    {
        surface_effects.emitter[7 - i].active = 0;
    }
    for (i = 0; i < TRAIL_CAPACITY; ++i)
    {
        TRAIL_SEGMENT *segment = &surface_effects.segments[i];
        segment->flags = 0;
        setVector(&segment->edge[0], -300, 0, 300);
        setVector(&segment->edge[1], 300, 0, 300);
        setVector(&segment->edge[2], -300, 0, -300);
        setVector(&segment->edge[3], 800, 0, -300);
        for (bank = 0; bank < 2; ++bank)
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
        segment->dx = ~0;
        segment->dz = ~0;
    }
}
