#ifndef GAME_MENU_H
#define GAME_MENU_H

#include "psx.h"
#include "game_textures.h"

typedef struct SOUND_MENU
{
    uint32 sfx_steps;
    uint32 music_steps;
    uint32 track;
} SOUND_MENU;

extern SOUND_MENU sound_menu;
extern const SOUND_MENU sound_menu_defaults;

void sound_menu_init(void);
void sound_menu_input(uint32 object);

typedef struct MENU_NAVIGATION
{
    uint32 sel;
    uint32 prev;
    uint32 cursor_first;
    uint32 count;
    uint32 grp[2];
    /* One-based object indices, with zero for an empty navigation slot */
    uint32 object_ref[64];
} MENU_NAVIGATION;

extern MENU_NAVIGATION menu_nav;
extern const TEXTURE_RECORD *controls_icon_tex;
void controls_menu_init(void);

typedef struct MENU_CURVE
{
    uint32 x[2];
    uint32 y[2];
    uint32 rate[2];
} MENU_CURVE;

typedef struct MENU_GRADIENT
{
    uint32 width, height;
    uint32 top_offset, bottom_offset;
    uint8 rgb[4][3];
} MENU_GRADIENT;

extern const MENU_GRADIENT name_cell_active;
extern const MENU_GRADIENT name_cell_empty;

typedef struct MENU_PREVIEW
{
    sint16 depth;
    uint32 spin[3];
    sint32 camera[3];
    uint16 direction[3];
    uint8 ambient[3];
    uint8 light[3];
} MENU_PREVIEW;

typedef union MENU_CONTENT
{
    uint32 text_ref;
    const char *sprite;
    const MENU_PREVIEW *preview;
    MENU_GRADIENT gradient;
    struct
    {
        uint32 offset;
        sint16 width, height;
    } image;
    uint32 strip[2];
} MENU_CONTENT;

typedef struct MENU_CHILD
{
    uint16 type;
    uint16 flags;
    MENU_CONTENT content;
    uint32 pos[2];
} MENU_CHILD;

typedef struct MENU_OBJECT_DESC
{
    uint16 type;
    uint16 flags;
    MENU_CONTENT content;
    uint32 delay[2];
    uint32 pos[2];
    uint32 start[2];
    uint32 end[2];
    const MENU_CURVE *curve[2];
    const MENU_CHILD *children;
} MENU_OBJECT_DESC;

typedef struct MENU_OBJECT
{
    MENU_OBJECT_DESC *desc;
    struct MENU_OBJECT *parent;
    const TEXTURE_RECORD *tex;
    union
    {
        POLY_FT4 *sprite;
        POLY_GT4 *gradient;
    } packet;
    uint32 delay;
    uint32 pos[3];
    uint32 phase[2];
    uint32 size[2];
    uint16 blink;
    uint16 pulse;
    uint16 pulse_ticks;
    uint16 disabled;
    uint8 color[3];
    uint16 angle[3];
} MENU_OBJECT;

typedef struct MENU_OBJECTS
{
    uint32 count;
    uint32 cursor_visible;
    uint32 track_prompt;
    uint32 header_y;
    MENU_OBJECT node[128];
    MENU_OBJECT_DESC desc[128];
} MENU_OBJECTS;

extern MENU_OBJECTS menu_objects;

typedef struct MENU_OBJECT_PACKETS
{
    POLY_FT4 sprite[256];
    POLY_GT4 gradient[256];
} MENU_OBJECT_PACKETS;

extern MENU_OBJECT_PACKETS menu_object_packets;

void main_menu_init(void);
void unlock_notice_menu_init(void);
void menu_object_packets_init(void);
void menu_object_create(const MENU_OBJECT_DESC *object);
void menu_object_apply_flags(sint32 flags, MENU_OBJECT *entry);
void menu_object_tick(MENU_OBJECT *entry);
void menu_animate_objects(void);
void menu_cursor_create(void);
void menu_cursor_update(void);
void menu_objects_draw(void);

typedef struct MENU_FLOW
{
    uint32 action;
    uint32 frame;
    uint32 next_scr;
    uint32 transition_ticks; /* Frame countdown in Q8 units */
    uint32 anim_phase;
    uint32 route;
    uint32 step;
    uint32 scr;
    uint32 race_requested;
    uint32 track_grp;
    uint32 name_target;
    uint32 paint_context;
} MENU_FLOW;

typedef struct MENU_COMMAND_HISTORY
{
    uint32 next;
    uint8 command[16];
} MENU_COMMAND_HISTORY;

extern MENU_COMMAND_HISTORY menu_commands;

void menu_record_commands(void);
void menu_check_unlock_sequence(void);

extern MENU_FLOW menu_flow;
extern uint8 menu_last_sel[32];

void vehicle_menu_init(void);
void vehicle_menu_input(uint32 object);
void split_vehicle_menu_init(void);
void split_vehicle_menu_input(uint32 object);

void menu_enter(void);
void menu_run(void);
void menu_open(uint32 mode);
void menu_update(uint32 menu);
void menu_begin_exit(void);
void menu_advance(void);

void menu_model_packets_init(void);
void menu_set_preview_mesh(MODEL_MESH model);
void menu_model_draw_envmap(MODEL_MESH model);

#endif
