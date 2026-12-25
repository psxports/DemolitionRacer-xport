#include "draft_signatures.h"
#include <stdint.h>

/* Unverified draft translation; module is not registered */
#define D32(a) (*(uint32 *)psx_addr((uint32)(a), 4u))
#define D16(a) (*(uint16 *)psx_addr((uint32)(a), 2u))
#define D8(a) (*(uint8 *)psx_addr((uint32)(a), 1u))
#define GP 0x80064A10u

/* TODO: Resolve external SDK and game helpers without inventing implementations */
extern sint32 draft_agent3_missing_800437EC(uint32 angle);
extern sint32 draft_agent3_missing_8004388C(uint32 angle);
extern uint32 draft_agent3_missing_80049F84(uint32 enabled, uint32 voices);
extern uint32 draft_agent3_missing_8004AD94(uint32 bytes);
extern uint32 draft_agent3_missing_8004A224(uint32 mode);
extern uint32 draft_agent3_missing_8004A254(uint32 address);
extern uint32 draft_agent3_missing_8004BAC4(uint32 mode);
extern uint32 draft_agent3_missing_8001F860(void);
extern uint32 draft_agent3_missing_8001FBE4(uint32 voice, sint32 volume, uint32 mode, sint32 pitch);
extern uint32 draft_agent3_missing_8004BB74(const void *attributes);
extern uint32 draft_agent3_missing_8003D9AC(uint32 mode);
extern uint32 draft_agent3_missing_8003D914(uint32 mode);
extern uint32 draft_agent3_missing_8003DE98(uint32 *ordering_table, uint32 entries);
extern void draft_agent3_missing_8003DD18(const sint16 *rectangle, uint32 x, uint32 y);
extern void draft_agent3_missing_8003DF44(uint32 packet);
extern void draft_agent3_missing_8004FB3C(uint32 red, uint32 green, uint32 blue);
extern void draft_agent3_missing_8004FB0C(const MATRIX *matrix);
extern void draft_agent3_missing_8004FB5C(const sint16 *light_matrix);
extern void draft_agent3_missing_800556CC(uint32 source, uint32 bytes);

static sint32 draft_product(uint32 left, uint32 right)
{
    return (sint32)(left * right);
}

static sint32 draft_fixed_round(uint32 value)
{
    return (sint32)(value + 2048u) >> 12;
}

uint32 sub_8001D01C(uint32 sound_index)
{
    sub_8001E858(sound_index + 35u, sound_index + 20u, 4096u, 0u, 4096u);
    return draft_agent3_missing_80049F84(1u, 1u << ((sound_index + 20u) & 31u));
}



uint32 sub_8001E858(uint32 sound_index, uint32 voice, uint32 pitch, uint32 mode, uint32 volume)
{
    uint32 selected = voice, offset, mask;
    sint32 scaled_pitch = draft_product(pitch, game_settings.sfx_volume) / 4096;
    sint32 limited_volume = (sint32)volume;
    if (selected == 0xFFFFFFFFu)
    {
        selected = draft_agent3_missing_8001F860();
        if (selected == 0xFFFFFFFFu)
            return 0xFFFFFFFFu;
    }
    offset = selected << 5;
    sound_voices[selected].sound = (uint16)sound_index;
    sound_voices[selected].velocity = NULL;
    sound_voices[selected].position = NULL;
    sound_voices[selected].pitch = volume;
    sound_voices[selected].pan = (uint16)mode;
    if (scaled_pitch == -1)
        scaled_pitch = (sint32)sound_voices[selected].gain;
    else
        sound_voices[selected].gain = (uint32)scaled_pitch;
    if ((sint32)volume >= 0x4000)
        limited_volume = 0x3FFF;
    mask = 1u << (selected & 31u);
    draft_agent3_missing_80049F84(0u, mask);
    sound_attributes.voice = mask;
    sound_attributes.mask = 128u;
    sound_attributes.addr = sound_samples[sound_index].spu_address;
    draft_agent3_missing_8004BB74(&sound_attributes);
    if (sound_control.alternate_mix)
        draft_agent3_missing_8001FBE4(selected, limited_volume, mode, scaled_pitch);
    else
        sub_8001F8FC(selected, limited_volume, (sint32)mode, scaled_pitch);
    draft_agent3_missing_80049F84(1u, mask);
    return voice;
}

uint32 sub_8002B4B0(void)
{
    sint16 rectangle[4] = {256, (sint16)((D32(0x80065218u) << 8) + 180u), 63, 63};
    sint32 sine, cosine;
    uint32 phase;
    draft_agent3_missing_8003DD18(rectangle, 256u, ((D32(0x80065218u) ^ 1u) << 8) | 0xB4u);
    draft_agent3_missing_8003D9AC(0u);
    D16(GP + 1696u) = (uint16)(D16(GP + 1696u) + 64u);
    phase = (uint32)(sint32)(sint16)D16(GP + 1696u);
    sine = draft_agent3_missing_800437EC(phase);
    cosine = draft_agent3_missing_8004388C(phase);
    D16(0x80078C60u) = (uint16)((sint32)((uint32)-21 * (uint32)sine + 21u * (uint32)cosine) / 4096 + 277);
    D16(0x80078C62u) = (uint16)((sint32)((uint32)-21 * (uint32)cosine - 21u * (uint32)sine) / 4096 + 201);
    D16(0x80078C68u) = (uint16)((sint32)(21u * (uint32)sine + 21u * (uint32)cosine) / 4096 + 277);
    D16(0x80078C6Au) = (uint16)((sint32)(21u * (uint32)cosine - 21u * (uint32)sine) / 4096 + 201);
    D16(0x80078C70u) = (uint16)((sint32)((uint32)-21 * (uint32)sine - 21u * (uint32)cosine) / 4096 + 277);
    D16(0x80078C72u) = (uint16)((sint32)((uint32)-21 * (uint32)cosine + 21u * (uint32)sine) / 4096 + 201);
    D16(0x80078C78u) = (uint16)((sint32)(21u * (uint32)sine - 21u * (uint32)cosine) / 4096 + 277);
    D16(0x80078C7Au) = (uint16)((sint32)(21u * (uint32)cosine + 21u * (uint32)sine) / 4096 + 201);
    draft_agent3_missing_8003DF44(0x80078C58u);
    return draft_agent3_missing_8003D9AC(0u);
}

uint32 sub_8002B6AC(void)
{
    return sub_8002B4B0();
}



void sub_8003AAFC(uint32 value)
{
}


void sub_8003C0B4(uint32 red, uint32 green, uint32 blue)
{
    draft_agent3_missing_8004FB3C(red << 1, green << 1, blue << 1);
}






uint8 *sub_80041A5C(uint32 sector, uint8 *position)
{
    uint32 frames = sector % 75u;
    uint32 seconds = sector % 4500u / 75u;
    uint32 minutes = sector / 4500u;
    position[3] = 0;
    position[2] = (uint8)((frames / 10u << 4) + frames % 10u);
    position[1] = (uint8)((seconds / 10u << 4) + seconds % 10u);
    position[0] = (uint8)((minutes / 10u << 4) + minutes % 10u);
    return position;
}



uint32 sub_8004A914(uint32 source, uint32 bytes)
{
    uint32 count = bytes > 0x7EFF0u ? 0x7EFF0u : bytes;
    draft_agent3_missing_800556CC(source, count);
    if (!D32(0x8005FFA8u))
        D32(0x8005FFA4u) = 0;
    return count;
}

/* TODO: Resolve directory SDK APIs with native local buffers */
extern uint32 draft_agent3_missing_first_file(const char *pattern, uint8 *entry);
extern uint32 draft_agent3_missing_next_file(uint8 *entry);
extern void draft_agent3_missing_8004DCC4(void *destination, const void *source);
extern void draft_agent3_missing_8004DD04(void *destination, const void *source);
extern sint32 draft_agent3_missing_compare_name(const char *left, const char *right, uint32 count);

uint32 sub_80023C2C(uint32 card_slot)
{
    uint32 slot, used = 0, offset = 0, result;
    uint8 entry[40], prefix[48];
    uint32 base = card_slot * 4396u;
    for (slot = 0; slot < 15; ++slot)
    {
        uint32 item = base + slot * 292u;
        D8(0x800746E0u + item) = 0;
        D8(0x800746F6u + item) = 0;
        D16(0x80074700u + item) = 0;
        D16(0x80074702u + item) = (uint16)slot;
    }
    result = card_slot << 4;
    if (!draft_agent3_missing_first_file((const char *)psx_addr(card_slot ? 0x80064E80u : 0x80064E78u, 1u), entry))
        return result;
    do
    {
        uint32 item = base + offset, first = used, i;
        uint32 prefix_address = GP + (card_slot ? 1152u : 1144u);
        uint32 prefix_word = D32(prefix_address);
        prefix[0] = (uint8)prefix_word;
        prefix[1] = (uint8)(prefix_word >> 8);
        prefix[2] = (uint8)(prefix_word >> 16);
        prefix[3] = (uint8)(prefix_word >> 24);
        prefix[4] = (uint8)D16(prefix_address + 4u);
        prefix[5] = (uint8)(D16(prefix_address + 4u) >> 8);
        draft_agent3_missing_8004DCC4(prefix, entry);
        if (draft_agent3_missing_compare_name((const char *)entry, (const char *)psx_addr(0x80011064u, 1u), 12u))
        {
            uint32 file_bytes = (uint32)entry[24] | (uint32)entry[25] << 8 | (uint32)entry[26] << 16 | (uint32)entry[27] << 24;
            sint32 blocks = (sint32)file_bytes / 8192;
            D16(0x80074700u + item) = 2;
            D16(0x80074702u + item) = (uint16)used;
            draft_agent3_missing_8004DD04(psx_addr(0x800746E0u + item, 1u), entry);
            for (i = 0; i < 5; ++i)
                D8(0x800746F6u + item + i) = D8(0x80064E98u + i);
            offset += 292u;
            ++used;
            if (blocks >= 2)
            {
                sint32 block;
                for (block = 1; block < blocks; ++block)
                {
                    item = base + offset;
                    D16(0x80074700u + item) = 2;
                    D16(0x80074702u + item) = (uint16)first;
                    offset += 292u;
                    ++used;
                }
            }
        }
        else
        {
            for (i = 0; i < 8; ++i)
                D8(0x800746F6u + item + i) = entry[12u + i];
            D8(0x800746FEu + item) = 0;
            draft_agent3_missing_8004DD04(psx_addr(0x800746E0u + item, 1u), entry);
            offset += 292u;
            D16(0x80074702u + item) = (uint16)used;
            D16(0x80074700u + item) = 1;
            ++used;
        }
        result = draft_agent3_missing_next_file(entry);
    } while (result);
    return result;
}

uint32 sub_8003C960(sint16 *matrix, const sint16 *angles)
{
    sint32 sx = draft_agent3_missing_800437EC((uint32)(sint32)angles[0]);
    sint32 cx = draft_agent3_missing_8004388C((uint32)(sint32)angles[0]);
    sint32 sy = draft_agent3_missing_800437EC((uint32)(sint32)angles[1]);
    sint32 cy = draft_agent3_missing_8004388C((uint32)(sint32)angles[1]);
    sint32 sz = draft_agent3_missing_800437EC((uint32)(sint32)angles[2]);
    sint32 cz = draft_agent3_missing_8004388C((uint32)(sint32)angles[2]);
    sint32 cxcy = draft_fixed_round((uint32)cx * (uint32)cy);
    sint32 cxsy = draft_fixed_round((uint32)cx * (uint32)sy), result;
    matrix[5] = (sint16)(0u - (uint32)cx);
    matrix[2] = (sint16)draft_fixed_round((uint32)sx * (uint32)cy);
    matrix[3] = (sint16)draft_fixed_round((uint32)sx * (uint32)cz);
    matrix[4] = (sint16)draft_fixed_round((uint32)sx * (uint32)sz);
    matrix[8] = (sint16)draft_fixed_round((uint32)sx * (uint32)sy);
    matrix[0] = (sint16)draft_fixed_round((uint32)sy * (uint32)sz + (uint32)cxcy * (uint32)cz);
    matrix[1] = (sint16)draft_fixed_round(0u - (uint32)sy * (uint32)cz + (uint32)cxcy * (uint32)sz);
    matrix[6] = (sint16)draft_fixed_round(0u - (uint32)cy * (uint32)sz + (uint32)cxsy * (uint32)cz);
    result = draft_fixed_round((uint32)cy * (uint32)cz + (uint32)cxsy * (uint32)sz);
    matrix[7] = (sint16)result;
    return (uint32)result;
}
