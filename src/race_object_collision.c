#include "game.h"
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include <string.h>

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
    uint32 bits = value;
    if (value < 0)
        bits += (1u << shift) - 1u;
    return (sint32)bits >> shift;
}

static sint32 collision_div(sint32 value, sint32 divisor)
{
    if (!divisor)
        xport_mips_break(7);
    if (value == INT_MIN && divisor == -1)
        xport_mips_break(6);
    return value / divisor;
}

static sint32 collision_rotation_divisor(sint32 value)
{
    return collision_sub(((sint32)(((sint64)value * 0x0C907DA5) >> 32)) >> 5, value >> 31);
}

void object_impact_effects(SCENE_OBJECT *entry, sint32 impulse, uint32 flags)
{
    FUNCTION_MARKER(0x800AE184, "GAME.BIN");
    static const uint8 material_sound[16] = {15, 28, 28, 27, 11, 27, 34, 34, 34, 18, 15, 15, 0, 255, 2, 255};
    uint32 material = entry->kind >> 4;
    sint32 magnitude = impulse < 0 ? (sint32)(0u - impulse) : impulse;
    sint32 volume = (uint32)magnitude << 7;
    uint32 sound = material_sound[material];
    if (material >= 6 || volume > 4096)
        volume = 4096;
    audio_play_sound(sound, -1, volume, 4096, entry->position.component, NULL);
    if (magnitude >= 49 && material < 6 && entry->behavior & 8)
    {
        scene_emit_fragments(&entry->model, entry->rotation.component, entry->velocity.component, flags);
        if (!entry->release_ticks)
            entry->release_ticks = 4;
    }
}

void scene_wall_impulse(SCENE_OBJECT *entry, const sint32 position[3], sint32 angle, sint32 penetration)
{
    FUNCTION_MARKER(0x800AAA94, "GAME.BIN");
    sint32 c = rcos(angle);
    sint32 s = rsin(angle);
    sint32 vx, vz, rotation, along_product, along, tangent, lever, incoming, mass, mass_scale;
    sint32 impulse, rotation_delta, new_tangent, new_along, term, reduction;
    penetration = collision_sub(penetration, 4);
    vx = entry->velocity.x;
    vz = entry->velocity.z;
    rotation = entry->angular_velocity.y;
    entry->position.x = (uint32)entry->position.x + (uint32)collision_truncate(collision_mul((sint32)(0u - penetration), s), 4);
    entry->position.z = (uint32)entry->position.z + (uint32)collision_truncate(collision_mul(penetration, c), 4);
    along_product = collision_add(collision_mul(vx, c), collision_mul(vz, s));
    along = collision_truncate(along_product, 12);
    tangent = collision_truncate(collision_sub(collision_mul(vz, c), collision_mul(vx, s)), 12);
    /* Position may alias the object and must be reread after the two position writes */
    lever = collision_truncate(collision_add(collision_mul(collision_sub(entry->position.x, position[0]) >> 8, c), collision_mul(collision_sub(entry->position.z, position[2]) >> 8, s)), 12);
    incoming = collision_add(tangent, collision_mul(lever, collision_rotation_divisor(rotation)));
    if (incoming < 0)
        return;
    mass = WALL_COLLISION_MASS;
    mass_scale = collision_truncate((sint32)((uint32)collision_mul(collision_truncate(mass, 8), 17) << 8), 12);
    impulse = collision_div(collision_mul((sint32)(0u - mass_scale), incoming), collision_truncate(collision_add(mass, collision_mul(lever, lever)), 8));
    rotation_delta = collision_div(collision_mul(impulse, lever), collision_rotation_divisor(mass));
    new_tangent = collision_add(tangent, impulse);
    if (along > 0)
    {
        sint32 adjusted = along_product;
        if (adjusted < 0)
            adjusted = collision_add(adjusted, 4095);
        term = collision_add(collision_add((sint32)((uint32)incoming << 1), adjusted >> 18), 2048);
        reduction = collision_truncate((sint32)((uint32)collision_mul(term, 3) << 7), 11);
        new_along = collision_sub(along, reduction);
        if (new_along < 0)
            new_along = 0;
    }
    else
    {
        term = collision_sub((sint32)((uint32)incoming << 1), collision_sub(collision_truncate(along, 6), 2048));
        reduction = collision_truncate((sint32)((uint32)collision_mul(term, 3) << 7), 11);
        new_along = collision_add(along, reduction);
        if (new_along > 0)
            new_along = 0;
    }
    entry->angular_velocity.y = collision_add(rotation, rotation_delta);
    entry->velocity.x = collision_truncate(collision_sub(collision_mul(new_along, c), collision_mul(new_tangent, s)), 12);
    entry->velocity.z = collision_truncate(collision_add(collision_mul(new_tangent, c), collision_mul(new_along, s)), 12);
    object_impact_effects(entry, impulse >> 10, 0);
}

void scene_emit_fragments(const STREAM_BUFFER *model, const sint16 angles[3], const sint32 velocity[3], uint32 flags)
{
    FUNCTION_MARKER(0x800BC824, "GAME.BIN");
    const MODEL_HEADER *header = (const MODEL_HEADER *)model->data;
    sint32 origin[3] = {header->pos.x, header->pos.y, header->pos.z};
    uint32 group = header->groups_offset;
    uint32 first = header->packet_offset[0], second = header->packet_offset[1], used = 0;
    XASSERT(header->vertices_offset >= sizeof(*header) && group >= header->vertices_offset && header->vertex_count <= (group - header->vertices_offset) / sizeof(SVECTOR) && group <= first && first <= second && second <= model->bytes && second - first <= model->bytes - second);
    for (;;)
    {
        uint32 kind, count, stride, packet_bytes, index;
        XASSERT(first - group >= 4);
        if (!model->data[group + 3])
            return;
        kind = model->data[group + 2];
        uint16 face_count;
        memcpy(&face_count, model->data + group, sizeof(face_count));
        count = face_count;
        group += 4;
        XASSERT(kind <= 3 && count <= 32767);
        stride = kind < 2 ? 20 : kind == 2 ? 44 : 56;
        packet_bytes = kind == 0 ? 32 : kind == 3 ? 52 : 40;
        XASSERT(count <= (first - group) / stride && count <= (second - first - used) / packet_bytes);
        for (index = 0; index < count; ++index)
        {
            const uint8 *vertex[4] = {NULL};
            sint16 indices[4];
            memcpy(indices, model->data + group, sizeof(indices));
            uint32 i, vertex_count = (kind & 1) ? 4 : 3;
            for (i = 0; i < vertex_count; ++i)
            {
                sint16 id = indices[i];
                XASSERT(id >= 0 && id < header->vertex_count);
                vertex[i] = model->data + header->vertices_offset + (uint32)id * sizeof(SVECTOR);
            }
            group += stride;
            effect_polygon(kind, origin, angles, velocity, vertex, model->data + first + used, model->data + second + used, flags);
            used += packet_bytes;
        }
    }
}

static void effect_rotate_vertex(MATRIX *matrix, sint16 vertex[4])
{
    uint32 i;
    SetRotMatrix(matrix);
    xport_gte_write_data(0, (uint16)vertex[0] | (uint32)(uint16)vertex[1] << 16);
    xport_gte_write_data(1, (uint16)vertex[2] | (uint32)(uint16)vertex[3] << 16);
    xport_gte_execute(0x486012);
    for (i = 0; i < 3; ++i)
    {
        vertex[i] = (sint16)xport_gte_read_data(9 + i);
    }
}

static void effect_polygon(uint32 kind, const sint32 origin[3], const sint16 angles[3], const sint32 velocity[3], const uint8 *const vertex[4], const uint8 *packet_a, const uint8 *packet_b, uint32 flags)
{
    FUNCTION_MARKER(0x800BB800, "GAME.BIN");
    MATRIX matrix = {0};
    sint32 center[3] = {0};
    uint32 i, j, count = (kind & 1) ? 4 : 3;
    sint32 random, largest = 0;
    SCENE_FRAGMENT *effect = fragments.available;
    if (!effect)
        return;
    fragments.available = effect->next;
    effect->next = fragments.active;
    fragments.active = effect;
    matrix.m[0][0] = matrix.m[1][1] = matrix.m[2][2] = 4096;
    random = randPSX();
    effect->floor_height = flags;
    effect->age = 0;
    effect->ticks = (uint8)(random % 30 + 30);
    for (i = 0; i < 3; ++i)
    {
        random = randPSX();
        effect->rotation.component[i] = 0;
        effect->spin.component[i] = (sint16)(32 - random % 64);
    }
    for (i = 0; i < count; ++i)
    {
        memcpy(effect->vertices[i], vertex[i], sizeof(effect->vertices[i]));
    }
    if (angles)
    {
        rotation_matrix_from_angles((sint16 *)&matrix, angles);
        for (i = 0; i < count; ++i)
        {
            effect_rotate_vertex(&matrix, effect->vertices[i]);
        }
    }
    for (i = 0; i < count; ++i)
    {
        for (j = 0; j < 3; ++j)
        {
            center[j] = collision_add(center[j], effect->vertices[i][j]);
        }
    }
    for (j = 0; j < 3; ++j)
    {
        sint32 magnitude;
        center[j] = collision_div(center[j], count);
        effect->velocity.component[j] = (sint16)center[j];
        magnitude = (sint16)center[j];
        if (magnitude < 0)
            magnitude = -magnitude;
        if (magnitude > largest)
            largest = magnitude;
    }
    for (j = 0; j < 3; ++j)
    {
        effect->velocity.component[j] = (sint16)collision_div(effect->velocity.component[j] * 32, largest);
    }
    if (velocity)
        for (j = 0; j < 3; ++j)
        {
            sint32 input = velocity[j];
            effect->velocity.component[j] = (sint16)(effect->velocity.component[j] + (input >> 8));
        }
    for (j = 0; j < 3; ++j)
    {
        effect->origin.bits[j] = ((uint32)center[j] << 8) + origin[j];
        effect->displacement.bits[j] = 0;
    }
    for (i = 0; i < count; ++i)
    {
        for (j = 0; j < 3; ++j)
        {
            effect->vertices[i][j] = (sint16)(effect->vertices[i][j] - center[j]);
        }
    }
    effect->kind = (uint8)kind;
    uint32 bytes = kind == 0 ? sizeof(POLY_FT3) : kind == 3 ? sizeof(POLY_GT4) : sizeof(POLY_FT4);
    memcpy(effect->packets[0], packet_a, bytes);
    memcpy(effect->packets[1], packet_b, bytes);
}
