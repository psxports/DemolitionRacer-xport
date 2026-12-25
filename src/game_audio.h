#ifndef GAME_AUDIO_H
#define GAME_AUDIO_H

#include "psx.h"
#include "game_level.h"

typedef struct SOUND_REVERB
{
    const LEVEL_REVERB_ZONE *record;
    uint32 depth;
} SOUND_REVERB;

typedef struct SOUND_LOCAL
{
    uint32 start_tick;
    uint16 reset_word;
    uint8 reset_flag;
    uint8 loop_sound;
} SOUND_LOCAL;

extern SOUND_REVERB sound_reverb;
extern SOUND_LOCAL sound_local[2];

uint32 audio_reverb_init(uint32 player);
uint32 audio_reverb_update(uint32 player);
uint32 audio_set_reverb_depth(uint32 depth);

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

uint32 audio_init(void);

typedef struct SOUND_BANK
{
    uint32 selected;
    char path[32];
} SOUND_BANK;

extern SOUND_BANK sound_bank;
extern const SOUND_BANK sound_bank_defaults;
extern const char sound_main_bank_path[];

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

uint32 audio_load_sample_guest(uint32 header, uint32 total_bytes, SOUND_SAMPLE *sound_info);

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
extern uint32 sound_next_voice;

uint32 audio_play_sound(uint32 sound, uint32 voice, uint32 mode, sint32 frequency,
                        const sint32 *position, const sint32 *velocity);

#endif
