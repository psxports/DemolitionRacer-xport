#ifndef GAME_FONT_METRICS_H
#define GAME_FONT_METRICS_H

#include "game_textures.h"

/* Extended glyph widths observe the bytes of this font context */
typedef struct MENU_FONT_CONTEXT
{
    sint16 light[3][4];
    /* Three angles followed by the original reserved halfword */
    uint16 angle[4];
    SVECTOR normal[4];
    uint32 normal_pad;
    uint32 active_pad;
} MENU_FONT_CONTEXT;

typedef struct FONT_METRIC
{
    /* extended glyphs read the encoded names and texture locations as widths */
    uint32 name_code;
    uint8 cell_w;
    uint8 cell_h;
    uint8 columns;
    uint8 trim;
    sint8 baseline;
    uint8 reserved[3];
    uint32 texture_code;
    uint8 advance[128];
} FONT_METRIC;

typedef struct FONT_PALETTE
{
    uint32 style[9][4];
} FONT_PALETTE;

extern FONT_PALETTE menu_font_palette;
extern const FONT_PALETTE menu_font_palette_defaults;

typedef struct RACE_FONT_SET
{
    FONT_METRIC row[7];
    sint16 light[3][4];
    SVECTOR normal[4];
    uint32 prompt_ref_prefix[18];
    const TEXTURE_RECORD *textures[7];
} RACE_FONT_SET;

extern RACE_FONT_SET race_fonts;
extern const RACE_FONT_SET race_font_defaults;

typedef struct MENU_FONT_SET
{
    FONT_METRIC row[3];
    char subtitle_name[12];
    char title_name[8];
    char tiny_name[8];
    MENU_FONT_CONTEXT context;
    uint32 curve_prefix[7];
    const TEXTURE_RECORD *textures[3];
} MENU_FONT_SET;

extern MENU_FONT_SET menu_fonts;
extern const MENU_FONT_SET menu_font_defaults;

void menu_font_update_lighting(void);
uint32 race_font_metrics_init(void);
uint32 race_text_measure(uint32 font, const char *text);
void menu_font_metrics_init(void);
uint32 menu_text_half_width(uint32 identifier, const char *text);
uint32 menu_text_measure(uint32 font, const char *text);

#endif
