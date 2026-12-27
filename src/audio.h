#ifndef GAME_AUDIO_H
#define GAME_AUDIO_H

#include "psx.h"
#include "level.h"

typedef struct SOUND_REVERB
{
    const LEVEL_REVERB_ZONE *record;
    uint32 depth;
} SOUND_REVERB;

extern SOUND_REVERB sound_reverb;
extern uint8 player_loop_sound[2];

uint32 audio_reverb_init(uint32 player);
uint32 audio_reverb_update(uint32 player);

typedef struct SOUND_CONTROL
{
    uint32 split_updates;
    uint32 collision_decay;
    uint32 alternate_mix;
    uint32 boot_mix_word;
    uint8 initialized;
    uint8 engine_high[2];
    uint8 boost_mode;
    uint8 hazard;
} SOUND_CONTROL;

extern SOUND_CONTROL sound_control;
extern const SOUND_CONTROL sound_control_defaults;
extern SpuCommonAttr sound_common_attributes;
extern uint32 sound_spu_heap_records[49][2];

void audio_init_reverb(void);
sint32 audio_enable_reverb(void);

typedef struct SOUND_BANK
{
    uint32 selected;
    char path[32];
} SOUND_BANK;

extern SOUND_BANK sound_bank;
extern const SOUND_BANK sound_bank_defaults;

uint32 audio_load_main_bank(void);
void audio_load_vehicle_bank(uint32 mode);

typedef struct SOUND_SAMPLE
{
    uint32 spu_address;
    uint32 sample_rate;
    uint32 scaled_length;
} SOUND_SAMPLE;

extern SOUND_SAMPLE sound_samples[48];
extern SpuVoiceAttr sound_attributes;

typedef struct SOUND_VOICE
{
    const sint32 *position;
    const sint32 *velocity;
    uint32 gain;
    uint32 pitch;
    uint16 sound;
    uint16 locked;
    uint16 pan;
    uint8 muted;
    uint8 flags;
} SOUND_VOICE;

extern SOUND_VOICE sound_voices[24];
void audio_lock_race_voices(void);
void audio_raise_collision_gain(sint32 strength, const VECTOR *position);
uint32 audio_reset_race_voices(void);
uint32 audio_mix_split_screen(void);
void audio_update_spatial_voices(void);
sint32 audio_select_voice(void);
void audio_mix_voice(uint32 voice, sint32 frequency, sint32 pan, sint32 volume);
void audio_mix_alternate(uint32 voice, sint32 frequency, uint32 pan, sint32 volume);
void audio_play_effect(uint32 sound_index, sint32 voice, uint32 volume, uint32 pan, uint32 frequency);
void audio_play_menu_sound(uint32 sound_index);
void audio_play_collision(uint32 sound, sint32 voice, sint32 volume, sint32 frequency, const VECTOR *position);
uint32 audio_update_vehicle_voices(void);
uint32 audio_update_surface_loop(uint32 player, uint32 vehicle, uint32 surface);
void audio_update_tire_sound(uint32 classification, uint32 strength, uint32 player);
extern uint32 sound_next_voice;

sint32 audio_play_sound(uint32 sound, sint32 voice, uint32 mode, sint32 frequency, const sint32 *position, const sint32 *velocity);

#endif
