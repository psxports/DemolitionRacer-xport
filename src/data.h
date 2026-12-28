#ifndef GAME_DATA_H
#define GAME_DATA_H

#include "psx.h"
#include "xport.h"

enum
{
    MENU_RESOURCE_BYTES = 0x14F9A0,
    RACE_RESOURCE_BYTES = 0x1366D8,
    RESOURCE_UNIT_LIMIT = MENU_RESOURCE_BYTES / 16
};

typedef struct RESOURCE_ENTRY
{
    uint32 length, offset;
} RESOURCE_ENTRY;

typedef char RESOURCE_ENTRY_SIZE_CHECK[sizeof(RESOURCE_ENTRY) == 8 ? 1 : -1];

typedef struct RESOURCE_BLOCK
{
    uint32 next_free;
    uint32 units;
} RESOURCE_BLOCK;

typedef struct RESOURCE_HEAP
{
    RESOURCE_BLOCK blocks[RESOURCE_UNIT_LIMIT];
    uint32 search;
    uint32 capacity;
    uint32 free_bytes;
} RESOURCE_HEAP;

extern RESOURCE_HEAP resource_heap;

void resource_heap_init(uint32 capacity);
uint8 *resource_heap_alloc(uint32 bytes);
void resource_heap_release(uint8 *allocation);
uint32 resource_texture_code(const uint8 *records);

typedef struct STREAM_BUFFER
{
    uint8 *data;
    uint32 bytes;
} STREAM_BUFFER;

typedef struct STREAM_BLOCK
{
    STREAM_BUFFER *owner;
    uint32 bytes;
} STREAM_BLOCK;

/* 30 model owners and two sets of nine sections, with one free gap on each side */
enum
{
    STREAM_BLOCK_LIMIT = 2 * (30 + 2 * 9) + 1
};

typedef struct RESOURCE_STREAM_HEAP
{
    STREAM_BLOCK blocks[STREAM_BLOCK_LIMIT];
    uint32 count, search;
    uint8 *base;
    uint32 capacity, free_bytes;
    uint32 compaction_count;
} RESOURCE_STREAM_HEAP;

void resource_stream_init(uint8 *buffer, uint32 capacity);
void resource_stream_alloc(uint32 bytes, STREAM_BUFFER *owner);
void resource_stream_release(STREAM_BUFFER *owner);
void resource_stream_shutdown(void);

uint32 data_catalog_load(void);
uint32 data_file_read(const char *path, void *destination, uint32 capacity);
uint32 data_file_size(const char *path, uint32 enabled);
uint32 data_file_aligned_size(const char *path, uint32 enabled);

typedef struct RNC_RECORD
{
    const uint8 *packed;
    uint32 packed_bytes;
    uint32 decoded_bytes;
} RNC_RECORD;

RNC_RECORD rnc_record(const uint8 *data, uint32 bytes);
uint32 rnc_capacity(const RNC_RECORD *record);
void rnc_decode(const RNC_RECORD *record, uint8 *destination, uint32 capacity);
void rnc_unpack(const RNC_RECORD *record, uint8 *destination, uint32 capacity);

typedef struct MENU_ARCHIVE
{
    uint8 *data;
    uint32 bytes;
} MENU_ARCHIVE;

extern MENU_ARCHIVE menu_cars, menu_flags, menu_logos;

void menu_upload_image(const RNC_RECORD *record, const char *texture_name);

RNC_RECORD menu_archive_record(const MENU_ARCHIVE *archive, const uint32 *offsets, uint32 count, uint32 index);

#endif
