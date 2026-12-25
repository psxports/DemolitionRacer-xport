#include "draft_signatures.h"
#include "game_race_scene_packets.h"
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern uint32 camera_scale_matrices(void);
static void circuit_draw_visible_model(MODEL_MESH object, sint32 maximum);
SCENE_STATE scene;
SCENE_OBJECT scene_objects[SCENE_OBJECT_CAPACITY];

static void scene_spawn_objects(const CIRCUIT_SLOT *slot);
static void scene_measure_object(SCENE_OBJECT *entry, const SCENE_MODEL *model);
static void align_ground(SCENE_OBJECT *entry);

static sint32 scene_div(sint32 first, sint32 second)
{
    if (!second || (first == INT_MIN && second == -1))
        abort();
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

static MODEL_MESH circuit_model(const STREAM_BUFFER *section, uint32 index)
{
    const CIRCUIT_DIRECTORY *directory = (const CIRCUIT_DIRECTORY *)section->data;
    const uint8 *offsets = section->data + sizeof(*directory);
    uint32 start = xport_load_le32(offsets + index * 4u);
    uint32 end = index + 1u < directory->count ? xport_load_le32(offsets + index * 4u + 4u) : section->bytes;
    MODEL_MESH model;
    if (start < sizeof(*directory) + directory->count * 4u || start > end ||
        end > section->bytes || end - start < sizeof(MODEL_HEADER) || (start & 3u))
        abort();
    model.data = section->data + start;
    model.bytes = end - start;
    return model;
}

void circuit_update_sections(uint32 port, sint32 track, sint32 progress)
{
    FUNCTION_MARKER(0x800B8DB8u, "GAME.BIN");
    sint32 wanted[7];
    sint32 sections = (sint32)circuit_stream.count;
    sint32 center = scene_div((sint32)((uint32)track + 6u), 12);
    sint32 radius = race_config.last_local_player ? 2 : 3;
    sint32 begin = center - radius, end = center + radius, section, i, count = 0;
    CIRCUIT_SLOT *slots = circuit_stream.slots[port];
    sint32 distance = (sint32)circuit_stream.distance;
    circuit_stream.first[port] = (uint16)((uint32)progress - (uint32)distance);
    circuit_stream.last[port] = (uint16)((uint32)progress + (uint32)distance);
    progress = (sint32)((uint32)progress - 36u);
    if (begin < 0)
        begin = scene_remainder(begin, sections) + sections;
    end = scene_remainder((sint32)((uint32)end + 1u), sections);
    for (section = begin; section != end; section = scene_remainder(section + 1, sections))
    {
        if (count >= 7 || (uint32)section >= circuit_stream.count)
            abort();
        wanted[count++] = section;
    }
    for (i = 0; i < (sint32)circuit_stream.slot_count; ++i)
    {
        CIRCUIT_SLOT *slot = &slots[i];
        uint8 state = slot->state;
        if (state == 3u)
            slot->state = 0u;
        if (state == 2u)
        {
            sint32 j, found = 0;
            for (j = 0; j < count; ++j)
            {
                if (slot->section == wanted[j])
                    ++found;
            }
            if (!found)
                slot->state = 3u;
        }
    }
    for (section = begin; section != end; section = scene_remainder(section + 1, sections), progress = (sint32)((uint32)progress + 12u))
    {
        sint32 free_slot = -1, present = 0, selected;
        for (i = 0; i < (sint32)circuit_stream.slot_count; ++i)
        {
            const CIRCUIT_SLOT *slot = &slots[i];
            if (!slot->state && free_slot == -1)
                free_slot = i;
            if (slot->section == section && slot->state == 2u)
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
            slot->state = 1u;
            rnc_unpack(record, slot->buffer.data, size);
            slot->buffer.bytes = record->decoded_bytes;
            if (slot->buffer.bytes < sizeof(CIRCUIT_DIRECTORY) ||
                xport_load_le32(slot->buffer.data) > (slot->buffer.bytes - sizeof(CIRCUIT_DIRECTORY)) / 4u)
                abort();
            slot->state = 2u;
            slot->section = (sint16)section;
            slot->track = (sint16)track;
            scene_spawn_objects(slot);
            {
                sint32 length = (sint32)track_world.lap_period, offset, j;
                uint32 objects = ((const CIRCUIT_DIRECTORY *)slot->buffer.data)->count;
                if (progress < 0)
                {
                    sint32 magnitude = (sint32)(0u - (uint32)progress);
                    offset = (sint32)(0u - ((uint32)scene_div(magnitude, length) * (uint32)length + (uint32)length));
                }
                else
                    offset = (sint32)((uint32)scene_div(progress, length) * (uint32)length);
                for (j = 0; j < (sint32)objects; ++j)
                {
                    MODEL_MESH model = circuit_model(&slot->buffer, (uint32)j);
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

void circuit_draw_sections(uint32 port)
{
    FUNCTION_MARKER(0x800B9374u, "GAME.BIN");
    sint32 translation[3];
    uint32 axis, i;
    for (axis = 0; axis < 3; ++axis)
    {
        translation[axis] = (sint32)(uint32)geometry.view_rot.t[axis];
    }
    projection_state.coordinate_shift = 0u;
    projection_state.ot_depth_shift = 0u;
    for (axis = 0; axis < 3; ++axis)
    {
        geometry.view_rot.t[axis] = (sint32)((uint32)(translation[axis] >> 2));
    }
    camera_scale_matrices();
    for (axis = 0; axis < 5; ++axis)
    {
        xport_gte_write_control(axis, xport_load_le32((const uint8 *)&geometry.view_rot + 0u + axis * 4u));
    }
    for (i = 0; i < circuit_stream.slot_count && (sint32)circuit_stream.slot_count > 0; ++i)
    {
        const CIRCUIT_SLOT *slot = &circuit_stream.slots[port][i];
        uint32 count, j;
        if (slot->state != 2u)
            continue;
        count = ((const CIRCUIT_DIRECTORY *)slot->buffer.data)->count;
        for (j = 0; j < count && (sint32)count > 0; ++j)
        {
            circuit_draw_visible_model(circuit_model(&slot->buffer, j), 16384);
        }
    }
    for (axis = 0; axis < 3; ++axis)
    {
        geometry.view_rot.t[axis] = (sint32)((uint32)translation[axis]);
    }
    projection_state.coordinate_shift = 2u;
    projection_state.ot_depth_shift = 2u;
    camera_scale_matrices();
}


static void scene_rotate_long(const sint32 input[3], sint32 output[3])
{
    sint32 high[3], low[3], rotated_high[3];
    uint32 axis;
    for (axis = 0; axis < 3; ++axis)
    {
        uint32 magnitude = input[axis] < 0 ? 0u - (uint32)input[axis] : (uint32)input[axis];
        high[axis] = (sint32)magnitude >> 15;
        low[axis] = (sint32)(magnitude & 32767u);
        if (input[axis] < 0)
        {
            high[axis] = (sint32)(0u - (uint32)high[axis]);
            low[axis] = -low[axis];
        }
        xport_gte_write_data(9u + axis, (uint32)high[axis]);
    }
    xport_gte_execute(0x41E012u);
    for (axis = 0; axis < 3; ++axis)
        rotated_high[axis] = (sint32)xport_gte_read_data(25u + axis);
    for (axis = 0; axis < 3; ++axis)
        xport_gte_write_data(9u + axis, (uint32)low[axis]);
    xport_gte_execute(0x49E012u);
    for (axis = 0; axis < 3; ++axis)
        output[axis] = (sint32)(xport_gte_read_data(25u + axis) + ((uint32)rotated_high[axis] << 3));
}

static void circuit_draw_visible_model(MODEL_MESH object, sint32 maximum)
{
    sint32 input[3], output[3], radius, term, side;
    const MODEL_HEADER *header = (const MODEL_HEADER *)object.data;
    uint32 axis;
    input[0] = (sint32)((uint32)header->pos.x - (uint32)geometry.view_rot.t[0]);
    input[1] = (sint32)((uint32)header->pos.y - (uint32)geometry.view_rot.t[1]);
    input[2] = (sint32)((uint32)header->pos.z - (uint32)geometry.view_rot.t[2]);
    radius = header->radius >> (projection_state.coordinate_shift & 31u);
    scene_rotate_long(input, output);
    if ((sint32)((uint32)output[2] + (uint32)radius) <= 0 || (sint32)((uint32)output[2] - (uint32)radius) >= maximum)
        return;
    for (axis = 0; axis < 2; ++axis)
    {
        sint32 normal = (sint16)(uint16)projection_state.clip_normal[axis ? 1 : 0][axis ? 1 : 0];
        sint32 depth = (sint16)(uint16)projection_state.clip_normal[axis ? 1 : 0][2];
        term = (sint32)((uint32)output[2] * (uint32)depth);
        side = (sint32)((uint32)output[axis] * (uint32)normal + (uint32)term) >> 12;
        if (side >= radius)
            return;
        side = (sint32)((0u - (uint32)output[axis]) * (uint32)normal + (uint32)term) >> 12;
        if (side >= radius)
            return;
    }
    projection_state.visible_depth = (uint32)output[2];
    model_draw(object);
}

void arena_draw_visible_model(MODEL_MESH object, sint32 maximum)
{
    sint32 input[3], output[3], radius;
    const MODEL_HEADER *header = (const MODEL_HEADER *)object.data;
    uint32 term, side;
    input[0] = (sint32)((uint32)header->pos.x - (uint32)geometry.view_rot.t[0]);
    input[1] = (sint32)((uint32)header->pos.y - (uint32)geometry.view_rot.t[1]);
    input[2] = (sint32)((uint32)header->pos.z - (uint32)geometry.view_rot.t[2]);
    radius = header->radius >> (projection_state.coordinate_shift & 31u);
    scene_rotate_long(input, output);
    if ((sint32)((uint32)output[2] + (uint32)radius) <= 0)
        return;
    if ((sint32)((uint32)output[2] - (uint32)radius) >= maximum)
        return;
    term = (uint32)output[2] * (uint32)(sint32)projection_state.clip_normal[0][2];
    side = (uint32)output[0] * (uint32)(sint32)projection_state.clip_normal[0][0] + term;
    if (((sint32)side >> 12) >= radius)
        return;
    side = (0u - (uint32)output[0]) * (uint32)(sint32)projection_state.clip_normal[0][0] + term;
    if (((sint32)side >> 12) >= radius)
        return;
    term = (uint32)output[2] * (uint32)(sint32)projection_state.clip_normal[1][2];
    side = (uint32)output[1] * (uint32)(sint32)projection_state.clip_normal[1][1] + term;
    if (((sint32)side >> 12) >= radius)
        return;
    side = (0u - (uint32)output[1]) * (uint32)(sint32)projection_state.clip_normal[1][1] + term;
    if (((sint32)side >> 12) >= radius)
        return;
    projection_state.visible_depth = (uint32)output[2];
    scene_draw_detail(object);
}





void scene_init_objects(void)
{
    FUNCTION_MARKER(0x800AA450u, "GAME.BIN");
    uint32 mode = game_selection.mode;
    memset(&scene, 0, sizeof(scene));
    memset(scene_objects, 0, sizeof(scene_objects));
    scene.spawn_mask = mode - 1u < 2u ? 0u : game_settings.powerups_enabled ? 3u : 2u;
}

static sint32 scene_free_object(void)
{
    uint32 i;
    for (i = 0; i < SCENE_OBJECT_CAPACITY; ++i)
    {
        if (!scene_objects[i].active_flags)
            return (sint32)i;
    }
    draft_agent1_missing_diagnostic("%s", "Create free object error\n");
    return -1;
}

static void scene_spawn_objects(const CIRCUIT_SLOT *slot)
{
    FUNCTION_MARKER(0x800AA078u, "GAME.BIN");
    uint32 index;
    for (index = 0; index < 30u; ++index)
    {
        const CIRCUIT_SPAWN *record = &((const CIRCUIT_DIRECTORY *)slot->buffer.data)->spawn[index];
        uint32 identity = record->identity, i, blocked = 0u;
        sint32 free_index;
        uint32 kind;
        const SCENE_MODEL *model;
        if (!identity)
            continue;
        if (identity >= SCENE_ID_COUNT || scene.hit[identity])
            continue;
        for (i = 0; i < 30; ++i)
        {
            if (scene_objects[i].active_flags && scene_objects[i].identity == identity)
            {
                draft_agent1_missing_diagnostic("Create Ok error\n", identity);
                blocked = 1u;
                break;
            }
        }
        if (blocked || !(scene.spawn_mask & record->mask))
            continue;
        free_index = scene_free_object();
        if (free_index == -1)
            continue;
        kind = record->kind & 15u;
        model = level_models.objects + kind;
        if (!model->data || xport_load_le16(model->data + 10u) != 1u)
            abort();
        SCENE_OBJECT *entry = &scene_objects[free_index];
        memset(entry, 0, sizeof(*entry));
        resource_stream_alloc(model->bytes, &entry->model);
        if (!entry->model.data)
        {
            draft_agent1_missing_diagnostic("%s", "Create free mem error\n");
            continue;
        }
        /* allocating the model can relocate this section */
        record = &((const CIRCUIT_DIRECTORY *)slot->buffer.data)->spawn[index];
        entry->behavior = record->behavior;
        entry->kind = record->kind;
        memcpy(entry->model.data, model->data, model->bytes);
        entry->identity = (uint8)identity;
        entry->distance = 0u;
        entry->position[0] = record->position[0];
        entry->position[1] = record->position[1];
        entry->position[2] = record->position[2];
        entry->moving = 0u;
        entry->active_flags = 1u;
        entry->angles[1] = (sint32)record->angle << 12;
        entry->mass = (sint16)(record->mass << 2);
        entry->track.section = record->section;
        entry->track.next_section = (sint16)track_map_section((uint32)(sint32)entry->track.section);
        entry->track.progress = entry->track.next_section;
        entry->release_ticks = 0u;
        entry->update_range = record->range;
        draft_agent1_missing_diagnostic("Model Create %d,%d\n", entry->track.next_section, entry->track.section);
        scene_measure_object(entry, model);
        ((MODEL_HEADER *)entry->model.data)->radius = (sint16)entry->radius;
        {
            sint32 track = entry->track.progress, length = (sint32)track_world.lap_period;
            sint32 remainder = scene_remainder(track, length);
            if (track < 0)
                remainder = (sint32)((uint32)remainder + (uint32)length);
            entry->track.next_section = (sint16)remainder;
        }
        scene_integrate_object(entry);
        for (i = 0; i < 4; ++i)
        {
            track_find(&entry->track, entry->position);
        }
        align_ground(entry);
        ++scene.active_count;
    }
}

extern sint32 draft_agent3_missing_800437EC(uint32 angle);
extern sint32 draft_agent3_missing_8004388C(uint32 angle);

static void scene_measure_object(SCENE_OBJECT *entry, const SCENE_MODEL *model)
{
    FUNCTION_MARKER(0x800AB380u, "GAME.BIN");
    const uint8 *vertices = model->data + sizeof(MODEL_HEADER);
    uint32 i;
    sint32 count = (sint16)xport_load_le16(model->data + 14u), width = 0, depth = 0, top = 0, bottom = 0;
    for (i = 0; i < (uint32)count && count > 0; ++i)
    {
        sint32 x = (sint16)xport_load_le16(vertices + i * 8u), y = (sint16)xport_load_le16(vertices + i * 8u + 2u), z = (sint16)xport_load_le16(vertices + i * 8u + 4u);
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
    for (i = 0; i < 8; ++i)
    {
        entry->corners[i].vx = (sint16)((i & 1u) ? width : -width);
        entry->corners[i].vy = (sint16)((i & 4u) ? top : bottom);
        entry->corners[i].vz = (sint16)((i & 2u) ? -depth : depth);
    }
    entry->radius = sub_8003B674((uint32)width * (uint32)width + (uint32)top * (uint32)top + (uint32)depth * (uint32)depth);
}

void scene_integrate_object(SCENE_OBJECT *entry)
{
    FUNCTION_MARKER(0x800AB0D8u, "GAME.BIN");
    uint32 i, axis;
    sint32 factor = (sint32)race_clock.step;
    MATRIX *matrix = &entry->transform;
    for (i = 0; i < 3; ++i)
    {
        sint32 product = (sint32)((uint32)entry->angular_velocity[i] * (uint32)factor);
        entry->angles[i] = (sint32)((uint32)entry->angles[i] + (uint32)(product / 256));
    }
    for (i = 0; i < 3; ++i)
    {
        sint32 product = (sint32)((uint32)entry->velocity[i] * (uint32)factor);
        entry->position[i] = (sint32)((uint32)entry->position[i] + (uint32)(product / 256));
    }
    for (i = 0; i < 3; ++i)
    {
        entry->rotation[i] = (sint16)(entry->angles[i] >> 8);
        matrix->t[i] = entry->position[i] >> 8;
    }
    track_find(&entry->track, entry->position);
    {
        sint32 progress = entry->track.progress, length = (sint32)track_world.lap_period;
        sint32 remainder = scene_remainder(progress, length);
        if (progress < 0)
            remainder = (sint32)((uint32)remainder + (uint32)length);
        entry->track.next_section = (sint16)remainder;
    }
    sub_8003C960((sint16 *)matrix->m, entry->rotation);
    SetRotMatrix(matrix);
    SetTransMatrix(matrix);
    for (i = 0; i < 8; ++i)
    {
        const SVECTOR *corner = &entry->corners[i];
        xport_gte_write_data(0u, (uint16)corner->vx | ((uint32)(uint16)corner->vy << 16));
        xport_gte_write_data(1u, (uint16)corner->vz);
        xport_gte_execute(0x480012u);
        for (axis = 0; axis < 3; ++axis)
        {
            entry->world_corners[i][axis] = (sint32)(xport_gte_read_data(25u + axis) << 8);
        }
    }
}

static void align_ground(SCENE_OBJECT *entry)
{
    sint32 sum = 0, height, normal_x, normal_z, cosine, sine;
    uint32 i;
    sint16 normal[3];
    for (i = 0; i < 4; ++i)
    {
        TRACK_LOCATION *state = track_samples.location + i;
        state->lane = entry->track.lane;
        state->section = entry->track.section;
        const sint32 *position = entry->world_corners[i];
        track_find(state, position);
        track_height(state, position, &track_samples.height[i]);
        height = track_samples.height[i];
        sum = (sint32)((uint32)sum + (uint32)height);
    }
    entry->position[1] = (sint32)((uint32)(sum / 4) - ((uint32)(sint32)entry->corners[0].vy << 8));
    cosine = draft_agent3_missing_800437EC((uint32)(sint32)entry->rotation[1]);
    sine = draft_agent3_missing_8004388C((uint32)(sint32)entry->rotation[1]);
    if (!track_normal(&entry->track, entry->position, normal))
    {
        /* Original normal output is undefined for unsupported track cell types */
        draft_agent1_missing_diagnostic("Undefined scene normal slot=%u\n", (uint32)(entry - scene_objects));
        abort();
    }
    normal_x = (sint32)((uint32)(sint32)normal[0] * (uint32)cosine - (uint32)(sint32)normal[2] * (uint32)sine) / 4096;
    normal_z = (sint32)((uint32)(sint32)normal[0] * (uint32)sine + (uint32)(sint32)normal[2] * (uint32)cosine) / 4096;
    entry->angles[0] = (sint32)((uint32)(sint32)(sint16)normal_x << 8);
    entry->angles[2] = (sint32)((uint32)(sint32)(sint16)normal_z << 8);
}
