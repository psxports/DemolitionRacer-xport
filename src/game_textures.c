#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "draft_signatures.h"
#include "psx_gpu.h"

typedef struct VRAM_IMAGE_BLOCK
{
    uint32 x, y, w, h;
    uint32 offset;
} VRAM_IMAGE_BLOCK;

/* Payload references remain encoded until resource owners migrate */
TEXTURE_CATALOG texture_catalog;

const char vehicle_texture_names[8][8] = {
    "MARA", "BOB", "CRUISER", "PRED", "REN", "MANTIS", "WID", "VAN"
};

sint32 draft_agent1_missing_draw_mode(sint32 mode);

TIM_IMAGE texture_tim_entry(const uint8 *data, uint32 bytes, uint32 slot)
{
    TIM_IMAGE image;
    uint32 count, start, end = bytes, i;
    if (bytes < 4u)
        abort();
    count = xport_load_le32(data);
    if (!slot || slot > count || count > (bytes - 4u) / 4u)
        abort();
    start = xport_load_le32(data + slot * 4u);
    if (start < (count + 1u) * 4u || start >= bytes)
        abort();
    /* preview directory entries can repeat or point backwards */
    for (i = 1u; i <= count; ++i)
    {
        uint32 offset = xport_load_le32(data + i * 4u);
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
    if (bytes < 12u)
        abort();
    rectangle.x = (sint16)x;
    rectangle.y = (sint16)y;
    rectangle.w = (sint16)xport_load_le16(block + 8u);
    rectangle.h = (sint16)xport_load_le16(block + 10u);
    if (gpu_load_image_span(&rectangle, block + 12u, bytes - 12u) < 0)
        abort();
}

uint32 texture_upload_tim(TIM_IMAGE image, uint32 x, uint32 y, uint32 clut_x, uint32 clut_y, uint32 load_clut)
{
    FUNCTION_MARKER(0x8001B7B0u, "SLUS_009.69");
    const uint8 *block;
    uint32 palette_bytes, pixel_bytes;
    if (image.bytes < 4u)
        abort();
    if (xport_load_le32(image.data) != 16u)
        return 16u;
    if (image.bytes < 16u)
        abort();
    block = image.data + 8u;
    palette_bytes = xport_load_le32(block) & ~3u;
    if (palette_bytes < 4u || palette_bytes > image.bytes - 12u)
        abort();
    if (load_clut)
        upload_tim_block(block, palette_bytes, clut_x, clut_y);
    block += palette_bytes;
    pixel_bytes = xport_load_le32(block);
    if (pixel_bytes > image.bytes - 8u - palette_bytes)
        abort();
    if (pixel_bytes != 4u)
        upload_tim_block(block, pixel_bytes, x, y);
    return (uint32)DrawSync(0);
}

void texture_upload_4bit_tim(const char *path, const PSX_RECT *rectangle)
{
    uint32 bytes = data_file_size(path, 1u);
    uint8 *image;
    if (rectangle->w <= 0 || rectangle->h <= 0 ||
        bytes != 64u + 2u * (uint32)rectangle->w * (uint32)rectangle->h)
        abort();
    image = malloc(bytes);
    draft_agent1_missing_diagnostic("LOADING %s\n", path);
    if (!image || data_file_read(path, image, bytes) != bytes ||
        xport_load_le32(image) != 16u || xport_load_le32(image + 4) != 8u ||
        xport_load_le32(image + 8) != 44u || xport_load_le16(image + 16) != 16u ||
        xport_load_le16(image + 18) != 1u || xport_load_le32(image + 52) != bytes - 52u ||
        xport_load_le16(image + 60) != rectangle->w || xport_load_le16(image + 62) != rectangle->h)
        abort();
    if (gpu_load_image_span(rectangle, image + 64, bytes - 64u) < 0)
        abort();
    DrawSync(0);
    free(image);
}

sint32 texture_upload_vram(const void *image, uint32 bytes)
{
    FUNCTION_MARKER(0x80015238u, "SLUS_009.69");
    const uint8 *img = image;
    const VRAM_IMAGE_BLOCK *blocks = image;
    uint32 idx;
    if (!image || ((uintptr_t)image & 3u) || sizeof(VRAM_IMAGE_BLOCK) != 20u || bytes < 2u * sizeof(VRAM_IMAGE_BLOCK))
        abort();
    draft_agent1_missing_draw_mode(1);
    for (idx = 0u; idx < 2u; ++idx)
    {
        const VRAM_IMAGE_BLOCK *block = blocks + idx;
        PSX_RECT rect;
        rect.x = (sint16)block->x;
        rect.y = (sint16)block->y;
        rect.w = (sint16)block->w;
        rect.h = (sint16)block->h;
        if (rect.w < 0 || rect.h < 0 || (block->offset & 3u) || block->offset > bytes ||
            (uint32)rect.w * (uint32)rect.h > (bytes - block->offset) / 2u)
            abort();
        LoadImagePSX(&rect, (uint32 *)(img + block->offset));
    }
    return DrawSync(0);
}

void texture_catalog_set(void *data, uint32 data_ref, uint32 bytes)
{
    FUNCTION_MARKER(0x80039A4Cu, "SLUS_009.69");
    if (!data || ((uintptr_t)data & 1u) || sizeof(TEXTURE_RECORD) != 26u ||
        offsetof(TEXTURE_RECORD, tpage) != 8u || offsetof(TEXTURE_RECORD, clut) != 10u ||
        offsetof(TEXTURE_RECORD, x) != 12u || offsetof(TEXTURE_RECORD, clut_x) != 16u ||
        offsetof(TEXTURE_RECORD, w) != 22u || offsetof(TEXTURE_RECORD, v) != 25u || bytes < sizeof(TEXTURE_RECORD))
        abort();
    texture_catalog.records = data;
    texture_catalog.data_ref = data_ref;
    texture_catalog.capacity = bytes / sizeof(TEXTURE_RECORD);
}

static sint32 texture_name_matches(const TEXTURE_RECORD *record, const char *name)
{
    FUNCTION_MARKER(0x80039A58u, "SLUS_009.69");
    uint32 offset;
    for (offset = 0; offset < 8u; ++offset)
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
        if (left >= 97u)
            left = (left - 32u) & 255u;
        if (right >= 97u)
            right = (right - 32u) & 255u;
        if (left != right)
        {
            return 0;
        }
    }
    return 1;
}

TEXTURE_RECORD *texture_lookup(const char *name)
{
    FUNCTION_MARKER(0x80039ADCu, "SLUS_009.69");
    const TEXTURE_CATALOG catalog = texture_catalog;
    uint32 idx = 0u;
    for (;;)
    {
        TEXTURE_RECORD *record;
        if (!catalog.records || idx >= catalog.capacity)
            abort();
        record = catalog.records + idx;
        if (texture_name_matches(record, name))
            return record;
        if (!record->name[0])
        {
            draft_agent1_missing_diagnostic("couldn't find texture %s\n", name);
            if (!idx)
                abort();
            return record - 1;
        }
        ++idx;
    }
}

const TEXTURE_RECORD *texture_find(const char *name)
{
    FUNCTION_MARKER(0x800BE730u, "GAME.BIN");
    const TEXTURE_CATALOG catalog = texture_catalog;
    uint32 idx = 0u;
    for (;;)
    {
        const TEXTURE_RECORD *texture;
        if (!catalog.records || idx >= catalog.capacity)
            abort();
        texture = catalog.records + idx;
        if (texture_name_matches(texture, name))
            return texture;
        if (!texture->name[0])
            break;
        ++idx;
    }
    draft_agent1_missing_diagnostic("couldn't find texture %s\n", name);
    return NULL;
}

static void model_reset_colors(MODEL_MESH model)
{
    FUNCTION_MARKER(0x80017484u, "SLUS_009.69");
    const MODEL_HEADER *header;
    uint32 group, first, second, used = 0u;
    if (model.bytes < sizeof(MODEL_HEADER) || ((uintptr)model.data & 3u))
        abort();
    header = (const MODEL_HEADER *)model.data;
    group = header->groups_offset;
    first = header->packet_offset[0];
    second = header->packet_offset[1];
    if (header->signature != 0x00585350u || header->renderer != 1 ||
        header->vertices_offset != sizeof(*header) ||
        group != sizeof(*header) + header->vertex_count * sizeof(SVECTOR) ||
        group > first || first > second || second > model.bytes || second - first != model.bytes - second)
        abort();
    for (;;)
    {
        uint32 kind, count, stride, packet_bytes, item;
        if (first - group < 4u)
            abort();
        count = xport_load_le16(model.data + group);
        kind = model.data[group + 2u];
        stride = model.data[group + 3u];
        group += 4u;
        if (!stride)
        {
            if (count || group != first || used != second - first)
                abort();
            return;
        }
        packet_bytes = kind == 0u ? 32u : kind == 3u ? 52u : 40u;
        if (kind > 3u || !count || count > 32767u ||
            stride != (kind < 2u ? 20u : kind == 2u ? 44u : 56u) ||
            count > (first - group) / stride || count > (second - first - used) / packet_bytes)
            abort();
        for (item = 0u; item < count; ++item)
        {
            uint8 *face = model.data + group;
            uint32 vertex, colors = kind < 2u ? 1u : 3u + (kind & 1u);
            for (vertex = 0u; vertex < 3u + (kind & 1u); ++vertex)
            {
                sint16 index = (sint16)xport_load_le16(face + vertex * 2u);
                if (index < 0 || index >= header->vertex_count)
                    abort();
            }
            for (vertex = 0u; vertex < colors; ++vertex)
            {
                memset(face + 8u + vertex * 4u, 128, 3u);
            }
            if (kind < 2u)
            {
                memset(model.data + first + used + 4u, 128, 3u);
                memset(model.data + second + used + 4u, 128, 3u);
            }
            group += stride;
            used += packet_bytes;
        }
    }
}

void vehicle_prepare_model(MODEL_MESH model, const TEXTURE_RECORD *tex0, const TEXTURE_RECORD *tex1)
{
    model_reset_colors(model);
    FUNCTION_MARKER(0x8001AB18u, "SLUS_009.69");
    const MODEL_HEADER *header = (const MODEL_HEADER *)model.data;
    const uint8 *stream = model.data + header->groups_offset;
    uint8 *first = model.data + header->packet_offset[0];
    uint8 *second = model.data + header->packet_offset[1];
    uint32 type, item, vertex, stride, vertices, uv_step, tpage_offset;
    const TEXTURE_RECORD *tex;
    uint32 width_a, height_a, width_b, height_b, width, height;
    uint32 origin_u_a, origin_v_a, origin_u_b, origin_v_b, origin_u, origin_v;
    uint32 coordinate, offset;
    uint16 palette;
    sint32 count;
    while (stream[3] != 0u)
    {
        count = (sint16)xport_load_le16(stream);
        type = stream[2];
        stream += 4u;
        origin_u_a = tex0->u;
        origin_v_a = tex0->v;
        origin_u_b = tex1->u;
        origin_v_b = tex1->v;
        height_a = (uint8)(tex0->h - 1u) + 1u;
        width_a = (uint8)(tex0->w - 1u) + 1u;
        width_b = (uint8)(tex1->w - 1u) + 1u;
        height_b = (uint8)(tex1->h - 1u) + 1u;
        if (type <= 3u)
        {
            vertices = (type & 1u) ? 4u : 3u;
            stride = type == 0u ? 32u : type == 3u ? 52u : 40u;
            uv_step = type < 2u ? 8u : 12u;
            tpage_offset = type < 2u ? 22u : 26u;
            for (item = 0u; (sint32)item < count; ++item)
            {
                if (xport_load_le16(second + 14u) != 0u)
                {
                    tex = tex0;
                    width = width_a;
                    height = height_a;
                    origin_u = origin_u_a;
                    origin_v = origin_v_a;
                }
                else
                {
                    tex = tex1;
                    width = width_b;
                    height = height_b;
                    origin_u = origin_u_b;
                    origin_v = origin_v_b;
                }
                palette = tex->tpage;
                xport_store_le16(first + tpage_offset, palette);
                xport_store_le16(second + tpage_offset, palette);
                palette = tex->clut;
                xport_store_le16(first + 14u, palette);
                xport_store_le16(second + 14u, palette);
                for (vertex = 0u; vertex < vertices; ++vertex)
                {
                    offset = 12u + vertex * uv_step;
                    coordinate = origin_u + ((uint32)first[offset] * width >> 8);
                    first[offset] = (uint8)coordinate;
                    second[offset] = (uint8)coordinate;
                }
                for (vertex = 0u; vertex < vertices; ++vertex)
                {
                    offset = 13u + vertex * uv_step;
                    coordinate = origin_v + ((uint32)first[offset] * height >> 8);
                    first[offset] = (uint8)coordinate;
                    second[offset] = (uint8)coordinate;
                }
                first += stride;
                second += stride;
                stream += type < 2u ? 20u : type == 2u ? 44u : 56u;
            }
        }
    }
}
