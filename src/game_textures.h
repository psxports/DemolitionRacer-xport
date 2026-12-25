#ifndef GAME_TEXTURES_H
#define GAME_TEXTURES_H

#include "psx.h"
#include "game_model.h"

typedef struct TEXTURE_RECORD
{
    uint8 name[8];
    uint16 tpage, clut;
    uint16 x, y, clut_x, clut_y;
    uint16 reserved;
    uint8 w, h, u, v;
} TEXTURE_RECORD;

typedef struct TEXTURE_CATALOG
{
    TEXTURE_RECORD *records;
    uint32 data_ref;
    uint32 capacity;
} TEXTURE_CATALOG;

extern TEXTURE_CATALOG texture_catalog;
extern const char vehicle_texture_names[8][8];

typedef struct TIM_IMAGE
{
    const uint8 *data;
    uint32 bytes;
} TIM_IMAGE;

TIM_IMAGE texture_tim_entry(const uint8 *data, uint32 bytes, uint32 slot);
uint32 texture_upload_tim(TIM_IMAGE image, uint32 x, uint32 y, uint32 clut_x, uint32 clut_y, uint32 load_clut);
void texture_upload_4bit_tim(const char *path, const PSX_RECT *rectangle);
sint32 texture_upload_vram(const void *image, uint32 bytes);
void texture_catalog_set(void *data, uint32 data_ref, uint32 bytes);
TEXTURE_RECORD *texture_lookup(const char *name);
const TEXTURE_RECORD *texture_find(const char *name);

void vehicle_prepare_model(MODEL_MESH model, const TEXTURE_RECORD *tex0, const TEXTURE_RECORD *tex1);

#endif
