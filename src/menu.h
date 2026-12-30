#ifndef GAME_MENU_H
#define GAME_MENU_H

#include "psx.h"
#include "vectors.h"
#include "textures.h"

typedef enum MENU_LABEL_ID
{
    LABEL_NONE,
    LABEL_MAIN_TITLE,
    LABEL_SINGLE_RACE,
    LABEL_TWO_PLAYER,
    LABEL_LEAGUE,
    LABEL_OPTIONS,
    LABEL_SELECT,
    LABEL_BACK,
    LABEL_LOADING_SAVE,
    LABEL_CARD_STATUS,
    LABEL_CARD_MISSING,
    LABEL_SAVE_UNAVAILABLE,
    LABEL_ENGLISH,
    LABEL_FRENCH,
    LABEL_SPANISH,
    LABEL_GERMAN,
    LABEL_ITALIAN,
    LABEL_OPTIONS_TITLE,
    LABEL_LOAD_SAVE,
    LABEL_AUDIO,
    LABEL_SCREEN,
    LABEL_SETTINGS,
    LABEL_CONTROLLER,
    LABEL_HIGH_SCORES,
    LABEL_TRACK_TITLE,
    LABEL_FORWARD,
    LABEL_REVERSE,
    LABEL_LOCKED,
    LABEL_TRACK_NAME,
    LABEL_CAR_TITLE,
    LABEL_CAR_NAME,
    LABEL_ACCELERATION,
    LABEL_SPEED,
    LABEL_HANDLING,
    LABEL_ARMOR,
    LABEL_RACE,
    LABEL_PAINTSHOP,
    LABEL_SCREEN_TITLE,
    LABEL_AUDIO_TITLE,
    LABEL_SFX_VOLUME,
    LABEL_MUSIC_VOLUME,
    LABEL_CD_TRACK,
    LABEL_MODE_TITLE,
    LABEL_MODE_NAME,
    LABEL_SETTINGS_TITLE,
    LABEL_POWER_UPS,
    LABEL_CHASE_LAPS,
    LABEL_SPLIT_SCREEN,
    LABEL_CREDITS,
    LABEL_LAP_VALUE,
    LABEL_POWER_VALUE,
    LABEL_SPLIT_VALUE,
    LABEL_PAINT_TITLE,
    LABEL_PRIMARY,
    LABEL_SECONDARY,
    LABEL_RESET,
    LABEL_LOGO,
    LABEL_FINISH,
    LABEL_COLOR_HELP,
    LABEL_LOGO_HELP,
    LABEL_CONTROLLER_TITLE,
    LABEL_LEAGUE_TITLE,
    LABEL_LEAGUE_MENU,
    LABEL_CONTINUE_LEAGUE,
    LABEL_LEAGUE_MENU_TITLE,
    LABEL_ARENA,
    LABEL_ROOKIE,
    LABEL_SEMI_PRO,
    LABEL_PRO,
    LABEL_ENDURANCE,
    LABEL_SINGLE_EVENT,
    LABEL_CIRCUIT,
    LABEL_BOWL,
    LABEL_SPLIT_TITLE,
    LABEL_TEAM,
    LABEL_HEAD_TO_HEAD,
    LABEL_CHASE,
    LABEL_SUICIDE,
    LABEL_LAST_MAN,
    LABEL_CHICKEN,
    LABEL_SPLIT_CAR_TITLE,
    LABEL_NAME_1,
    LABEL_NAME_2,
    LABEL_NAME_3,
    LABEL_NAME_4,
    LABEL_NAME_5,
    LABEL_NAME_6,
    LABEL_NAME_7,
    LABEL_NAME_8,
    LABEL_NAME_TITLE,
    LABEL_KEY_A,
    LABEL_KEY_B,
    LABEL_KEY_C,
    LABEL_KEY_D,
    LABEL_KEY_E,
    LABEL_KEY_F,
    LABEL_KEY_G,
    LABEL_KEY_H,
    LABEL_KEY_I,
    LABEL_KEY_J,
    LABEL_KEY_K,
    LABEL_KEY_L,
    LABEL_KEY_M,
    LABEL_KEY_N,
    LABEL_KEY_O,
    LABEL_KEY_P,
    LABEL_KEY_Q,
    LABEL_KEY_R,
    LABEL_KEY_S,
    LABEL_KEY_T,
    LABEL_KEY_U,
    LABEL_KEY_V,
    LABEL_KEY_W,
    LABEL_KEY_X,
    LABEL_KEY_Y,
    LABEL_KEY_Z,
    LABEL_KEY_SPACE,
    LABEL_KEY_STAR,
    LABEL_KEY_BACKSPACE,
    LABEL_KEY_ACCEPT,
    LABEL_CARD_SLOT,
    LABEL_SAVE,
    LABEL_LOAD,
    LABEL_EXIT,
    LABEL_SCORES_TITLE,
    LABEL_SCORES_HELP,
    LABEL_MULTIPLAYER,
    LABEL_ONLINE,
    LABEL_NET_DIGIT,
    LABEL_NET_INPUT = LABEL_NET_DIGIT + 10,
    LABEL_NET_CHAT,
    LABEL_NET_TITLE,
    LABEL_NET_ROW,
    LABEL_COUNT = LABEL_NET_ROW + 15
} MENU_LABEL_ID;

typedef struct MENU_LABEL
{
    uint32 font, style;
    const char *text[5];
} MENU_LABEL;

extern MENU_LABEL menu_labels[LABEL_COUNT];
void menu_labels_reset(void);

typedef struct SOUND_MENU
{
    uint32 sfx_steps;
    uint32 music_steps;
    uint32 track;
} SOUND_MENU;

extern SOUND_MENU sound_menu;
extern const SOUND_MENU sound_menu_defaults;

void sound_menu_init(void);
void sound_menu_input(MENU_LABEL_ID object);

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

typedef struct CARD_BLOCK
{
    char filename[21];
    char label[9];
    uint16 kind, first;
} CARD_BLOCK;

typedef struct CARD_DIRECTORY
{
    CARD_BLOCK blocks[15];
    uint32 present, formatted;
} CARD_DIRECTORY;

typedef struct CARD_DIALOG
{
    CARD_DIRECTORY directory[2];
    uint32 width, ready, race_font;
    uint8 reset_choice, choice;
    uint32 state, save_after_format, ticks, slot;
    uint32 status, previous_status;
    uint32 software_event[4], hardware_event[4];
    const TEXTURE_RECORD *icon;
    POLY_FT4 cross[2];
} CARD_DIALOG;

extern CARD_DIALOG card_dialog;
void card_menu_init(void);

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
    GAME_VECTOR spin;
    GAME_VECTOR camera;
    GAME_SHORT_VECTOR direction;
    uint8 ambient[3];
    uint8 light[3];
} MENU_PREVIEW;

typedef union MENU_CONTENT
{
    MENU_LABEL_ID label;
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
    GAME_SHORT_VECTOR angle;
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
#if USE_NET
    POLY_G4 chat[2][4];
#endif
} MENU_OBJECT_PACKETS;

extern MENU_OBJECT_PACKETS menu_object_packets;

void main_menu_init(void);
extern const char *const menu_track_names[15];
extern const char *const menu_vehicle_names[8];
extern const char *const menu_mode_names[5];
void unlock_notice_menu_init(void);
void unlock_notice_menu_input(MENU_LABEL_ID object);
void menu_object_packets_init(void);
void menu_object_apply_flags(sint32 flags, MENU_OBJECT *entry);
void menu_objects_draw(void);

typedef struct MENU_SESSION
{
    uint32 attract_ticks;
    uint32 records_initialized;
    uint32 show_results_background;
    uint32 save_load_phase;
    uint32 unlock_notice;
    uint32 language_selected;
    uint32 credits_requested;
    uint32 input_enabled;
    uint32 skip_menu;
    uint32 card_events_initialized;
} MENU_SESSION;

extern MENU_SESSION menu_session;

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
    uint32 mode_logo_slot;
    uint32 track_grp;
    uint32 track_category;
    uint32 score_category;
    uint8 name_character;
    uint32 name_target;
    uint32 paint_context;
    uint32 paint_mode;
    uint32 paint_choice;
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
void menu_reset_selections(void);

void vehicle_menu_init(void);
void vehicle_menu_input(MENU_LABEL_ID object);
void split_vehicle_menu_init(void);
void split_vehicle_menu_input(MENU_LABEL_ID object);

void menu_enter(void);
void menu_open(uint32 mode);
void menu_update(uint32 menu);
void menu_begin_exit(void);
void menu_chat_hint(uint32 center_y);
void menu_advance(void);

void menu_model_packets_init(void);
void menu_set_preview_mesh(MODEL_MESH model);
void menu_model_draw_envmap(MODEL_MESH model);

void track_menu_init(void);
void controller_menu_init(void);
void screen_menu_init(void);
void league_progress_menu_init(void);
void league_selection_menu_init(void);
void split_mode_menu_init(void);
void mode_menu_init(void);
void language_menu_input(MENU_LABEL_ID object);
void options_menu_input(MENU_LABEL_ID object);
void settings_menu_input(MENU_LABEL_ID object);
void single_event_menu_input(MENU_LABEL_ID object);
void high_scores_menu_input(MENU_LABEL_ID object);
void track_menu_input(MENU_LABEL_ID object);
void controller_menu_input(MENU_LABEL_ID object);
void screen_menu_input(MENU_LABEL_ID object);
void league_progress_menu_input(MENU_LABEL_ID object);
void league_selection_menu_input(MENU_LABEL_ID object);
void split_mode_menu_input(MENU_LABEL_ID object);
void card_menu_update(MENU_LABEL_ID object);
void mode_menu_update(MENU_LABEL_ID object);
void main_menu_update(MENU_LABEL_ID object);

typedef struct SELECTION_PACKETS
{
    POLY_FT4 logo[2];
    POLY_F4 panel[2];
    POLY_G4 bar[4][2];
} SELECTION_PACKETS;

extern SELECTION_PACKETS selection_packets;

#endif
