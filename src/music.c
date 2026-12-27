#include "game.h"
#include "psx_spu.h"

MUSIC_STATE music;
const uint32 music_track_count = 16;

const MUSIC_TRACK music_tracks[16] = {
    {"STOP AND PANIC",      "CIRRUS",          "DATA/GAME.XA", 9412608,  0},
    {"CLEAR THE AREA",      "EMPIRION",        "DATA/GAME.XA", 10775968, 1},
    {"THE DARK INSIDE ME",  "EMPIRION",        "DATA/GAME.XA", 8133952,  2},
    {"DEMOLITION RACER",    "EMPIRION",        "DATA/GAME.XA", 9344000,  3},
    {"GAMMA",               "EMPIRION",        "DATA/GAME.XA", 9451456,  4},
    {"FULL METAL CONTACT",  "FEAR FACTORY",    "DATA/GAME.XA", 9974720,  5},
    {"MACHINE DEBASER",     "FEAR FACTORY",    "DATA/GAME.XA", 11156736, 6},
    {"MELT DOWN",           "TOMMY TALLARICO", "DATA/GAME.XA", 6302528,  7},
    {"DEMOLITION RACER",    "FEAR FACTORY",    "DATA/PRES.XA", 2172480,  0},
    {"DESCENT REMIX",       "JUNKIE XL",       "DATA/PRES.XA", 11502464, 1},
    {"EDGE CRUSHER",        "FEAR FACTORY",    "DATA/PRES.XA", 11025920, 2},
    {"BREAK THE MADNESS",   "CIRRUS",          "DATA/PRES.XA", 11518816, 3},
    {"ABBA ZABBA",          "CIRRUS",          "DATA/PRES.XA", 13210080, 4},
    {"WILL THIS NEVER END", "FEAR FACTORY",    "DATA/PRES.XA", 9423424,  5},
    {"END INTSTRUMENTAL",   "FEAR FACTORY",    "DATA/PRES.XA", 9423424,  6},
    {"MOVING VIOLATION",    "TOMMY TALLARICO", "DATA/PRES.XA", 6797760,  7},
};

static sint32 music_command(uint8 command, uint8 *response)
{
    uint32 attempt;
    for (attempt = 0; attempt < 4; ++attempt)
    {
        if (CdControl(command, NULL, response))
            return 1;
    }
    return 0;
}

uint32 music_end_stream(void)
{
    FUNCTION_MARKER(0x800200B0, "SLUS_009.69");
#if defined(AP_WEB)
    return (uint32)music_command(CdlStop, NULL);
#else
    uint8 parameter = 0x80u;
    return (uint32)CdControlBPSX(14u, &parameter, NULL);
#endif
}

uint32 music_fade_out(void)
{
    FUNCTION_MARKER(0x8001DE6C, "SLUS_009.69");
    uint32 original = game_settings.music_volume;
    uint32 volume = original;
    uint32 result;
    while ((sint32)volume >= 0)
    {
        game_settings.music_volume = volume - 32;
        music_update_volume();
        VSync(0);
        volume = game_settings.music_volume;
    }
    result = music_end_stream();
    game_settings.music_volume = original;
    return result;
}

uint32 music_update_volume(void)
{
    FUNCTION_MARKER(0x8001FF98, "SLUS_009.69");
    CdlATV volume;
    uint32 word = music.mix_word;
    sint32 level = (sint32)game_settings.music_volume / 16;
    if (level < 0)
        level = 0;
    if (level > 255)
        level = 255;
    volume.val0 = volume.val2 = (uint8)level;
    volume.val1 = (uint8)(word >> 8);
    volume.val3 = (uint8)(word >> 24);
    return CdMix(&volume);
}

#if !defined(AP_WEB)
static sint32 music_read_xa(void)
{
    CdlLOC position = {0};
    uint8 filter[2] = {1, music_tracks[music.track].channel};
    CdControlF(13u, filter);
    CdIntToPos(0, &position);
    return CdControlF(27u, (uint8 *)&position);
}
#endif

sint32 music_poll(void)
{
    FUNCTION_MARKER(0x800200E0, "SLUS_009.69");
#if defined(AP_WEB)
    /* RedBook playback repeats in the shared mixer without XA position polling */
    return 0;
#else
    uint8 status[8];
    CdlLOC position;
    sint32 sector;
    if ((sint32)music.poll_frames++ < 61)
        return 1;
    music.poll_frames = 0;
    if (!music_command(1u, status) || !(status[0] & 32))
        return 0;
    /* GetlocP reports the mounted file position without the original disc offset */
    if (!music_command(CdlGetlocP, status))
        return 0;
    position.minute = status[5];
    position.second = status[6];
    position.sector = status[7];
    position.track = 0;
    sector = CdPosToInt(&position);
    if (sector < 0 || (uint32)sector > music.end)
        return music_read_xa();
    return 0;
#endif
}

static void music_play_xa(void)
{
    FUNCTION_MARKER(0x800201EC, "SLUS_009.69");
#if defined(AP_WEB)
    SpuCommonAttr routing = {0};
    sint32 track = (sint32)music.track + 1;
    XASSERT(track >= 1 && track <= 16);
    routing.mask = SPU_COMMON_CDVOLL | SPU_COMMON_CDVOLR | SPU_COMMON_CDMIX;
    routing.cd.volume.left = routing.cd.volume.right = 0x3FFF;
    routing.cd.mix = 1;
    SpuSetCommonAttr(&routing);
    music_command(CdlDemute, NULL);
    music_update_volume();
    {
        sint32 valid = CdPlay(1, &track, 0);
        XASSERT(valid);
    }
    audio_enable_reverb();
#else
    const MUSIC_TRACK *track = &music_tracks[music.track];
    uint8 mode = 0xCC;
    /* movie playback unmounts its stream, so mount the XA file before CdReset */
    sint32 mounted = cd_mount_stream_file(track->path);
    XASSERT(mounted);
    if (!mounted)
        return;
    CdReset(1);
    music.end = 8u * (track->stream_bytes / 2336u);
    CdControlBPSX(CdlSetmode, &mode, NULL);
    music_read_xa();
    music_update_volume();
    audio_enable_reverb();
#endif
}

void music_play_track(uint32 index)
{
    FUNCTION_MARKER(0x80020430, "SLUS_009.69");
    XASSERT(index < music_track_count);
    music.track = index;
    music_play_xa();
}

uint32 music_pause(void)
{
    FUNCTION_MARKER(0x8002037C, "SLUS_009.69");
    return (uint32)music_command(CdlMute, NULL);
}

uint32 music_resume(void)
{
    FUNCTION_MARKER(0x800203A4, "SLUS_009.69");
    music_command(CdlDemute, NULL);
    return music_update_volume();
}
