#ifndef GAME_MUSIC_H
#define GAME_MUSIC_H

#include "xport.h"
#include "psx.h"

typedef struct MUSIC_TRACK
{
    const char *title;
    const char *artist;
    const char *path;
    uint32 stream_bytes;
    uint8 channel;
} MUSIC_TRACK;

extern const MUSIC_TRACK music_tracks[16];

typedef struct MUSIC_STATE
{
    uint32 mix_word;
    uint32 poll_frames;
    uint32 end;
    uint32 track;
} MUSIC_STATE;

extern MUSIC_STATE music;
extern const uint32 music_track_count;

uint32 music_end_stream(void);
uint32 music_fade_out(void);
uint32 music_pause(void);
uint32 music_resume(void);
uint32 music_update_volume(void);
sint32 music_poll(void);
void music_play_track(uint32 index);

#endif
