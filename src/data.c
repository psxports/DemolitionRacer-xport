#include "game.h"
#include "psx_gpu.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct FILE_INDEX_RECORD
{
    char name[32];
    uint32 bytes;
    uint32 sector;
} FILE_INDEX_RECORD;

typedef char FILE_INDEX_RECORD_SIZE_CHECK[sizeof(FILE_INDEX_RECORD) == 40 ? 1 : -1];

static FILE_INDEX_RECORD file_index[512];
static uint32 file_count;

/* mesh packets need stable GPU links across allocations and stream compaction */
static uint8 *resource_storage;
RESOURCE_HEAP resource_heap;
static RESOURCE_STREAM_HEAP resource_stream_heap;

static void data_path(char destination[256], const char *path)
{
    size_t length = 5;
    strcpy(destination, "DATA/");
    if (!strncmp(path, "cdrom:", 6))
        path += 6;
    while (*path == '/' || *path == '\\')
    {
        ++path;
    }
    while (*path && *path != ';')
    {
        char value = *path++;
        XASSERT(length < 255 && value != ':' && (value != '.' || *path != '.'));
        destination[length++] = value == '\\' ? '/' : value;
    }
    destination[length] = 0;
}

static FILE *data_open(const char *path, char resolved[256], long *length)
{
    FILE *file;
    data_path(resolved, path);
    file = xport_fopen(resolved, "rb");
    XASSERT(file);
    if (fseek(file, 0, SEEK_END) || (*length = ftell(file)) < 0 || fseek(file, 0, SEEK_SET))
    {
        fclose(file);
        XASSERT(!"file size query failed");
    }
    return file;
}

uint32 data_file_read(const char *path, void *destination, uint32 capacity)
{
    char resolved[256];
    long length;
    FILE *file = data_open(path, resolved, &length);
    uint32 bytes = (uint32)length;
    if (bytes > capacity || xport_fread(destination, 1, bytes, file) != bytes)
    {
        fclose(file);
        XASSERT(!"resource read failed");
    }
    fclose(file);
    return bytes;
}

uint32 data_catalog_load(void)
{
    FUNCTION_MARKER(0x80041E24, "SLUS_009.69");
    char resolved[256];
    long len;
    uint32 idx;
    FILE *file = data_open("DD.IDX", resolved, &len);
    if (len < sizeof(file_index) || xport_fread(file_index, 1, sizeof(file_index), file) != sizeof(file_index))
    {
        fclose(file);
        XASSERT(!"catalog read failed");
    }
    fclose(file);
    file_count = 0;
    for (idx = 0; idx < 512; ++idx)
    {
        FILE_INDEX_RECORD *rec = file_index + idx;
        if (!rec->name[0])
            return idx * 40;
        {
            sint32 valid = memchr(rec->name, 0, sizeof(rec->name)) != NULL;
            XASSERT(valid);
        }
        /* Preserve archive metadata while payloads come from extracted files */
        rec->sector += 10;
        file_count = idx + 1;
    }
    return 512;
}

static sint32 data_find_file(const char *path)
{
    FUNCTION_MARKER(0x80041D50, "SLUS_009.69");
    uint32 idx;
    for (idx = 0; idx < file_count; ++idx)
    {
        if (!strcmp(path, file_index[idx].name))
            return idx;
    }
    return -1;
}

uint32 data_file_size(const char *path, uint32 enabled)
{
    FUNCTION_MARKER(0x80042488, "SLUS_009.69");
    sint32 idx;
    if (!enabled)
        return 0;
    idx = data_find_file(path);
    XASSERT(idx >= 0);
    return file_index[idx].bytes;
}

uint32 data_file_aligned_size(const char *path, uint32 enabled)
{
    FUNCTION_MARKER(0x800423EC, "SLUS_009.69");
    sint32 idx;
    if (!enabled)
        return 0;
    idx = data_find_file(path);
    XASSERT(idx >= 0);
    return ((file_index[idx].bytes + 2047) >> 11) << 11;
}

void resource_heap_init(uint32 capacity)
{
    FUNCTION_MARKER(0x8004250C, "SLUS_009.69");
    XASSERT(capacity == MENU_RESOURCE_BYTES || capacity == RACE_RESOURCE_BYTES);
    if (!resource_storage)
    {
        resource_storage = gpu_packet_alloc(MENU_RESOURCE_BYTES);
        XASSERT(resource_storage);
    }
    memset(&resource_heap, 0, sizeof(resource_heap));
    resource_heap.capacity = capacity;
    resource_heap.free_bytes = capacity;
    resource_heap.blocks[0].units = capacity >> 4;
}

uint8 *resource_heap_alloc(uint32 bytes)
{
    FUNCTION_MARKER(0x80042544, "SLUS_009.69");
    RESOURCE_BLOCK *blocks = resource_heap.blocks;
    uint32 previous = resource_heap.search;
    uint32 units = (bytes >> 4) + ((bytes & 15) != 0) + 1;
    uint32 block, remaining;
    if (previous != RESOURCE_UNIT_LIMIT)
    {
        block = blocks[previous].next_free;
        for (;;)
        {
            if (blocks[block].units >= units)
                break;
            if (block == resource_heap.search)
                goto exhausted;
            previous = block;
            block = blocks[block].next_free;
        }
        remaining = blocks[block].units - units;
        if (remaining)
        {
            blocks[block].units = remaining;
            block += remaining;
            blocks[block].units = units;
        }
        else if (previous == block)
            previous = RESOURCE_UNIT_LIMIT;
        else
            blocks[previous].next_free = blocks[block].next_free;
        blocks[block].next_free = RESOURCE_UNIT_LIMIT;
        resource_heap.search = previous;
        resource_heap.free_bytes -= units * 16;
        return resource_storage + (block + 1) * 16;
    }
exhausted:
    for (;;)
    {
        SetDispMask(0);
        SetDispMask(1);
    }
}

/* extended glyphs observe the original encoded texture location */
uint32 resource_texture_code(const uint8 *records)
{
    return 0x801FF400 - resource_heap.capacity + (uint32)(records - resource_storage);
}

void resource_heap_release(uint8 *allocation)
{
    FUNCTION_MARKER(0x8004261C, "SLUS_009.69");
    RESOURCE_BLOCK *blocks = resource_heap.blocks;
    uint32 previous = resource_heap.search;
    uintptr offset = (uintptr)allocation - (uintptr)resource_storage;
    uint32 block, next;
    XASSERT(offset >= 16u && offset <= resource_heap.capacity && !((offset & 15)));
    block = (uint32)(offset >> 4) - 1u;
    XASSERT(blocks[block].units && blocks[block].next_free == RESOURCE_UNIT_LIMIT);
    resource_heap.free_bytes += blocks[block].units * 16;
    if (previous == RESOURCE_UNIT_LIMIT)
    {
        blocks[block].next_free = block;
        resource_heap.search = block;
        return;
    }
    for (;;)
    {
        next = blocks[previous].next_free;
        if (previous < block && block < next || previous >= next && (previous < block || block < next))
            break;
        previous = next;
    }
    if (block + blocks[block].units == next)
    {
        blocks[block].units += blocks[next].units;
        blocks[block].next_free = blocks[next].next_free;
        blocks[next].units = 0;
        if (previous == next)
        {
            blocks[block].next_free = block;
            resource_heap.search = block;
            return;
        }
    }
    else
        blocks[block].next_free = next;
    if (previous + blocks[previous].units == block)
    {
        blocks[previous].units += blocks[block].units;
        blocks[previous].next_free = blocks[block].next_free;
        blocks[block].units = 0;
    }
    else
        blocks[previous].next_free = block;
    resource_heap.search = previous;
}

void resource_stream_init(uint8 *buffer, uint32 capacity)
{
    FUNCTION_MARKER(0x800427C8, "SLUS_009.69");
    RESOURCE_STREAM_HEAP *heap = &resource_stream_heap;
    XASSERT(buffer && capacity >= 16 && !(capacity & 15));
    memset(heap, 0, sizeof(*heap));
    heap->base = buffer;
    heap->capacity = capacity;
    heap->free_bytes = capacity;
    heap->blocks[0].bytes = capacity;
    heap->count = 1;
}

static void stream_compact(RESOURCE_STREAM_HEAP *heap)
{
    uint32 read_index, write_index = 0;
    uint8 *destination = heap->base;
    ++heap->compaction_count;
    DrawSync(0);
    for (read_index = 0; read_index < heap->count; ++read_index)
    {
        STREAM_BLOCK block = heap->blocks[read_index];
        if (!block.owner)
            continue;
        if (block.owner->data != destination + 16)
        {
            memmove(destination + 16, block.owner->data, block.bytes - 16);
            block.owner->data = destination + 16;
        }
        heap->blocks[write_index++] = block;
        destination += block.bytes;
    }
    heap->search = 0;
    if (heap->free_bytes)
    {
        heap->search = write_index;
        heap->blocks[write_index].owner = NULL;
        heap->blocks[write_index++].bytes = heap->free_bytes;
    }
    heap->count = write_index;
}

void resource_stream_alloc(uint32 bytes, STREAM_BUFFER *owner)
{
    FUNCTION_MARKER(0x80042924, "SLUS_009.69");
    RESOURCE_STREAM_HEAP *heap = &resource_stream_heap;
    uint32 attempt, needed;
    XASSERT(!(owner->data) && bytes <= 0xFFFFFFE0 && heap->count);
    /* preserve the original 16-byte charge and high-end splitting */
    needed = (bytes + 15 & ~15) + 16;
    for (attempt = 0; attempt < 2; ++attempt)
    {
        uint32 index = heap->search;
        do
        {
            STREAM_BLOCK *block = &heap->blocks[index];
            if (!block->owner && block->bytes >= needed)
            {
                uint32 i, remaining = block->bytes - needed;
                uint8 *start = heap->base;
                for (i = 0; i < index; ++i)
                {
                    start += heap->blocks[i].bytes;
                }
                if (remaining)
                {
                    XASSERT(heap->count < STREAM_BLOCK_LIMIT);
                    for (i = heap->count; i > index + 1; --i)
                    {
                        heap->blocks[i] = heap->blocks[i - 1];
                    }
                    ++heap->count;
                    block->bytes = remaining;
                    ++block;
                }
                block->bytes = needed;
                block->owner = owner;
                heap->search = index;
                heap->free_bytes -= needed;
                owner->data = start + remaining + 16;
                owner->bytes = bytes;
                return;
            }
            index = (index + 1) % heap->count;
        } while (index != heap->search);
        if (!attempt)
            stream_compact(heap);
    }
    owner->data = NULL;
    owner->bytes = 0;
}

static void stream_join_next(RESOURCE_STREAM_HEAP *heap, uint32 index)
{
    uint32 i;
    heap->blocks[index].bytes += heap->blocks[index + 1].bytes;
    --heap->count;
    for (i = index + 1; i < heap->count; ++i)
    {
        heap->blocks[i] = heap->blocks[i + 1];
    }
}

void resource_stream_release(STREAM_BUFFER *owner)
{
    FUNCTION_MARKER(0x80042B3C, "SLUS_009.69");
    RESOURCE_STREAM_HEAP *heap = &resource_stream_heap;
    uint32 index;
    for (index = 0; index < heap->count; ++index)
    {
        if (heap->blocks[index].owner == owner)
            break;
    }
    XASSERT(index != heap->count);
    hd_forget(owner->data, owner->bytes);
    owner->data = NULL;
    owner->bytes = 0;
    heap->free_bytes += heap->blocks[index].bytes;
    heap->blocks[index].owner = NULL;
    if (index + 1 < heap->count && !heap->blocks[index + 1].owner)
        stream_join_next(heap, index);
    if (index && !heap->blocks[index - 1].owner)
        stream_join_next(heap, index - 1);
    heap->search = index ? index - 1 : heap->count - 1;
}

void resource_stream_shutdown(void)
{
    hd_world_free();
    RESOURCE_STREAM_HEAP *heap = &resource_stream_heap;
    uint32 i;
    for (i = 0; i < heap->count; ++i)
    {
        if (heap->blocks[i].owner)
        {
            heap->blocks[i].owner->data = NULL;
            heap->blocks[i].owner->bytes = 0;
        }
    }
    resource_heap_release(heap->base);
    memset(heap, 0, sizeof(*heap));
}

typedef struct RNC_INPUT
{
    const uint8 *cursor;
    uint32 remaining;
    uint32 bits;
    uint32 mask;
} RNC_INPUT;

RNC_RECORD rnc_record(const uint8 *data, uint32 bytes)
{
    RNC_RECORD record;
    {
        sint32 valid = bytes >= 19 && !(memcmp(data, "RNC", 3)) && data[3] == 2;
        XASSERT(valid);
    }
    record.decoded_bytes = (uint32)data[4] << 24 | (uint32)data[5] << 16 | (uint32)data[6] << 8 | data[7];
    record.packed_bytes = (uint32)data[8] << 24 | (uint32)data[9] << 16 | (uint32)data[10] << 8 | data[11];
    XASSERT(record.packed_bytes && record.packed_bytes <= bytes - 18 && record.decoded_bytes <= 2147482623);
    record.packed = data + 18;
    return record;
}

uint32 rnc_capacity(const RNC_RECORD *record)
{
    FUNCTION_MARKER(0x80015150, "SLUS_009.69");
    return record->decoded_bytes + 1024;
}

static uint32 rnc_byte(RNC_INPUT *input)
{
    XASSERT(input->remaining);
    --input->remaining;
    return *input->cursor++;
}

static uint32 rnc_bit(RNC_INPUT *input)
{
    uint32 bit;
    if (!input->mask)
    {
        input->bits = rnc_byte(input);
        input->mask = 128;
    }
    bit = (input->bits & input->mask) != 0;
    input->mask >>= 1;
    return bit;
}

static uint32 rnc_distance(RNC_INPUT *input, uint32 length)
{
    uint32 high = 0;
    if (length != 2 && rnc_bit(input))
    {
        high = rnc_bit(input);
        if (rnc_bit(input))
        {
            high = 4 | high << 1 | rnc_bit(input);
            if (!rnc_bit(input))
                high = high << 1 | rnc_bit(input);
        }
        else if (!high)
            high = 2 | rnc_bit(input);
    }
    return (high << 8 | rnc_byte(input)) + 1;
}

void rnc_decode(const RNC_RECORD *record, uint8 *destination, uint32 capacity)
{
    FUNCTION_MARKER(0x8004395C, "SLUS_009.69");
    XASSERT(capacity >= record->decoded_bytes);
    RNC_INPUT input = {record->packed, record->packed_bytes, 0, 0};
    uint32 written = 0;
    /* skip the first two control bits */
    input.bits = rnc_byte(&input);
    input.mask = 32;
    for (;;)
    {
        uint32 length, distance, i;
        if (!rnc_bit(&input))
        {
            XASSERT(written != record->decoded_bytes);
            destination[written++] = (uint8)rnc_byte(&input);
            continue;
        }
        if (!rnc_bit(&input))
        {
            length = 4 + rnc_bit(&input);
            if (rnc_bit(&input))
                length = 2 * (length - 1) + rnc_bit(&input);
            if (length == 9)
            {
                uint32 groups = 0;
                for (i = 0; i < 4; ++i)
                {
                    groups = groups << 1 | rnc_bit(&input);
                }
                length = (groups + 3) * 4;
                XASSERT(length <= input.remaining && length <= record->decoded_bytes - written);
                memcpy(destination + written, input.cursor, length);
                input.cursor += length;
                input.remaining -= length;
                written += length;
                continue;
            }
        }
        else if (!rnc_bit(&input))
            length = 2;
        else if (!rnc_bit(&input))
            length = 3;
        else
        {
            length = rnc_byte(&input);
            if (!length)
            {
                if (rnc_bit(&input))
                    continue;
                break;
            }
            length += 8;
        }
        distance = rnc_distance(&input, length);
        XASSERT(distance <= written && length <= record->decoded_bytes - written);
        /* a match can consume bytes written earlier in the same run */
        for (i = 0; i < length; ++i)
        {
            destination[written] = destination[written - distance];
            ++written;
        }
    }
    XASSERT(written == record->decoded_bytes);
}

void rnc_unpack(const RNC_RECORD *record, uint8 *destination, uint32 capacity)
{
    FUNCTION_MARKER(0x80015074, "SLUS_009.69");
    XASSERT(capacity >= record->decoded_bytes);
    xport_bios_enter_critical();
    rnc_decode(record, destination, capacity);
    xport_bios_exit_critical();
}
