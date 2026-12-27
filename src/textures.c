#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "game.h"
#include "psx_gpu.h"

typedef struct VRAM_IMAGE_BLOCK
{
    uint32 x, y, w, h;
    uint32 offset;
} VRAM_IMAGE_BLOCK;

/* Payload references remain encoded until resource owners migrate */
TEXTURE_CATALOG texture_catalog;

const char vehicle_texture_names[8][8] = {"MARA", "BOB", "CRUISER", "PRED", "REN", "MANTIS", "WID", "VAN"};

TIM_IMAGE texture_tim_entry(const uint8 *data, uint32 bytes, uint32 slot)
{
    TIM_IMAGE image;
    uint32 count, start, end = bytes, i;
    XASSERT(bytes >= 4);
    const uint32 *directory = (const uint32 *)data;
    count = directory[0];
    XASSERT(slot && slot <= count && count <= (bytes - 4) / 4);
    start = directory[slot];
    XASSERT(start >= (count + 1) * 4 && start < bytes);
    /* preview directory entries can repeat or point backwards */
    for (i = 1; i <= count; ++i)
    {
        uint32 offset = directory[i];
        if (offset > start && offset < end)
            end = offset;
    }
    image.data = data + start;
    image.bytes = end - start;
    return image;
}

static void upload_tim_block(const uint8 *block, uint32 bytes, uint32 x, uint32 y)
{
    PSX_RECT rectangle;
    TIM_BLOCK_HEADER header;
    XASSERT(bytes >= sizeof(header));
    memcpy(&header, block, sizeof(header));
    rectangle.x = (sint16)x;
    rectangle.y = (sint16)y;
    rectangle.w = (sint16)header.width;
    rectangle.h = (sint16)header.height;
    {
        sint32 loaded = gpu_load_image_span(&rectangle, block + sizeof(header), bytes - sizeof(header)) >= 0;
        XASSERT(loaded);
    }
}

uint32 texture_upload_tim(TIM_IMAGE image, uint32 x, uint32 y, uint32 clut_x, uint32 clut_y, uint32 load_clut)
{
    FUNCTION_MARKER(0x8001B7B0, "SLUS_009.69");
    const uint8 *block;
    uint32 palette_bytes, pixel_bytes;
    XASSERT(image.bytes >= 4);
    uint32 magic;
    memcpy(&magic, image.data, sizeof(magic));
    if (magic != 16)
        return 16;
    XASSERT(image.bytes >= 16);
    block = image.data + 8;
    memcpy(&palette_bytes, block, sizeof(palette_bytes));
    palette_bytes &= ~3;
    XASSERT(palette_bytes >= 4 && palette_bytes <= image.bytes - 12);
    if (load_clut)
        upload_tim_block(block, palette_bytes, clut_x, clut_y);
    block += palette_bytes;
    memcpy(&pixel_bytes, block, sizeof(pixel_bytes));
    XASSERT(pixel_bytes <= image.bytes - 8 - palette_bytes);
    if (pixel_bytes != 4)
        upload_tim_block(block, pixel_bytes, x, y);
    return DrawSync(0);
}

typedef struct TIM_4BIT_HEADER
{
    TIM_HEADER header;
    uint16 palette[16];
    TIM_BLOCK_HEADER image;
} TIM_4BIT_HEADER;

typedef char TIM_4BIT_SIZE_CHECK[sizeof(TIM_4BIT_HEADER) == 64 ? 1 : -1];

void texture_upload_4bit_tim(const char *path, const PSX_RECT *rectangle)
{
    uint32 bytes = data_file_size(path, 1);
    uint8 *image;
    XASSERT(rectangle->w > 0 && rectangle->h > 0 && bytes == 64 + 2u * rectangle->w * rectangle->h);
    image = malloc(bytes);
    const TIM_4BIT_HEADER *tim = (const TIM_4BIT_HEADER *)image;
    {
        sint32 loaded = image && data_file_read(path, image, bytes) == bytes && tim->header.magic == 16 && tim->header.mode == 8 && tim->header.block.bytes == 44 && tim->header.block.width == 16 && tim->header.block.height == 1 && tim->image.bytes == bytes - 52 && tim->image.width == rectangle->w && tim->image.height == rectangle->h;
        XASSERT(loaded);
    }
    {
        sint32 loaded = gpu_load_image_span(rectangle, image + sizeof(*tim), bytes - sizeof(*tim)) >= 0;
        XASSERT(loaded);
    }
    DrawSync(0);
    free(image);
}

sint32 texture_upload_vram(const void *image, uint32 bytes)
{
    FUNCTION_MARKER(0x80015238, "SLUS_009.69");
    const uint8 *img = image;
    const VRAM_IMAGE_BLOCK *blocks = image;
    uint32 idx;
    XASSERT(image && !(((uintptr)image & 3u)) && sizeof(VRAM_IMAGE_BLOCK) == 20u && bytes >= 2u * sizeof(VRAM_IMAGE_BLOCK));
    SetDispMask(1);
    for (idx = 0; idx < 2; ++idx)
    {
        const VRAM_IMAGE_BLOCK *block = blocks + idx;
        PSX_RECT rect;
        rect.x = (sint16)block->x;
        rect.y = (sint16)block->y;
        rect.w = (sint16)block->w;
        rect.h = (sint16)block->h;
        XASSERT(rect.w >= 0 && rect.h >= 0 && !((block->offset & 3)) && block->offset <= bytes && rect.w * (uint32)rect.h <= (bytes - block->offset) / 2);
        LoadImagePSX(&rect, (uint32 *)(img + block->offset));
    }
    return DrawSync(0);
}

void texture_catalog_set(void *data, uint32 data_ref, uint32 bytes)
{
    FUNCTION_MARKER(0x80039A4C, "SLUS_009.69");
    XASSERT(data && !(((uintptr)data & 1u)) && sizeof(TEXTURE_RECORD) == 26u && offsetof(TEXTURE_RECORD, tpage) == 8u && offsetof(TEXTURE_RECORD, clut) == 10u && offsetof(TEXTURE_RECORD, x) == 12u && offsetof(TEXTURE_RECORD, clut_x) == 16u && offsetof(TEXTURE_RECORD, w) == 22u && offsetof(TEXTURE_RECORD, v) == 25u && bytes >= sizeof(TEXTURE_RECORD));
    texture_catalog.records = data;
    texture_catalog.data_ref = data_ref;
    texture_catalog.capacity = bytes / sizeof(TEXTURE_RECORD);
}

static sint32 texture_name_matches(const TEXTURE_RECORD *record, const char *name)
{
    FUNCTION_MARKER(0x80039A58, "SLUS_009.69");
    uint32 offset;
    for (offset = 0; offset < 8; ++offset)
    {
        uint32 left = record->name[offset], right = (uint8)name[offset];
        if (!left)
        {
            return !right;
        }
        if (!right)
        {
            return 0;
        }
        if (left >= 97)
            left = left - 32 & 255;
        if (right >= 97)
            right = right - 32 & 255;
        if (left != right)
        {
            return 0;
        }
    }
    return 1;
}

TEXTURE_RECORD *texture_lookup(const char *name)
{
    FUNCTION_MARKER(0x80039ADC, "SLUS_009.69");
    const TEXTURE_CATALOG catalog = texture_catalog;
    uint32 idx = 0;
    for (;;)
    {
        TEXTURE_RECORD *record;
        XASSERT(catalog.records && idx < catalog.capacity);
        record = catalog.records + idx;
        if (texture_name_matches(record, name))
            return record;
        if (!record->name[0])
        {
            XASSERT(idx);
            return record - 1;
        }
        ++idx;
    }
}

const TEXTURE_RECORD *texture_find(const char *name)
{
    FUNCTION_MARKER(0x800BE730, "GAME.BIN");
    const TEXTURE_CATALOG catalog = texture_catalog;
    uint32 idx = 0;
    for (;;)
    {
        const TEXTURE_RECORD *texture;
        XASSERT(catalog.records && idx < catalog.capacity);
        texture = catalog.records + idx;
        if (texture_name_matches(texture, name))
            return texture;
        if (!texture->name[0])
            break;
        ++idx;
    }
    return NULL;
}

static void model_reset_colors(MODEL_MESH model)
{
    FUNCTION_MARKER(0x80017484, "SLUS_009.69");
    const MODEL_HEADER *header;
    uint32 group, first, second, used = 0;
    XASSERT(model.bytes >= sizeof(MODEL_HEADER) && !(((uintptr)model.data & 3u)));
    header = (const MODEL_HEADER *)model.data;
    group = header->groups_offset;
    first = header->packet_offset[0];
    second = header->packet_offset[1];
    XASSERT(header->signature == 0x00585350 && header->renderer == 1 && header->vertices_offset == sizeof(*header) && group == sizeof(*header) + header->vertex_count * sizeof(SVECTOR) && group <= first && first <= second && second <= model.bytes && second - first == model.bytes - second);
    for (;;)
    {
        uint32 kind, count, stride, packet_bytes, item;
        XASSERT(first - group >= 4);
        uint16 face_count;
        memcpy(&face_count, model.data + group, sizeof(face_count));
        count = face_count;
        kind = model.data[group + 2];
        stride = model.data[group + 3];
        group += 4;
        if (!stride)
        {
            XASSERT(!(count) && group == first && used == second - first);
            return;
        }
        packet_bytes = kind == 0 ? 32 : kind == 3 ? 52 : 40;
        XASSERT(!(kind > 3 || !count || count > 32767 || stride != (kind < 2 ? 20 : kind == 2 ? 44 : 56u) || count > (first - group) / stride || count > (second - first - used) / packet_bytes));
        for (item = 0; item < count; ++item)
        {
            uint8 *face = model.data + group;
            uint32 vertex, colors = kind < 2 ? 1 : 3 + (kind & 1);
            for (vertex = 0; vertex < 3 + (kind & 1); ++vertex)
            {
                sint16 index;
                memcpy(&index, face + vertex * sizeof(index), sizeof(index));
                XASSERT(index >= 0 && index < header->vertex_count);
            }
            for (vertex = 0; vertex < colors; ++vertex)
            {
                memset(face + 8 + vertex * 4, 128, 3);
            }
            if (kind < 2)
            {
                memset(model.data + first + used + 4, 128, 3);
                memset(model.data + second + used + 4, 128, 3);
            }
            group += stride;
            used += packet_bytes;
        }
    }
}

/* callers validate type and packet extent before binding */
uint8 *texture_bind_face(TEXTURED_FACE *face, uint8 *packet, uint32 type)
{
    face->tag = (uint32 *)packet;
    face->corners = 3 + (type & 1);
    if (type < 2)
    {
        face->color[0] = type == 0 ? &((POLY_FT3 *)packet)->rgbc : &((POLY_FT4 *)packet)->rgbc;
        POINT_T *points = type == 0 ? ((POLY_FT3 *)packet)->p : ((POLY_FT4 *)packet)->p;
        face->palette = &points[0].attr;
        face->page = &points[1].attr;
        for (uint32 corner = 0; corner < face->corners; ++corner)
        {
            face->position[corner] = &points[corner].xy;
            face->uv[corner] = &points[corner].uv;
        }
        packet += type == 0 ? sizeof(POLY_FT3) : sizeof(POLY_FT4);
    }
    else
    {
        POINT_CT *points = type == 2 ? ((POLY_GT3 *)packet)->p : ((POLY_GT4 *)packet)->p;
        face->palette = &points[0].attr;
        face->page = &points[1].attr;
        for (uint32 corner = 0; corner < face->corners; ++corner)
        {
            face->color[corner] = &points[corner].rgbc;
            face->position[corner] = &points[corner].xy;
            face->uv[corner] = &points[corner].uv;
        }
        packet += type == 2 ? sizeof(POLY_GT3) : sizeof(POLY_GT4);
    }
    return packet;
}

void vehicle_prepare_model(MODEL_MESH model, const TEXTURE_RECORD *tex0, const TEXTURE_RECORD *tex1)
{
    model_reset_colors(model);
    FUNCTION_MARKER(0x8001AB18, "SLUS_009.69");
    const MODEL_HEADER *header = (const MODEL_HEADER *)model.data;
    const uint8 *stream = model.data + header->groups_offset;
    uint8 *first = model.data + header->packet_offset[0];
    uint8 *second = model.data + header->packet_offset[1];
    while (stream[3])
    {
        uint16 count;
        uint32 type = stream[2];
        uint32 descriptor_size = stream[3];
        memcpy(&count, stream, sizeof(count));
        stream += 4;
        for (uint32 item = 0; item < count; ++item)
        {
            TEXTURED_FACE a, b;
            first = texture_bind_face(&a, first, type);
            second = texture_bind_face(&b, second, type);
            const TEXTURE_RECORD *tex = *b.palette ? tex0 : tex1;
            uint32 width = tex->w ? tex->w : 256;
            uint32 height = tex->h ? tex->h : 256;
            *a.page = tex->tpage;
            *b.page = tex->tpage;
            *a.palette = tex->clut;
            *b.palette = tex->clut;
            for (uint32 vertex = 0; vertex < a.corners; ++vertex)
            {
                uint8 u = (uint8)(tex->u + ((a.uv[vertex]->u * width) >> 8));
                a.uv[vertex]->u = u;
                b.uv[vertex]->u = u;
            }
            for (uint32 vertex = 0; vertex < a.corners; ++vertex)
            {
                uint8 v = (uint8)(tex->v + ((a.uv[vertex]->v * height) >> 8));
                a.uv[vertex]->v = v;
                b.uv[vertex]->v = v;
            }
        }
        stream += count * descriptor_size;
    }
}
