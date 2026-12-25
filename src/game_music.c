#include "draft_signatures.h"
#include <stdlib.h>

MUSIC_STATE music;
const uint32 music_track_count = 16u;

const MUSIC_TRACK music_tracks[16] = {
    {"STOP AND PANIC", "CIRRUS", "\\GAME.XA;1", 9412608u, 0u},
    {"CLEAR THE AREA", "EMPIRION", "\\GAME.XA;1", 10775968u, 1u},
    {"THE DARK INSIDE ME", "EMPIRION", "\\GAME.XA;1", 8133952u, 2u},
    {"DEMOLITION RACER", "EMPIRION", "\\GAME.XA;1", 9344000u, 3u},
    {"GAMMA", "EMPIRION", "\\GAME.XA;1", 9451456u, 4u},
    {"FULL METAL CONTACT", "FEAR FACTORY", "\\GAME.XA;1", 9974720u, 5u},
    {"MACHINE DEBASER", "FEAR FACTORY", "\\GAME.XA;1", 11156736u, 6u},
    {"MELT DOWN", "TOMMY TALLARICO", "\\GAME.XA;1", 6302528u, 7u},
    {"DEMOLITION RACER", "FEAR FACTORY", "\\PRES.XA;1", 2172480u, 0u},
    {"DESCENT REMIX", "JUNKIE XL", "\\PRES.XA;1", 11502464u, 1u},
    {"EDGE CRUSHER", "FEAR FACTORY", "\\PRES.XA;1", 11025920u, 2u},
    {"BREAK THE MADNESS", "CIRRUS", "\\PRES.XA;1", 11518816u, 3u},
    {"ABBA ZABBA", "CIRRUS", "\\PRES.XA;1", 13210080u, 4u},
    {"WILL THIS NEVER END", "FEAR FACTORY", "\\PRES.XA;1", 9423424u, 5u},
    {"END INTSTRUMENTAL", "FEAR FACTORY", "\\PRES.XA;1", 9423424u, 6u},
    {"MOVING VIOLATION", "TOMMY TALLARICO", "\\PRES.XA;1", 6797760u, 7u}
};


sint32 draft_agent1_missing_cd_command(uint32 command, const uint8 *parameters, uint8 *result);
sint32 draft_agent1_missing_cd_command_wait(uint32 command, const uint8 *parameters);
sint32 draft_agent1_missing_cd_position_to_sector(const uint8 *position);
void draft_agent1_missing_cd_sector_to_position(uint32 sector, uint8 *position);
sint32 CdControlBPSX(uint8 command, uint8 *parameters, uint8 *result);

static void music_build_volume(uint8 volume[4])
{
    uint32 word = music.mix_word;
    sint32 level = (sint32)game_settings.music_volume / 16;
    volume[0] = (uint8)word;
    volume[1] = (uint8)(word >> 8);
    volume[2] = (uint8)(word >> 16);
    volume[3] = (uint8)(word >> 24);
    if (level < 0)
        level = 0;
    if (level > 255)
        level = 255;
    volume[0] = volume[2] = (uint8)level;
}

uint32 music_update_volume(void)
{
    FUNCTION_MARKER(0x8001FF98u, "SLUS_009.69");
    uint8 volume[4];
    music_build_volume(volume);
    return sub_8004B89C(volume);
}

sint32 music_poll(void)
{
    FUNCTION_MARKER(0x800200E0u, "SLUS_009.69");
#if defined(AP_WEB)
    /* RedBook playback repeats in the shared mixer without XA position polling */
    return 0;
#else
    uint32 previous = music.poll_frames;
    sint32 result = (sint32)previous < 61;
    music.poll_frames = previous + 1u;
    if (!result)
    {
        uint8 *status = music.status;
        music.poll_frames = 0;
        draft_agent1_missing_cd_command(1, NULL, status);
        result = music.status[0u] & 32;
        if (result)
        {
            uint8 position[8];
            sint32 sector;
            draft_agent1_missing_cd_command(16, NULL, status);
            position[0] = music.status[0u];
            position[1] = music.status[1u];
            position[2] = music.status[2u];
            position[3] = 0;
            sector = draft_agent1_missing_cd_position_to_sector(position);
            music.position = (uint32)sector;
            result = (sint32)music.end < sector;
            if (!result)
                result = sector < (sint32)music.start;
            if (result)
            {
                uint8 parameters[8], restart[8];
                uint32 start = music.restart_start;
                uint32 end = music.restart_end;
                uint32 channel = music.restart_channel;
                parameters[0] = 1;
                parameters[1] = (uint8)channel;
                music.start = start;
                music.end = end;
                music.position = start;
                music.channel = channel;
                draft_agent1_missing_cd_command_wait(13, parameters);
                draft_agent1_missing_cd_sector_to_position(music.start, restart);
                return draft_agent1_missing_cd_command_wait(27, restart);
            }
        }
    }
    return result;
#endif
}

sint32 music_play_xa(const char *path, uint32 channel)
{
    FUNCTION_MARKER(0x800201ECu, "SLUS_009.69");
#if defined(AP_WEB)
    SpuCommonAttr routing = {0};
    sint32 track = (sint32)music.track + 1;
    (void)path;
    (void)channel;
    if (track < 1 || track > 16)
        abort();
    routing.mask = SPU_COMMON_CDVOLL | SPU_COMMON_CDVOLR | SPU_COMMON_CDMIX;
    routing.cd.volume.left = routing.cd.volume.right = 0x3FFF;
    routing.cd.mix = 1;
    SpuSetCommonAttr(&routing);
    CdControl(CdlDemute, NULL, NULL);
    music_update_volume();
    if (!CdPlay(1, &track, 0))
    {
        xport_message_error("Demolition Racer", "Cannot play MUSIC track");
        abort();
    }
    return sub_8001FEF4();
#else
    uint8 file[24], mode[8], parameters[8], position[8], volume[4];
    uint32 start, end, track;
    sint32 bytes;
    CdReset(1);
    if (!dr_data_stream((CdlFILE *)file, path))
        return draft_agent1_missing_diagnostic("Got here: PlayXA\n");
    start = (uint32)draft_agent1_missing_cd_position_to_sector(file);
    track = music.track;
    bytes = (sint32)music_tracks[track].stream_bytes;
    music.restart_start = start;
    music.restart_channel = channel;
    mode[0] = 0xCC;
    end = start + 8u * (uint32)(bytes / 2336);
    music.restart_end = end;
    CdControlBPSX(14, mode, NULL);
    music.start = start;
    music.end = end;
    music.position = start;
    music.channel = channel;
    parameters[0] = 1;
    parameters[1] = (uint8)channel;
    draft_agent1_missing_cd_command_wait(13, parameters);
    draft_agent1_missing_cd_sector_to_position(music.start, position);
    draft_agent1_missing_cd_command_wait(27, position);
    music_build_volume(volume);
    sub_8004B89C(volume);
    return sub_8001FEF4();
#endif
}

uint32 music_play_track(uint32 index)
{
    FUNCTION_MARKER(0x80020430u, "SLUS_009.69");
    const MUSIC_TRACK *entry = music_tracks + index;
    uint32 channel;
    const char *path;
    music.track = index;
    channel = entry->channel;
    path = entry->path;
    return (uint32)music_play_xa(path, channel);
}

/* native CD dispatch retains the original retry and callback shadow sequence */
static uint32 pause_cd_command(uint8 command)
{
    uint32 previous = r_u32(0x8005FBD0u), attempts = 3u;
    for (;;)
    {
        w_u32(0x8005FBD0u, 0u);
        if (command != 1u && (r_u8(0x8005FBDCu) & 0x10u))
            CD_cw(1u, NULL, NULL, 0u);
        w_u32(0x8005FBD0u, previous);
        if (CD_cw(command, NULL, NULL, 0u) == 0)
            return 1u;
        if (--attempts == 0xFFFFFFFFu)
            break;
    }
    w_u32(0x8005FBD0u, previous);
    return 0u;
}

uint32 music_pause(void)
{
    FUNCTION_MARKER(0x8002037Cu, "SLUS_009.69");
    return pause_cd_command(11u);
}

uint32 music_resume(void)
{
    FUNCTION_MARKER(0x800203A4u, "SLUS_009.69");
    uint8 volume[4];
    uint32 i;
    sint32 level;
    pause_cd_command(12u);
    for (i = 0u; i < 4u; ++i)
        volume[i] = (uint8)(music.mix_word >> (i * 8u));
    level = (sint32)game_settings.music_volume / 16;
    if (level < 0)
        level = 0;
    if (level > 255)
        level = 255;
    volume[0] = volume[2] = (uint8)level;
    return sub_8004B89C(volume);
}
