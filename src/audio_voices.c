#include "game.h"

sint32 audio_select_voice(void)
{
    FUNCTION_MARKER(0x8001F860, "SLUS_009.69");
    sint32 voice = sound_next_voice;
    while (voice < 24)
    {
        if (!sound_voices[voice].locked)
        {
            sound_next_voice = voice + 1u;
            return voice;
        }
        ++voice;
    }
    voice = 0;
    while (voice < (sint32)sound_next_voice)
    {
        if (!sound_voices[voice].locked)
        {
            sound_next_voice = voice + 1u;
            return voice;
        }
        ++voice;
    }
    return -1;
}

void audio_mix_voice(uint32 voice, sint32 frequency, sint32 pan, sint32 volume)
{
    FUNCTION_MARKER(0x8001F8FC, "SLUS_009.69");
    uint32 sound = (sint32)(sint16)sound_voices[voice].sound;
    uint32 product = fixed_mul((sound == 0xFFFFFFFF ? ((uint32)sound_attributes.sl | (uint32)sound_attributes.adsr1 << 16) : sound_samples[sound].sample_rate), frequency);
    sint32 pitch = (sint32)product / 44100;
    uint32 left, right, amount;
    sint32 clamped;
    if (pitch >= 16384)
        pitch = 16383;
    left = volume;
    if (pan >= 0)
    {
        amount = fixed_div4096(fixed_mul(volume, pan));
        right = volume - amount;
        if ((sint32)right < 0)
            right = amount - volume;
        right <<= 2;
    }
    else
    {
        left = volume + (uint32)fixed_div4096(fixed_mul(volume, pan));
        if ((sint32)left < 0)
            left = 0 - left;
        right = (uint32)volume << 2;
    }
    sound_attributes.mask = 19;
    sound_attributes.voice = 1u << (voice & 31);
    sound_attributes.pitch = (uint16)pitch;
    clamped = right;
    if (clamped < -16384)
        clamped = -16384;
    else if (clamped >= 16384)
        clamped = 16383;
    sound_attributes.volume.left = (sint16)clamped;
    left <<= 2;
    clamped = left;
    if (clamped < -16384)
        clamped = -16384;
    else if (clamped >= 16384)
        clamped = 16383;
    sound_attributes.volume.right = (sint16)clamped;
    SpuSetVoiceAttr(&sound_attributes);
}

void audio_mix_alternate(uint32 voice, sint32 frequency, uint32 pan, sint32 volume)
{
    FUNCTION_MARKER(0x8001FBE4, "SLUS_009.69");
    uint32 sound = (sint32)(sint16)sound_voices[voice].sound;
    sint32 scaled = (sint32)((sound == 0xFFFFFFFF ? ((uint32)sound_attributes.sl | (uint32)sound_attributes.adsr1 << 16) : sound_samples[sound].sample_rate) * frequency) / 44100;
    uint32 left = volume, right = volume;
    sint32 delta = (sint32)(volume * pan) / 4096;
    sint32 left_volume, right_volume;
    if (scaled >= 0x4000)
        scaled = 0x3FFF;
    if ((sint32)pan < 0)
        right += delta;
    else
        left -= delta;
    left_volume = left << 2;
    right_volume = right << 2;
    if (left_volume < -16384)
        left_volume = -16384;
    else if (left_volume >= 16384)
        left_volume = 16383;
    if (right_volume < -16384)
        right_volume = -16384;
    else if (right_volume >= 16384)
        right_volume = 16383;
    sound_attributes.mask = 19;
    sound_attributes.voice = 1u << (voice & 31);
    sound_attributes.pitch = (uint16)scaled;
    sound_attributes.volume.left = (sint16)left_volume;
    sound_attributes.volume.right = (sint16)right_volume;
    SpuSetVoiceAttr(&sound_attributes);
}

void audio_play_effect(uint32 sound_index, sint32 voice, uint32 volume, uint32 pan, uint32 frequency)
{
    FUNCTION_MARKER(0x8001E858, "SLUS_009.69");
    sint32 selected = voice;
    uint32 mask;
    sint32 scaled_volume = (sint32)(volume * game_settings.sfx_volume) / 4096;
    sint32 limited_frequency = frequency;
    if (selected == -1)
    {
        selected = audio_select_voice();
        if (selected == -1)
            return;
    }
    sound_voices[selected].sound = (uint16)sound_index;
    sound_voices[selected].velocity = NULL;
    sound_voices[selected].position = NULL;
    sound_voices[selected].pitch = frequency;
    sound_voices[selected].pan = (uint16)pan;
    if (scaled_volume == -1)
        scaled_volume = sound_voices[selected].gain;
    else
        sound_voices[selected].gain = scaled_volume;
    if ((sint32)frequency >= 0x4000)
        limited_frequency = 0x3FFF;
    mask = 1u << (selected & 31u);
    SpuSetKey(0, mask);
    sound_attributes.voice = mask;
    sound_attributes.mask = 128;
    sound_attributes.addr = sound_samples[sound_index].spu_address;
    SpuSetVoiceAttr(&sound_attributes);
    if (sound_control.alternate_mix)
        audio_mix_alternate(selected, limited_frequency, pan, scaled_volume);
    else
        audio_mix_voice(selected, limited_frequency, (sint32)pan, scaled_volume);
    SpuSetKey(1, mask);
}

void audio_play_menu_sound(uint32 sound_index)
{
    FUNCTION_MARKER(0x8001D01C, "SLUS_009.69");
    audio_play_effect(sound_index + 35, sound_index + 20, 4096, 0, 4096);
    SpuSetKey(1, 1u << (sound_index + 20 & 31));
}
