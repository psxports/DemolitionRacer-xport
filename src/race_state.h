#ifndef GAME_RACE_STATE_H
#define GAME_RACE_STATE_H

#include "xport.h"
#include <stddef.h>

typedef struct RACE_CONFIG
{
    uint32 primary_vehicle;
    uint32 selected_track;
    uint32 vehicle_count;
    uint32 split_vertical;
    uint32 lap_count;
    uint32 last_local_player;
    uint32 track_kind;
    uint32 environment_variant;
    uint32 requested_level;
    uint32 level;
    uint32 split_active;
    uint32 camera_rate;
    uint32 alternate;
    char level_path[20];
} RACE_CONFIG;

typedef struct RACE_OPTIONS
{
    uint32 metric_speed;
    uint32 camera_rate;
    uint32 lap_idx;
    uint32 balance;
    uint32 alternate;
    uint32 entry_state;
} RACE_OPTIONS;

extern const RACE_OPTIONS race_options_defaults;
extern RACE_OPTIONS race_options;

extern const RACE_CONFIG race_config_defaults;
extern RACE_CONFIG race_config;

extern const uint8 race_level_music[32];

uint32 race_apply_options(void);

typedef struct RESULT_ROW
{
    uint8 vehicle;
    char initial_place[8];
    char name[10];
    uint32 multiplier;
    uint32 points;
    uint32 score;
    uint32 shown_score;
    uint32 rank;
    uint32 final_rank;
    uint32 ticks;
    uint8 retired;
    uint8 finished;
    char final_place[10];
} RESULT_ROW;

typedef struct RACE_RESULTS
{
    RESULT_ROW rows[16];
    uint32 scroll_y;
    uint32 target_y;
    uint32 points_step;
    uint32 first_row;
    uint32 second_row;
    uint32 reveal_row;
    uint32 frame;
    uint8 phase;
    uint32 final_page;
    uint32 first_score;
    uint32 second_score;
    uint32 place;
    uint32 qualified;
    uint32 reset_menu;
    uint8 reset_confirm;
    uint8 confirm_choice;
    uint8 menu_choice;
    uint32 screen;
    uint8 row_gap;
    uint32 result;
    uint32 league_won;
} RACE_RESULTS;

extern RACE_RESULTS race_results;
extern const uint32 results_multiplier[16];
extern const char *const results_press[5];
extern const char *const card_yes[5];
extern const char *const card_no[5];

enum
{
    LAP_HISTORY_SIZE = 8
};

typedef struct RACE_STANDING
{
    uint32 score_tick;
    sint16 points;
    sint16 pending_points;
    sint8 popup_kind;
    uint16 finish_ticks;
    uint16 lap_ticks[LAP_HISTORY_SIZE];
    uint16 lap_index;
    uint8 rank;
    uint8 finished;
} RACE_STANDING;

typedef struct RACE_FLOW
{
    uint8 control_kind[16];
    uint32 finish_state;
    uint32 replay_active;
    uint32 attract_active;
    uint8 replay_requested;
    uint8 repeat_requested;
    uint32 fade_requested;
    uint32 result;
    uint32 finish_input_ticks;
    uint32 finish_hold_ticks;
    uint32 exit_single;
    uint32 exit_split;
    uint32 stop_single;
    uint32 stop_split;
    uint32 pause_exit;
    uint32 skip_results;
    uint32 intro_ticks;
    uint8 order[16];
    RACE_STANDING standings[16];
    uint32 retired_count;
    uint32 disconnected_ticks;
    uint32 pending_pickup;
    uint32 voice_lock_mode;
} RACE_FLOW;

typedef struct RACE_CLOCK
{
    uint32 tick;
    uint32 step;
    uint32 elapsed;
} RACE_CLOCK;

extern RACE_CLOCK race_clock;

extern const RACE_FLOW race_flow_defaults;
extern RACE_FLOW race_flow;

void race_reset_scores(void);
uint32 race_update_scores_and_shields(void);
sint32 race_score_event(uint32 player, uint32 event);
sint32 race_score_impact(uint32 player, sint32 strength);
uint32 race_result_points(uint32 vehicle);

uint32 race_intro_start(void);
uint32 race_intro_tick(void);
void race_prepare(void);
uint32 race_check_finish(void);
void race_run(void);
uint32 race_set_split_view(uint32 mode);

uint32 results_menu(void);
uint32 results_two_player(void);
uint32 results_initialize(void);
uint32 results_draw_standings(void);
void results_format_place(char *text, size_t capacity, uint32 number, uint32 position);
void results_draw_gradients(void);
uint32 results_run(void);
void race_update_track_drivers(void);
void arena_update_drivers(void);

#endif
