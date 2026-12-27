#ifndef GAME_VEHICLE_PAINT_H
#define GAME_VEHICLE_PAINT_H

#include "psx.h"
#include "xport.h"
#include "menu.h"
#include "textures.h"

enum
{
    PAINT_HUE,
    PAINT_BLEND,
    PAINT_NAVIGATION
};

enum
{
    PAINT_PRIMARY,
    PAINT_SECONDARY,
    PAINT_DECAL
};

typedef struct PAINT_PARAMETERS
{
    uint32 palette_index;
    uint32 blend;
    uint32 fade;
} PAINT_PARAMETERS;

typedef struct VEHICLE_PAINT
{
    uint8 colors[2][4];
    PAINT_PARAMETERS parameters[2];
} VEHICLE_PAINT;

typedef struct PAINT_PACKET_STATE
{
    LINE_G2 strip[256];
    LINE_G2 slider[6];
} PAINT_PACKET_STATE;

typedef struct PAINT_GRADIENT
{
    uint8 start[2][4];
    uint8 end[2][4];
} PAINT_GRADIENT;

typedef struct PAINT_PALETTE_TIM
{
    TIM_HEADER header;
    uint16 pixels[96][32];
} PAINT_PALETTE_TIM;

extern PAINT_PALETTE_TIM paint_palette_tim;
extern PAINT_PACKET_STATE paint_packets;
extern PAINT_GRADIENT paint_gradient;

extern const VEHICLE_PAINT vehicle_paint_defaults[2][8];
extern VEHICLE_PAINT vehicle_paints[2][8];
extern uint32 vehicle_decals[2];
extern VEHICLE_PAINT *paint_edit;
extern VEHICLE_PAINT *race_paints[2];

uint32 vehicle_paint_apply(uint32 index, const VEHICLE_PAINT *paint);
void vehicle_load_logos(void);
void vehicle_release_logos(void);
void vehicle_preview_logo(uint32 selection);
void paint_menu_init(void);
void paint_menu_input(MENU_LABEL_ID object);
void paint_draw_sliders(void);

void vehicle_init_materials(uint32 flags);
uint32 vehicle_upload_paint(uint32 clut_offset, const uint8 *first_color, const uint8 *second_color);
uint32 vehicle_upload_lights(uint32 clut_offset, uint32 color_bits);

#endif
