#include "draft_signatures.h"
extern uint32 sub_80043450(uint32, uint32);
extern uint32 draft_agent3_missing_8001F860(void);
extern uint32 draft_agent3_missing_80049F84(uint32, uint32);
extern uint32 draft_agent3_missing_8004BB74(const void *);
extern uint32 draft_agent3_missing_8001FBE4(uint32, sint32, uint32, sint32);

uint32 sub_8001EA08(uint32 sound, sint32 voice, sint32 volume, sint32 frequency, const VECTOR *position)
{
    sint32 scaled, angle, pan, limited_frequency;
    uint32 product, selected = (uint32)voice, offset, mask;
    if (volume >= 4097)
        volume = 4096;
    product = (uint32)volume * game_settings.sfx_volume;
    if ((sint32)product < 0)
        product += 4095u;
    scaled = (sint32)product >> 12;
    if (scaled <= 0)
        return 0xFFFFFFFFu;
    angle = (sint32)sub_80043450((uint32)position->vz, (uint32)position->vx);
    if (angle < 2049 || sound_control.alternate_mix)
        pan = (sint32)((1024u - (uint32)angle) << 2u);
    else
        pan = (sint32)(((uint32)angle - 3072u) << 2u);
    if (voice == -1)
    {
        selected = draft_agent3_missing_8001F860();
        if (selected == 0xFFFFFFFFu)
            return 0xFFFFFFFFu;
    }
    offset = selected << 5u;
    sound_voices[selected].sound = (uint16)sound;
    sound_voices[selected].velocity = NULL;
    sound_voices[selected].position = NULL;
    sound_voices[selected].pitch = (uint32)frequency;
    sound_voices[selected].pan = (uint16)pan;
    // Preserve the original retained-volume branch omitted by pseudocode
    if (scaled == -1)
        scaled = (sint32)sound_voices[selected].gain;
    else
        sound_voices[selected].gain = (uint32)scaled;
    mask = 1u << (selected & 31u);
    limited_frequency = frequency;
    if (limited_frequency >= 16384)
        limited_frequency = 16383;
    draft_agent3_missing_80049F84(0u, mask);
    sound_attributes.voice = mask;
    sound_attributes.mask = 128u;
    sound_attributes.addr = sound_samples[sound].spu_address;
    draft_agent3_missing_8004BB74(&sound_attributes);
    if (sound_control.alternate_mix)
        draft_agent3_missing_8001FBE4(selected, limited_frequency, (uint32)pan, scaled);
    else
        sub_8001F8FC(selected, limited_frequency, pan, scaled);
    draft_agent3_missing_80049F84(1u, mask);
    return selected;
}
