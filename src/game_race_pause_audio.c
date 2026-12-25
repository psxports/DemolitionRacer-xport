#include "draft_signatures.h"

SpuVolume pause_voice_levels[24];



static sint16 pause_decode_volume(sint16 raw)
{
    uint32 value = (uint16)raw;
    if (value >= 0x4000u)
        value -= 0x8000u;
    return (sint16)value;
}

static void pause_voice_volume(uint32 voice, sint16 left, sint16 right)
{
    SpuSetVoiceVolume((sint32)voice, (sint16)((uint16)left & 0x7FFFu), (sint16)((uint16)right & 0x7FFFu));
}

uint32 audio_pause_voices(void)
{
    FUNCTION_MARKER(0x8001E328u, "SLUS_009.69");
    uint32 voice;
    for (voice = 0u; voice < 24u; ++voice)
    {
        SpuVoiceAttr attr = {0};
        sint32 volume;
        sint16 left, right;
        attr.voice = 1u << voice;
        SpuGetVoiceAttr(&attr);
        left = pause_decode_volume(attr.volume.left);
        right = pause_decode_volume(attr.volume.right);
        volume = (sint32)game_settings.sfx_volume;
        pause_voice_levels[voice].left = (sint16)(uint16)(volume >= 17 ? ((sint32)left * 4096) / volume : 0);
        volume = (sint32)game_settings.sfx_volume;
        pause_voice_levels[voice].right = (sint16)(uint16)(volume >= 17 ? ((sint32)right * 4096) / volume : 0);
        pause_voice_volume(voice, 0, 0);
    }
    return 0u;
}

uint32 audio_resume_voices(void)
{
    FUNCTION_MARKER(0x8001E450u, "SLUS_009.69");
    uint32 voice;
    for (voice = 0u; voice < 24u; ++voice)
    {
        uint32 volume = game_settings.sfx_volume;
        sint32 left = (sint32)((uint32)(sint32)pause_voice_levels[voice].left * volume);
        sint32 right = (sint32)((uint32)(sint32)pause_voice_levels[voice].right * volume);
        pause_voice_volume(voice, (sint16)(left / 4096), (sint16)(right / 4096));
    }
    return 0u;
}





uint32 sub_8001B9A4(uint32 mode)
{
    race_config.split_vertical = mode;
    frame_state.viewport_width = mode ? 160u : 320u;
    frame_state.viewport_height = mode ? 240u : 120u;
    projection_update_frustum();
    w_u8(0x80073D73u, 3u);
    w_u8(0x80073D77u, 64u);
    w_u8(0x80073D74u, 0u);
    w_u8(0x80073D75u, 0u);
    w_u8(0x80073D76u, 0u);
    w_u16(0x80073D78u, mode ? 159u : 0u);
    w_u16(0x80073D7Au, mode ? 0u : 119u);
    w_u16(0x80073D7Cu, mode ? 159u : 320u);
    w_u16(0x80073D7Eu, mode ? 256u : 119u);
    return mode ? 256u : 320u;
}
