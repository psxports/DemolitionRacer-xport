#ifndef GAME_RACE_CONFIG_H
#define GAME_RACE_CONFIG_H

#include "xport.h"

typedef struct RACE_CONFIG
{
    uint32 primary_vehicle;
    uint32 selection_ready;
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
    uint32 reset_words[2];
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

#endif
