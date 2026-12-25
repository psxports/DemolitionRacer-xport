#include "draft_signatures.h"
#include "psx_spu.h"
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
static sint32 stream_sector_origin;

RESOURCE_HEAP resource_heap;
RESOURCE_STREAM_HEAP resource_stream_heap;

static void data_failure(const char *path)
{
    xport_message_error("Demolition Racer: DATA", path);
    abort();
}

static void data_path(char destination[256], const char *path)
{
    size_t length = 5;
    strcpy(destination, "DATA/");
    if (!strncmp(path, "cdrom:", 6))
        path += 6;
    while (*path == '/' || *path == '\\')
        ++path;
    while (*path && *path != ';')
    {
        char value = *path++;
        if (length >= 255 || value == ':' || (value == '.' && *path == '.'))
            data_failure("Invalid DATA path");
        destination[length++] = value == '\\' ? '/' : value;
    }
    destination[length] = 0;
}

static FILE *data_open(const char *path, char resolved[256], long *length)
{
    FILE *file;
    data_path(resolved, path);
    file = xport_fopen(resolved, "rb");
    if (!file)
        data_failure(resolved);
    if (fseek(file, 0, SEEK_END) || (*length = ftell(file)) < 0 || fseek(file, 0, SEEK_SET))
    {
        fclose(file);
        data_failure(resolved);
    }
    return file;
}

uint32 data_file_read(const char *path, void *destination, uint32 capacity)
{
    char resolved[256];
    long length;
    FILE *file = data_open(path, resolved, &length);
    uint32 bytes = (uint32)length;
    if (bytes > capacity || fread(destination, 1, bytes, file) != bytes)
    {
        fclose(file);
        data_failure(resolved);
    }
    fclose(file);
    return bytes;
}

uint32 data_catalog_load(void)
{
    FUNCTION_MARKER(0x80041E24u, "SLUS_009.69");
    char resolved[256];
    long len;
    uint32 idx;
    FILE *file = data_open("DD.IDX", resolved, &len);
    if (len < sizeof(file_index) || fread(file_index, 1, sizeof(file_index), file) != sizeof(file_index))
    {
        fclose(file);
        data_failure(resolved);
    }
    fclose(file);
    file_count = 0;
    for (idx = 0; idx < 512; ++idx)
    {
        FILE_INDEX_RECORD *rec = file_index + idx;
        if (!rec->name[0])
            return idx * 40;
        if (!memchr(rec->name, 0, sizeof(rec->name)))
            data_failure("Invalid DATA catalog entry");
        /* Preserve archive metadata while payloads come from extracted files */
        rec->sector += 10;
        file_count = idx + 1;
    }
    return 512;
}

static sint32 data_find_file(const char *path)
{
    FUNCTION_MARKER(0x80041D50u, "SLUS_009.69");
    uint32 idx;
    for (idx = 0; idx < file_count; ++idx)
        if (!strcmp(path, file_index[idx].name))
            return idx;
    draft_agent1_missing_diagnostic("can't find file %s\n", path);
    return -1;
}

uint32 data_file_size(const char *path, uint32 enabled)
{
    FUNCTION_MARKER(0x80042488u, "SLUS_009.69");
    sint32 idx;
    if (!enabled)
        return 0;
    idx = data_find_file(path);
    if (idx < 0)
        data_failure(path);
    return file_index[idx].bytes;
}

uint32 data_file_aligned_size(const char *path, uint32 enabled)
{
    FUNCTION_MARKER(0x800423ECu, "SLUS_009.69");
    sint32 idx;
    if (!enabled)
        return 0;
    idx = data_find_file(path);
    if (idx < 0)
        data_failure(path);
    return ((file_index[idx].bytes + 2047u) >> 11) << 11;
}

CdlFILE *dr_data_stream(CdlFILE *result, const char *path)
{
    char resolved[256];
    uint8 header[12], chunk[8], position[4];
    long length;
    uint32 data_offset = 0, data_bytes;
    FILE *file = data_open(path, resolved, &length);
    data_bytes = (uint32)length;
    if (fread(header, 1, sizeof(header), file) != sizeof(header))
        goto invalid;
    if (!memcmp(header, "RIFF", 4) && !memcmp(header + 8, "CDXA", 4))
    {
        uint32 cursor = 12;
        while (cursor <= (uint32)length && (uint32)length - cursor >= 8)
        {
            uint32 bytes;
            if (fseek(file, (long)cursor, SEEK_SET) || fread(chunk, 1, 8, file) != 8)
                goto invalid;
            memcpy(&bytes, chunk + 4, sizeof(bytes));
            if (bytes > (uint32)length - cursor - 8)
                goto invalid;
            if (!memcmp(chunk, "data", 4))
            {
                data_offset = cursor + 8;
                data_bytes = bytes;
                break;
            }
            cursor += 8 + bytes + (bytes & 1);
        }
        if (!data_offset)
            goto invalid;
    }
    if (data_bytes < 2352 || data_bytes % 2352 ||
        fseek(file, (long)(data_offset + 12), SEEK_SET) || fread(position, 1, 4, file) != 4 || position[3] != 2)
        goto invalid;
    stream_sector_origin = CdPosToInt((CdlLOC *)position);
    fclose(file);
    if (!cd_mount_stream_file(resolved))
        data_failure(resolved);
    memset(result, 0, sizeof(*result));
    CdIntToPos(0, &result->pos);
    result->size = data_bytes / 2352 * 2048;
    return result;
invalid:
    fclose(file);
    data_failure(resolved);
    return NULL;
}

void dr_data_stream_position(uint8 *position)
{
    /* Extracted sectors retain disc MSF headers; game seeks are file-relative */
    sint32 sector = CdPosToInt((CdlLOC *)position) - stream_sector_origin;
    CdIntToPos(sector, (CdlLOC *)position);
}

extern uint32 draft_agent3_missing_8003D914(uint32 mode);

void resource_heap_init_guest(uint32 base)
{
    FUNCTION_MARKER(0x8004250Cu, "SLUS_009.69");
    uint32 capacity = 0x801FF400u - base;
    if (capacity < 16u || capacity > RESOURCE_UNIT_LIMIT * 16u)
        abort();
    memset(&resource_heap, 0, sizeof(resource_heap));
    resource_heap.base_guest = base;
    resource_heap.capacity = capacity;
    resource_heap.free_bytes = capacity;
    resource_heap.blocks[0].units = capacity >> 4;
}

uint32 resource_heap_alloc_guest(uint32 bytes)
{
    FUNCTION_MARKER(0x80042544u, "SLUS_009.69");
    RESOURCE_BLOCK *blocks = resource_heap.blocks;
    uint32 previous = resource_heap.search;
    uint32 units = (bytes >> 4) + ((bytes & 15u) != 0u) + 1u;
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
        resource_heap.free_bytes -= units * 16u;
        return resource_heap.base_guest + (block + 1u) * 16u;
    }
exhausted:
    for (;;)
    {
        draft_agent3_missing_8003D914(0u);
        draft_agent3_missing_8003D914(1u);
    }
}

void resource_heap_release_guest(uint32 allocation)
{
    FUNCTION_MARKER(0x8004261Cu, "SLUS_009.69");
    RESOURCE_BLOCK *blocks = resource_heap.blocks;
    uint32 previous = resource_heap.search;
    uint32 offset = allocation - resource_heap.base_guest;
    uint32 block, next;
    if (offset < 16u || offset > resource_heap.capacity || (offset & 15u))
        abort();
    block = (offset >> 4) - 1u;
    if (!blocks[block].units || blocks[block].next_free != RESOURCE_UNIT_LIMIT)
        abort();
    resource_heap.free_bytes += blocks[block].units * 16u;
    if (previous == RESOURCE_UNIT_LIMIT)
    {
        blocks[block].next_free = block;
        resource_heap.search = block;
        return;
    }
    for (;;)
    {
        next = blocks[previous].next_free;
        if ((previous < block && block < next) || (previous >= next && (previous < block || block < next)))
            break;
        previous = next;
    }
    if (block + blocks[block].units == next)
    {
        blocks[block].units += blocks[next].units;
        blocks[block].next_free = blocks[next].next_free;
        blocks[next].units = 0u;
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
        blocks[block].units = 0u;
    }
    else
        blocks[previous].next_free = block;
    resource_heap.search = previous;
}

extern uint32 draft_agent3_missing_8003D9AC(uint32 mode);

void resource_stream_init(uint32 buffer, uint32 capacity)
{
    FUNCTION_MARKER(0x800427C8u, "SLUS_009.69");
    RESOURCE_STREAM_HEAP *heap = &resource_stream_heap;
    if (!buffer || capacity < 16u || (capacity & 15u))
        abort();
    memset(heap, 0, sizeof(*heap));
    heap->base_guest = buffer;
    heap->base = psx_addr(buffer, capacity);
    heap->capacity = capacity;
    heap->free_bytes = capacity;
    heap->blocks[0].bytes = capacity;
    heap->count = 1u;
}

static void stream_compact(RESOURCE_STREAM_HEAP *heap)
{
    uint32 read_index, write_index = 0u;
    uint8 *destination = heap->base;
    ++heap->compaction_count;
    draft_agent1_missing_diagnostic("%s", "out of memory -- defragging\n");
    draft_agent3_missing_8003D9AC(0u);
    for (read_index = 0; read_index < heap->count; ++read_index)
    {
        STREAM_BLOCK block = heap->blocks[read_index];
        if (!block.owner)
            continue;
        if (block.owner->data != destination + 16u)
        {
            memmove(destination + 16u, block.owner->data, block.bytes - 16u);
            block.owner->data = destination + 16u;
        }
        heap->blocks[write_index++] = block;
        destination += block.bytes;
    }
    heap->search = 0u;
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
    FUNCTION_MARKER(0x80042924u, "SLUS_009.69");
    RESOURCE_STREAM_HEAP *heap = &resource_stream_heap;
    uint32 attempt, needed;
    if (owner->data || bytes > 0xFFFFFFE0u || !heap->count)
        abort();
    /* preserve the original 16-byte charge and high-end splitting */
    needed = ((bytes + 15u) & ~15u) + 16u;
    for (attempt = 0; attempt < 2u; ++attempt)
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
                    if (heap->count >= STREAM_BLOCK_LIMIT)
                        abort();
                    for (i = heap->count; i > index + 1u; --i)
                    {
                        heap->blocks[i] = heap->blocks[i - 1u];
                    }
                    ++heap->count;
                    block->bytes = remaining;
                    ++block;
                }
                block->bytes = needed;
                block->owner = owner;
                heap->search = index;
                heap->free_bytes -= needed;
                owner->data = start + remaining + 16u;
                owner->bytes = bytes;
                return;
            }
            index = (index + 1u) % heap->count;
        } while (index != heap->search);
        if (!attempt)
            stream_compact(heap);
    }
    owner->data = NULL;
    owner->bytes = 0u;
}

static void stream_join_next(RESOURCE_STREAM_HEAP *heap, uint32 index)
{
    uint32 i;
    heap->blocks[index].bytes += heap->blocks[index + 1u].bytes;
    --heap->count;
    for (i = index + 1u; i < heap->count; ++i)
    {
        heap->blocks[i] = heap->blocks[i + 1u];
    }
}

void resource_stream_release(STREAM_BUFFER *owner)
{
    FUNCTION_MARKER(0x80042B3Cu, "SLUS_009.69");
    RESOURCE_STREAM_HEAP *heap = &resource_stream_heap;
    uint32 index;
    for (index = 0; index < heap->count; ++index)
    {
        if (heap->blocks[index].owner == owner)
            break;
    }
    if (index == heap->count)
        abort();
    owner->data = NULL;
    owner->bytes = 0u;
    heap->free_bytes += heap->blocks[index].bytes;
    heap->blocks[index].owner = NULL;
    if (index + 1u < heap->count && !heap->blocks[index + 1u].owner)
        stream_join_next(heap, index);
    if (index && !heap->blocks[index - 1u].owner)
        stream_join_next(heap, index - 1u);
    heap->search = index ? index - 1u : heap->count - 1u;
}

void resource_stream_shutdown(void)
{
    RESOURCE_STREAM_HEAP *heap = &resource_stream_heap;
    uint32 i;
    for (i = 0; i < heap->count; ++i)
    {
        if (heap->blocks[i].owner)
        {
            heap->blocks[i].owner->data = NULL;
            heap->blocks[i].owner->bytes = 0u;
        }
    }
    resource_heap_release_guest(heap->base_guest);
    memset(heap, 0, sizeof(*heap));
}

/* Temporary guest resource boundary pending native heap ownership */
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
    if (bytes < 19u || memcmp(data, "RNC", 3u) || data[3] != 2u)
        data_failure("Invalid RNC2 header");
    record.decoded_bytes = ((uint32)data[4] << 24) | ((uint32)data[5] << 16) | ((uint32)data[6] << 8) | data[7];
    record.packed_bytes = ((uint32)data[8] << 24) | ((uint32)data[9] << 16) | ((uint32)data[10] << 8) | data[11];
    if (!record.packed_bytes || record.packed_bytes > bytes - 18u || record.decoded_bytes > 0x7FFFFFFFu - 1024u)
        data_failure("Invalid RNC2 record size");
    record.packed = data + 18u;
    return record;
}

uint32 rnc_capacity(const RNC_RECORD *record)
{
    FUNCTION_MARKER(0x80015150u, "SLUS_009.69");
    return record->decoded_bytes + 1024u;
}

static uint32 rnc_byte(RNC_INPUT *input)
{
    if (!input->remaining)
        data_failure("Truncated RNC2 stream");
    --input->remaining;
    return *input->cursor++;
}

static uint32 rnc_bit(RNC_INPUT *input)
{
    uint32 bit;
    if (!input->mask)
    {
        input->bits = rnc_byte(input);
        input->mask = 128u;
    }
    bit = (input->bits & input->mask) != 0u;
    input->mask >>= 1;
    return bit;
}

static uint32 rnc_distance(RNC_INPUT *input, uint32 length)
{
    uint32 high = 0u;
    if (length != 2u && rnc_bit(input))
    {
        high = rnc_bit(input);
        if (rnc_bit(input))
        {
            high = 4u | (high << 1) | rnc_bit(input);
            if (!rnc_bit(input))
                high = (high << 1) | rnc_bit(input);
        }
        else if (!high)
            high = 2u | rnc_bit(input);
    }
    return ((high << 8) | rnc_byte(input)) + 1u;
}

static void rnc_decode(const RNC_RECORD *record, uint8 *destination)
{
    FUNCTION_MARKER(0x8004395Cu, "SLUS_009.69");
    RNC_INPUT input = {record->packed, record->packed_bytes, 0u, 0u};
    uint32 written = 0u;
    /* skip the first two control bits */
    input.bits = rnc_byte(&input);
    input.mask = 32u;
    for (;;)
    {
        uint32 length, distance, i;
        if (!rnc_bit(&input))
        {
            if (written == record->decoded_bytes)
                data_failure("RNC2 literal exceeds output");
            destination[written++] = (uint8)rnc_byte(&input);
            continue;
        }
        if (!rnc_bit(&input))
        {
            length = 4u + rnc_bit(&input);
            if (rnc_bit(&input))
                length = 2u * (length - 1u) + rnc_bit(&input);
            if (length == 9u)
            {
                uint32 groups = 0u;
                for (i = 0u; i < 4u; ++i)
                {
                    groups = (groups << 1) | rnc_bit(&input);
                }
                length = (groups + 3u) * 4u;
                if (length > input.remaining || length > record->decoded_bytes - written)
                    data_failure("Invalid RNC2 literal run");
                memcpy(destination + written, input.cursor, length);
                input.cursor += length;
                input.remaining -= length;
                written += length;
                continue;
            }
        }
        else if (!rnc_bit(&input))
            length = 2u;
        else if (!rnc_bit(&input))
            length = 3u;
        else
        {
            length = rnc_byte(&input);
            if (!length)
            {
                if (rnc_bit(&input))
                    continue;
                break;
            }
            length += 8u;
        }
        distance = rnc_distance(&input, length);
        if (distance > written || length > record->decoded_bytes - written)
            data_failure("Invalid RNC2 back-reference");
        /* a match can consume bytes written earlier in the same run */
        for (i = 0u; i < length; ++i)
        {
            destination[written] = destination[written - distance];
            ++written;
        }
    }
    if (written != record->decoded_bytes)
        data_failure("Incomplete RNC2 output");
}

void rnc_unpack(const RNC_RECORD *record, uint8 *destination, uint32 capacity)
{
    FUNCTION_MARKER(0x80015074u, "SLUS_009.69");
    if (capacity < record->decoded_bytes)
        data_failure("RNC2 output exceeds capacity");
    sub_80047254();
    rnc_decode(record, destination);
    sub_800437BC();
}
