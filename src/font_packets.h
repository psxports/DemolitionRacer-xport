#ifndef GAME_FONT_PACKETS_H
#define GAME_FONT_PACKETS_H

#include "psx.h"
#include "xport.h"

typedef struct FONT_PACKET_STATE
{
    uint32 index;
    uint32 used;
    uint32 tab_stop;
    uint32 second_column;
    uint32 color[4];
} FONT_PACKET_STATE;

typedef struct FONT_PACKET_CACHE
{
    uint32 font;
    uint32 height;
    uint32 u;
    uint32 v;
    uint32 columns;
    uint32 cell_width;
    uint32 tpage;
    uint32 clut;
} FONT_PACKET_CACHE;

extern POLY_FT4 race_font_pool[1000];
extern FONT_PACKET_STATE race_font;
extern POLY_GT4 menu_font_pool[1000];
extern FONT_PACKET_STATE menu_font;
extern FONT_PACKET_CACHE race_font_cache;

uint32 race_font_packets_init(void);
void menu_font_packets_init(void);
uint32 race_font_packets_begin(void);
void menu_font_packets_begin(void);
uint32 race_font_set_color(uint32 index);
void menu_font_set_color(uint32 style);
uint32 race_text_draw(uint32 font, sint32 x, sint32 y, const char *text);
void menu_text_draw(uint32 font, sint32 x, sint32 y, const char *text);

#endif
