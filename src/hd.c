#include "game.h"
#include "psx_gpu.h"
#include "vid.h"
#include "hd_flares.h"
#include "vid_psx_sampling.h"
#include "vid_reflection.h"
#include "vid_shadow.h"
#include <stdlib.h>
#include <string.h>

typedef struct HD_POSE
{
    uintptr identity;
    uint32 next;
    QUATF rotation;
    float scale[3], origin[3], translation[3];
    sint32 x, y, focal;
} HD_POSE;

typedef struct HD_TRANSFORM
{
    HD_POSE current, previous;
    MATRIXF view;
} HD_TRANSFORM;

typedef struct HD_FACE
{
    const void *packet;
    uint32 pose, next;
    SVECTOR vertices[4];
} HD_FACE;

typedef struct HD_DRAW
{
    GpuDrawPrimitive primitive;
    uint32 face, part, ui;
} HD_DRAW;

typedef struct HD_GEOMETRY
{
    HD_TRANSFORM *poses;
    HD_POSE *history;
    HD_FACE *faces;
    uint32 buckets[4096], history_buckets[1024];
    uint32 count, capacity, previous_count, previous_capacity, face_count, face_capacity;
} HD_GEOMETRY;

typedef struct WORLD_GROUP
{
    MODEL_POINT center;
    float radius;
    uint32 first, count;
    sint32 visible;
} WORLD_GROUP;

typedef struct BLEND_RUN
{
    uint32 first, count, pass;
} BLEND_RUN;

typedef struct BLEND_LIST
{
    BLEND_RUN *runs;
    uint32 count, capacity;
} BLEND_LIST;

typedef struct WORLD_SECTION
{
    sint32 section;
    uint32 groups, visible_count, total;
    sint32 cube_visible;
    VID_INDEX *all;
    BLEND_LIST all_blends;
    WORLD_GROUP *group;
    VID_GEOMETRY *mesh;
    VID_INDEX *indices;
    uint32 *source;
    uint8 *modes;
    BLEND_LIST blends;
} WORLD_SECTION;

enum
{
    HD_FAR = 65536
};

typedef struct WORLD_VIEW
{
    WORLD_SECTION slots[CIRCUIT_ENTRY_CAPACITY];
    uint32 active, pose, auxiliary, split, cached;
    uintptr packets, end;
} WORLD_VIEW;

typedef struct HD_MODEL
{
    const void *owner;
    uintptr packets, end;
    VID_GEOMETRY *mesh;
    VID_INDEX *indices;
    uint32 pose, count, revision, car, hidden;
    BLEND_LIST blends;
    float lighting[6][4];
    uint8 *snapshot;
    uint32 bytes;
} HD_MODEL;

typedef struct HD_TRAIL_SAMPLE
{
    TRAIL_SEGMENT segment;
    POLY_FT4 packet;
} HD_TRAIL_SAMPLE;

typedef struct HD_CAR
{
    MODEL_MESH body, panel[2];
    uint32 panel_owner[2];
    uint16 page, u, v;
    uint32 owner, revision;
    sint16 region[13];
    uint8 stage[13];
} HD_CAR;

typedef struct CAR_QUAD
{
    SVECTOR vertices[4];
    uint32 pose, rgb;
    uint16 uv[4], page, clut;
    sint32 textured, shadow;
} CAR_QUAD;

typedef struct HD_SKY
{
    VECTOR vertices[4];
    GpuDrawPrimitive draw;
    uint32 pose;
} HD_SKY;

typedef struct HD_UI
{
    float angle, cx, cy, flag_x, flag_y;
    float popup_x, popup_y, rounded_y, health[2], edge[2];
    uint32 phase, serial, valid;
} HD_UI;

enum
{
    CUBE_SIZE = 128,
    SHADOW_SIZE = 1024,
    SHADOW_LAYERS = 2
};

typedef struct CAR_LIGHT
{
    VID_TARGET *cube, *shadow;
    VID_MATERIAL *surface[5];
    float inverse[3][4], light[2][3][4], capture[3][4];
    uint32 owner, mode, ready;
    uint64 stamp;
    float phase;
    float center[3];
} CAR_LIGHT;

typedef struct DRAW_LAYER
{
    HD_UI ui, previous_ui;
    CAR_LIGHT light;
    uint32 wheels[16], wheel_count[16], hidden, sky_end_vertex;
    GpuRenderList *list[2];
    uint32 lists;
    DRAWENV environment;
    HD_DRAW *draws;
    HD_GEOMETRY geometry;
    WORLD_VIEW world;
    HD_MODEL *models;
    HD_SKY sky[18 * 16];
    uint32 sky_count;
    uintptr sky_start, sky_end;
    CAR_QUAD quads[16 * (4 * 10 + 2)];
    uint32 quad_count, quad_start, wheel_start, quad_end, shadow_start;
    uint32 model_count, model_capacity, model_marker;
    uint32 base;
    uint32 count, capacity;
} DRAW_LAYER;

static struct
{
    FRAME_KIND kind, race;
    MODEL_MESH template_body, template_panel[2];
    HD_CAR cars[16];
    HD_TRAIL_SAMPLE trails[2][TRAIL_CAPACITY];
    sint32 enabled, ready, dirty;
    uint32 next_view, reseed;
    float phase, aspect;
    uint32 bank, views, width, height, top;
    DRAW_LAYER layer[3], *active;
    const uint32 *tail;
    sint32 recording, resume;
    VID_TEXTURE *vram, *palette;
    uint32 uploaded, rows, row_versions[512];
    VID_SHADER *shader;
    VID_MATERIAL *material[5], *world_material[5];
    VID_SHADER *world_shader, *surface_shader;
    VID_GEOMETRY *mesh;
    uint8 *pass;
    uint32 capacity, version, count;

    struct
    {
        HD_FLARES *resolve;
        VID_SHADER *shader, *copy_shader;
        VID_TARGET *world;
        VID_MATERIAL *copy;
        VID_GEOMETRY *triangle;
        float scale[8];
        SVECTOR direction;
        float screen[2];
        uint64 stamp, accepted;
        uint32 marker, boundary;
        sint32 active, ghosts, overlay, width, height;
    } sun;
} hd;

typedef struct MENU_MOTION
{
    uintptr packet;
    uint32 bytes, axes;
    float position[2], size[2], fraction[2];
} MENU_MOTION;

static MENU_MOTION menu_motion[2][sizeof(menu_objects.node) / sizeof(menu_objects.node[0])];

void hd_menu_reset(void)
{
    memset(menu_motion, 0, sizeof(menu_motion));
}

void hd_menu_position(uint32 index, uint32 axis, float position)
{
    MENU_MOTION *motion = &menu_motion[1][index];
    motion->axes |= 1u << axis;
    motion->position[axis] = position;
}

void hd_menu_packets(uint32 index, const void *packet, uint32 bytes)
{
    MENU_MOTION *motion = &menu_motion[1][index];
    const MENU_OBJECT *entry = menu_objects.node + index;
    motion->packet = (uintptr)packet;
    motion->bytes = bytes;
    for (uint32 axis = 0; axis < 2; ++axis)
    {
        float rounded = (float)(sint32)entry->pos[axis];
        if (!(motion->axes & (1u << axis)))
        {
            const MENU_OBJECT *parent = entry->desc->pos[axis] & 0xe0000000u ? (index ? entry - 1 : NULL) : entry->parent;
            motion->position[axis] = rounded;
            if (parent && parent < entry)
                motion->position[axis] += menu_motion[1][parent - menu_objects.node].fraction[axis];
        }
        motion->fraction[axis] = motion->position[axis] - rounded;
        motion->size[axis] = entry->desc->type ? (float)(sint32)entry->size[axis] : 0.f;
    }
}

static void reset_history(void)
{
    for (uint32 i = 0; i < 2; ++i)
    {
        HD_GEOMETRY *geo = &hd.layer[i].geometry;
        for (uint32 j = 0; j < geo->count; ++j)
        {
            geo->poses[j].previous = geo->poses[j].current;
        }
    }
    memcpy(hd.trails[0], hd.trails[1], sizeof(hd.trails[0]));
    hd.reseed = 1;
    hd.layer[0].geometry.previous_count = hd.layer[1].geometry.previous_count = 0;
    hd.dirty = 1;
}

void hd_reset_motion(void)
{
    reset_history();
}

void hd_forget(const void *start, uint32 bytes)
{
    for (uint32 i = 0; i < 2; ++i)
    {
        HD_GEOMETRY *geo = &hd.layer[i].geometry;
        for (uint32 j = 0; j < geo->previous_count; ++j)
        {
            if (geo->history[j].identity - (uintptr)start < bytes)
                geo->history[j].identity = 0;
        }
        for (uint32 j = 0; j < geo->count; ++j)
        {
            if (geo->poses[j].current.identity - (uintptr)start < bytes)
                geo->poses[j].current.identity = 0;
        }
    }
}

static void begin_geometry(uint32 view)
{
    HD_GEOMETRY *geo = &hd.layer[view].geometry;
    if (geo->count > geo->previous_capacity)
    {
        geo->previous_capacity = geo->capacity;
        geo->history = realloc(geo->history, geo->previous_capacity * sizeof(*geo->history));
        XASSERT(geo->history);
    }
    memset(geo->history_buckets, 0, sizeof(geo->history_buckets));
    geo->previous_count = hd.reseed ? 0 : geo->count;
    for (uint32 i = 0; i < geo->previous_count; ++i)
    {
        HD_POSE *pose = geo->history + i;
        *pose = geo->poses[i].current;
        uint32 bucket = (pose->identity >> 3) & 1023;
        pose->next = geo->history_buckets[bucket];
        geo->history_buckets[bucket] = i + 1;
    }
    geo->count = geo->face_count = 0;
    memset(geo->buckets, 0, sizeof(geo->buckets));
}

// retain translation in game units and separate projection scaling from rotation
static void capture_pose(const void *identity, sint32 dx, sint32 dy, sint32 dz, PsxGteSnapshot registers)
{
    HD_GEOMETRY *geo = &hd.layer[hd.next_view].geometry;
    MATRIXF basis = {0};
    HD_POSE pose = {
        .identity = (uintptr)identity, .origin = {(float)dx, (float)dy, (float)dz}
    };
    pose.focal = registers.h;
    pose.x = registers.ofx;
    pose.y = registers.ofy;
    for (uint32 i = 0; i < 3; ++i)
    {
        const sint16 *row = registers.rotation.m[i];
        VECTORF v = {row[0] / 4096.f, row[1] / 4096.f, row[2] / 4096.f};
        pose.scale[i] = NormalizeVectorf(&v, &v);
        basis.m[i][0] = v.vx;
        basis.m[i][1] = v.vy;
        basis.m[i][2] = v.vz;
        pose.translation[i] = (float)registers.translation[i];
    }
    MatrixQuatf(&basis, &pose.rotation);
    if (geo->count == geo->capacity)
    {
        geo->capacity = geo->capacity ? geo->capacity * 2 : 128;
        geo->poses = realloc(geo->poses, geo->capacity * sizeof(*geo->poses));
        XASSERT(geo->poses);
    }
    HD_TRANSFORM *transform = geo->poses + geo->count++;
    transform->previous = transform->current = pose;
    uint32 bucket = (pose.identity >> 3) & 1023;
    for (uint32 id = geo->history_buckets[bucket]; geo->previous_count && id; id = geo->history[id - 1].next)
    {
        const HD_POSE *old = geo->history + id - 1;
        if (old->identity == pose.identity && old->focal == pose.focal && old->x == pose.x && old->y == pose.y)
        {
            transform->previous = *old;
            break;
        }
    }
}

void hd_pose(const void *identity, sint32 dx, sint32 dy, sint32 dz)
{
    PsxGteSnapshot registers;
    psx_gte_snapshot(&registers);
    capture_pose(identity, dx, dy, dz, registers);
}

// the sky rotates with the camera but has no camera translation
void hd_sky(const SKY_MODEL *model, uint16 visibility, sint32 height)
{
    if (!visibility || xport_is_headless())
        return;
    DRAW_LAYER *layer = &hd.layer[hd.next_view];
    sint32 center[3] = {model->pos.x >> 8, (model->pos.y >> 8) + height, model->pos.z >> 8};
    // transform shared sky edges once in a common coordinate system
    if (!layer->sky_count)
    {
        PsxGteSnapshot registers;
        psx_gte_snapshot(&registers);
        registers.rotation = geometry.view_rot;
        memset(registers.translation, 0, sizeof(registers.translation));
        capture_pose(layer->sky, 0, 0, 0, registers);
    }
    for (uint32 j = 0; j < 16; ++j)
    {
        if (!(visibility & (1u << j)))
            continue;
        const SKY_FACE *face = model->faces + j;
        const uint8 *packet = face->packet[frame_state.buffer_index];
        uint32 count = face->vertices[3] ? 4 : 3;
        const POINT_T *points = count == 4 ? ((const POLY_FT4 *)packet)->p : ((const POLY_FT3 *)packet)->p;
        const RGBC *color = count == 4 ? &((const POLY_FT4 *)packet)->rgbc : &((const POLY_FT3 *)packet)->rgbc;
        HD_SKY *sky = layer->sky + layer->sky_count++;
        sky->pose = layer->geometry.count - 1;
        sky->draw = (GpuDrawPrimitive){.count = count, .page = points[1].attr, .clut = points[0].attr, .flags = GPU_DRAW_TEXTURE | ((color->rgbc >> 24) & 3)};
        for (uint32 i = 0; i < count; ++i)
        {
            const SVECTOR *v = face->vertices[i];
            sky->vertices[i] = (VECTOR){center[0] + v->vx, center[1] + v->vy, center[2] + v->vz, 0};
            sky->draw.vertex[i] = (GpuDrawVertex){0, 0, points[i].uv.u, points[i].uv.v, (color->r << 16) | (color->g << 8) | color->b};
        }
        uintptr key = (uintptr)packet;
        if (!layer->sky_start || key < layer->sky_start)
            layer->sky_start = key;
        if (key > layer->sky_end)
            layer->sky_end = key;
    }
}

static void free_model(HD_MODEL *model)
{
    if (model->mesh)
        vid_mesh_free(model->mesh);
    if (model->indices)
        vid_index_free(model->indices);
    free(model->blends.runs);
    free(model->snapshot);
    memset(model, 0, sizeof(*model));
}

static void free_models(DRAW_LAYER *layer)
{
    for (uint32 i = 0; i < layer->model_capacity; ++i)
    {
        free_model(layer->models + i);
    }
    free(layer->models);
    layer->models = NULL;
    layer->model_capacity = layer->model_count = 0;
}

static void copy_mesh(MODEL_MESH *dst, MODEL_MESH src)
{
    free(dst->data);
    *dst = (MODEL_MESH){0};
    if (!src.data)
        return;
    dst->bytes = src.bytes;
    dst->data = malloc(src.bytes);
    XASSERT(dst->data);
    memcpy(dst->data, src.data, src.bytes);
}

void hd_vehicle_source(MODEL_MESH body, MODEL_MESH left, MODEL_MESH right)
{
    if (xport_is_headless())
        return;
    copy_mesh(&hd.template_body, body);
    copy_mesh(&hd.template_panel[0], left);
    copy_mesh(&hd.template_panel[1], right);
}

void hd_vehicle_changed(uint32 player)
{
    ++hd.cars[player].revision;
}

// keep a separate deformable high-detail body per opponent
static MODEL_MESH opponent_body(uint32 player)
{
    HD_CAR *car = hd.cars + player;
    const VEHICLE_APPEARANCE *skin = vehicle_appearance + player;
    const VEHICLE_DAMAGE *damage = vehicle_damage + player;
    uint32 owner = vehicle_motion[player].owner;
    if (!car->body.data || car->owner != owner || car->page != skin->tpage || car->u != skin->u || car->v != skin->v || memcmp(car->region, damage->region, sizeof(car->region)) || memcmp(car->stage, damage->stage, sizeof(car->stage)))
    {
        if (!car->body.data)
        {
            car->body.bytes = hd.template_body.bytes;
            car->body.data = malloc(car->body.bytes);
            XASSERT(car->body.data);
        }
        memcpy(car->body.data, hd.template_body.data, car->body.bytes);
        hd_vehicle_materials(player, car->body);
        ++car->revision;
        car->owner = owner;
        car->page = skin->tpage;
        car->u = skin->u;
        car->v = skin->v;
        memcpy(car->region, damage->region, sizeof(car->region));
        memcpy(car->stage, damage->stage, sizeof(car->stage));
    }
    return car->body;
}

static void model_bounds(VID_VERTEX16 *out, uint32 n)
{
    sint16 x0 = out->uv[0], y0 = out->uv[1], x1 = x0, y1 = y0;
    for (uint32 j = 1; j < n; ++j)
    {
        sint16 x = out[j].uv[0], y = out[j].uv[1];
        if (x < x0)
            x0 = x;
        if (x > x1)
            x1 = x;
        if (y < y0)
            y0 = y;
        if (y > y1)
            y1 = y;
    }
    for (uint32 j = 0; j < n; ++j)
    {
        out[j].tex[3] = (uint16)(x0 | y0 << 8);
        out[j].rect[0] = (uint16)(x1 - x0 + 1);
        out[j].rect[1] = (uint16)(y1 - y0 + 1);
    }
}

// positions, normals and UVs are independent of OG projected packet coordinates
// preserve source order across incompatible blend equations
static void append_blend(BLEND_LIST *list, uint32 first, uint32 count, uint32 pass)
{
    if (!pass)
        return;
    if (list->count)
    {
        BLEND_RUN *last = list->runs + list->count - 1;
        if (last->pass == pass && last->first + last->count == first)
        {
            last->count += count;
            return;
        }
    }
    if (list->count == list->capacity)
    {
        list->capacity = list->capacity ? list->capacity * 2 : 16;
        list->runs = realloc(list->runs, list->capacity * sizeof(BLEND_RUN));
        XASSERT(list->runs);
    }
    list->runs[list->count++] = (BLEND_RUN){first, count, pass};
}

static void build_model(HD_MODEL *asset, MODEL_MESH source)
{
    const MODEL_HEADER *mesh = (const MODEL_HEADER *)source.data;
    const uint8 *base = source.data;
    const SVECTOR *points = (const SVECTOR *)(base + mesh->vertices_offset);
    uint32 count = 0, indices = 0;
    const uint8 *start = base + mesh->groups_offset;
    const uint8 *end = base + mesh->packet_offset[0];
    const uint8 *run = start;
    XASSERT(mesh->groups_offset <= mesh->packet_offset[0] && mesh->packet_offset[1] <= source.bytes);
    while (run + 4 <= end)
    {
        uint32 n = run[0] | run[1] << 8;
        if (!n)
            break;
        XASSERT(run[2] < 4 && run[3] && n * run[3] <= (uint32)(end - run - 4));
        count += n * (3 + (run[2] & 1));
        indices += n * ((run[2] & 1) ? 6 : 3);
        run += 4 + n * run[3];
    }
    if (!count)
        return;
    asset->mesh = vid_mesh_create_16(count);
    asset->indices = vid_index_create(indices);
    XASSERT(asset->mesh && asset->indices);
    VID_VERTEX16 *vertices = vid_mesh_data_16(asset->mesh);
    uint32 *order = vid_index_data(asset->indices);
    uint8 *packet = source.data + mesh->packet_offset[frame_state.buffer_index];
    uint32 v = 0, k = 0;
    run = start;
    while (v < count)
    {
        uint32 n = run[0] | run[1] << 8, kind = run[2], stride = run[3];
        run += 4;
        for (uint32 j = 0; j < n; ++j, run += stride)
        {
            TEXTURED_FACE face;
            packet = texture_bind_face(&face, packet, kind);
            XASSERT(packet <= base + source.bytes);
            uint32 flags = run[11] & 3;
            if (flags & GPU_DRAW_BLEND)
                append_blend(&asset->blends, k, face.corners == 4 ? 6 : 3, 1 + ((*face.page >> 5) & 3));
            for (uint32 i = 0; i < face.corners; ++i)
            {
                uint16 index;
                SVECTOR normal;
                memcpy(&index, run + i * 2, 2);
                XASSERT(index < mesh->vertex_count);
                const SVECTOR *p = points + index;
                memcpy(&normal, run + (kind < 2 ? 12 : ((kind == 2 ? 20 : 24) + 8 * i)), sizeof(normal));
                vertices[v + i] = (VID_VERTEX16){
                    .pos = {p->vx, p->vy, p->vz, 1},
                      .uv = {face.uv[i]->u, face.uv[i]->v},
                      .color = {run[8], run[9], run[10], 255},
                      .n = {normal.vx, normal.vy, normal.vz},
                      .tex = {*face.page, *face.palette, (uint16)flags}
                };
            }
            model_bounds(vertices + v, face.corners);
            static const uint32 corners[] = {0, 1, 2, 2, 1, 3};
            for (uint32 i = 0; i < (face.corners == 4 ? 6u : 3u); ++i)
            {
                order[k++] = v + corners[i];
            }
            v += face.corners;
        }
    }
    XASSERT(v == count && k == indices);
    asset->count = k;
    vid_mesh_commit(asset->mesh);
    vid_mesh_static(asset->mesh);
    vid_index_commit(asset->indices, k);
    vid_index_static(asset->indices);
}

// retain the source mesh across camera changes, rebinding a reused object slot
static HD_MODEL *capture_model(DRAW_LAYER *layer, MODEL_MESH source, const void *owner, uint32 revision)
{
    if (layer->model_count == layer->model_capacity)
    {
        uint32 previous = layer->model_capacity;
        layer->model_capacity = previous ? previous * 2 : 32;
        layer->models = realloc(layer->models, layer->model_capacity * sizeof(HD_MODEL));
        XASSERT(layer->models);
        memset(layer->models + previous, 0, (layer->model_capacity - previous) * sizeof(HD_MODEL));
    }
    uint32 id = layer->model_count++;
    for (uint32 j = id; j < layer->model_capacity; ++j)
    {
        if (layer->models[j].owner == owner)
        {
            HD_MODEL tmp = layer->models[j];
            layer->models[j] = layer->models[id];
            layer->models[id] = tmp;
            break;
        }
    }
    HD_MODEL *asset = layer->models + id;
    const MODEL_HEADER *mesh = (const MODEL_HEADER *)source.data;
    const uint8 *start = source.data + mesh->vertices_offset;
    uint32 size = mesh->packet_offset[0] - mesh->vertices_offset;
    if (asset->owner != owner || asset->bytes != size || asset->revision != revision || memcmp(asset->snapshot, start, size))
    {
        free_model(asset);
        asset->owner = owner;
        asset->bytes = size;
        asset->revision = revision;
        asset->snapshot = malloc(size);
        XASSERT(asset->snapshot);
        memcpy(asset->snapshot, start, size);
        build_model(asset, source);
    }
    asset->car = asset->hidden = 0;
    asset->pose = layer->geometry.count;
    hd_pose(owner, 0, 0, 0);
    PsxGteSnapshot registers;
    psx_gte_snapshot(&registers);
    for (uint32 r = 0; r < 3; ++r)
    {
        for (uint32 c = 0; c < 3; ++c)
        {
            asset->lighting[r][c] = registers.light.m[r][c] / 4096.f;
            asset->lighting[3 + r][c] = registers.color.m[r][c] / 4096.f;
        }
        asset->lighting[3 + r][3] = (float)registers.back_color[r];
    }
    return asset;
}

static void ignore_model(HD_MODEL *asset, MODEL_MESH og)
{
    const MODEL_HEADER *mesh = (const MODEL_HEADER *)og.data;
    asset->packets = (uintptr)og.data + mesh->packet_offset[frame_state.buffer_index];
    asset->end = asset->packets + mesh->packet_offset[1] - mesh->packet_offset[0];
}

void hd_prop(const void *owner, MODEL_MESH model)
{
    HD_MODEL *asset = capture_model(hd.layer + hd.next_view, model, owner, 0);
    asset->packets = asset->end = 0;
}

void hd_mesh(MODEL_MESH model)
{
    if (xport_is_headless())
        return;
    DRAW_LAYER *layer = &hd.layer[hd.next_view];
    const MODEL_HEADER *mesh = (const MODEL_HEADER *)model.data;
    uintptr packet = (uintptr)model.data + mesh->packet_offset[frame_state.buffer_index];
    for (uint32 i = 0; i < layer->model_count; ++i)
    {
        if (layer->models[i].packets == packet)
            return;
    }
    HD_MODEL *asset = capture_model(layer, model, model.data, 0);
    ignore_model(asset, model);
}

void hd_car_quad(const SVECTOR *vertices, const POLY_FT4 *texture, uint32 rgb, sint32 shadow)
{
    DRAW_LAYER *layer = &hd.layer[hd.next_view];
    XASSERT(layer->quad_count < sizeof(layer->quads) / sizeof(layer->quads[0]));
    CAR_QUAD *quad = layer->quads + layer->quad_count++;
    memcpy(quad->vertices, vertices, sizeof(quad->vertices));
    quad->pose = layer->geometry.count - 1;
    quad->rgb = rgb;
    quad->shadow = shadow;
    quad->textured = texture != NULL;
    if (texture)
    {
        quad->page = texture->p[1].attr;
        quad->clut = texture->p[0].attr;
        for (uint32 i = 0; i < 4; ++i)
        {
            quad->uv[i] = texture->p[i].uv.uv;
        }
    }
}

void hd_panel(uint32 player, uint32 side, MODEL_MESH model)
{
    MODEL_MESH original = vehicle_models[player].panel[side];
    HD_MODEL *asset = capture_model(&hd.layer[hd.next_view], model, &hd.cars[player].panel[side], vehicle_motion[player].owner);
    asset->car = player + 1;
    if (original.data)
        ignore_model(asset, original);
    else
        asset->packets = asset->end = 0;
}

// capture beyond the original viewport without advancing game visibility or light zones
void hd_vehicle_outside(uint32 player, MODEL_MESH model)
{
    if (xport_is_headless())
        return;
    GEOMETRY_STATE state = geometry;
    PsxGteContext saved;
    uint8 zone = vehicle_light_zone[player];
    psx_gte_save_context(&saved);
    vehicle_apply_lighting(player);
    MODEL_POINT position = {vehicle_position[player].x, vehicle_position[player].y, vehicle_position[player].z};
    geometry_set_object_view(&vehicle_orientation[player].transform, &position);
    hd_vehicle(player, model);
    vehicle_light_zone[player] = zone;
    geometry = state;
    psx_gte_restore_context(&saved);
}

void hd_vehicle(uint32 player, MODEL_MESH original)
{
    if (xport_is_headless())
        return;
    DRAW_LAYER *layer = &hd.layer[hd.next_view];
    MODEL_MESH body = race_flow.control_kind[player] == 2 ? opponent_body(player) : original;
    HD_MODEL *asset = capture_model(layer, body, &vehicle_models[player], hd.cars[player].revision);
    ignore_model(asset, original);
    PsxGteContext saved;
    MATRIX view = geometry.object_view;
    psx_gte_save_context(&saved);
    asset->car = player + 1;
    layer->wheels[player] = 0;
    for (uint32 i = 0; i < layer->quad_count; ++i)
    {
        if (!layer->quads[i].shadow)
            ++layer->wheels[player];
    }
    uint32 first_quad = layer->quad_count;
    hd_wheels(player);
    layer->wheel_count[player] = layer->quad_count - first_quad;
    hd_shadow(player);
    if (vehicle_damage[player].flags & 0x14)
    {
        HD_CAR *car = hd.cars + player;
        for (uint32 i = 0; i < 2; ++i)
        {
            if (hd.template_panel[i].data && (!car->panel[i].data || car->panel_owner[i] != vehicle_motion[player].owner))
            {
                copy_mesh(&car->panel[i], hd.template_panel[i]);
                hd_panel_materials(player, car->panel[i]);
                car->panel_owner[i] = vehicle_motion[player].owner;
            }
        }
        hd_panels(player, car->panel);
    }
    geometry.object_view = view;
    psx_gte_restore_context(&saved);
}

void hd_onboard(uint32 player, MODEL_MESH model)
{
    if (xport_is_headless())
        return;
    DRAW_LAYER *layer = hd.layer + hd.next_view;
    uint32 first = layer->model_count;
    hd_vehicle_outside(player, model);
    layer->hidden = player + 1;
    for (uint32 i = first; i < layer->model_count; ++i)
    {
        layer->models[i].hidden = 1;
    }
}

static void free_section(WORLD_SECTION *slot)
{
    if (slot->mesh)
        vid_mesh_free(slot->mesh);
    if (slot->indices)
        vid_index_free(slot->indices);
    if (slot->all)
        vid_index_free(slot->all);
    free(slot->all_blends.runs);
    free(slot->group);
    free(slot->source);
    free(slot->modes);
    free(slot->blends.runs);
    memset(slot, 0, sizeof(*slot));
}

void hd_world_free(void)
{
    for (uint32 i = 0; i < 2; ++i)
        copy_mesh(&hd.template_panel[i], (MODEL_MESH){0});
    free(hd.template_body.data);
    hd.template_body = (MODEL_MESH){0};
    for (uint32 i = 0; i < 16; ++i)
    {
        free(hd.cars[i].body.data);
        free(hd.cars[i].panel[0].data);
        free(hd.cars[i].panel[1].data);
    }
    memset(hd.cars, 0, sizeof(hd.cars));
    for (uint32 i = 0; i < 2; ++i)
    {
        CAR_LIGHT *light = &hd.layer[i].light;
        if (light->cube)
        {
            for (uint32 j = 0; j < 5; ++j)
            {
                vid_mat_free(light->surface[j]);
            }
            vid_target_free(light->cube);
            vid_target_free(light->shadow);
        }
        memset(light, 0, sizeof(*light));
        free_models(hd.layer + i);
        WORLD_VIEW *world = &hd.layer[i].world;
        for (uint32 j = 0; j < CIRCUIT_ENTRY_CAPACITY; ++j)
        {
            free_section(&world->slots[j]);
        }
        world->active = world->cached = 0;
    }
}

void hd_world_begin(void)
{
    flare_light_direction();
    DRAW_LAYER *layer = &hd.layer[hd.next_view];
    WORLD_VIEW *world = &layer->world;
    world->active = 0;
    world->packets = (uintptr)scene_packets.cursor;
    world->pose = layer->geometry.count;
    hd_pose(world, -geometry.view_rot.t[0], -geometry.view_rot.t[1], -geometry.view_rot.t[2]);
    HD_POSE *pose = &layer->geometry.poses[world->pose].current;
    memset(pose->translation, 0, sizeof(pose->translation));
    memset(layer->geometry.poses[world->pose].previous.translation, 0, sizeof(pose->translation));
    PsxGteSnapshot registers;
    psx_gte_snapshot(&registers);
    registers.rotation = geometry.view_aux[1];
    world->auxiliary = layer->geometry.count;
    capture_pose(&world->auxiliary, 0, 0, 0, registers);
}

sint32 hd_circuit_ready(void)
{
    if (xport_is_headless())
        return 1;
    WORLD_VIEW *world = &hd.layer[hd.next_view].world;
    world->active = world->cached;
    return world->cached != 0;
}

void hd_world_end(void)
{
    WORLD_VIEW *world = &hd.layer[hd.next_view].world;
    world->end = (uintptr)scene_packets.cursor;
    world->cached = world->active;
}

// source offsets follow scene_validate_packed, before either OG distance path
static void packed_face(VID_VERTEX16 *out, const MODEL_HEADER *mesh, const uint8 *face, uint32 kind)
{
    const SVECTOR *points = (const SVECTOR *)((const uint8 *)mesh + mesh->vertices_offset);
    uint32 quad = kind & 1, colors = quad ? 20 : 16;
    uint32 flags = face[kind >= 2 ? (quad ? 25 : 20) : colors + 2] & 3;
    uint16 texture[6] = {0};
    memcpy(texture, face, quad ? 12 : 10);
    uint32 left = 255, top = 255, right = 0, bottom = 0;
    for (uint32 i = 0; i < 3 + quad; ++i)
    {
        const SVECTOR *v = points + face[(quad ? 12 : 10) + i];
        uint32 rgb = fog_palette[face[colors + (kind >= 2 ? i : 0)]];
        uint16 uv = texture[i < 2 ? 2 * i : i + 2];
        uint32 u = uv & 255, t = uv >> 8;
        if (u < left)
            left = u;
        if (u > right)
            right = u;
        if (t < top)
            top = t;
        if (t > bottom)
            bottom = t;
        out[i] = (VID_VERTEX16){
            .pos = {v->vx, v->vy, v->vz},
              .uv = {(sint16)u, (sint16)t},
              .color = {(uint8)rgb, (uint8)(rgb >> 8), (uint8)(rgb >> 16), 255},
              .extra = {(float)mesh->pos.x, (float)mesh->pos.y, (float)mesh->pos.z},
              .tex = {texture[3], texture[1], (uint16)flags}
        };
    }
    for (uint32 i = 0; i < 3 + quad; ++i)
    {
        out[i].tex[3] = (uint16)(left | top << 8);
        out[i].rect[0] = (uint16)(right - left + 1);
        out[i].rect[1] = (uint16)(bottom - top + 1);
    }
}

static const MODEL_HEADER *section_model(const STREAM_BUFFER *source, uint32 i)
{
    MODEL_MESH model = source ? circuit_model(source, i) : circuit_stream.arena_models[i];
    return (const MODEL_HEADER *)model.data;
}

void hd_world_section(uint32 index, sint32 section, const STREAM_BUFFER *source, uint32 count)
{
    if (xport_is_headless())
        return;
    WORLD_VIEW *world = &hd.layer[hd.next_view].world;
    XASSERT(index < CIRCUIT_ENTRY_CAPACITY);
    WORLD_SECTION *slot = &world->slots[index];
    world->active = index + 1;
    if (!count)
        return;
    if (slot->groups && slot->section == section)
        return;
    free_section(slot);
    slot->section = section;
    slot->groups = count;
    slot->group = calloc(count, sizeof(*slot->group));
    XASSERT(slot->group);
    uint32 vertices = 0, indices = 0;
    for (uint32 i = 0; i < count; ++i)
    {
        const MODEL_HEADER *mesh = section_model(source, i);
        WORLD_GROUP *g = slot->group + i;
        g->center = mesh->pos;
        g->radius = (float)mesh->radius;
        const SVECTOR *points = (const SVECTOR *)((const uint8 *)mesh + mesh->vertices_offset);
        for (uint32 j = 0; j < mesh->vertex_count; ++j)
        {
            float extent = (float)(abs(points[j].vx) + abs(points[j].vy) + abs(points[j].vz));
            if (extent > g->radius)
                g->radius = extent;
        }
        g->first = indices;
        if (source && (mesh->renderer == 1 || mesh->renderer == 3 || mesh->renderer == 9 || mesh->renderer == 12))
            continue;
        const uint8 *run = (const uint8 *)mesh + mesh->groups_offset;
        while (run[3])
        {
            uint32 n = run[0] | run[1] << 8;
            vertices += n * (3 + (run[2] & 1));
            indices += n * ((run[2] & 1) ? 6 : 3);
            run += 4 + n * run[3];
        }
        g->count = indices - g->first;
    }
    if (!vertices)
        return;
    slot->mesh = vid_mesh_create_16(vertices);
    slot->indices = vid_index_create(indices);
    slot->source = malloc(indices * sizeof(uint32));
    slot->modes = calloc(indices / 3, 1);
    XASSERT(slot->modes);
    XASSERT(slot->mesh && slot->indices && slot->source);
    VID_VERTEX16 *out = vid_mesh_data_16(slot->mesh);
    uint32 v = 0, k = 0;
    for (uint32 i = 0; i < count; ++i)
    {
        if (!slot->group[i].count)
            continue;
        const MODEL_HEADER *mesh = section_model(source, i);
        const uint8 *run = (const uint8 *)mesh + mesh->groups_offset;
        while (run[3])
        {
            uint32 n = run[0] | run[1] << 8, kind = run[2], stride = run[3];
            run += 4;
            for (uint32 j = 0; j < n; ++j, run += stride)
            {
                static const uint32 corners[] = {0, 1, 2, 2, 1, 3};
                packed_face(out + v, mesh, run, kind);
                if (out[v].tex[2] & GPU_DRAW_BLEND)
                    memset(slot->modes + k / 3, 1 + ((out[v].tex[0] >> 5) & 3), 1 + (kind & 1));
                if (source && (mesh->renderer == 10 || mesh->renderer == 11 || mesh->renderer == 13))
                {
                    for (uint32 t = 0; t < 3 + (kind & 1); ++t)
                        out[v + t].pos[3] = -1;
                }
                for (uint32 c = 0; c < ((kind & 1) ? 6u : 3u); ++c)
                {
                    slot->source[k++] = v + corners[c];
                }
                v += 3 + (kind & 1);
            }
        }
    }
    XASSERT(v == vertices && k == indices);
    vid_mesh_commit(slot->mesh);
    vid_mesh_static(slot->mesh);
    slot->total = indices;
    slot->all = vid_index_create(indices);
    XASSERT(slot->all);
    memcpy(vid_index_data(slot->all), slot->source, indices * sizeof(uint32));
    vid_index_commit(slot->all, indices);
    vid_index_static(slot->all);
    for (uint32 j = 0; j < indices; j += 3)
    {
        append_blend(&slot->all_blends, j, 3, slot->modes[j / 3]);
    }
}

static uint32 face_bucket(const void *packet)
{
    return ((uintptr)packet >> 3) & 4095;
}

void hd_face(const void *packet, const SVECTOR *vertices, const SVECTOR *fourth)
{
    HD_GEOMETRY *geo = &hd.layer[hd.next_view].geometry;
    uint32 bucket = face_bucket(packet);
    XASSERT(geo->count);
    if (geo->face_count == geo->face_capacity)
    {
        geo->face_capacity = geo->face_capacity ? geo->face_capacity * 2 : 1024;
        geo->faces = realloc(geo->faces, geo->face_capacity * sizeof(*geo->faces));
        XASSERT(geo->faces);
    }
    HD_FACE *face = geo->faces + geo->face_count++;
    face->packet = packet;
    face->pose = geo->count - 1;
    face->next = geo->buckets[bucket];
    geo->buckets[bucket] = geo->face_count;
    memcpy(face->vertices, vertices, 3 * sizeof(SVECTOR));
    if (fourth)
        face->vertices[3] = *fourth;
}

static void interpolate(HD_GEOMETRY *geo, float phase)
{
    for (uint32 i = 0; i < geo->count; ++i)
    {
        HD_TRANSFORM *transform = geo->poses + i;
        const HD_POSE *a = &transform->previous, *b = &transform->current;
        QUATF rotation;
        MATRIXF *view = &transform->view;
        SlerpQuatf(&a->rotation, &b->rotation, phase, &rotation);
        QuatMatrixf(&rotation, view);
        for (uint32 r = 0; r < 3; ++r)
        {
            float scale = a->scale[r] + (b->scale[r] - a->scale[r]) * phase;
            view->t[r] = a->translation[r] + (b->translation[r] - a->translation[r]) * phase;
            for (uint32 c = 0; c < 3; ++c)
            {
                view->m[r][c] *= scale;
                view->t[r] += view->m[r][c] * (a->origin[c] - b->origin[c]) * (1.f - phase);
            }
        }
    }
}

static void bind_face(const DRAW_LAYER *layer, const HD_DRAW *draw, VID_VERTEX3D *vertices)
{
    const HD_FACE *face = &layer->geometry.faces[draw->face - 1];
    XASSERT(draw->part <= 1);
    for (uint32 i = 0; i < 3; ++i)
    {
        const SVECTOR *point = face->vertices + draw->part + i;
        vertices[i].pos[0] = (float)point->vx;
        vertices[i].pos[1] = (float)point->vy;
        vertices[i].pos[2] = (float)point->vz;
        vertices[i].pos[3] = (float)(layer->base + face->pose + 1);
    }
}

// one matrix palette for both views, with a projection row per transform
static void upload_poses(void)
{
    uint32 count = 0;
    for (uint32 i = 0; i < hd.views; ++i)
    {
        hd.layer[i].base = count;
        count += hd.layer[i].geometry.count;
    }
    if (!count)
        return;
    if (count > hd.rows)
    {
        VID_TEXTURE *old = hd.palette;
        hd.rows = (count + 127) & ~127u;
        hd.palette = vid_tex_create_fmt(4, hd.rows, VID_RGBA32F);
        XASSERT(hd.palette);
        for (uint32 i = 0; i < 5; ++i)
        {
            vid_mat_data(hd.material[i])->aux[2] = hd.palette;
            vid_mat_commit(hd.material[i]);
        }
        if (old)
            vid_tex_free(old);
    }
    float *out = (float *)vid_tex_data(hd.palette);
    for (uint32 i = 0; i < hd.views; ++i)
    {
        DRAW_LAYER *layer = &hd.layer[i];
        interpolate(&layer->geometry, hd.phase);
        for (uint32 j = 0; j < layer->geometry.count; ++j)
        {
            const HD_TRANSFORM *t = &layer->geometry.poses[j];
            for (uint32 r = 0; r < 3; ++r)
            {
                memcpy(out, t->view.m[r], 3 * sizeof(float));
                out[3] = t->view.t[r];
                out += 4;
            }
            out[0] = (float)(layer->environment.ofs[0] + t->current.x);
            out[1] = (float)(layer->environment.ofs[1] + t->current.y);
            out[2] = (float)t->current.focal;
            out[3] = 0;
            out += 4;
        }
    }
    vid_tex_commit_rows(hd.palette, 0, count);
}

void hd_preview_wheels(void)
{
    if (xport_is_headless())
        return;
    PsxGteContext saved;
    psx_gte_save_context(&saved);
    MATRIX view = geometry.object_view;
    hd_wheels(0);
    geometry.object_view = view;
    psx_gte_restore_context(&saved);
}

void hd_needle(float angle, float x, float y)
{
    HD_UI *ui = &hd.layer[hd.next_view].ui;
    ui->valid |= 1;
    ui->angle = angle;
    ui->cx = x;
    ui->cy = y;
}

void hd_flag(float x, float y, uint32 phase)
{
    HD_UI *ui = &hd.layer[hd.next_view].ui;
    ui->valid |= 2;
    ui->flag_x = x;
    ui->flag_y = y;
    ui->phase = phase;
}

void hd_popup(uint32 serial, float x, float y, float rounded_y)
{
    HD_UI *ui = &hd.layer[hd.next_view].ui;
    ui->valid |= 4;
    ui->serial = serial;
    ui->popup_x = x;
    ui->popup_y = y;
    ui->rounded_y = rounded_y;
}

void hd_health(float height, float a, float b, float top, float bottom)
{
    HD_UI *ui = &hd.layer[hd.next_view].ui;
    ui->valid |= 8;
    ui->health[0] = height - (height - 1.f) * (a > b ? a : b);
    ui->health[1] = height - (height - 1.f) * (a < b ? a : b);
    ui->edge[0] = top;
    ui->edge[1] = bottom;
}

void hd_begin_view(void)
{
    if (hd.kind != FRAME_PAUSE)
    {
        XASSERT(hd.next_view < 2);
        DRAW_LAYER *layer = hd.layer + hd.next_view;
        layer->hidden = 0;
        memset(layer->wheel_count, 0, sizeof(layer->wheel_count));
        if (hd.kind == FRAME_MENU)
        {
            if (hd.reseed)
                hd_menu_reset();
            else
            {
                memcpy(menu_motion[0], menu_motion[1], sizeof(menu_motion[0]));
                memset(menu_motion[1], 0, sizeof(menu_motion[1]));
            }
        }
        layer->previous_ui = layer->ui;
        if (hd.reseed)
            layer->previous_ui.valid = 0;
        layer->ui.valid = 0;
        hd.layer[hd.next_view].sky_count = 0;
        hd.layer[hd.next_view].sky_start = hd.layer[hd.next_view].sky_end = 0;
        hd.layer[hd.next_view].quad_count = 0;
        hd.layer[hd.next_view].model_count = 0;
        hd.layer[hd.next_view].model_marker = ~0u;
        hd.layer[hd.next_view].world.active = 0;
        begin_geometry(hd.next_view);
    }
}

static void hd_free(void)
{
    hd_world_free();
    for (uint32 i = 0; i < 5; ++i)
    {
        if (hd.world_material[i])
            vid_mat_free(hd.world_material[i]);
    }
    if (hd.surface_shader)
        vid_shader_free(hd.surface_shader);
    if (hd.world_shader)
        vid_shader_free(hd.world_shader);
    for (uint32 i = 0; i < 3; ++i)
    {
        DRAW_LAYER *layer = &hd.layer[i];
        free(layer->draws);
        free(layer->geometry.poses);
        free(layer->geometry.history);
        free(layer->geometry.faces);
        for (uint32 j = 0; j < 2; ++j)
        {
            if (layer->list[j])
                gpu_render_list_free(layer->list[j]);
        }
    }
    free(hd.pass);
    if (hd.mesh)
        vid_mesh_free(hd.mesh);
    for (uint32 i = 0; i < 5; ++i)
    {
        if (hd.material[i])
            vid_mat_free(hd.material[i]);
    }
    if (hd.sun.resolve)
    {
        hd_flares_free(hd.sun.resolve);
        vid_shader_free(hd.sun.shader);
        vid_mesh_free(hd.sun.triangle);
        vid_mat_free(hd.sun.copy);
        vid_shader_free(hd.sun.copy_shader);
        vid_target_free(hd.sun.world);
    }
    if (hd.shader)
        vid_shader_free(hd.shader);
    if (hd.palette)
        vid_tex_free(hd.palette);
    if (hd.vram)
        vid_tex_free(hd.vram);
    memset(&hd, 0, sizeof(hd));
}

static void record_begin(DRAW_LAYER *layer)
{
    GpuRenderList **list = layer->list + layer->lists;
    XASSERT(layer->lists < 2);
    if (!*list)
        *list = gpu_render_list_create();
    hd.recording = gpu_render_list_begin(*list, &layer->environment);
    XASSERT(hd.recording);
}

static void record_end(DRAW_LAYER *layer)
{
    if (hd.recording)
    {
        sint32 valid = gpu_render_list_end(layer->list[layer->lists++]);
        XASSERT(valid);
        hd.recording = 0;
    }
}

// replay only drawing commands, leaving probe and tail transfers with the GPU
static void observe_tag(void *context, const uint32 *tag)
{
    DRAW_LAYER *layer = context;
    if (tag == hd.tail || tag == (const uint32 *)&flare.move[hd.bank])
    {
        record_end(layer);
        hd.resume = tag != hd.tail;
        if (hd.resume)
        {
            hd.sun.active = 1;
            hd.sun.marker = layer->count;
        }
    }
    else if (hd.resume)
    {
        record_begin(layer);
        hd.resume = 0;
    }
}

enum
{
    HD_ANCHOR_LEFT = 128,
    HD_ANCHOR_RIGHT = 256,
    HD_FILL_VIEW = 512,
    HD_DEPTH = 1024,
    HD_WHEEL = 2048,
    HD_FILTER = 4096,
    HD_TRAIL = 8192,
    HD_SHADOW = 16384,
    HD_NEEDLE = 32768,
    HD_FLAG = 65536,
    HD_MOTION = 131072,
    HD_DISC = 262144,
    HD_CHECKER = 524288,
    HD_GHOST = 1048576
};

static uint32 layout_flags(const void *packet)
{
    uintptr key = (uintptr)packet;
    if (key - (uintptr)race_fade.packet < sizeof(race_fade.packet))
        return HD_FILL_VIEW;
    if (key - (uintptr)&hud_speed_packets < sizeof(hud_speed_packets) || key - (uintptr)&hud_timer < sizeof(hud_timer) || key - (uintptr)hud_panel_packets.points_label < sizeof(hud_panel_packets.points_label) + sizeof(hud_panel_packets.points) || key - (uintptr)&hud_backdrop[HUD_BG_TIME] < 4 * sizeof(*hud_backdrop))
        return HD_ANCHOR_RIGHT;
    if (key - (uintptr)&hud_stats_packets < sizeof(hud_stats_packets) || key - (uintptr)hud_panel_packets.lap_label < sizeof(hud_panel_packets) - offsetof(HUD_PANEL_PACKETS, lap_label) || key - (uintptr)&hud_backdrop[HUD_BG_LAP] < 2 * sizeof(*hud_backdrop))
        return HD_ANCHOR_LEFT;
    return 0;
}

static void observe_draw(void *context, const GpuDrawPrimitive *draw)
{
    DRAW_LAYER *layer = context;
    if (!draw)
        return;
    uintptr packet_address = (uintptr)gpu_draw_observer_source(NULL);
    if (hd.kind == FRAME_SINGLE && (packet_address == (uintptr)&flare.sprite[0].packet[hd.bank] || packet_address == (uintptr)&flare.sprite[8].packet[hd.bank]))
        return;
    if (layer->sky_count && packet_address >= layer->sky_start && packet_address <= layer->sky_end)
        return;
    if ((layer->world.active || layer->quad_count) && (packet_address - (uintptr)wheel_packets < sizeof(wheel_packets) || packet_address - (uintptr)vehicle_panel_packets < sizeof(vehicle_panel_packets) || packet_address - (uintptr)surface_effects.packets < sizeof(surface_effects.packets) || packet_address - (uintptr)wheel_tread_packets < sizeof(wheel_tread_packets) || packet_address - (uintptr)vehicle_shadow_packets < sizeof(vehicle_shadow_packets)))
        return;
    if (layer->world.active && packet_address >= layer->world.packets && packet_address < layer->world.end)
        return;
    for (uint32 i = 0; i < layer->model_count; ++i)
    {
        const HD_MODEL *asset = layer->models + i;
        if (packet_address >= asset->packets && packet_address < asset->end)
        {
            if (layer->model_marker == ~0u)
                layer->model_marker = layer->count;
            return;
        }
    }
    if (layer->count == layer->capacity)
    {
        layer->capacity = layer->capacity ? layer->capacity * 2 : 256;
        layer->draws = realloc(layer->draws, layer->capacity * sizeof(*layer->draws));
        XASSERT(layer->draws);
    }
    HD_DRAW *entry = &layer->draws[layer->count++];
    entry->primitive = *draw;
    entry->face = entry->ui = entry->part = 0;
    if (hd.kind == FRAME_SINGLE || hd.kind == FRAME_SPLIT)
        entry->primitive.flags |= layout_flags(gpu_draw_observer_source(NULL));
    if (hd.kind == FRAME_MENU)
    {
        for (uint32 i = 0; i < menu_objects.count; ++i)
        {
            const MENU_MOTION *motion = &menu_motion[1][i];
            if (packet_address - motion->packet < motion->bytes)
            {
                entry->ui = i + 1;
                break;
            }
        }
    }
    const HD_UI *ui = &layer->ui;
    if (hd.kind == FRAME_MENU && (ui->valid & 2) && packet_address - (uintptr)menu_wave.packet[frame_state.buffer_index] < sizeof(menu_wave.packet[0]))
        entry->ui = HD_FLAG + (uint32)((packet_address - (uintptr)menu_wave.packet[frame_state.buffer_index]) / sizeof(POLY_GT4));
    if (hd.kind == FRAME_SINGLE || hd.kind == FRAME_SPLIT)
    {
        if ((ui->valid & 1) && packet_address - (uintptr)hud_speed_packets.needle < sizeof(hud_speed_packets.needle))
            entry->ui = HD_NEEDLE + (uint32)((packet_address - (uintptr)hud_speed_packets.needle) / sizeof(POLY_F3)) / 2;
        if ((ui->valid & 1) && packet_address - (uintptr)hud_speed_packets.shadow < sizeof(hud_speed_packets.shadow))
            entry->ui = HD_NEEDLE + 2 + (uint32)((packet_address - (uintptr)hud_speed_packets.shadow) / sizeof(POLY_F3)) / 2;
        if ((ui->valid & 4) && packet_address - (uintptr)&hud_popups.packet < sizeof(hud_popups.packet))
            entry->ui = HD_MOTION;
        if ((ui->valid & 8) && packet_address - (uintptr)hud_stats_packets.health < sizeof(hud_stats_packets.health))
            entry->ui = HD_MOTION + 1 + (uint32)((packet_address - (uintptr)hud_stats_packets.health) / sizeof(POLY_FT4)) / 2;
    }
    if (draw->count == 3)
    {
        const void *packet = gpu_draw_observer_source(&entry->part);
        HD_GEOMETRY *geo = &layer->geometry;
        for (uint32 id = geo->buckets[face_bucket(packet)]; id; id = geo->faces[id - 1].next)
        {
            if (geo->faces[id - 1].packet == packet)
            {
                entry->face = id;
                break;
            }
        }
    }
}

void hd_view_buffer(uint32 buffer)
{
    hd.bank = buffer;
}

void hd_pause_environment(void)
{
    PutDrawEnv(&frame_state.buffers[hd.bank].draw);
    PutDispEnv(&frame_state.buffers[hd.bank ^ 1].display);
    ++frame_state.environment_submits;
}

void hd_capture_begin(const uint32 *tail)
{
    uint32 view = hd.kind == FRAME_PAUSE ? 2 : hd.next_view++;
    DRAW_LAYER *layer = &hd.layer[view];
    XASSERT(view < 3);
    if (hd.kind != FRAME_PAUSE && hd.kind != FRAME_SPLIT)
        hd.bank = frame_state.buffer_index;
    if (!view)
    {
        PSX_RECT display = frame_state.buffers[hd.bank ^ 1].display.disp;
        hd.width = display.w;
        hd.height = display.h;
        hd.top = hd.kind == FRAME_SPLIT ? hd.bank << 8 : display.y;
    }
    layer->environment = frame_state.buffers[hd.bank].draw;
    layer->count = layer->lists = 0;
    hd.active = layer;
    hd.tail = tail;
    hd.resume = 0;
    gpu_set_draw_observer(observe_draw, layer);
    gpu_observe_vram_fills(1);
    gpu_set_linked_tag_observer(observe_tag, layer);
    record_begin(layer);
}

void hd_capture_end(void)
{
    gpu_set_linked_tag_observer(NULL, NULL);
    gpu_set_draw_observer(NULL, NULL);
    record_end(hd.active);
    hd.active = NULL;
    if (hd.kind != FRAME_PAUSE)
    {
        hd.views = hd.next_view;
        if (hd.kind == FRAME_SPLIT && hd.views == 2)
            hd.next_view = 0;
    }
    hd.ready = hd.dirty = 1;
}

static void replay_layer(DRAW_LAYER *layer)
{
    for (uint32 i = 0; i < layer->lists; ++i)
    {
        sint32 valid = gpu_render_list_replay(layer->list[i]);
        XASSERT(valid);
    }
}

static void replay_scene(void)
{
    gpu_frame_begin();
    for (uint32 i = 0; i < hd.views; ++i)
    {
        replay_layer(hd.layer + i);
    }
    if (hd.kind == FRAME_PAUSE)
        replay_layer(hd.layer + 2);
    gpu_frame_end();
}

static const char world_vertex[] = "layout(location=0) in vec4 aPos;layout(location=1) in vec2 aUV;layout(location=2) in vec4 aColor;\n"
                                   "layout(location=4) in vec4 aOrigin;layout(location=5) in uvec4 aTex;layout(location=6) in uvec2 aSize;\n"
                                   "layout(location=3) in vec4 aNormal;uniform vec4 uDraw[26];out vec3 eyePos;out vec3 eyeNormal;out vec2 vUV;out vec4 vColor;out float vDepth;out vec2 vFog;\n"
                                   "out vec2 pixel;flat out vec4 bounds;flat out uvec4 meta;flat out ivec2 extent;\n"
                                   "void main(){vec4 p=vec4((aOrigin.xyz+uDraw[3].xyz)+aPos.xyz,1.);\n"
                                   "if(aPos.w<0.)p.xyz-=aPos.xyz;vec3 eye=vec3(dot(uDraw[0],p),dot(uDraw[1],p),dot(uDraw[2],p));\n"
                                   "if(aPos.w<0.)for(int i=0;i<3;i++)eye[i]+=dot(uDraw[7+i].xyz,aPos.xyz);\n"
                                   "float z=eye.z;pixel=uDraw[4].xy*z+eye.xy*uDraw[3].w;bounds=uDraw[5];\n"
                                   "gl_Position=vec4(pixel*uDraw[6].xy+uDraw[6].zw*z,uDraw[4].z*z+uDraw[4].w,z);\n"
                                   "eyePos=eye;eyeNormal=vec3(dot(uDraw[0].xyz,aNormal.xyz),dot(uDraw[1].xyz,aNormal.xyz),dot(uDraw[2].xyz,aNormal.xyz));\n"
                                   "if(uDraw[22].x>0.){vec4 e=vec4(eye,1.);vec3 q=vec3(dot(uDraw[23],e),dot(uDraw[24],e),dot(uDraw[25],e));\n"
                                   "gl_Position=uDraw[22].x==1.?vec4(q.x,-q.y,uDraw[4].z*q.z+uDraw[4].w,q.z):vec4(q,1.);pixel=vec2(0.);bounds=vec4(-1.,-1.,1.,1.);z=1.;}\n"
                                   "vUV=aUV+vec2(.5);vColor=aColor/255.;\n"
                                   "if(aPos.w>0.){vec3 l;for(int i=0;i<3;i++){l[i]=clamp(floor(dot(uDraw[7+i].xyz,aNormal.xyz)),0.,32767.);}\n"
                                   "for(int i=0;i<3;i++){float lit=clamp(floor(dot(uDraw[10+i],vec4(l,1.))),0.,32767.);\n"
                                   "vColor[i]=min(floor(aColor[i]*lit/4096.),255.)/255.;}}vDepth=z;vFog=vec2(0.);meta=aTex;extent=ivec2(aSize);}\n";

static const char world_fragment[] = "layout(location=1) out vec4 surface;in vec2 pixel;flat in vec4 bounds;flat in uvec4 meta;flat in ivec2 extent;\n"
                                     "uniform vec4 uDraw[26];in vec3 eyePos;in vec3 eyeNormal;\n" VID_PSX_SAMPLING_GLSL "#ifdef CAR_LIGHTING\n"
                                     "uniform sampler2D uAux0;uniform highp sampler2DArrayShadow uAux1;\n" VID_SHADOW_SAMPLING_GLSL VID_CUBE_REFLECTION_GLSL "uint vidPsxWord(ivec2 p){uvec2 b=uvec2(round(texelFetch(uAux0,p,0).rg*255.));return b.x|(b.y<<8u);}\n"
                                     "vec3 projected(int i){vec4 p=vec4(eyePos,1.);return .5+.5*vec3(dot(uDraw[i],p),dot(uDraw[i+1],p),dot(uDraw[i+2],p));}\n"
                                     "float visibility(vec3 p,float layer){vec2 dx=vidShadowGradient(dFdx(p),dFdy(p));vec2 texel=vec2(1./1024.);\n"
                                     "if(any(lessThan(p,vec3(.005)))||any(greaterThan(p,vec3(.995))))return 1.;p.z-=.00025;\n"
                                     "return vidShadowTent3Array(uAux1,p,layer,texel,clamp(dx,vec2(-.1),vec2(.1)));}\n"
                                     "vec3 finishSurface(vec3 color){vec3 a=projected(13),b=projected(16);float nearV=visibility(a,0.),farV=visibility(b,1.);\n"
                                     "if(uDraw[22].y>0.){vec3 n=eyeNormal;vec3 p=eyePos;vec3 q=vec3(dot(uDraw[19].xyz,p),dot(uDraw[20].xyz,p),dot(uDraw[21].xyz,p));\n"
                                     "vec3 wn=vec3(dot(uDraw[19].xyz,n),dot(uDraw[20].xyz,n),dot(uDraw[21].xyz,n));\n"
                                     "if(dot(wn,wn)>1.){vec3 ray=vidCubeRay(q,wn,vec3(1,0,0),vec3(0,1,0),vec3(0,0,1));float nv=abs(dot(normalize(q),normalize(wn)));\n"
                                     "vec3 coat=vidCubeSurface(uTex,ray,.22,7.,.7,nv,.055);color=mix(color,coat,.11+.46*vidCubeFresnel(nv,.045));}return color;}\n"
                                     "float fade=smoothstep(.42,.49,max(abs(a.x-.5),abs(a.y-.5)));return color*(.54+.46*mix(nearV,farV,fade));}\n"
                                     "#else\n"
                                     "uint vidPsxWord(ivec2 p){uvec2 b=uvec2(round(texelFetch(uTex,p,0).rg*255.));return b.x|(b.y<<8u);}\n"
                                     "#endif\n"
                                     "void main(){vec2 xy=pixel/vDepth;if(any(lessThan(xy,bounds.xy))||any(greaterThanEqual(xy,bounds.zw)))discard;\n"
                                     "bool semi=(meta.z&2u)!=0u;int pass=int(uParams[0].x);int mode=int(meta.x>>5u)&3;\n"
                                     "if(pass!=0&&(!semi||pass!=mode+1))discard;ivec2 origin=ivec2(meta.w&255u,meta.w>>8u);uint word;\n"
                                     "vec4 tex=vidPsxSample(vUV-vec2(origin),meta.x,meta.y,ivec4(origin,extent),0u,semi?(pass==0?1u:2u):0u,true,false,word);\n"
                                     "if(tex.a==0.)discard;vec3 color=tex.rgb;if((meta.z&1u)==0u)color*=vColor.rgb*(255./128.);\n"
                                     "#ifdef CAR_LIGHTING\n"
                                     "if(pass==0)color=finishSurface(color);\n"
                                     "#endif\n"
                                     "color=min(color,vec3(1.));outColor=vec4(color*(pass==4?.25:1.),pass==1?.5:1.);\n"
                                     "surface=vec4((word&32768u)!=0u?1.:0.,0.,0.,1.);}\n";

static const char vertex_shader[] = "layout(location=0) in vec4 aPos; layout(location=1) in vec2 aUV;\n"
                                    "layout(location=2) in vec4 aColor; layout(location=3) in vec4 aClip;\n"
                                    "layout(location=4) in vec4 aMeta; uniform vec4 uDraw[7];\n"
                                    "out vec2 vUV; out vec4 vColor; out float vDepth; out vec2 vFog;\n"
                                    "out vec2 pixel; flat out vec4 bounds; flat out uvec4 meta; flat out int regionSize;\n"
                                    "uniform sampler2D uAux2;\n"
                                    "void main(){vec2 xy=aPos.xy; float depth=1.; float clipZ=0.; bounds=aClip; meta=uvec4(aMeta);vec3 point=aPos.xyz;vColor=aColor;\n"
                                    "float t=uDraw[1].y;float rad=0.00153398078788564;\n"
                                    "if((meta.z&262144u)!=0u)xy+=uDraw[2].xy;\n"
                                    "if((meta.z&1048576u)!=0u){vec2 o=(aClip.xy+aClip.zw)*.5;vec2 dir=uDraw[2].xy-o;\n"
                                    "float angle=dot(dir,dir)>0.?atan(dir.y,dir.x)-.7853981634:0.;vec2 a=vec2(cos(angle),sin(angle));\n"
                                    "xy=o+dir*aPos.z+mat2(a,vec2(-a.y,a.x))*xy;}\n"
                                    "if((meta.z&131072u)!=0u)xy+=vec2(aPos.z,aColor.a)*(1.-t);\n"
                                    "if((meta.z&32768u)!=0u){int n=int(meta.w);float a=(mix(aColor.a,aPos.z,t)+(n>=4?2048.:0.))*rad;\n"
                                    "vec2 d=vec2(cos(a),sin(a));xy+=(n%4==0)?-d*vec2(1.,.66666667)*(n>=4?14.:29.):d.yx*vec2(3.,-2.)*(n%4==1?1.:-1.);}\n"
                                    "if((meta.z&65536u)!=0u){float c=float(meta.w&7u),r=float(meta.w>>3u),p=aPos.z-aColor.a*(1.-t);\n"
                                    "float w=64.*sin((72.*p+768.*(c+r))*rad);vec2 wave=cos((vec2(80.,96.)*p+c*vec2(512.,768.)+r*vec2(1024.,384.))*rad);\n"
                                    "xy+=(4096.*wave+vec2((2.*c-6.)*28000.,r*32000.-80000.))/(1280.+w);vColor.rgb=vec3((80.+(80.-w)*(((meta.z&524288u)!=0u)?1.:.5))/255.);meta.w=0u;}\n"
                                    "if((meta.z&8192u)!=0u){point=mix(aClip.xyz,point,uDraw[1].y);bounds=vec4(0.,uDraw[0].w,uDraw[1].zw);\n"
                                    "uint rgb=uint(aClip.w);vColor.rgb=mix(vec3(uvec3(rgb,rgb>>8u,rgb>>16u)&255u)/255.,aColor.rgb,uDraw[1].y);}\n"
                                    "if(aPos.w>0.){int j=int(aPos.w)-1; vec4 p=vec4(point,1.);\n"
                                    "vec4 proj=texelFetch(uAux2,ivec2(3,j),0);\n"
                                    "vec3 eye=vec3(dot(texelFetch(uAux2,ivec2(0,j),0),p),dot(texelFetch(uAux2,ivec2(1,j),0),p),dot(texelFetch(uAux2,ivec2(2,j),0),p));\n"
                                    "depth=eye.z;xy=proj.xy*depth+eye.xy*proj.z;if((meta.z&1024u)!=0u)clipZ=uDraw[3].z*depth+uDraw[3].w;\n"
                                    "if((meta.z&24576u)!=0u)clipZ-=min(.05,4./max(depth,1.));}\n"
                                    "float anchor=(meta.z&128u)!=0u?aClip.x:((meta.z&256u)!=0u?aClip.z:(bounds.x+bounds.z)*.5);\n"
                                    "if((meta.z&512u)!=0u)anchor=xy.x;xy.x+=anchor*depth*(uDraw[1].x-1.);bounds.xz*=uDraw[1].x;\n"
                                    "pixel=xy;gl_Position=vec4((xy-uDraw[0].zw*depth)*uDraw[0].xy+vec2(-depth,depth),clipZ,depth);\n"
                                    "if(uDraw[3].x>0.){int k=int(aPos.w)-1;vec4 v=vec4(aPos.xyz,1.);vec4 e=vec4(dot(texelFetch(uAux2,ivec2(0,k),0),v),dot(texelFetch(uAux2,ivec2(1,k),0),v),dot(texelFetch(uAux2,ivec2(2,k),0),v),uDraw[3].y);\n"
                                    "vec3 q=vec3(dot(uDraw[4],e),dot(uDraw[5],e),dot(uDraw[6],e));gl_Position=uDraw[3].x==1.?vec4(q.x,-q.y,uDraw[3].y==0.?q.z:uDraw[3].z*q.z+uDraw[3].w,q.z):vec4(q,1.);\n"
                                    "pixel=vec2(0.);bounds=vec4(-1.,-1.,1.,1.);depth=1.;}\n"
                                    "regionSize=int(aColor.a);vUV=aUV; vDepth=depth; vFog=vec2(0.);}\n";

static const char fragment_shader[] = "layout(location=1) out vec4 surface;uniform sampler2D uAux0;uniform sampler2D uAux1;uniform sampler2D uAux3;uniform vec4 uDraw[7];\n"
                                      "in vec2 pixel; flat in vec4 bounds; flat in uvec4 meta; flat in int regionSize;\n" VID_PSX_SAMPLING_GLSL "uint vidPsxWord(ivec2 p){uvec2 b=uvec2(round(texelFetch(uTex,p,0).rg*255.));return b.x|(b.y<<8u);}\n"
                                      "void main(){vec2 xy=pixel/vDepth;if(any(lessThan(xy,bounds.xy))||any(greaterThanEqual(xy,bounds.zw)))discard;\n"
                                      "uint flags=meta.z;if((flags&2048u)!=0u&&!gl_FrontFacing)discard; vec3 c=vColor.rgb; bool blend=(flags&2u)!=0u;\n"
                                      "surface=vec4(0.,0.,0.,1.);if((flags&32u)!=0u){float visibility=texelFetch(uAux0,ivec2(0),0).r;if(visibility==0.)discard;c*=visibility;}\n"
                                      "if((flags&262144u)!=0u){vec2 q=vec2(xy.x/uDraw[2].z,1.-(xy.y-uDraw[0].w)/uDraw[2].w);if(texture(uAux3,q).r<1.)discard;}\n"
                                      "if((flags&64u)!=0u)c=vec3(texelFetch(uAux0,ivec2(0),0).r*.5);\n"
                                      "if((flags&8u)!=0u){vec2 p=vUV-.5;ivec2 a=ivec2(floor(p));vec2 f=fract(p);vec3 rgb=vec3(0.);\n"
                                      "for(int j=0;j<4;j++){ivec2 d=ivec2(j&1,j>>1);vec2 weight=mix(vec2(1.)-f,f,vec2(d));\n"
                                      "ivec2 q=clamp(a+d,ivec2(bounds.xy),ivec2(bounds.zw)-1);rgb+=vidPsxColor(vidPsxWord(q),0u,true).rgb*weight.x*weight.y;}outColor=vec4(rgb,1.);return;}\n"
                                      "if((flags&4096u)!=0u){ivec2 o=ivec2(meta.w&255u,meta.w>>8u);ivec2 size=ivec2(regionSize&255,regionSize>>8)+1;\n"
                                      "uint word;uint cls=blend?((flags&16u)!=0u?2u:1u):0u;\n"
                                      "vec2 local=vUV+vec2(.5)-vec2(o);if(blend&&((meta.x>>5u)&3u)!=2u){uint nearest=vidPsxDecode(meta.x,meta.y,ivec2(floor(vUV+.5)));cls=(nearest&32768u)!=0u?2u:1u;}\n"
                                      "vec4 tex=vidPsxSample(local,meta.x,meta.y,ivec4(o,size),0u,cls,true,false,word);if(tex.a==0.)discard;\n"
                                      "c=tex.rgb*((flags&1u)!=0u?vec3(1.):c*(255./128.));surface.r=(word&32768u)!=0u?1.:0.;blend=blend&&(word&32768u)!=0u;}\n"
                                      "else if((flags&4u)!=0u){uint w=meta.w; ivec2 mask=ivec2(w&31u,(w>>5u)&31u)*8;\n"
                                      "ivec2 off=ivec2((w>>10u)&31u,(w>>15u)&31u)*8;\n"
                                      "ivec2 uv=((ivec2(floor(vUV))&(~mask))|(off&mask))&ivec2(255);\n"
                                      "uint word=vidPsxDecode(meta.x,meta.y,uv); if(word==0u)discard;\n"
                                      "vec3 tex=vidPsxColor(word,0u,false).rgb; c=tex*((flags&1u)!=0u?vec3(1.):c*(255./128.));\n"
                                      "surface.r=(word&32768u)!=0u?1.:0.;blend=blend&&(word&32768u)!=0u;}\n"
                                      "uint mode=(meta.x>>5u)&3u; c=min(c,vec3(1.));\n"
                                      "if((flags&16u)!=0u){if(!blend)discard; outColor=vec4(c,1.);return;}\n"
                                      "if(!blend)outColor=vec4(c,1.);else if(mode==2u)discard;\n"
                                      "else if(mode==0u)outColor=vec4(c*.5,.5);else outColor=vec4(mode==3u?c*.25:c,0.);}\n";

// sky leaves depth clear, cutouts and opaque geometry write actual coverage
static const char flare_shader[] = "void main(){float visible=0.;float taps=0.;\n"
                                   "for(int y=0;y<8;y++)for(int x=0;x<8;x++){vec2 d=(vec2(x,y)+.5)*.25-1.;if(dot(d,d)>1.)continue;taps+=1.;\n"
                                   "vec2 p=(uParams[0].xy+d*7.)/uParams[0].zw;if(any(lessThan(p,vec2(0.)))||any(greaterThanEqual(p,vec2(1.))))continue;\n"
                                   "if(texture(uTex,vec2(p.x,1.-p.y)).r>=1.)visible+=1.;}outColor=vec4(visible/taps,0.,0.,1.);}\n";

static void init_sun(void)
{
    hd.sun.shader = vid_shader_create(hd_flares_vertex_shader(), flare_shader);
    HD_FLARES_CONFIG config = {HD_FLARES_GPU, 1, 1, VID_RGBA8, hd.sun.shader, 1};
    hd.sun.resolve = hd_flares_create(&config);
    hd.sun.world = vid_target_create_scene();
    // subtractive passes can leave valid scene color with zero alpha
    hd.sun.copy_shader = vid_shader_create(hd_flares_vertex_shader(), "void main(){outColor=vec4(texture(uTex,vUV).rgb,1.);}");
    hd.sun.copy = vid_mat_create();
    hd.sun.triangle = vid_mesh_create(3);
    XASSERT(hd.sun.resolve && hd.sun.world && hd.sun.copy_shader && hd.sun.copy && hd.sun.triangle);
    VID_VERTEX *v = vid_mesh_data(hd.sun.triangle);
    for (uint32 i = 0; i < 3; ++i)
    {
        float u = i == 1 ? 2.f : 0.f, t = i == 2 ? 2.f : 0.f;
        v[i] = (VID_VERTEX){
            {u * 2 - 1, t * 2 - 1, 0, 1},
            {u, t},
            {1, 1, 1, 1}
        };
    }
    vid_mesh_commit(hd.sun.triangle);
    vid_mesh_static(hd.sun.triangle);
    vid_mat_data(hd.sun.copy)->shader = hd.sun.copy_shader;
    vid_mat_data(hd.sun.copy)->texture = vid_target_texture(hd.sun.world);
    vid_mat_commit(hd.sun.copy);
}

void hd_sun_direction(const SVECTOR *direction)
{
    hd.sun.direction = *direction;
}

void hd_sun_probe(const sint16 *scale, sint32 ghosts, sint32 overlay)
{
    for (uint32 i = 0; i < 8; ++i)
    {
        hd.sun.scale[i] = scale[i] / 256.f;
    }
    hd.sun.ghosts = ghosts;
    hd.sun.overlay = overlay;
}

static void bind_visibility(VID_TEXTURE *visibility, VID_TEXTURE *intensity)
{
    for (uint32 i = 0; i < 5; ++i)
    {
        VID_MATERIAL_DATA *data = vid_mat_data(hd.material[i]);
        data->aux[3] = visibility ? vid_target_depth_texture(hd.sun.world) : NULL;
        data->aux[0] = visibility;
        data->aux[1] = intensity;
        vid_mat_commit(hd.material[i]);
    }
}

static void hd_resources(void)
{
    if (hd.vram)
        return;
    init_sun();
    hd.shader = vid_shader_create(vertex_shader, fragment_shader);
    hd.vram = vid_tex_create(1024, 512);
    XASSERT(hd.shader && hd.vram);
    hd.world_shader = vid_shader_create(world_vertex, world_fragment);
    static const char prefix[] = "#define CAR_LIGHTING 1\n";
    char *source = malloc(sizeof(prefix) + sizeof(world_fragment));
    XASSERT(source);
    memcpy(source, prefix, sizeof(prefix) - 1);
    memcpy(source + sizeof(prefix) - 1, world_fragment, sizeof(world_fragment));
    hd.surface_shader = vid_shader_create_cube(world_vertex, source);
    free(source);
    XASSERT(hd.world_shader && hd.surface_shader);
    for (uint32 i = 0; i < 5; ++i)
    {
        static const uint32 blends[] = {VID_BLEND_NONE, VID_BLEND_ALPHA, VID_BLEND_ADD, VID_BLEND_SUBTRACT, VID_BLEND_ADD};
        hd.world_material[i] = vid_mat_create();
        VID_MATERIAL_DATA *data = vid_mat_data(hd.world_material[i]);
        data->texture = hd.vram;
        data->shader = hd.world_shader;
        data->depth_test = 1;
        data->depth_write = i == 0;
        data->cull = 2;
        data->surface_write = VID_SURFACE_WITH_COLOR;
        data->params[0] = (float)i;
        data->blend = blends[i];
        vid_mat_commit(hd.world_material[i]);
    }
    hd.version = ~gpu_vram_version();
    for (uint32 i = 0; i < 5; ++i)
    {
        hd.material[i] = vid_mat_create();
        VID_MATERIAL_DATA *data = vid_mat_data(hd.material[i]);
        data->surface_write = VID_SURFACE_WITH_COLOR;
        data->texture = hd.vram;
        data->shader = hd.shader;
        data->blend = i == 4 ? VID_BLEND_NONE : i & 1 ? VID_BLEND_SUBTRACT : VID_BLEND_PREMULTIPLIED;
        data->depth_test = i >= 2;
        data->depth_write = i == 4;
        vid_mat_commit(hd.material[i]);
    }
}

static void upload_vram(void)
{
    uint32 version = gpu_vram_version();
    if (version == hd.version)
        return;
    uint8 *pixels = vid_tex_data(hd.vram);
    for (uint32 y = 0; y < 512; ++y)
    {
        uint32 row = gpu_vram_row_version(y);
        if (hd.row_versions[y] == row && hd.uploaded)
            continue;
        hd.row_versions[y] = row;
        for (uint32 i = y * 1024; i < (y + 1) * 1024; ++i)
        {
            pixels[i * 4] = (uint8)VRAM[i];
            pixels[i * 4 + 1] = (uint8)(VRAM[i] >> 8);
        }
        vid_tex_commit_rows(hd.vram, y, 1);
    }
    hd.uploaded = 1;
    hd.version = version;
}

static uint32 emit_draw(VID_VERTEX3D *out, const GpuDrawPrimitive *draw, uint32 flags)
{
    static const uint8 order[] = {0, 1, 2, 2, 1, 3};
    uint32 count = draw->count == 3 ? 3 : 6;
    uint32 region = draw->texture_window & 0xfffff;
    float size = 1.f;
    if ((flags & HD_FILTER) && (flags & GPU_DRAW_TEXTURE) && !region)
    {
        sint32 x = 255, y = 255, u = 0, v = 0;
        for (uint32 i = 0; i < draw->count; ++i)
        {
            const GpuDrawVertex *point = draw->vertex + i;
            if (x > point->u)
                x = point->u;
            if (y > point->v)
                y = point->v;
            if (u < point->u)
                u = point->u;
            if (v < point->v)
                v = point->v;
        }
        region = (uint32)(x | (y << 8));
        size = (float)((u - x) | ((v - y) << 8));
    }
    else
        flags &= ~HD_FILTER;
    for (uint32 i = 0; i < count; ++i)
    {
        uint32 corner = order[i];
        const GpuDrawVertex *v = &draw->vertex[draw->count == 2 ? corner & 1 : corner];
        VID_VERTEX3D *vertex = out + i;
        float x = (float)v->x, y = (float)v->y;
        if (draw->count == 2)
        {
            sint32 dx = draw->vertex[1].x - draw->vertex[0].x;
            sint32 dy = draw->vertex[1].y - draw->vertex[0].y;
            if (abs(dx) >= abs(dy))
            {
                x += (corner & 1) == (dx >= 0);
                y += corner >> 1;
            }
            else
            {
                y += (corner & 1) == (dy >= 0);
                x += corner >> 1;
            }
        }
        *vertex = (VID_VERTEX3D){
            {x, y, 0, 0},
            {(float)v->u, (float)v->v},
            {((v->rgb >> 16) & 255) / 255.f, ((v->rgb >> 8) & 255) / 255.f, (v->rgb & 255) / 255.f, size},
            {(float)draw->clip[0], (float)draw->clip[1], (float)draw->clip[2], (float)draw->clip[3]},
            {(float)draw->page, (float)draw->clut, (float)flags, (float)region}
        };
    }
    return count;
}

static uint32 emit_ghosts(VID_VERTEX3D *vertices)
{
    uint32 used = 0;
    DRAWENV *env = &hd.layer[0].environment;
    GpuDrawPrimitive draw = {
        .count = 4, .clip = {env->clip.x, env->clip.y, env->clip.x + env->clip.w, env->clip.y + env->clip.h}
    };
    static const uint32 order[] = {0, 8, 7, 6, 5, 4, 3, 2, 1};
    for (uint32 n = 0; n < (hd.sun.ghosts ? 9u : 2u); ++n)
    {
        uint32 i = order[n];
        const FLARE_SPRITE *sprite = flare.sprite + i;
        const POLY_FT4 *quad = sprite->packet + hd.bank;
        draw.page = quad->p[1].attr;
        draw.clut = quad->p[0].attr;
        for (uint32 j = 0; j < 4; ++j)
        {
            const POINT_T *p = quad->p + j;
            draw.vertex[j] = (GpuDrawVertex){0, 0, p->uv.u, p->uv.v, 0x808080};
        }
        uint32 flags = (uint32)GPU_DRAW_BLEND | GPU_DRAW_TEXTURE | HD_FILTER | (i ? 96 : 0) | (n < 2 ? HD_DISC : HD_GHOST);
        uint32 count = emit_draw(vertices + used, &draw, flags);
        static const uint32 corners[] = {0, 1, 2, 2, 1, 3};
        for (uint32 j = 0; j < count; ++j)
        {
            VID_VERTEX3D *v = vertices + used + j;
            v->pos[0] = sprite->width * ((corners[j] & 1) ? .5f : -.5f);
            v->pos[1] = sprite->height * ((corners[j] & 2) ? .5f : -.5f);
            v->pos[2] = n < 2 ? 0.f : hd.sun.scale[i];
        }
        used += count;
    }
    if (hd.sun.ghosts && hd.sun.overlay)
    {
        const POLY_F4 *quad = &flare.overlay[hd.bank];
        draw.page = 32;
        for (uint32 j = 0; j < 4; ++j)
        {
            draw.vertex[j] = (GpuDrawVertex){env->ofs[0] + quad->p[j].x, env->ofs[1] + quad->p[j].y, 0, 0, quad->rgbc.r * 0x010101u};
        }
        used += emit_draw(vertices + used, &draw, GPU_DRAW_BLEND | 32 | HD_FILL_VIEW);
    }
    return used;
}

static uint32 emit_sky(VID_VERTEX3D *vertices, const DRAW_LAYER *layer)
{
    const PSX_RECT *clip = &layer->environment.clip;
    uint32 used = 0;
    for (uint32 j = layer->sky_count; j; --j)
    {
        const HD_SKY *sky = layer->sky + j - 1;
        GpuDrawPrimitive draw = sky->draw;
        draw.clip[0] = clip->x;
        draw.clip[1] = clip->y;
        draw.clip[2] = clip->x + clip->w;
        draw.clip[3] = clip->y + clip->h;
        uint32 count = emit_draw(vertices + used, &draw, draw.flags | HD_FILTER);
        static const uint32 corners[] = {0, 1, 2, 2, 1, 3};
        for (uint32 i = 0; i < count; ++i)
        {
            const VECTOR *v = sky->vertices + corners[i];
            float *pos = vertices[used++].pos;
            pos[0] = (float)v->vx;
            pos[1] = (float)v->vy;
            pos[2] = (float)v->vz;
            pos[3] = (float)(layer->base + sky->pose + 1);
        }
    }
    return used;
}

void hd_trails(void)
{
    if (xport_is_headless())
        return;
    memcpy(hd.trails[0], hd.trails[1], sizeof(hd.trails[0]));
    for (uint32 i = 0; i < TRAIL_CAPACITY; ++i)
    {
        hd.trails[1][i].segment = surface_effects.segments[i];
        hd.trails[1][i].packet = surface_effects.packets[i][frame_state.buffer_index];
    }
    if (hd.reseed)
        memcpy(hd.trails[0], hd.trails[1], sizeof(hd.trails[0]));
}

// collapse removed sections towards their join, including slots reused in the same tick
static uint32 emit_trail(VID_VERTEX3D *out, const DRAW_LAYER *layer, const HD_TRAIL_SAMPLE *a, const HD_TRAIL_SAMPLE *b)
{
    const HD_TRAIL_SAMPLE *sample = b ? b : a;
    const POLY_FT4 *p = &sample->packet;
    const HD_POSE *camera = &layer->geometry.poses[layer->world.pose].current;
    GpuDrawPrimitive draw = {.count = 4, .page = p->p[1].attr, .clut = p->p[0].attr};
    for (uint32 j = 0; j < 4; ++j)
        draw.vertex[j] = (GpuDrawVertex){0, 0, p->p[j].uv.u, p->p[j].uv.v, (p->rgbc.r << 16) | (p->rgbc.g << 8) | p->rgbc.b};
    uint32 used = 0;
    for (uint32 pass = 0; pass <= (uint32)((draw.page & 96) == 64); ++pass)
    {
        emit_draw(out + used, &draw, HD_TRAIL | HD_DEPTH | (uint32)GPU_DRAW_TEXTURE | GPU_DRAW_BLEND | (pass << 4));
        static const uint32 corners[] = {0, 1, 2, 2, 1, 3};
        for (uint32 j = 0; j < 6; ++j)
        {
            uint32 k = corners[j];
            const SVECTOR *prev = a ? a->segment.edge + k : b->segment.edge + (k | 2);
            const SVECTOR *curr = b ? b->segment.edge + k : a->segment.edge + (k | 2);
            VID_VERTEX3D *v = out + used++;
            v->n[0] = (float)prev->vx;
            v->n[1] = (float)prev->vy;
            v->n[2] = (float)prev->vz;
            v->n[3] = (float)((a ? a : b)->packet.rgbc.rgbc & 0xffffff);
            v->pos[0] = (float)curr->vx;
            v->pos[1] = (float)curr->vy;
            v->pos[2] = (float)curr->vz;
            for (uint32 c = 0; c < 3; ++c)
            {
                float offset = (float)((sint32)sample->segment.position.bits[c] >> 8) + camera->origin[c];
                v->pos[c] += offset;
                v->n[c] += offset;
            }
            v->pos[3] = (float)(layer->base + layer->world.pose + 1);
        }
    }
    return used;
}

static uint32 emit_trails(VID_VERTEX3D *out, const DRAW_LAYER *layer)
{
    uint32 used = 0;
    for (uint32 i = 0; i < TRAIL_CAPACITY; ++i)
    {
        const HD_TRAIL_SAMPLE *a = hd.trails[0] + i, *b = hd.trails[1] + i;
        sint32 old = a->segment.flags & 2, current = b->segment.flags & 2;
        if (old && current && (a->segment.age + 1 == b->segment.age || !memcmp(&a->segment, &b->segment, sizeof(a->segment))))
            used += emit_trail(out + used, layer, a, b);
        else
        {
            if (old)
                used += emit_trail(out + used, layer, a, NULL);
            if (current)
                used += emit_trail(out + used, layer, NULL, b);
        }
    }
    return used;
}

static uint32 emit_car_quads(VID_VERTEX3D *vertices, DRAW_LAYER *layer, sint32 shadow)
{
    uint32 used = 0;
    const PSX_RECT *clip = &layer->environment.clip;
    for (uint32 j = 0; j < layer->quad_count; ++j)
    {
        const CAR_QUAD *quad = layer->quads + j;
        if (quad->shadow != shadow)
            continue;
        GpuDrawPrimitive draw = {
            .count = 4, .page = quad->page, .clut = quad->clut, .clip = {clip->x, clip->y, clip->x + clip->w, clip->y + clip->h}
        };
        for (uint32 i = 0; i < 4; ++i)
        {
            draw.vertex[i] = (GpuDrawVertex){0, 0, quad->uv[i] & 255, quad->uv[i] >> 8, ((quad->rgb & 255) << 16) | (quad->rgb & 0xff00) | ((quad->rgb >> 16) & 255)};
        }
        uint32 flags = (quad->textured ? (uint32)GPU_DRAW_TEXTURE | HD_FILTER : 0) | HD_DEPTH | (shadow ? (uint32)GPU_DRAW_BLEND | HD_SHADOW : HD_WHEEL);
        for (uint32 pass = 0; pass <= (uint32)shadow; ++pass)
        {
            emit_draw(vertices + used, &draw, flags | (pass << 4));
            static const uint32 corners[] = {0, 1, 2, 2, 1, 3};
            for (uint32 i = 0; i < 6; ++i)
            {
                const SVECTOR *v = quad->vertices + corners[i];
                float *pos = vertices[used++].pos;
                pos[0] = (float)v->vx;
                pos[1] = (float)v->vy;
                pos[2] = (float)v->vz;
                pos[3] = (float)(layer->base + quad->pose + 1);
            }
        }
    }
    return used;
}

// use original packets only for ordering, atlas selection and static layout
static void bind_ui(VID_VERTEX3D *out, const DRAW_LAYER *layer, const HD_DRAW *entry)
{
    const HD_UI *u = &layer->ui, *old = &layer->previous_ui;
    for (uint32 i = 0; i < 3; ++i)
    {
        VID_VERTEX3D *v = out + i;
        uint32 k = i + entry->part, id = entry->ui;
        if (id <= sizeof(menu_motion[0]) / sizeof(menu_motion[0][0]))
        {
            const MENU_MOTION *now = &menu_motion[1][id - 1], *previous = &menu_motion[0][id - 1];
            float delta[2] = {0};
            for (uint32 axis = 0; axis < 2; ++axis)
            {
                v->pos[axis] += now->fraction[axis];
                if (previous->bytes)
                {
                    delta[axis] = previous->position[axis] - now->position[axis];
                    if (k & (1u << axis))
                        delta[axis] += previous->size[axis] - now->size[axis];
                }
            }
            v->pos[2] = delta[0];
            v->color[3] = delta[1];
            v->extra[2] += HD_MOTION;
        }
        else if (id >= HD_MOTION)
        {
            float dx = 0, dy = 0;
            if (id == HD_MOTION)
            {
                v->pos[1] += u->popup_y - u->rounded_y;
                if ((old->valid & 4) && old->serial == u->serial)
                {
                    dx = old->popup_x - u->popup_x;
                    dy = old->popup_y - u->popup_y;
                }
            }
            else
            {
                uint32 part = (id - HD_MOTION - 1) * 2;
                if ((part == HUD_HEALTH_BOTTOM && k < 2) || (part == HUD_HEALTH_TOP && k >= 2))
                    continue;
                uint32 edge = part == HUD_HEALTH_TOP || (part == HUD_HEALTH_DELTA && k >= 2);
                v->pos[1] += u->health[edge] - u->edge[edge];
                if (old->valid & 8)
                    dy = old->health[edge] - u->health[edge];
            }
            v->pos[2] = dx;
            v->color[3] = dy;
            v->extra[2] += HD_MOTION;
        }
        else if (id >= HD_FLAG)
        {
            uint32 cell = id - HD_FLAG;
            v->pos[0] = u->flag_x + layer->environment.ofs[0];
            v->pos[1] = u->flag_y + layer->environment.ofs[1];
            v->pos[2] = (float)(u->phase & 4095);
            v->color[3] = (float)((old->valid & 2) && old->phase + 1 == u->phase);
            v->extra[3] = (float)((cell / 5 + (k & 1)) + 8 * (cell % 5 + (k >> 1)));
            v->extra[2] += HD_FLAG + (((cell / 5 + cell % 5) & 1) ? HD_CHECKER : 0);
        }
        else
        {
            uint32 part = id - HD_NEEDLE;
            v->pos[0] = u->cx + layer->environment.ofs[0];
            v->pos[1] = u->cy + layer->environment.ofs[1] + (part >= 2 ? 2.f : 0.f);
            v->pos[2] = u->angle;
            v->color[3] = (old->valid & 1) ? old->angle : u->angle;
            v->extra[3] = (float)(i + 4 * (part & 1));
            v->extra[2] += HD_NEEDLE;
        }
    }
}

static uint32 build_mesh(void)
{
    uint32 required = 66 + 24 * TRAIL_CAPACITY, used = 0;
    for (uint32 i = 0; i < 3; ++i)
    {
        if (i < hd.views || (i == 2 && hd.kind == FRAME_PAUSE))
            required += (hd.layer[i].count + hd.layer[i].quad_count + hd.layer[i].sky_count) * 12;
    }
    if (hd.capacity < required)
    {
        if (hd.mesh)
            vid_mesh_free(hd.mesh);
        hd.capacity = required + 4096;
        hd.mesh = vid_mesh_create_3d(hd.capacity);
        hd.pass = realloc(hd.pass, hd.capacity / 3);
        XASSERT(hd.pass && hd.mesh);
    }
    VID_VERTEX3D *vertices = vid_mesh_data_3d(hd.mesh);
    if (hd.kind == FRAME_MENU || hd.kind == FRAME_RESULTS || hd.kind == FRAME_LOADING)
    {
        sint32 w = (sint32)hd.width, y = (sint32)(hd.bank << 8);
        GpuDrawPrimitive background = {
            .vertex = {{0, y, 0, y, 0}, {w, y, w, y, 0}, {0, y + 256, 0, y + 256, 0}, {w, y + 256, w, y + 256, 0}},
              .clip = {0,               y,               w,                           y + 256                    },
              .count = 4
        };
        used += emit_draw(vertices, &background, 8);
    }
    for (uint32 i = 0; i < 3; ++i)
    {
        if (i >= hd.views && !(i == 2 && hd.kind == FRAME_PAUSE))
            continue;
        DRAW_LAYER *layer = &hd.layer[i];
        layer->quad_start = used;
        if (!i && hd.race == FRAME_SINGLE && layer->world.active)
            used += emit_trails(vertices + used, layer);
        layer->shadow_start = used;
        used += emit_car_quads(vertices + used, layer, 1);
        layer->wheel_start = used;
        used += emit_car_quads(vertices + used, layer, 0);
        layer->quad_end = used;
        used += emit_sky(vertices + used, layer);
        layer->sky_end_vertex = used;
        layer->world.split = used;
        for (uint32 j = 0; j < layer->count; ++j)
        {
            if (!layer->world.active && j == layer->model_marker)
                layer->world.split = used;
            const HD_DRAW *entry = layer->draws + j;
            const GpuDrawPrimitive *draw = &entry->primitive;
            if (!i && hd.sun.active && j == hd.sun.marker)
            {
                hd.sun.boundary = used;
                used += emit_ghosts(vertices + used);
            }
            uint32 flags = draw->flags & (7 | 64 | HD_ANCHOR_LEFT | HD_ANCHOR_RIGHT | HD_FILL_VIEW);
            uint32 first = used;
            used += emit_draw(vertices + used, draw, flags);
            if (entry->ui && draw->count == 3)
                bind_ui(vertices + first, layer, entry);
            if (entry->face)
            {
                bind_face(layer, entry, vertices + first);
                if (layer->world.active || hd.kind == FRAME_MENU)
                {
                    flags |= HD_DEPTH;
                    for (uint32 k = first; k < used; ++k)
                    {
                        vertices[k].extra[2] = (float)flags;
                    }
                }
            }
            if ((flags & GPU_DRAW_BLEND) && (draw->page & 96) == 64)
            {
                uint32 second = used;
                used += emit_draw(vertices + used, draw, flags | 16);
                if (entry->ui && draw->count == 3)
                    bind_ui(vertices + second, layer, entry);
                if (entry->face)
                    bind_face(layer, entry, vertices + second);
            }
        }
        if (!i && hd.sun.active && hd.sun.marker == layer->count)
        {
            hd.sun.boundary = used;
            used += emit_ghosts(vertices + used);
        }
    }
    for (uint32 i = 0; i < used; i += 3)
    {
        uint32 flags = (uint32)vertices[i].extra[2];
        uint32 pass = (flags >> 4) & 1;
        if (flags & HD_DEPTH)
            pass = (flags & GPU_DRAW_BLEND) ? pass + 2 : 4;
        hd.pass[i / 3] = (uint8)pass;
    }
    if (used)
        vid_mesh_commit_range(hd.mesh, 0, used);
    return used;
}

static void select_world(WORLD_SECTION *slot, const HD_TRANSFORM *camera, float half_width, float half_height)
{
    const MATRIXF *m = &camera->view;
    float focal = (float)camera->current.focal;
    sint32 changed = 0;
    for (uint32 i = 0; i < slot->groups; ++i)
    {
        WORLD_GROUP *group = &slot->group[i];
        float x = group->center.x + camera->current.origin[0];
        float y = group->center.y + camera->current.origin[1];
        float z = group->center.z + camera->current.origin[2];
        float eye[3];
        for (uint32 j = 0; j < 3; ++j)
        {
            eye[j] = m->m[j][0] * x + m->m[j][1] * y + m->m[j][2] * z + m->t[j];
        }
        float r = group->radius;
        float w = half_width * (eye[2] + r) + focal * r * camera->current.scale[0];
        float h = half_height * (eye[2] + r) + focal * r * camera->current.scale[1];
        sint32 visible = eye[2] + r > 0 && eye[2] - r < HD_FAR && eye[0] * focal >= -w && eye[0] * focal <= w && eye[1] * focal >= -h && eye[1] * focal <= h;
        changed |= visible != group->visible;
        group->visible = visible;
    }
    if (!changed)
        return;
    uint32 *indices = vid_index_data(slot->indices);
    slot->visible_count = 0;
    slot->blends.count = 0;
    for (uint32 i = 0; i < slot->groups; ++i)
    {
        const WORLD_GROUP *group = &slot->group[i];
        if (group->visible && group->count)
        {
            memcpy(indices + slot->visible_count, slot->source + group->first, group->count * sizeof(uint32));
            for (uint32 t = 0; t < group->count; t += 3)
                append_blend(&slot->blends, slot->visible_count + t, 3, slot->modes[(group->first + t) / 3]);
            slot->visible_count += group->count;
        }
    }
    vid_index_commit(slot->indices, slot->visible_count);
}

static sint32 submit_geometry(VID_MATERIAL **materials, VID_GEOMETRY *mesh, VID_INDEX *indices, uint32 count, const BLEND_LIST *list, sint32 blended)
{
    if (!count)
        return 1;
    if (!blended)
    {
        vid_pass(materials[0]);
        return vid_submit(mesh, indices, 0, count);
    }
    for (uint32 i = 0; i < list->count; ++i)
    {
        const BLEND_RUN *run = list->runs + i;
        vid_pass(materials[run->pass]);
        if (!vid_submit(mesh, indices, run->first, run->count))
            return 0;
    }
    return 1;
}

// reject a cube face only when every group lies outside its 90 degree frustum
static sint32 cube_section_visible(const WORLD_SECTION *slot, const HD_TRANSFORM *camera, const CAR_LIGHT *light)
{
    const MATRIXF *m = &camera->view;
    for (uint32 i = 0; i < slot->groups; ++i)
    {
        const WORLD_GROUP *group = slot->group + i;
        if (!group->count)
            continue;
        float x = group->center.x + camera->current.origin[0];
        float y = group->center.y + camera->current.origin[1];
        float z = group->center.z + camera->current.origin[2];
        float eye[3], face[3];
        for (uint32 j = 0; j < 3; ++j)
        {
            eye[j] = m->m[j][0] * x + m->m[j][1] * y + m->m[j][2] * z + m->t[j];
        }
        for (uint32 j = 0; j < 3; ++j)
        {
            const float *row = light->capture[j];
            face[j] = row[0] * eye[0] + row[1] * eye[1] + row[2] * eye[2] + row[3];
        }
        float limit = face[2] + 2.f * group->radius;
        if (face[2] + group->radius > 0 && face[0] >= -limit && face[0] <= limit && face[1] >= -limit && face[1] <= limit)
            return 1;
    }
    return 0;
}

static sint32 submit_world(DRAW_LAYER *layer, const HD_MODEL *asset, sint32 blended)
{
    WORLD_VIEW *world = &layer->world;
    const HD_TRANSFORM *camera = &layer->geometry.poses[asset ? asset->pose : world->pose];
    const PSX_RECT *clip = &layer->environment.clip;
    float x = clip->x * hd.aspect, w = clip->w * hd.aspect;
    const float near_z = 1.f, far_z = HD_FAR;
    float uniforms[26][4] = {
        {0},
        {0},
        {0},
        {camera->current.origin[0], camera->current.origin[1], camera->current.origin[2], (float)camera->current.focal},
        {layer->environment.ofs[0] + camera->current.x + (clip->x + clip->w * .5f) * (hd.aspect - 1.f), (float)(layer->environment.ofs[1] + camera->current.y), (far_z + near_z) / (far_z - near_z), -2.f * far_z * near_z / (far_z - near_z)},
        {x, (float)clip->y, x + w, (float)(clip->y + clip->h)},
        {2.f / (hd.width * hd.aspect), -2.f / hd.height, -1.f, 1.f + 2.f * hd.top / hd.height},
    };
    for (uint32 j = 0; j < 3; ++j)
    {
        memcpy(uniforms[j], camera->view.m[j], 3 * sizeof(float));
        uniforms[j][3] = camera->view.t[j];
    }
    if (asset)
        memcpy(uniforms + 7, asset->lighting, sizeof(asset->lighting));
    else
    {
        const MATRIXF *aux = &layer->geometry.poses[world->auxiliary].view;
        for (uint32 i = 0; i < 3; ++i)
            memcpy(uniforms[7 + i], aux->m[i], 3 * sizeof(float));
    }
    const CAR_LIGHT *light = &layer->light;
    VID_MATERIAL **materials = hd.world_material;
    if (light->mode)
    {
        uniforms[22][0] = (float)light->mode;
        memcpy(uniforms + 23, light->capture, sizeof(light->capture));
    }
    else if (light->ready && world->active)
    {
        memcpy(uniforms + 13, light->light, sizeof(light->light));
        memcpy(uniforms + 19, light->inverse, sizeof(light->inverse));
        uniforms[22][1] = (float)(asset && asset->car);
        materials = layer->light.surface;
        // keep each local car bound to its own probe in both viewports
        if (!online_active() && asset && asset->car && asset->car <= hd.views)
        {
            CAR_LIGHT *owner = &hd.layer[asset->car - 1].light;
            if (owner->ready && owner->owner == asset->car)
                materials = owner->surface;
        }
    }
    vid_uniforms(uniforms[0], 26);
    if (asset)
        return submit_geometry(materials, asset->mesh, asset->indices, asset->count, &asset->blends, blended);
    for (uint32 i = 0; i < world->active; ++i)
    {
        WORLD_SECTION *slot = world->slots + i;
        if (!slot->mesh)
            continue;
        if (light->mode == 1)
        {
            if (!blended)
                slot->cube_visible = cube_section_visible(slot, camera, light);
            if (!slot->cube_visible)
                continue;
            if (!submit_geometry(materials, slot->mesh, slot->all, slot->total, &slot->all_blends, blended))
                return 0;
            continue;
        }
        if (!blended)
            select_world(slot, camera, w * .5f, clip->h * .5f);
        if (!submit_geometry(materials, slot->mesh, slot->indices, slot->visible_count, &slot->blends, blended))
            return 0;
    }
    return 1;
}

static sint32 submit_dynamic(uint32 first, uint32 count)
{
    float transform[28] = {2.f / (hd.width * hd.aspect), -2.f / hd.height, 0, (float)hd.top, hd.aspect, hd.phase, (float)hd.width, (float)(hd.top + hd.height), hd.sun.screen[0], hd.sun.screen[1], hd.width * hd.aspect, (float)hd.height};
    transform[14] = (HD_FAR + 1.f) / (HD_FAR - 1.f);
    transform[15] = -2.f * HD_FAR / (HD_FAR - 1.f);
    vid_uniforms(transform, 7);
    while (first < count)
    {
        uint32 pass = hd.pass[first / 3];
        uint32 end = first + 3;
        while (end < count && hd.pass[end / 3] == pass)
        {
            end += 3;
        }
        if (!vid_draw(hd.mesh, first, end - first, hd.material[pass]))
            return 0;
        first = end;
    }
    return 1;
}

static float light_dot(const float *a, const float *b)
{
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

static void light_resources(CAR_LIGHT *light)
{
    if (light->cube)
        return;
    light->cube = vid_target_create_cube_depth(CUBE_SIZE);
    light->shadow = vid_target_create_depth_array(SHADOW_SIZE, SHADOW_LAYERS);
    XASSERT(light->cube && light->shadow);
    for (uint32 i = 0; i < 5; ++i)
    {
        light->surface[i] = vid_mat_create();
        VID_MATERIAL_DATA *data = vid_mat_data(light->surface[i]);
        *data = *vid_mat_read(hd.world_material[i]);
        data->shader = hd.surface_shader;
        data->texture = vid_target_texture(light->cube);
        data->filter = VID_FILTER_TRILINEAR;
        data->aux[0] = hd.vram;
        data->aux[1] = vid_target_texture(light->shadow);
        data->aux_filter[1] = VID_FILTER_LINEAR;
        vid_mat_commit(light->surface[i]);
    }
}

static sint32 capture_quads(DRAW_LAYER *layer, sint32 sky)
{
    CAR_LIGHT *light = &layer->light;
    float uniforms[7][4] = {0};
    uniforms[3][0] = (float)light->mode;
    uniforms[3][2] = (HD_FAR + 1.f) / (HD_FAR - 1.f);
    uniforms[3][3] = -2.f * HD_FAR / (HD_FAR - 1.f);
    uniforms[3][1] = sky ? 0.f : 1.f;
    memcpy(uniforms + 4, light->capture, sizeof(light->capture));
    vid_uniforms(uniforms[0], 7);
    if (sky)
    {
        uint32 count = layer->sky_end_vertex - layer->quad_end;
        return !count || vid_draw(hd.mesh, layer->quad_end, count, hd.material[0]);
    }
    for (uint32 p = 0; p < 16; ++p)
    {
        if (!layer->wheel_count[p] || (light->mode == 1 && light->owner == p + 1))
            continue;
        if (!vid_draw(hd.mesh, layer->wheel_start + layer->wheels[p] * 6, layer->wheel_count[p] * 6, hd.material[4]))
            return 0;
    }
    return 1;
}

static sint32 capture_models(DRAW_LAYER *layer, sint32 blended)
{
    for (uint32 j = 0; j < layer->model_count; ++j)
    {
        HD_MODEL *asset = layer->models + j;
        if (layer->light.mode == 2 ? !asset->car : asset->car == layer->light.owner)
            continue;
        if (!submit_world(layer, asset, blended))
            return 0;
    }
    return 1;
}

static void light_row(const CAR_LIGHT *light, float *out, const float *axis, float scale)
{
    for (uint32 j = 0; j < 3; ++j)
    {
        out[j] = (axis[0] * light->inverse[0][j] + axis[1] * light->inverse[1][j] + axis[2] * light->inverse[2][j]) * scale;
    }
    out[3] = -light_dot(axis, light->center) * scale;
}

static sint32 capture_face(void *context, const VID_CUBE_FACE *face)
{
    DRAW_LAYER *layer = context;
    for (uint32 r = 0; r < 3; ++r)
    {
        light_row(&layer->light, layer->light.capture[r], face->rotation[r], 1.f);
    }
    return capture_quads(layer, 1) && submit_world(layer, NULL, 0) && capture_models(layer, 0) && capture_quads(layer, 0) && submit_world(layer, NULL, 1) && capture_models(layer, 1);
}

static sint32 capture_shadows(DRAW_LAYER *layer, const float *origin)
{
    CAR_LIGHT *light = &layer->light;
    const SVECTOR *sun = &hd.sun.direction;
    VECTORF d = {-(float)sun->vx, -(float)sun->vy, -(float)sun->vz};
    NormalizeVectorf(&d, &d);
    VECTORF x = {d.vz, 0, -d.vx};
    NormalizeVectorf(&x, &x);
    float axis[3][3] = {
        {x.vx,        0,                         x.vz        },
        {d.vy * x.vz, d.vz * x.vx - d.vx * x.vz, -d.vy * x.vx},
        {d.vx,        d.vy,                      d.vz        },
    };
    if (!vid_begin(0, 0, 0))
        return 0;
    for (uint32 i = 0; i < SHADOW_LAYERS; ++i)
    {
        if (!(i ? vid_target_next_part(i) : vid_target_select_depth_layer(light->shadow, i)))
            goto fail;
        VID_RECT rect = {0, 0, SHADOW_SIZE, SHADOW_SIZE};
        vid_viewport(rect);
        for (uint32 r = 0; r < 3; ++r)
        {
            float *row = light->light[i][r];
            light_row(light, row, axis[r], r == 2 ? 1.f / 8192.f : (i ? 1.f / 8500.f : 1.f / 1100.f));
            if (r < 2)
            {
                // anchor shadow texels to the track as the camera moves
                float texel = (light_dot(axis[r], origin) * (i ? 1.f / 8500.f : 1.f / 1100.f) + row[3]) * SHADOW_SIZE * .5f;
                row[3] += ((sint32)(texel + (texel < 0 ? -.5f : .5f)) - texel) * (2.f / SHADOW_SIZE);
            }
        }
        memcpy(light->capture, light->light[i], sizeof(light->capture));
        if (!capture_models(layer, 0) || !capture_quads(layer, 0))
            goto fail;
    }
    return vid_end();
fail:
    vid_cancel();
    return 0;
}

static sint32 prepare_light(DRAW_LAYER *layer, uint32 player)
{
    CAR_LIGHT *light = &layer->light;
    if (light->ready && light->stamp == hd.sun.stamp && light->phase == hd.phase)
        return 1;
    light->ready = 0;
    if (!layer->world.active)
        return 1;
    const HD_MODEL *body = NULL;
    for (uint32 i = 0; i < layer->model_count; ++i)
    {
        HD_MODEL *asset = layer->models + i;
        if (asset->car && asset->owner == &vehicle_models[asset->car - 1])
        {
            body = asset;
            if (asset->car == player + 1)
                break;
        }
    }
    if (!body)
        return 1;
    light_resources(light);
    light->owner = body->car;
    const HD_TRANSFORM *camera = layer->geometry.poses + layer->world.pose;
    const MATRIXF *m = &camera->view;
    float origin[3];
    for (uint32 i = 0; i < 3; ++i)
    {
        float norm = light_dot(m->m[i], m->m[i]);
        if (norm < .000001f)
            return 1;
        for (uint32 j = 0; j < 3; ++j)
        {
            light->inverse[j][i] = m->m[i][j] / norm;
        }
    }
    for (uint32 j = 0; j < 3; ++j)
    {
        light->center[j] = light_dot(light->inverse[j], layer->geometry.poses[body->pose].view.t);
        origin[j] = camera->current.origin[j] + light_dot(light->inverse[j], m->t);
    }
    static const float clear[3] = {.38f, .46f, .58f};
    light->mode = 1;
    sint32 ok = vid_cube_capture(light->cube, clear, capture_face, layer);
    light->mode = 2;
    if (ok)
        ok = capture_shadows(layer, origin);
    light->mode = 0;
    light->stamp = hd.sun.stamp;
    light->phase = hd.phase;
    light->ready = ok;
    return ok;
}

static sint32 visible_wheels(DRAW_LAYER *layer)
{
    if (!layer->hidden)
        return submit_dynamic(layer->wheel_start, layer->quad_end);
    uint32 p = layer->hidden - 1;
    uint32 start = layer->wheel_start + layer->wheels[p] * 6;
    return submit_dynamic(layer->wheel_start, start) && submit_dynamic(start + layer->wheel_count[p] * 6, layer->quad_end);
}

static sint32 submit_range(uint32 first, uint32 count)
{
    if (!first && hd.kind != FRAME_LOADING)
    {
        for (uint32 i = 0; i < hd.views; ++i)
        {
            DRAW_LAYER *layer = &hd.layer[i];
            if (!layer->world.active && !layer->model_count)
                continue;
            uint32 split = layer->world.split;
            XASSERT(first <= split && split <= count);
            if (!submit_dynamic(first, layer->quad_start) || !submit_dynamic(layer->quad_end, split) || (layer->world.active && (!submit_world(layer, NULL, 0) || !submit_world(layer, NULL, 1))) || !submit_dynamic(layer->quad_start, layer->light.ready ? layer->shadow_start : layer->wheel_start))
                return 0;
            for (uint32 j = 0; j < layer->model_count; ++j)
            {
                if (!layer->models[j].hidden && !submit_world(layer, layer->models + j, 0))
                    return 0;
            }
            if (!visible_wheels(layer))
                return 0;
            for (uint32 j = 0; j < layer->model_count; ++j)
            {
                if (!layer->models[j].hidden && layer->models[j].blends.count && !submit_world(layer, layer->models + j, 1))
                    return 0;
            }
            first = split;
        }
    }
    return submit_dynamic(first, count);
}

static sint32 resolve_sun(VID_RECT rect)
{
    HD_FLARES_RESULT result;
    HD_FLARES_FRAME frame = {.stamp = hd.sun.stamp};
    if (!hd_flares_read(hd.sun.resolve, &result))
        return 0;
    frame.hold = hd.kind == FRAME_PAUSE && result.ready && hd.sun.accepted == hd.sun.stamp;
    bind_visibility(NULL, hd.sun.accepted == hd.sun.stamp ? result.previous : result.current);
    if (!vid_begin(0, 0, 0))
        return 0;
    if (!vid_target_select_offscreen_size(hd.sun.world, rect.w, rect.h))
    {
        vid_cancel();
        return 0;
    }
    vid_viewport((VID_RECT){0, 0, rect.w, rect.h});
    if (!submit_range(0, hd.sun.boundary))
    {
        vid_cancel();
        return 0;
    }
    if (!vid_end())
        return 0;
    frame.texture = vid_target_depth_texture(hd.sun.world);
    const DRAW_LAYER *layer = hd.layer;
    const HD_TRANSFORM *camera = layer->geometry.poses + layer->world.pose;
    const SVECTOR *d = &hd.sun.direction;
    float eye[3];
    for (uint32 r = 0; r < 3; ++r)
    {
        const float *row = camera->view.m[r];
        eye[r] = row[0] * d->vx + row[1] * d->vy + row[2] * d->vz;
    }
    float x = eye[2] > 0.f ? camera->current.x + camera->current.focal * eye[0] / eye[2] : -2048.f;
    float y = eye[2] > 0.f ? camera->current.y + camera->current.focal * eye[1] / eye[2] : -2048.f;
    hd.sun.screen[0] = x + layer->environment.ofs[0];
    hd.sun.screen[1] = y + layer->environment.ofs[1];
    frame.params[0] = x + layer->environment.ofs[0] + hd.width * (hd.aspect - 1.f) * .5f;
    frame.params[1] = y + layer->environment.ofs[1] - (float)hd.top;
    frame.params[2] = hd.width * hd.aspect;
    frame.params[3] = (float)hd.height;
    if (!hd_flares_resolve(hd.sun.resolve, &frame, &result))
        return 0;
    bind_visibility(result.current, result.previous);
    return 1;
}

static void present_hd(void)
{
    sint32 w, h, ok = 0;
    vid_resize(&w, &h);
    if (w <= 0 || h <= 0)
        return;
    VID_RECT rect = vid_best_fit(w, h);
    hd.aspect = 1.f;
    if (hd.kind == FRAME_SINGLE || hd.kind == FRAME_SPLIT || hd.kind == FRAME_PAUSE)
    {
        if (w > rect.w)
        {
            rect.w = w < 2 * rect.w ? w : 2 * rect.w;
            rect.x = (w - rect.w) / 2;
            hd.aspect = 0.75f * rect.w / rect.h;
        }
    }
    hd_resources();
    upload_vram();
    upload_poses();
    if (hd.dirty)
    {
        hd.count = build_mesh();
        hd.dirty = 0;
    }
    for (uint32 i = 0; hd.kind != FRAME_LOADING && i < hd.views; ++i)
    {
        if (!prepare_light(hd.layer + i, online_active() ? online_slot() : i))
            goto finish;
    }
    if (hd.sun.active)
    {
        if (hd.sun.width != rect.w || hd.sun.height != rect.h)
        {
            hd_flares_reset(hd.sun.resolve);
            hd.sun.width = rect.w;
            hd.sun.height = rect.h;
        }
        if (!resolve_sun(rect))
            goto finish;
    }
    if (!vid_begin(0, 0, 0))
        goto finish;
    vid_viewport(rect);
    if ((hd.sun.active && !vid_draw(hd.sun.triangle, 0, 3, hd.sun.copy)) || !submit_range(hd.sun.active ? hd.sun.boundary : 0, hd.count))
        vid_cancel();
    else
        ok = vid_end();
finish:
    if (hd.sun.active)
    {
        bind_visibility(NULL, NULL);
        hd_flares_finish(hd.sun.resolve, ok);
        if (ok)
            hd.sun.accepted = hd.sun.stamp;
    }
}

void hd_loading_start(void)
{
    xport_set_cleanup(hd_free);
    hd.kind = FRAME_LOADING;
    hd.layer[0].sky_count = 0;
    hd.layer[0].quad_count = 0;
    hd.layer[0].model_count = 0;
    hd.layer[0].world.active = 0;
    hd.layer[0].count = 0;
    hd.sun.active = 0;
    hd.views = 1;
    hd.layer[0].geometry.count = 0;
    hd.layer[0].geometry.face_count = 0;
    memset(hd.layer[0].geometry.buckets, 0, sizeof(hd.layer[0].geometry.buckets));
    hd.bank = frame_state.loading_page ^ 1;
    PSX_RECT display = frame_state.buffers[frame_state.loading_page].display.disp;
    hd.width = display.w;
    hd.height = display.h;
    hd.top = display.y;
    hd.dirty = 1;
    hd.enabled = xport_hd && !xport_is_headless();
    gpu_set_raster(!hd.enabled);
    if (hd.enabled)
        present_hd();
}

void hd_loading_disc(POLY_FT4 *packet)
{
    hd.enabled = xport_hd && !xport_is_headless();
    gpu_set_raster(!hd.enabled);
    hd.layer[0].count = 0;
    if (hd.enabled)
        gpu_set_draw_observer(observe_draw, hd.layer);
    DrawPrimNative(packet, sizeof(*packet));
    if (hd.enabled)
    {
        gpu_set_draw_observer(NULL, NULL);
        hd.dirty = 1;
        present_hd();
    }
}

void hd_loading_stop(void)
{
    hd.views = 0;
    gpu_set_raster(1);
}

static void present_frame(void)
{
    if (hd.enabled)
        present_hd();
    else
    {
        if (hd.ready)
        {
            if (hd.kind == FRAME_PAUSE)
                replay_scene();
            PutDispEnv(&frame_state.buffers[hd.bank ^ 1].display);
        }
        if (gpu_present() && !xport_is_headless())
            xport_present_complete();
    }
}

void frame_clock_reset(FRAME_CLOCK *clock)
{
    clock->field = xport_frame();
    clock->steps = 0;
    hd.kind = clock->kind;
    hd.phase = 1;
    reset_history();
    hd.enabled = xport_hd && !xport_is_headless();
    hd.dirty = 1;
    gpu_set_raster(!hd.enabled);
}

void frame_clock_init(FRAME_CLOCK *clock, FRAME_KIND kind)
{
    *clock = (FRAME_CLOCK){.kind = kind, .fields = kind == FRAME_MENU || kind == FRAME_RESULTS ? 1 : 2};
    if (kind != FRAME_PAUSE)
    {
        hd.ready = hd.views = hd.next_view = 0;
        // present the initialized display while waiting for the first simulation step
        hd.bank = frame_state.buffer_index ^ 1;
        PSX_RECT initial = frame_state.buffers[frame_state.buffer_index].display.disp;
        hd.width = initial.w;
        hd.height = initial.h;
        hd.top = initial.y;
        memset(hd.trails, 0, sizeof(hd.trails));
        hd.race = kind;
        hd.sun.active = 0;
        hd_flares_reset(hd.sun.resolve);
        xport_set_cleanup(hd_free);
    }
    else
        hd.layer[2].count = hd.layer[2].lists = 0;
    frame_clock_reset(clock);
}

sint32 frame_step(FRAME_CLOCK *clock, uint32 scene)
{
    uint64 field;
    gpu_frame_begin();
    VSync(-1);
    gpu_frame_end();
    field = xport_frame();
    if (clock->field > field || clock->scene != scene || hd.enabled != (xport_hd && !xport_is_headless()))
    {
        sint32 was_hd = hd.enabled;
        hd_flares_reset(hd.sun.resolve);
        clock->scene = scene;
        frame_clock_reset(clock);
        field = clock->field;
        if (was_hd && !hd.enabled && hd.ready && hd.kind != FRAME_PAUSE)
            replay_scene();
    }
    // keep the last four whole steps and the fractional remainder
    uint64 debt = field - clock->field;
    if (debt / clock->fields > 4)
    {
        clock->field += (debt / clock->fields - 4) * clock->fields;
        reset_history();
    }
    if (clock->steps >= 4 || field - clock->field < clock->fields)
    {
        if (hd.enabled && hd.kind != FRAME_PAUSE)
        {
            float fract = xport_frame_fract(&field);
            float phase = field < clock->field ? 1.f : ((float)(field - clock->field) + fract) / clock->fields;
            hd.phase = phase < 1.f ? phase : 1.f;
        }
        present_frame();
        clock->steps = 0;
        return 0;
    }
    if (online_active() && !online_step(clock->kind, scene))
    {
        present_frame();
        clock->steps = 0;
        return 0;
    }
    clock->field += clock->fields;
    ++clock->steps;
    gpu_frame_begin();
    if (hd.kind != FRAME_PAUSE)
    {
        hd.next_view = 0;
        hd.sun.active = 0;
        ++hd.sun.stamp;
    }
    return 1;
}

void frame_step_end(void)
{
    if (hd.views && hd.kind != FRAME_PAUSE)
    {
        hd.reseed = 0;
        if (hd.kind == FRAME_SINGLE && !hd.sun.active)
            hd_flares_reset(hd.sun.resolve);
    }
    gpu_frame_end();
}

void frame_pause_end(void)
{
    hd.kind = hd.race;
    hd.dirty = 1;
}

void frame_clock_close(void)
{
    gpu_set_raster(1);
    if (hd.kind == FRAME_MENU)
        free_models(&hd.layer[0]);
    hd.ready = hd.views = hd.next_view = 0;
}
