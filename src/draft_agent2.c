#include "draft_signatures.h"
#include <stdio.h>

/* Unverified draft translations */
/* TODO: Supply unavailable SDK and native adapter declarations at integration */
uint32 draft_agent2_missing_draw_otag_result(uint32 *ordering_table);
uint32 draft_agent2_missing_spu_voice_attr_result(SpuVoiceAttr *attributes);
uint32 draft_agent2_missing_8004D9D4(uint32 port);
uint32 draft_agent2_missing_8004DCF4(uint32 event);
uint32 draft_agent2_missing_8004DC84(uint32 port);
uint32 draft_agent2_missing_8004DFD4(uint32 port);
sint32 CdControlBPSX(uint8 command, uint8 *parameter, uint8 *result);
sint32 CdRead(sint32 count, uint32 *destination, sint32 mode);
sint32 CdReadSync(sint32 mode, uint8 *result);
sint32 CdReset(sint32 mode);





void sub_8001E320(uint32 value)
{
}

uint32 sub_8001F8FC(uint32 voice, sint32 frequency, sint32 pan, sint32 volume)
{
    uint32 sound = (uint32)(sint32)(sint16)sound_voices[voice].sound;
    uint32 product = fixed_mul((sound == 0xFFFFFFFFu ? ((uint32)sound_attributes.sl | ((uint32)sound_attributes.adsr1 << 16u)) : sound_samples[sound].sample_rate), (uint32)frequency);
    sint32 pitch = (sint32)product / 44100;
    uint32 left, right, amount;
    sint32 clamped;
    if (pitch >= 16384)
        pitch = 16383;
    left = (uint32)volume;
    if (pan >= 0)
    {
        amount = (uint32)fixed_div4096(fixed_mul((uint32)volume, (uint32)pan));
        right = (uint32)volume - amount;
        if ((sint32)right < 0)
            right = amount - (uint32)volume;
        right <<= 2;
    }
    else
    {
        left = (uint32)volume + (uint32)fixed_div4096(fixed_mul((uint32)volume, (uint32)pan));
        if ((sint32)left < 0)
            left = 0u - left;
        right = (uint32)volume << 2;
    }
    sound_attributes.mask = 19u;
    sound_attributes.voice = 1u << (voice & 31u);
    sound_attributes.pitch = (uint16)pitch;
    clamped = (sint32)right;
    if (clamped < -16384)
        clamped = -16384;
    else if (clamped >= 16384)
        clamped = 16383;
    sound_attributes.volume.left = (sint16)((uint16)clamped);
    left <<= 2;
    clamped = (sint32)left;
    if (clamped < -16384)
        clamped = -16384;
    else if (clamped >= 16384)
        clamped = 16383;
    sound_attributes.volume.right = (sint16)((uint16)clamped);
    /* TODO: Original SpuSetVoiceAttr result needs a reviewed return adapter */
    return draft_agent2_missing_spu_voice_attr_result(&sound_attributes);
}



uint32 sub_80023F78(uint32 index)
{
    uint32 entry = 0x80074700u + index * 4396u;
    uint32 count = 0u, i;
    for (i = 0u; i < 15u; ++i, entry += 292u)
        if ((sint16)r_u16(entry) == 1)
            ++count;
    return count;
}










uint32 sub_8004225C(const char *path, uint32 buffer, uint32 capacity)
{
    draft_agent1_missing_diagnostic("LOADING %s\n", path);
    return data_file_read(path, psx_addr(buffer, capacity), capacity);
}

void sub_8004FABC(uint32 projection)
{
    xport_gte_write_control(26u, projection);
}

uint32 sub_80024A30(uint32 port)
{
    uint32 state = 3u, event, selection;
    draft_agent2_missing_8004D9D4(port << 4);
    for (;;)
    {
        if (draft_agent2_missing_8004DCF4(r_u32(0x800652FCu)) == 1u)
        {
            state = 0u;
            break;
        }
        if (draft_agent2_missing_8004DCF4(r_u32(0x80065300u)) == 1u)
        {
            state = 1u;
            break;
        }
        if (draft_agent2_missing_8004DCF4(r_u32(0x80065304u)) == 1u)
        {
            state = 2u;
            break;
        }
        if (draft_agent2_missing_8004DCF4(r_u32(0x80065308u)) == 1u)
            break;
    }
    if (state - 1u < 2u)
    {
        /* TODO: Bind the original CARD ERROR format string */
        draft_agent1_missing_diagnostic("CARD ERROR\n");
        return 0u;
    }
    if (state == 3u)
    {
        for (event = 0u; event < 4u; ++event)
            draft_agent2_missing_8004DCF4(r_u32(0x8006530Cu + event * 4u));
        draft_agent2_missing_8004DC84(port << 4);
        while (draft_agent2_missing_8004DCF4(r_u32(0x8006530Cu)) != 1u && draft_agent2_missing_8004DCF4(r_u32(0x80065310u)) != 1u && draft_agent2_missing_8004DCF4(r_u32(0x80065314u)) != 1u && draft_agent2_missing_8004DCF4(r_u32(0x80065318u)) != 1u)
            ;
    }
    for (event = 0u; event < 4u; ++event)
        draft_agent2_missing_8004DCF4(r_u32(0x800652FCu + event * 4u));
    draft_agent2_missing_8004DFD4(port << 4);
    for (;;)
    {
        selection = 0u;
        if (draft_agent2_missing_8004DCF4(r_u32(0x800652FCu)) == 1u)
            break;
        selection = 1u;
        if (draft_agent2_missing_8004DCF4(r_u32(0x80065300u)) == 1u)
            break;
        selection = 2u;
        if (draft_agent2_missing_8004DCF4(r_u32(0x80065304u)) == 1u)
            break;
        selection = 3u;
        if (draft_agent2_missing_8004DCF4(r_u32(0x80065308u)) == 1u)
            break;
    }
    if (selection == 0u)
    {
        w_u32(0x80075704u + port * 4396u, 1u);
        w_u32(0x80075708u + port * 4396u, 1u);
    }
    if (selection == 3u)
    {
        w_u32(0x80075704u + port * 4396u, 1u);
        w_u32(0x80075708u + port * 4396u, 0u);
    }
    sub_80023C2C(port);
    return 1u;
}





extern sint32 draft_agent3_missing_800437EC(uint32 angle);
extern sint32 draft_agent3_missing_8004388C(uint32 angle);
