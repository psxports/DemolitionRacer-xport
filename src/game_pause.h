#ifndef GAME_PAUSE_H
#define GAME_PAUSE_H

#include "psx.h"
#include "game_textures.h"

enum
{
    PAUSE_PANEL = 0,
    PAUSE_SFX_BACK = 2,
    PAUSE_SFX_FILL = 18,
    PAUSE_MUSIC_BACK = 34,
    PAUSE_MUSIC_FILL = 50,
    PAUSE_PACKET_COUNT = 66
};

typedef struct PAUSE_SCREEN
{
    uint32 active;
    uint32 reset_word;
    uint32 sel;
    uint32 confirm;
    uint32 restart;
    uint16 controller;
    uint8 detached[2];
    uint8 poll_second;
    uint8 return_to_exit;
    const TEXTURE_RECORD *panel;
    const TEXTURE_RECORD *bar_fill;
    const TEXTURE_RECORD *bar_back;
    POLY_FT4 packet[PAUSE_PACKET_COUNT];
} PAUSE_SCREEN;

extern PAUSE_SCREEN pause_screen;

/* signed Q12 gains captured before muting all voices */
extern SpuVolume pause_voice_levels[24];
uint32 audio_pause_voices(void);
uint32 audio_resume_voices(void);

void pause_run(void);
void pause_update(uint32 port);
void pause_draw_sfx_bar(sint32 x, sint32 y);
void pause_draw_music_bar(sint32 x, sint32 y);

#endif
