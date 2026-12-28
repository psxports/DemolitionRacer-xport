#include "game.h"
#include "race_scene_packets.h"
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void circuit_draw_visible_model(MODEL_MESH object, sint32 maximum);
SCENE_STATE scene;
SCENE_OBJECT scene_objects[SCENE_OBJECT_CAPACITY];

static void scene_spawn_objects(const CIRCUIT_SLOT *slot);
static void scene_measure_object(SCENE_OBJECT *entry);
static void align_ground(SCENE_OBJECT *entry);

static sint32 scene_div(sint32 first, sint32 second)
{
    XASSERT(second && !((first == INT_MIN && second == -1)));
    return first / second;
}

static sint32 scene_remainder(sint32 first, sint32 second)
{
    scene_div(first, second);
    return first % second;
}

typedef struct CIRCUIT_SPAWN
{
    uint16 identity;
    sint16 section;
    uint8 kind, range, mass, mask, behavior, angle;
    uint16 reserved;
    sint32 position[3];
} CIRCUIT_SPAWN;

typedef struct CIRCUIT_DIRECTORY
{
    uint32 count;
    CIRCUIT_SPAWN spawn[30];
} CIRCUIT_DIRECTORY;

typedef char CIRCUIT_DIRECTORY_SIZE_CHECK[sizeof(CIRCUIT_DIRECTORY) == 724 ? 1 : -1];

MODEL_MESH circuit_model(const STREAM_BUFFER *section, uint32 index)
{
    const CIRCUIT_DIRECTORY *directory = (const CIRCUIT_DIRECTORY *)section->data;
    const uint32 *offsets = (const uint32 *)(section->data + sizeof(*directory));
    uint32 start = offsets[index];
    uint32 end = index + 1 < directory->count ? offsets[index + 1] : section->bytes;
    MODEL_MESH model;
    XASSERT(start >= sizeof(*directory) + directory->count * 4u && start <= end && end <= section->bytes && end - start >= sizeof(MODEL_HEADER) && !(start & 3));
    model.data = section->data + start;
    model.bytes = end - start;
    return model;
}

void circuit_update_sections(uint32 port, sint32 track, sint32 progress)
{
    FUNCTION_MARKER(0x800B8DB8, "GAME.BIN");
    sint32 wanted[7];
    sint32 sections = circuit_stream.count;
    sint32 center = scene_div((sint32)(track + 6u), 12);
    sint32 radius = race_config.last_local_player ? 2 : 3;
    sint32 begin = center - radius, end = center + radius, section, i, count = 0;
    CIRCUIT_SLOT *slots = circuit_stream.slots[port];
    sint32 distance = circuit_stream.distance;
    circuit_stream.first[port] = (uint16)(progress - (uint32)distance);
    circuit_stream.last[port] = (uint16)(progress + (uint32)distance);
    progress -= 36u;
    if (begin < 0)
        begin = scene_remainder(begin, sections) + sections;
    end = scene_remainder((sint32)(end + 1u), sections);
    for (section = begin; section != end; section = scene_remainder(section + 1, sections))
    {
        XASSERT(count < 7 && (uint32)section < circuit_stream.count);
        wanted[count++] = section;
    }
    for (i = 0; i < (sint32)circuit_stream.slot_count; ++i)
    {
        CIRCUIT_SLOT *slot = &slots[i];
        uint8 state = slot->state;
        if (state == 3)
            slot->state = 0;
        if (state == 2)
        {
            sint32 j, found = 0;
            for (j = 0; j < count; ++j)
            {
                if (slot->section == wanted[j])
                    ++found;
            }
            if (!found)
                slot->state = 3;
        }
    }
    for (section = begin; section != end; section = scene_remainder(section + 1, sections), progress += 12u)
    {
        sint32 free_slot = -1, present = 0, selected;
        for (i = 0; i < (sint32)circuit_stream.slot_count; ++i)
        {
            const CIRCUIT_SLOT *slot = &slots[i];
            if (!slot->state && free_slot == -1)
                free_slot = i;
            if (slot->section == section && slot->state == 2)
                ++present;
        }
        selected = present ? -1 : free_slot;
        if (selected != -1)
        {
            CIRCUIT_SLOT *slot = &slots[selected];
            const RNC_RECORD *record = &circuit_stream.sections[section];
            uint32 size;
            if (slot->state)
                continue;
            if (slot->buffer.data)
                resource_stream_release(&slot->buffer);
            size = rnc_capacity(record);
            resource_stream_alloc(size, &slot->buffer);
            if (!slot->buffer.data)
                break;
            slot->state = 1;
            rnc_unpack(record, slot->buffer.data, size);
            slot->buffer.bytes = record->decoded_bytes;
            XASSERT(slot->buffer.bytes >= sizeof(CIRCUIT_DIRECTORY) && ((const CIRCUIT_DIRECTORY *)slot->buffer.data)->count <= (slot->buffer.bytes - sizeof(CIRCUIT_DIRECTORY)) / 4u);
            slot->state = 2;
            slot->section = (sint16)section;
            slot->track = (sint16)track;
            scene_spawn_objects(slot);
            {
                sint32 length = track_world.lap_period, offset, j;
                uint32 objects = ((const CIRCUIT_DIRECTORY *)slot->buffer.data)->count;
                if (progress < 0)
                {
                    offset = 0 - ((uint32)scene_div(((sint32)(0u - progress)), length) * (uint32)length + (uint32)length);
                }
                else
                    offset = (uint32)scene_div(progress, length) * (uint32)length;
                for (j = 0; j < (sint32)objects; ++j)
                {
                    MODEL_MESH model = circuit_model(&slot->buffer, j);
                    MODEL_HEADER *header = (MODEL_HEADER *)model.data;
                    scene_validate_packed(model);
                    header->lod_word += (uint32)offset << 16;
                    header->pos.x /= 256;
                    header->pos.y /= 256;
                    header->pos.z /= 256;
                }
            }
        }
    }
}

static SCENE_OBJECT distant_props[SCENE_ID_COUNT];

static void place_object(SCENE_OBJECT *entry, const CIRCUIT_SPAWN *record, sint32 live)
{
    entry->behavior = record->behavior;
    entry->kind = record->kind;
    entry->identity = (uint8)record->identity;
    entry->distance = 0;
    entry->position.x = record->position[0];
    entry->position.y = record->position[1];
    entry->position.z = record->position[2];
    entry->moving = 0;
    entry->active_flags = 1;
    entry->angles.y = record->angle << 12;
    entry->mass = (sint16)(record->mass << 2);
    entry->track.section = record->section;
    entry->track.next_section = (sint16)track_map_section(entry->track.section);
    entry->track.progress = entry->track.next_section;
    entry->release_ticks = 0;
    entry->update_range = record->range;
    scene_measure_object(entry);
    if (live)
        ((MODEL_HEADER *)entry->model.data)->radius = (sint16)entry->radius;
    {
        sint32 track = entry->track.progress, length = track_world.lap_period;
        sint32 remainder = scene_remainder(track, length);
        if (track < 0)
            remainder = (uint32)remainder + (uint32)length;
        entry->track.next_section = (sint16)remainder;
    }
    scene_integrate_object(entry);
    for (uint32 i = 0; i < 4; ++i)
    {
        track_find(&entry->track, entry->position.component);
    }
    align_ground(entry);
}

// retain only visual instances until the game spawns their interactive counterparts
static void cache_props(const CIRCUIT_DIRECTORY *directory)
{
    for (uint32 i = 0; i < 30; ++i)
    {
        const CIRCUIT_SPAWN *record = directory->spawn + i;
        uint32 id = record->identity;
        if (!id || id >= SCENE_ID_COUNT || !(record->mask & scene.spawn_mask) || distant_props[id].active_flags)
            continue;
        const SCENE_MODEL *model = level_models.objects + (record->kind & 15);
        if (!model->data || ((const MODEL_HEADER *)model->data)->renderer != 1)
            continue;
        SCENE_OBJECT *entry = distant_props + id;
        entry->model = (STREAM_BUFFER){(uint8 *)model->data, model->bytes};
        place_object(entry, record, 0);
    }
}

void hd_distant_props(void)
{
    if (xport_is_headless() || race_config.track_kind)
        return;
    uint8 live[SCENE_ID_COUNT] = {0};
    for (uint32 i = 0; i < SCENE_OBJECT_CAPACITY; ++i)
    {
        const SCENE_OBJECT *entry = scene_objects + i;
        if (entry->active_flags && !entry->release_ticks && entry->identity < SCENE_ID_COUNT)
            live[entry->identity] = 1;
    }
    MATRIX view = geometry.object_view;
    PsxGteContext saved;
    psx_gte_save_context(&saved);
    for (uint32 id = 1; id < SCENE_ID_COUNT; ++id)
    {
        const SCENE_OBJECT *entry = distant_props + id;
        if (!entry->active_flags || live[id] || scene.hit[id])
            continue;
        MODEL_POINT pos = {entry->position.x, entry->position.y, entry->position.z};
        geometry_set_object_view(&entry->transform, &pos);
        hd_prop(entry, (MODEL_MESH){entry->model.data, entry->model.bytes});
    }
    geometry.object_view = view;
    psx_gte_restore_context(&saved);
}

// decode static scenery independently of the gameplay streaming and spawn window
static void capture_circuit(void)
{
    if (hd_circuit_ready())
        return;
    TRACK_SAMPLES samples = track_samples;
    PsxGteContext saved;
    psx_gte_save_context(&saved);
    memset(distant_props, 0, sizeof(distant_props));
    STREAM_BUFFER buffer = {0};
    uint32 capacity = 0;
    for (uint32 i = 0; i < circuit_stream.count; ++i)
    {
        const RNC_RECORD *record = circuit_stream.sections + i;
        uint32 size = rnc_capacity(record);
        if (size > capacity)
        {
            buffer.data = realloc(buffer.data, size);
            XASSERT(buffer.data);
            capacity = size;
        }
        rnc_decode(record, buffer.data, size);
        buffer.bytes = record->decoded_bytes;
        XASSERT(buffer.bytes >= sizeof(CIRCUIT_DIRECTORY));
        const CIRCUIT_DIRECTORY *directory = (const CIRCUIT_DIRECTORY *)buffer.data;
        XASSERT(directory->count <= (buffer.bytes - sizeof(*directory)) / 4u);
        for (uint32 j = 0; j < directory->count; ++j)
        {
            MODEL_MESH model = circuit_model(&buffer, j);
            scene_validate_packed(model);
            MODEL_HEADER *header = (MODEL_HEADER *)model.data;
            header->pos.x /= 256;
            header->pos.y /= 256;
            header->pos.z /= 256;
        }
        cache_props(directory);
        hd_world_section(i, (sint32)i, &buffer, directory->count);
    }
    free(buffer.data);
    track_samples = samples;
    psx_gte_restore_context(&saved);
}

void circuit_draw_sections(uint32 port)
{
    FUNCTION_MARKER(0x800B9374, "GAME.BIN");
    sint32 translation[3];
    uint32 axis, i;
    for (axis = 0; axis < 3; ++axis)
    {
        translation[axis] = (uint32)geometry.view_rot.t[axis];
    }
    projection_state.coordinate_shift = 0;
    projection_state.ot_depth_shift = 0;
    for (axis = 0; axis < 3; ++axis)
    {
        geometry.view_rot.t[axis] = ((uint32)(translation[axis] >> 2));
    }
    camera_scale_matrices();
    SetRotMatrix(&geometry.view_rot);
    hd_world_begin();
    capture_circuit();
    for (i = 0; i < circuit_stream.slot_count && (sint32)circuit_stream.slot_count > 0; ++i)
    {
        const CIRCUIT_SLOT *slot = &circuit_stream.slots[port][i];
        uint32 count, j;
        if (slot->state != 2)
            continue;
        count = ((const CIRCUIT_DIRECTORY *)slot->buffer.data)->count;
        for (j = 0; j < count && (sint32)count > 0; ++j)
        {
            circuit_draw_visible_model(circuit_model(&slot->buffer, j), 16384);
        }
    }
    hd_world_end();
    for (axis = 0; axis < 3; ++axis)
    {
        geometry.view_rot.t[axis] = ((uint32)translation[axis]);
    }
    projection_state.coordinate_shift = 2;
    projection_state.ot_depth_shift = 2;
    camera_scale_matrices();
}

static void scene_rotate_long(const sint32 input[3], sint32 output[3])
{
    sint32 high[3], low[3], rotated_high[3];
    uint32 axis;
    for (axis = 0; axis < 3; ++axis)
    {
        uint32 magnitude = input[axis] < 0 ? 0u - input[axis] : (uint32)input[axis];
        high[axis] = (sint32)magnitude >> 15;
        low[axis] = magnitude & 32767;
        if (input[axis] < 0)
        {
            high[axis] = 0u - high[axis];
            low[axis] = -low[axis];
        }
        xport_gte_write_data(9 + axis, high[axis]);
    }
    xport_gte_execute(0x41E012);
    for (axis = 0; axis < 3; ++axis)
    {
        rotated_high[axis] = xport_gte_read_data(25 + axis);
    }
    for (axis = 0; axis < 3; ++axis)
    {
        xport_gte_write_data(9 + axis, low[axis]);
    }
    xport_gte_execute(0x49E012);
    for (axis = 0; axis < 3; ++axis)
    {
        output[axis] = xport_gte_read_data(25 + axis) + ((uint32)rotated_high[axis] << 3);
    }
}

static void circuit_draw_visible_model(MODEL_MESH object, sint32 maximum)
{
    sint32 input[3], output[3], radius, term;
    const MODEL_HEADER *header = (const MODEL_HEADER *)object.data;
    uint32 axis;
    input[0] = (uint32)header->pos.x - (uint32)geometry.view_rot.t[0];
    input[1] = (uint32)header->pos.y - (uint32)geometry.view_rot.t[1];
    input[2] = (uint32)header->pos.z - (uint32)geometry.view_rot.t[2];
    radius = header->radius >> (projection_state.coordinate_shift & 31);
    scene_rotate_long(input, output);
    if ((sint32)((uint32)output[2] + (uint32)radius) <= 0 || (sint32)((uint32)output[2] - (uint32)radius) >= maximum)
        return;
    for (axis = 0; axis < 2; ++axis)
    {
        sint32 normal = projection_state.clip_normal[axis ? 1 : 0][axis ? 1 : 0];
        term = (uint32)output[2] * (uint32)(projection_state.clip_normal[axis ? 1 : 0][2]);
        if ((sint32)((uint32)output[axis] * (uint32)normal + (uint32)term) >> 12 >= radius)
            return;
        if ((sint32)((0u - output[axis]) * normal + term) >> 12 >= radius)
            return;
    }
    projection_state.visible_depth = output[2];
    model_draw(object);
}

void arena_draw_visible_model(MODEL_MESH object, sint32 maximum)
{
    sint32 input[3], output[3], radius;
    const MODEL_HEADER *header = (const MODEL_HEADER *)object.data;
    uint32 term;
    input[0] = (uint32)header->pos.x - (uint32)geometry.view_rot.t[0];
    input[1] = (uint32)header->pos.y - (uint32)geometry.view_rot.t[1];
    input[2] = (uint32)header->pos.z - (uint32)geometry.view_rot.t[2];
    radius = header->radius >> (projection_state.coordinate_shift & 31);
    scene_rotate_long(input, output);
    if ((sint32)((uint32)output[2] + (uint32)radius) <= 0)
        return;
    if ((sint32)((uint32)output[2] - (uint32)radius) >= maximum)
        return;
    term = output[2] * (uint32)projection_state.clip_normal[0][2];
    if ((sint32)((uint32)output[0] * (uint32)projection_state.clip_normal[0][0] + term) >> 12 >= radius)
        return;
    if ((sint32)((0u - output[0]) * projection_state.clip_normal[0][0] + term) >> 12 >= radius)
        return;
    term = output[2] * (uint32)projection_state.clip_normal[1][2];
    if ((sint32)((uint32)output[1] * (uint32)projection_state.clip_normal[1][1] + term) >> 12 >= radius)
        return;
    if ((sint32)((0u - output[1]) * projection_state.clip_normal[1][1] + term) >> 12 >= radius)
        return;
    projection_state.visible_depth = output[2];
    scene_draw_detail(object);
}

void scene_init_objects(void)
{
    FUNCTION_MARKER(0x800AA450, "GAME.BIN");
    uint32 mode = game_selection.mode;
    memset(&scene, 0, sizeof(scene));
    memset(scene_objects, 0, sizeof(scene_objects));
    scene.spawn_mask = mode - 1 < 2 ? 0 : game_settings.powerups_enabled ? 3 : 2;
}

static sint32 scene_free_object(void)
{
    uint32 i;
    for (i = 0; i < SCENE_OBJECT_CAPACITY; ++i)
    {
        if (!scene_objects[i].active_flags)
            return (sint32)i;
    }
    return -1;
}

static void scene_spawn_objects(const CIRCUIT_SLOT *slot)
{
    FUNCTION_MARKER(0x800AA078, "GAME.BIN");
    uint32 index;
    for (index = 0; index < 30; ++index)
    {
        const CIRCUIT_SPAWN *record = &((const CIRCUIT_DIRECTORY *)slot->buffer.data)->spawn[index];
        uint32 identity = record->identity, i, blocked = 0;
        sint32 free_index;
        const SCENE_MODEL *model;
        if (!identity)
            continue;
        if (identity >= SCENE_ID_COUNT || scene.hit[identity])
            continue;
        for (i = 0; i < 30; ++i)
        {
            if (scene_objects[i].active_flags && scene_objects[i].identity == identity)
            {
                blocked = 1;
                break;
            }
        }
        if (blocked || !(scene.spawn_mask & record->mask))
            continue;
        free_index = scene_free_object();
        if (free_index == -1)
            continue;
        model = level_models.objects + (record->kind & 15);
        MODEL_HEADER header;
        XASSERT(model->data && model->bytes >= sizeof(header));
        memcpy(&header, model->data, sizeof(header));
        XASSERT(header.renderer == 1);
        SCENE_OBJECT *entry = &scene_objects[free_index];
        memset(entry, 0, sizeof(*entry));
        resource_stream_alloc(model->bytes, &entry->model);
        if (!entry->model.data)
        {
            continue;
        }
        /* allocating the model can relocate this section */
        record = &((const CIRCUIT_DIRECTORY *)slot->buffer.data)->spawn[index];
        memcpy(entry->model.data, model->data, model->bytes);
        place_object(entry, record, 1);
        ++scene.active_count;
    }
}

static void scene_measure_object(SCENE_OBJECT *entry)
{
    FUNCTION_MARKER(0x800AB380, "GAME.BIN");
    const MODEL_HEADER *header = (const MODEL_HEADER *)entry->model.data;
    const SVECTOR *vertices = (const SVECTOR *)(entry->model.data + sizeof(*header));
    sint32 count = (sint16)header->vertex_count, width = 0, depth = 0, top = 0, bottom = 0;
    for (sint32 i = 0; i < count; ++i)
    {
        sint32 x = vertices[i].vx, y = vertices[i].vy, z = vertices[i].vz;
        if (width < x)
            width = x;
        if (width < -x)
            width = -x;
        if (depth < z)
            depth = z;
        if (depth < -z)
            depth = -z;
        if (top < y)
            top = y;
        if (y < bottom)
            bottom = y;
    }
    for (uint32 i = 0; i < 8; ++i)
    {
        entry->corners[i].vx = (sint16)((i & 1) ? width : -width);
        entry->corners[i].vy = (sint16)((i & 4) ? top : bottom);
        entry->corners[i].vz = (sint16)((i & 2) ? -depth : depth);
    }
    entry->radius = integer_square_root(width * (uint32)width + top * (uint32)top + depth * (uint32)depth);
}

void scene_integrate_object(SCENE_OBJECT *entry)
{
    FUNCTION_MARKER(0x800AB0D8, "GAME.BIN");
    uint32 i, axis;
    sint32 factor = race_clock.step;
    MATRIX *matrix = &entry->transform;
    for (i = 0; i < 3; ++i)
    {
        sint32 product = (uint32)entry->angular_velocity.component[i] * (uint32)factor;
        entry->angles.component[i] = (uint32)entry->angles.component[i] + (uint32)(product / 256);
    }
    for (i = 0; i < 3; ++i)
    {
        sint32 product = (uint32)entry->velocity.component[i] * (uint32)factor;
        entry->position.component[i] = (uint32)entry->position.component[i] + (uint32)(product / 256);
    }
    for (i = 0; i < 3; ++i)
    {
        entry->rotation.component[i] = (sint16)(entry->angles.component[i] >> 8);
        matrix->t[i] = entry->position.component[i] >> 8;
    }
    track_find(&entry->track, entry->position.component);
    {
        sint32 progress = entry->track.progress, length = track_world.lap_period;
        sint32 remainder = scene_remainder(progress, length);
        if (progress < 0)
            remainder = (uint32)remainder + (uint32)length;
        entry->track.next_section = (sint16)remainder;
    }
    rotation_matrix_from_angles((sint16 *)matrix->m, entry->rotation.component);
    SetRotMatrix(matrix);
    SetTransMatrix(matrix);
    for (i = 0; i < 8; ++i)
    {
        const SVECTOR *corner = &entry->corners[i];
        xport_gte_write_data(0, (uint16)corner->vx | (uint32)(uint16)corner->vy << 16);
        xport_gte_write_data(1, (uint16)corner->vz);
        xport_gte_execute(0x480012);
        for (axis = 0; axis < 3; ++axis)
        {
            entry->world_corners[i].component[axis] = xport_gte_read_data(25 + axis) << 8;
        }
    }
}

static void align_ground(SCENE_OBJECT *entry)
{
    sint32 sum = 0, c, s;
    uint32 i;
    sint16 normal[3];
    for (i = 0; i < 4; ++i)
    {
        TRACK_LOCATION *state = track_samples.location + i;
        state->lane = entry->track.lane;
        state->section = entry->track.section;
        const sint32 *position = entry->world_corners[i].component;
        track_find(state, position);
        track_height(state, position, &track_samples.height[i]);
        sum = (uint32)sum + (uint32)track_samples.height[i];
    }
    entry->position.y = (uint32)(sum / 4) - ((uint32)entry->corners[0].vy << 8);
    c = rcos((sint32)entry->rotation.y);
    s = rsin((sint32)entry->rotation.y);
    sint32 has_normal = track_normal(&entry->track, entry->position.component, normal);
    XASSERT(has_normal);
    entry->angles.x = (uint32)(sint16)((sint32)((uint32)normal[0] * (uint32)c - (uint32)normal[2] * (uint32)s) / 4096) << 8;
    entry->angles.z = (uint32)(sint16)((sint32)((uint32)normal[0] * (uint32)s + (uint32)normal[2] * (uint32)c) / 4096) << 8;
}
