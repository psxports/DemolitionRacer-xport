#ifndef GAME_HUD_H
#define GAME_HUD_H

#include "psx.h"
#include "game_textures.h"

typedef struct HUD_TEXTURES
{
    const TEXTURE_RECORD *numbers;
    const TEXTURE_RECORD *small2;
    const TEXTURE_RECORD *bignum;
    const TEXTURE_RECORD *nums;
    const TEXTURE_RECORD *speed_unit;
    const TEXTURE_RECORD *gear;
    const TEXTURE_RECORD *dial;
    const TEXTURE_RECORD *pad;
    const TEXTURE_RECORD *car;
    const TEXTURE_RECORD *go;
    const TEXTURE_RECORD *lighton;
} HUD_TEXTURES;

typedef struct HUD_START
{
    uint32 released;
    uint32 done;
    uint32 start_tick;
    uint32 x[2];
    uint32 y[2];
    uint8 phase;
    uint16 phase_ticks[5];
    POLY_FT4 go[4];
    POLY_FT4 light[24];
} HUD_START;

extern const HUD_START hud_start_defaults;
extern HUD_START hud_start;

void hud_start_draw(uint32 port);

typedef struct HUD_COUNTER
{
    POLY_FT4 digit[6];
} HUD_COUNTER;

extern HUD_COUNTER hud_counter;

void hud_draw_counter(uint32 player);

typedef union HUD_CLUT
{
    uint16 color[16];
    uint32 word[8];
} HUD_CLUT;

typedef struct HUD_PALETTE
{
    PSX_RECT rect;
    HUD_CLUT normal;
    HUD_CLUT filtered;
} HUD_PALETTE;

extern const HUD_PALETTE hud_palette_defaults;
extern HUD_PALETTE hud_palette;

typedef struct HUD_LAP_FLASH
{
    uint16 count[2];
    uint16 ticks[2];
} HUD_LAP_FLASH;

extern HUD_LAP_FLASH hud_lap_flash;

typedef struct HUD_WRONG_WAY
{
    uint32 prev_section[2];
    uint32 count[2];
    uint32 phase[2];
} HUD_WRONG_WAY;

extern HUD_WRONG_WAY hud_wrong_way;
extern uint32 hud_health_flash_tick;

void hud_draw_wrong_way(uint32 player);

typedef struct HUD_POINT
{
    sint16 x;
    sint16 y;
} HUD_POINT;

typedef struct HUD_LAYOUT
{
    HUD_POINT dial[2];
    HUD_POINT pad[2];
    HUD_POINT speed[2];
    HUD_POINT speed_unit[2];
    HUD_POINT gear[2];
    HUD_POINT needle[2];
    HUD_POINT time_label[2];
    HUD_POINT time[2];
    HUD_POINT time_bg[2];
    HUD_POINT position_label[2];
    HUD_POINT vehicle_count[2];
    HUD_POINT count_separator[2];
    HUD_POINT rank[2];
    HUD_POINT rank_bg[2];
    HUD_POINT lap_label[2];
    HUD_POINT lap_limit[2];
    HUD_POINT lap_separator[2];
    HUD_POINT lap[2];
    HUD_POINT lap_bg[2];
    HUD_POINT final_lap_label[2];
    HUD_POINT points_label[2];
    HUD_POINT points[2];
    HUD_POINT points_bg[2];
    HUD_POINT health_text[2];
    HUD_POINT health[2];
    HUD_POINT lap_times[2];
    HUD_POINT message[2];
} HUD_LAYOUT;

extern const HUD_LAYOUT *hud_layout;

typedef struct HUD_POPUP_PATH
{
    HUD_POINT start;
    HUD_POINT end;
    uint32 slope;
    sint16 step;
} HUD_POPUP_PATH;

typedef struct HUD_POPUP_STATE
{
    uint32 serial;
    uint32 x;
    uint32 y;
    uint8 kind;
} HUD_POPUP_STATE;

typedef struct HUD_POPUP_PACKETS
{
    POLY_FT4 glyph[40];
    POLY_FT4 digit[12];
    POLY_FT4 icon[2];
} HUD_POPUP_PACKETS;

typedef struct HUD_POPUPS
{
    HUD_POPUP_PATH path[2];
    HUD_POPUP_STATE state[2];
    HUD_POPUP_PACKETS packet;
} HUD_POPUPS;

extern HUD_POPUPS hud_popups;

void hud_draw_popup(uint32 vehicle, uint32 port);

enum
{
    HUD_BG_LAP = 0,
    HUD_BG_TIME = 2,
    HUD_BG_POINTS = 4,
    HUD_BG_RANK = 6,
    HUD_BG_COUNT = 8
};

typedef struct HUD_TIMER
{
    POLY_FT4 digit[16];
    POLY_FT4 label[8];
} HUD_TIMER;

extern HUD_TIMER hud_timer;
extern POLY_F4 hud_backdrop[HUD_BG_COUNT];

void hud_draw_time(uint32 freeze);

enum
{
    HUD_HEALTH_TOP = 0,
    HUD_HEALTH_BOTTOM = 2,
    HUD_HEALTH_DELTA = 4
};

typedef struct HUD_STATS_PACKETS
{
    POLY_FT4 lap_times[80];
    POLY_FT4 health[6];
    POLY_FT4 health_text[8];
} HUD_STATS_PACKETS;

extern HUD_STATS_PACKETS hud_stats_packets;

void hud_draw_lap_times(uint32 object, uint32 port);
void hud_draw_health(uint32 vehicle, uint32 port);

typedef struct HUD_PANEL_PACKETS
{
    POLY_FT4 message[28];
    POLY_FT4 position_label[16];
    POLY_FT4 vehicle_count[4];
    POLY_FT4 rank[4];
    POLY_FT4 count_separator[2];
    POLY_FT4 points_label[12];
    POLY_FT4 points[12];
    POLY_FT4 lap_label[6];
    POLY_FT4 lap_limit[2];
    POLY_FT4 lap_separator[2];
    POLY_FT4 lap[2];
    POLY_FT4 final_lap_label[18];
} HUD_PANEL_PACKETS;

typedef struct HUD_SPEED_PACKETS
{
    POLY_FT4 pad[2];
    POLY_FT4 dial[2];
    POLY_FT4 gear[2];
    POLY_FT4 unit[2];
    POLY_FT4 digit[6];
    POLY_F3 needle[4];
    POLY_F3 shadow[4];
} HUD_SPEED_PACKETS;

extern HUD_PANEL_PACKETS hud_panel_packets;
extern HUD_SPEED_PACKETS hud_speed_packets;

void hud_draw_position(uint32 vehicle, uint32 port, uint32 flag);
void hud_draw_points(uint32 vehicle, uint32 port);
void hud_draw_laps(uint32 object, uint32 port);
void hud_set_lap(uint32 player, uint32 lap, uint32 lap_limit);
void hud_draw_speed(uint32 player);
void hud_draw_speed_compact(uint32 player);

/* Fixed glyph spans retain bytes following original string terminators */
typedef struct HUD_LABELS
{
    const char *message;
    const char *message_count;
    const char *wrong_way;
    uint8 time[4];
    uint8 points[6];
    uint8 position[8];
    uint8 cars[8];
    uint8 lap[3];
    uint8 final_lap[9];
} HUD_LABELS;

extern const HUD_LABELS hud_labels[5];

uint32 hud_init(void);

extern HUD_TEXTURES hud_textures;

#endif
