#include "draft_signatures.h"
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>

extern sint32 draft_agent3_missing_800437EC(uint32 angle);
extern sint32 draft_agent3_missing_8004388C(uint32 angle);
static void effect_polygon(uint32 kind, const sint32 origin[3], const sint16 angles[3], const sint32 velocity[3], const uint8 *const vertex[4], const uint8 *packet_a, const uint8 *packet_b, uint32 flags);

static sint32 collision_add(sint32 a, sint32 b)
{
    return (sint32)((uint32)a + (uint32)b);
}

static sint32 collision_sub(sint32 a, sint32 b)
{
    return (sint32)((uint32)a - (uint32)b);
}

static sint32 collision_mul(sint32 a, sint32 b)
{
    return (sint32)((uint32)a * (uint32)b);
}

static sint32 collision_truncate(sint32 value, uint32 shift)
{
    uint32 bits = (uint32)value;
    if (value < 0)
        bits += (1u << shift) - 1u;
    return (sint32)bits >> shift;
}

static sint32 collision_div(sint32 value, sint32 divisor)
{
    if (!divisor)
        xport_mips_break(7u);
    if (value == INT_MIN && divisor == -1)
        xport_mips_break(6u);
    return value / divisor;
}

static sint32 collision_rotation_divisor(sint32 value)
{
    sint32 high = (sint32)(((sint64)value * 0x0C907DA5) >> 32);
    return collision_sub(high >> 5, value >> 31);
}

void object_impact_effects(SCENE_OBJECT *entry, sint32 impulse, uint32 flags)
{
    FUNCTION_MARKER(0x800AE184u, "GAME.BIN");
    static const uint8 material_sound[16] = {15, 28, 28, 27, 11, 27, 34, 34, 34, 18, 15, 15, 0, 255, 2, 255};
    uint32 material = entry->kind >> 4;
    sint32 magnitude = impulse < 0 ? (sint32)(0u - (uint32)impulse) : impulse;
    sint32 volume = (sint32)((uint32)magnitude << 7);
    uint32 sound = material_sound[material];
    if (material >= 6u || volume > 4096)
        volume = 4096;
    audio_play_sound(sound, 0xFFFFFFFFu, (uint32)volume, 4096, entry->position, NULL);
    if (magnitude >= 49 && material < 6u && (entry->behavior & 8u))
    {
        scene_emit_fragments(&entry->model, entry->rotation, entry->velocity, flags);
        if (!entry->release_ticks)
            entry->release_ticks = 4u;
    }
}

void scene_wall_impulse(SCENE_OBJECT *entry, const sint32 position[3], sint32 angle, sint32 penetration)
{
    FUNCTION_MARKER(0x800AAA94u, "GAME.BIN");
    sint32 cosine = draft_agent3_missing_800437EC((uint32)angle);
    sint32 sine = draft_agent3_missing_8004388C((uint32)angle);
    sint32 vx, vz, rotation, along_product, along, tangent, lever, incoming, mass, mass_scale;
    sint32 impulse, rotation_delta, new_tangent, new_along, term, reduction;
    penetration = collision_sub(penetration, 4);
    vx = entry->velocity[0];
    vz = entry->velocity[2];
    rotation = entry->angular_velocity[1];
    entry->position[0] = (sint32)((uint32)entry->position[0] + (uint32)collision_truncate(collision_mul((sint32)(0u - (uint32)penetration), sine), 4u));
    entry->position[2] = (sint32)((uint32)entry->position[2] + (uint32)collision_truncate(collision_mul(penetration, cosine), 4u));
    along_product = collision_add(collision_mul(vx, cosine), collision_mul(vz, sine));
    along = collision_truncate(along_product, 12u);
    tangent = collision_truncate(collision_sub(collision_mul(vz, cosine), collision_mul(vx, sine)), 12u);
    /* Position may alias the object and must be reread after the two position writes */
    lever = collision_truncate(collision_add(collision_mul(collision_sub(entry->position[0], position[0]) >> 8, cosine), collision_mul(collision_sub(entry->position[2], position[2]) >> 8, sine)), 12u);
    incoming = collision_add(tangent, collision_mul(lever, collision_rotation_divisor(rotation)));
    if (incoming < 0)
        return;
    mass = WALL_COLLISION_MASS;
    mass_scale = collision_truncate((sint32)((uint32)collision_mul(collision_truncate(mass, 8u), 17) << 8), 12u);
    impulse = collision_div(collision_mul((sint32)(0u - (uint32)mass_scale), incoming), collision_truncate(collision_add(mass, collision_mul(lever, lever)), 8u));
    rotation_delta = collision_div(collision_mul(impulse, lever), collision_rotation_divisor(mass));
    new_tangent = collision_add(tangent, impulse);
    if (along > 0)
    {
        sint32 adjusted = along_product;
        if (adjusted < 0)
            adjusted = collision_add(adjusted, 4095);
        term = collision_add(collision_add((sint32)((uint32)incoming << 1), adjusted >> 18), 2048);
        reduction = collision_truncate((sint32)((uint32)collision_mul(term, 3) << 7), 11u);
        new_along = collision_sub(along, reduction);
        if (new_along < 0)
            new_along = 0;
    }
    else
    {
        term = collision_sub((sint32)((uint32)incoming << 1), collision_sub(collision_truncate(along, 6u), 2048));
        reduction = collision_truncate((sint32)((uint32)collision_mul(term, 3) << 7), 11u);
        new_along = collision_add(along, reduction);
        if (new_along > 0)
            new_along = 0;
    }
    entry->angular_velocity[1] = collision_add(rotation, rotation_delta);
    entry->velocity[0] = collision_truncate(collision_sub(collision_mul(new_along, cosine), collision_mul(new_tangent, sine)), 12u);
    entry->velocity[2] = collision_truncate(collision_add(collision_mul(new_tangent, cosine), collision_mul(new_along, sine)), 12u);
    object_impact_effects(entry, impulse >> 10, 0u);
}

void scene_emit_fragments(const STREAM_BUFFER *model, const sint16 angles[3], const sint32 velocity[3], uint32 flags)
{
    FUNCTION_MARKER(0x800BC824u, "GAME.BIN");
    const MODEL_HEADER *header = (const MODEL_HEADER *)model->data;
    sint32 origin[3] = {header->pos.x, header->pos.y, header->pos.z};
    uint32 group = header->groups_offset;
    uint32 first = header->packet_offset[0], second = header->packet_offset[1], used = 0u;
    if (header->vertices_offset < sizeof(*header) || group < header->vertices_offset ||
        header->vertex_count > (group - header->vertices_offset) / sizeof(SVECTOR) ||
        group > first || first > second || second > model->bytes || second - first > model->bytes - second)
        abort();
    for (;;)
    {
        uint32 kind, count, stride, packet_bytes, index;
        if (first - group < 4u)
            abort();
        if (!model->data[group + 3u])
            return;
        kind = model->data[group + 2u];
        count = xport_load_le16(model->data + group);
        group += 4u;
        if (kind > 3u || count > 32767u)
            abort();
        stride = kind < 2u ? 20u : kind == 2u ? 44u : 56u;
        packet_bytes = kind == 0u ? 32u : kind == 3u ? 52u : 40u;
        if (count > (first - group) / stride || count > (second - first - used) / packet_bytes)
            abort();
        for (index = 0; index < count; ++index)
        {
            const uint8 *vertex[4] = {NULL};
            uint32 i, vertex_count = (kind & 1u) ? 4u : 3u;
            for (i = 0u; i < vertex_count; ++i)
            {
                sint16 id = (sint16)xport_load_le16(model->data + group + i * 2u);
                if (id < 0 || id >= header->vertex_count)
                    abort();
                vertex[i] = model->data + header->vertices_offset + (uint32)id * sizeof(SVECTOR);
            }
            group += stride;
            effect_polygon(kind, origin, angles, velocity, vertex, model->data + first + used, model->data + second + used, flags);
            used += packet_bytes;
        }
    }
}

static void effect_rotate_vertex(const MATRIX *matrix, sint16 vertex[4])
{
    uint32 i;
    const uint8 *bytes = (const uint8 *)matrix;
    for (i = 0u; i < 5u; ++i)
    {
        uint32 value = (uint32)bytes[i * 4u] | ((uint32)bytes[i * 4u + 1u] << 8) | ((uint32)bytes[i * 4u + 2u] << 16) | ((uint32)bytes[i * 4u + 3u] << 24);
        xport_gte_write_control(i, value);
    }
    xport_gte_write_data(0u, (uint16)vertex[0] | ((uint32)(uint16)vertex[1] << 16));
    xport_gte_write_data(1u, (uint16)vertex[2] | ((uint32)(uint16)vertex[3] << 16));
    xport_gte_execute(0x486012u);
    for (i = 0u; i < 3u; ++i)
    {
        vertex[i] = (sint16)xport_gte_read_data(9u + i);
    }
}

static void effect_polygon(uint32 kind, const sint32 origin[3], const sint16 angles[3], const sint32 velocity[3], const uint8 *const vertex[4], const uint8 *packet_a, const uint8 *packet_b, uint32 flags)
{
    FUNCTION_MARKER(0x800BB800u, "GAME.BIN");
    MATRIX matrix = {0};
    sint32 center[3] = {0};
    uint32 i, j, count = (kind & 1u) ? 4u : 3u;
    sint32 random, largest = 0;
    SCENE_FRAGMENT *effect = fragments.available;
    if (!effect)
        return;
    fragments.available = effect->next;
    effect->next = fragments.active;
    fragments.active = effect;
    matrix.m[0][0] = matrix.m[1][1] = matrix.m[2][2] = 4096;
    random = (sint32)randPSX();
    effect->floor_height = (sint32)flags;
    effect->age = 0u;
    effect->ticks = (uint8)(random % 30 + 30);
    for (i = 0u; i < 3u; ++i)
    {
        random = (sint32)randPSX();
        effect->rotation[i] = 0;
        effect->spin[i] = (sint16)(32 - random % 64);
    }
    for (i = 0u; i < count; ++i)
    {
        for (j = 0u; j < 4u; ++j)
        {
            effect->vertices[i][j] = (sint16)xport_load_le16(vertex[i] + j * 2u);
        }
    }
    if (angles)
    {
        sub_8003C960((sint16 *)&matrix, angles);
        for (i = 0u; i < count; ++i)
        {
            effect_rotate_vertex(&matrix, effect->vertices[i]);
        }
    }
    for (i = 0u; i < count; ++i)
    {
        for (j = 0u; j < 3u; ++j)
        {
            center[j] = collision_add(center[j], effect->vertices[i][j]);
        }
    }
    for (j = 0u; j < 3u; ++j)
    {
        sint32 magnitude;
        center[j] = collision_div(center[j], (sint32)count);
        effect->velocity[j] = (sint16)center[j];
        magnitude = (sint16)center[j];
        if (magnitude < 0)
            magnitude = -magnitude;
        if (magnitude > largest)
            largest = magnitude;
    }
    for (j = 0u; j < 3u; ++j)
    {
        effect->velocity[j] = (sint16)collision_div(effect->velocity[j] * 32, largest);
    }
    if (velocity)
        for (j = 0; j < 3; ++j)
        {
            sint32 input = velocity[j];
            effect->velocity[j] = (sint16)(effect->velocity[j] + (input >> 8));
        }
    for (j = 0u; j < 3u; ++j)
    {
        effect->origin[j] = ((uint32)center[j] << 8) + (uint32)origin[j];
        effect->displacement[j] = 0u;
    }
    for (i = 0u; i < count; ++i)
    {
        for (j = 0u; j < 3u; ++j)
        {
            effect->vertices[i][j] = (sint16)(effect->vertices[i][j] - center[j]);
        }
    }
    effect->kind = (uint8)kind;
    uint32 words = kind == 0u ? 8u : kind == 3u ? 13u : 10u;
    for (i = 0; i < words; ++i)
    {
        effect->packets[0][i] = xport_load_le32(packet_a + i * 4u);
    }
    for (i = 0; i < words; ++i)
    {
        effect->packets[1][i] = xport_load_le32(packet_b + i * 4u);
    }
}
