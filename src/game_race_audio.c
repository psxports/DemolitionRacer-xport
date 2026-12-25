#include "draft_signatures.h"
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#define AUDIO_GP 0x80064A10u
extern uint32 draft_agent3_missing_80049F84(uint32 enabled, uint32 voices);
extern uint32 draft_agent3_missing_8001F860(void);
extern uint32 draft_agent3_missing_8004BB74(const void *attributes);
extern uint32 draft_agent3_missing_8001FBE4(uint32 voice, sint32 frequency, uint32 pan, sint32 volume);

SOUND_VOICE sound_voices[24];
SOUND_SAMPLE sound_samples[48];
SpuVoiceAttr sound_attributes;
const char sound_main_bank_path[] = "VAGS\\MAIN.DAT";
const SOUND_BANK sound_bank_defaults = {0xFFFFFFFFu, "VAGS\\xxxx.DAT"};
SOUND_BANK sound_bank;
SOUND_CONTROL sound_control;
const SOUND_CONTROL sound_control_defaults = {0u, 150u, 0u, 0x00FF00FFu, 0u, {0u, 0u}, 0u, 0u};
SpuCommonAttr sound_common_attributes;
uint32 sound_spu_heap_records[49][2];
uint32 sound_next_voice;
SOUND_REVERB sound_reverb;
SOUND_LOCAL sound_local[2];

/* original SLUS_009.69:8001ED2C */
uint32 audio_play_sound(uint32 sound, uint32 voice, uint32 mode, sint32 frequency,
                        const sint32 *position, const sint32 *velocity)
{
    SOUND_VOICE *slot;
    uint32 mask, spu_address;
    if (voice == 0xFFFFFFFFu)
    {
        voice = draft_agent3_missing_8001F860();
        if (voice == 0xFFFFFFFFu)
            return voice;
    }
    slot = sound_voices + voice;
    slot->sound = (uint16)sound;
    slot->position = position;
    slot->velocity = velocity;
    slot->gain = mode;
    slot->pitch = (uint32)frequency;
    slot->muted = 0u;
    slot->flags = 1u;
    mask = 1u << (voice & 31u);
    if (frequency >= 16384)
        frequency = 16383;
    draft_agent3_missing_80049F84(0u, mask);
    spu_address = sound_samples[sound].spu_address;
    sound_attributes.voice = mask;
    sound_attributes.mask = 128u;
    sound_attributes.addr = spu_address;
    draft_agent3_missing_8004BB74(&sound_attributes);
    sub_8001F8FC(voice, frequency, 0, 0);
    draft_agent3_missing_80049F84(1u, mask);
    return voice;
}

uint32 audio_set_reverb_depth(uint32 depth)
{
    FUNCTION_MARKER(0x8001FF14u, "SLUS_009.69");
    SpuReverbAttr attr = {0};
    attr.depth.left = (sint16)depth;
    attr.depth.right = (sint16)depth;
    SpuSetReverbDepth(&attr);
    w_u16(0x8005FF18u, (uint16)depth);
    w_u16(0x8005FF1Au, (uint16)depth);
    return 0u;
}

uint32 sub_8001E2E8(uint32 voice)
{
    return draft_agent3_missing_80049F84(0u, 1u << (voice & 31u));
}

static const LEVEL_REVERB_ZONE *audio_reverb_record(uint32 player, const LEVEL_REVERB_ZONE *record)
{
    sint32 track = (sint16)(uint16)vehicle_track[player].section;
    uint32 i;
    if (track >= record->first_section && track <= record->last_section)
        return record;
    record = level_info.reverb;
    for (i = 0; i < 30u; ++i, ++record)
        if (track >= record->first_section && track <= record->last_section)
            return record;
    return level_info.reverb;
}

uint32 audio_reverb_init(uint32 player)
{
    FUNCTION_MARKER(0x8001DEDCu, "SLUS_009.69");
    const LEVEL_REVERB_ZONE *record;
    uint32 depth;
    if (race_config.last_local_player || race_config.track_kind)
        return audio_set_reverb_depth(0u);
    record = audio_reverb_record(player, level_info.reverb);
    depth = (uint32)(sint32)record->depth;
    sound_reverb.record = record;
    sound_reverb.depth = depth;
    return audio_set_reverb_depth(depth);
}

uint32 audio_reverb_update(uint32 player)
{
    FUNCTION_MARKER(0x8001DFBCu, "SLUS_009.69");
    const LEVEL_REVERB_ZONE *record;
    uint32 current, target, delta;
    if (race_config.last_local_player)
        return audio_set_reverb_depth(0u);
    if (race_config.track_kind)
        return player << 4;
    record = audio_reverb_record(player, sound_reverb.record);
    sound_reverb.record = record;
    current = sound_reverb.depth;
    target = (uint32)(sint32)record->depth;
    if (target != current)
    {
        delta = (uint32)vehicle_motion[player].rear_speed;
        if ((sint32)delta < 0)
            delta = 0u - delta;
        delta = (uint32)((sint32)delta >> 6);
        if ((sint32)delta < 100)
            delta = 100u;
        if ((sint32)target < (sint32)current)
        {
            current -= delta;
            if ((sint32)current <= (sint32)target)
                current = target;
        }
        else
        {
            current += delta;
            if ((sint32)current >= (sint32)target)
                current = target;
        }
        sound_reverb.depth = current;
    }
    return audio_set_reverb_depth(current);
}

static uint32 audio_abs(uint32 value)
{
    return (sint32)value < 0 ? 0u - value : value;
}

static uint32 audio_distance(uint32 x, uint32 z, const sint32 camera[3], uint32 strict)
{
    uint32 dx = audio_abs((uint32)camera[0] - x), dz = audio_abs((uint32)camera[2] - z);
    if (strict ? ((sint32)dx < 32767 && (sint32)dz < 32767) : ((sint32)dx <= 32767 && (sint32)dz <= 32767))
        return dx * dx + dz * dz;
    return 0x7FFFFFFFu;
}

static sint32 audio_div(uint32 numerator, sint32 denominator)
{
    if (!denominator || (denominator == -1 && numerator == 0x80000000u))
        abort();
    return (sint32)numerator / denominator;
}

uint32 sub_8001D1DC(void)
{
    uint32 distances[16], indices[16], player, slot = 0u, mode = race_config.last_local_player, pass, hazard, maximum = 0u, soundmode;
    if (mode && !sound_control.split_updates)
        return 0u;
    for (player = mode + 1u; (sint32)player < (sint32)race_config.vehicle_count; ++player, ++slot)
    {
        uint32 object = 0x80066D14u + player * 952u;
        uint32 x = (uint32)((sint32)(uint32)vehicle_position[((object - 0x80066D14u) / 952u)][0] >> 8), z = (uint32)((sint32)(uint32)vehicle_position[((object - 0x80066D14u) / 952u)][2] >> 8);
        indices[slot] = player;
        distances[slot] = audio_distance(x, z, race_config.last_local_player ? geometry.listener[0].t : geometry.view_rot.t, 0u);
        if (race_config.last_local_player)
        {
            uint32 dx = audio_abs((uint32)geometry.listener[1].t[0] - x), dz = audio_abs((uint32)geometry.listener[1].t[2] - z);
            if ((sint32)dx < 32767 && (sint32)dz < 32767)
            {
                uint32 d = dx * dx + dz * dz;
                if ((sint32)d < (sint32)distances[slot])
                    distances[slot] = d;
            }
        }
    }
    for (pass = 0u; (sint32)pass < (sint32)race_config.vehicle_count; ++pass)
    {
        uint32 limit = race_config.vehicle_count - (mode + 2u), j;
        if ((sint32)limit > 1)
        {
            limit = race_config.vehicle_count - (race_config.last_local_player + 2u);
            for (j = 1u; (sint32)j < (sint32)limit; ++j)
                if ((sint32)distances[j + 1u] < (sint32)distances[j])
                {
                    uint32 t = distances[j];
                    distances[j] = distances[j + 1u];
                    distances[j + 1u] = t;
                    t = indices[j];
                    indices[j] = indices[j + 1u];
                    indices[j + 1u] = t;
                }
        }
    }
    hazard = ((vehicle_damage[0].flags | vehicle_damage[1].flags) & 2u) ? 1u : 0u;
    if (hazard != sound_control.hazard)
    {
        if (hazard)
            audio_play_sound(21u, 11u, 4096u, 4096, vehicle_position[0], vehicle_velocity[0]);
        else
            sub_8001E2E8(11u);
        sound_control.hazard = (uint8)hazard;
    }
    for (player = 0u; (sint32)player <= (sint32)race_config.last_local_player; ++player)
    {
        uint32 voice = player * 32u;
        sint32 speed = vehicle_drive[player].rpm, state = vehicle_drive[player].throttle;
        uint32 value = (uint32)speed - 4000u - (uint32)((256 - state) / 4);
        sint32 pitch = audio_div((uint32)audio_div(value << 12, 5000) * 4u, 5) + 4096;
        sint32 amount = speed / 2 + 2048;
        uint32 high = state >= 193 ? 1u : 0u, ratio;
        sound_voices[voice / 32u].pitch = (uint32)pitch;
        if (amount >= 3073)
            amount = 3072;
        sound_voices[voice / 32u].gain = (uint32)amount;
        if (high && !sound_control.engine_high[player] && vehicle_motion[player].front_speed < 7680)
            audio_play_sound(40u, 0xFFFFFFFFu, 2048u, pitch, vehicle_position[player], NULL);
        sound_control.engine_high[player] = (uint8)high;
        ratio = (uint32)audio_div((uint32)(sint32)vehicle_damage[player].total << 12, vehicle_damage[player].limit);
        if ((sint32)ratio > (sint32)maximum)
            maximum = ratio;
    }
    soundmode = (sint32)maximum < 3073 ? 0u : ((sint32)maximum < 3891 ? 1u : 2u);
    if (!soundmode)
        sub_8001E2E8(12u);
    else
    {
        uint32 amount = soundmode == 2u ? (uint32)audio_div(maximum - 3890u, 206) : 3072u;
        uint32 numerator = (sound_voices[0u].pitch + 9000u) * 2u;
        sint32 high = (sint32)(((int64_t)(sint32)numerator * (sint32)0x92492493u) >> 32);
        uint32 frequency = (uint32)((sint32)((uint32)high + numerator) >> 2) - (uint32)((sint32)numerator >> 31);
        if (soundmode != sound_control.boost_mode)
            audio_play_sound(soundmode - 1u, 12u, amount, (sint32)frequency, vehicle_position[0], vehicle_velocity[0]);
        sound_voices[12u].pitch = frequency;
        sound_voices[12u].gain = amount;
    }
    sound_control.boost_mode = (uint8)soundmode;
    if ((sint32)sound_voices[10u].gain > 0)
    {
        uint32 volume = sound_voices[10u].gain - sound_control.collision_decay, alternate;
        sint32 scaled, frequency = (sint32)sound_voices[10u].pitch;
        uint32 pan = (uint32)(sint32)(sint16)sound_voices[10u].pan;
        if ((sint32)volume < 0)
            volume = 0u;
        alternate = sound_control.alternate_mix;
        sound_voices[10u].gain = volume;
        scaled = audio_div(volume * game_settings.sfx_volume, 4096);
        if (alternate)
            draft_agent3_missing_8001FBE4(10u, frequency, pan, scaled);
        else
            sub_8001F8FC(10u, frequency, pan, scaled);
    }
    for (player = race_config.last_local_player + 1u;; ++player)
    {
        uint32 count = race_config.vehicle_count, selected, offset, voice = player * 32u, pitch;
        sint32 speed, amount;
        if ((sint32)player >= ((sint32)count >= 5 ? 4 : (sint32)count))
            return player << 2;
        selected = indices[player - 1u];
        if ((sint32)selected >= (sint32)count)
            abort();
        offset = selected * 952u;
        speed = vehicle_drive[selected].rpm;
        pitch = (uint32)audio_div(((uint32)audio_div(((uint32)speed - 4000u) << 12, 5000) + 4096u) * 4u, 5);
        sound_voices[voice / 32u].pitch = pitch;
        amount = speed / 4 + 2048;
        if (amount >= 3073)
            amount = 3072;
        sound_voices[voice / 32u].gain = (uint32)amount;
        sound_voices[voice / 32u].position = vehicle_position[offset / 952u];
        sound_voices[voice / 32u].velocity = vehicle_velocity[offset / 952u];
    }
}

static uint32 audio_leading(uint32 value)
{
    uint32 count = 0u;
    if (value & 0x80000000u)
        value = ~value;
    if (!value)
        return 32u;
    while (!(value & 0x80000000u))
    {
        ++count;
        value <<= 1;
    }
    return count;
}

static uint32 audio_square(const sint32 vector[3])
{
    uint32 leading = audio_leading((uint32)vector[0]), i, shift;
    SVECTOR input;
    VECTOR output;
    for (i = 1u; i < 3u; ++i)
    {
        uint32 n = audio_leading((uint32)vector[i]);
        if (n < leading)
            leading = n;
    }
    shift = leading < 17u ? 17u - leading : 0u;
    input.vx = (sint16)(vector[0] >> shift);
    input.vy = (sint16)(vector[1] >> shift);
    input.vz = (sint16)(vector[2] >> shift);
    input.pad = 0;
    /* Original reduced path overwrites the first sum */
    /* SQR with sf=1 produces the squared signed halfwords shifted by twelve */
    output.vx = ((sint32)input.vx * input.vx) >> 12;
    output.vy = ((sint32)input.vy * input.vy) >> 12;
    output.vz = ((sint32)input.vz * input.vz) >> 12;
    return (shift ? 0u : (uint32)output.vx) + (uint32)output.vy + (uint32)output.vz;
}

static void audio_scale(sint32 scale, sint32 vector[3])
{
    uint32 leading = audio_leading((uint32)vector[0]), i, shift = 0u, scale_leading = audio_leading((uint32)scale);
    SVECTOR input;
    VECTOR output;
    for (i = 1u; i < 3u; ++i)
    {
        uint32 n = audio_leading((uint32)vector[i]);
        if (n < leading)
            leading = n;
    }
    if (scale_leading < 18u)
    {
        shift = 18u - scale_leading;
        scale >>= shift;
    }
    i = leading < 17u ? 17u - leading : 0u;
    input.vx = (sint16)(vector[0] >> i);
    input.vy = (sint16)(vector[1] >> i);
    input.vz = (sint16)(vector[2] >> i);
    input.pad = 0;
    shift += i;
    gte_gpf12(&input, scale, &output);
    vector[0] = (sint32)((uint32)output.vx << (shift & 31u));
    vector[1] = (sint32)((uint32)output.vy << (shift & 31u));
    vector[2] = (sint32)((uint32)output.vz << (shift & 31u));
}

static uint32 audio_log(uint32 value)
{
    sint32 shift = 20 - (sint32)audio_leading(value);
    uint32 x, y = 0u, i;
    x = shift >= 0 ? (uint32)((sint32)value >> ((uint32)shift & 31u)) : value << ((uint32)(-shift) & 31u);
    for (i = 1u; i < 7u; ++i)
    {
        uint32 next = x + (uint32)((sint32)x >> i);
        if ((sint32)next < 4096)
        {
            x = next;
            y -= r_u32(0x8005E82Cu + (i - 1u) * 4u);
        }
    }
    return y - 4096u + x + (uint32)shift * r_u32(0x8005E828u);
}

extern void draft_agent3_missing_80049C84(const MATRIX *matrix);
uint32 sub_80043450(uint32 x, uint32 z);

uint32 sub_8001EE94(void)
{
    uint32 voice;
    draft_agent3_missing_80049C84(&geometry.view_rot);
    for (voice = 0u; voice < 24u; ++voice)
    {
        SOUND_VOICE *slot = sound_voices + voice;
        const sint32 *position = slot->position;
        uint32 frequency = slot->pitch, pan = 0u, volume = 0u;
        sint32 delta[3];
        uint32 i;
        if (!position)
            continue;
        for (i = 0u; i < 3u; ++i)
        {
            uint32 sum = (uint32)geometry.view_rot.t[i] + (uint32)(vehicle_position[0][i] >> 8);
            delta[i] = (sint32)((uint32)((sint32)sum >> 1) - (uint32)(position[i] >> 8));
        }
        if ((uint32)delta[0] + 32767u <= 65534u && (uint32)delta[2] + 32767u <= 65534u)
        {
            sint32 distance = (sint32)race_sqrt_q12(audio_square(delta)), amount;
            if (distance < 1000)
            {
                if (distance < 10)
                    distance = 10;
                audio_scale(audio_div(4096000u, distance), delta);
                amount = (sint32)slot->gain;
            }
            else
            {
                sint32 attenuation = (sint32)(2798u - (uint32)audio_div(audio_log((uint32)distance << 12), 16));
                amount = attenuation < 0 ? 0 : attenuation < 1025 ? audio_div((uint32)attenuation * slot->gain, 1024) : (sint32)slot->gain;
            }
            if (amount > 0)
            {
                SVECTOR input;
                VECTOR rotated;
                sint32 angle;
                input.vx = (sint16)(0u - (uint32)delta[0]);
                input.vy = (sint16)(0u - (uint32)delta[1]);
                input.vz = (sint16)(0u - (uint32)delta[2]);
                input.pad = 0;
                xport_gte_write_data(0u, (uint16)input.vx | ((uint32)(uint16)input.vy << 16));
                xport_gte_write_data(1u, (uint16)input.vz);
                xport_gte_execute(0x486012u);
                rotated.vx = (sint32)xport_gte_read_data(9u);
                rotated.vy = (sint32)xport_gte_read_data(10u);
                rotated.vz = (sint32)xport_gte_read_data(11u);
                angle = (sint32)sub_80043450((uint32)(sint32)(sint16)rotated.vz << 4, (uint32)(sint32)(sint16)rotated.vx << 4);
                pan = (angle < 2049 || sound_control.alternate_mix) ? (1024u - (uint32)angle) << 2 : ((uint32)angle - 3072u) << 2;
                if ((slot->flags & 1u) && slot->velocity != vehicle_velocity[0] && distance >= 11)
                {
                    const sint32 *velocity = slot->velocity;
                    uint32 self_dot, other_dot, numerator, denominator;
                    if (!velocity)
                        velocity = (const sint32 *)psx_addr(0x80059BF4u, 12u);
                    self_dot = (uint32)delta[0] * (uint32)(vehicle_velocity[0][0] >> 12) + (uint32)delta[2] * (uint32)(vehicle_velocity[0][2] >> 12);
                    other_dot = (uint32)delta[0] * (uint32)(velocity[0] >> 12) + (uint32)delta[2] * (uint32)(velocity[2] >> 12);
                    numerator = frequency * (256u - (uint32)audio_div(self_dot, distance));
                    denominator = 256u - (uint32)audio_div(other_dot, distance);
                    if (denominator)
                    {
                        sint32 adjusted = audio_div(numerator, (sint32)denominator);
                        frequency = adjusted < 2048 ? 2048u : (uint32)adjusted;
                    }
                    else
                        frequency = slot->pitch;
                }
                volume = (uint32)audio_div((uint32)amount * game_settings.sfx_volume, 4096);
                if (sound_control.alternate_mix)
                {
                    draft_agent3_missing_8001FBE4(voice, (sint32)frequency, pan, (sint32)volume);
                    continue;
                }
            }
        }
        sub_8001F8FC(voice, (sint32)frequency, (sint32)pan, (sint32)volume);
    }
    return 0u;
}

void sub_8001E51C(uint32 voice)
{
    FUNCTION_MARKER(0x8001E51Cu, "SLUS_009.69");
    sound_voices[voice].locked = 0u;
}

uint32 sub_8001FF6C(void)
{
    FUNCTION_MARKER(0x8001FF6Cu, "SLUS_009.69");
    return audio_set_reverb_depth(0u);
}

uint32 sub_8001CD48(void)
{
    uint32 voice;
    FUNCTION_MARKER(0x8001CD48u, "SLUS_009.69");
    for (voice = 0u; voice < 24u; ++voice)
    {
        sub_8001E2E8(voice);
        if (voice < 13u)
            sub_8001E51C(voice);
        audio_play_sound(37u, voice, 0u, 4096, NULL, NULL);
    }
    return sub_8001FF6C();
}

static uint32 audio_listener_delta(const sint32 camera[3], const sint32 player[3], const sint32 position[3], sint32 delta[3])
{
    uint32 index;
    for (index = 0u; index < 3u; ++index)
    {
        uint32 sum = (uint32)camera[index] + (uint32)(player[index] >> 8);
        delta[index] = (sint32)((uint32)((sint32)sum >> 1) - (uint32)(position[index] >> 8));
    }
    if ((uint32)delta[0] + 32767u > 65534u || (uint32)delta[2] + 32767u > 65534u)
        return 0x7FFFFFFFu;
    return audio_square(delta);
}

uint32 sub_8001F354(void)
{
    uint32 voice;
    FUNCTION_MARKER(0x8001F354u, "SLUS_009.69");
    if (race_config.last_local_player && !sound_control.split_updates)
        return 0u;
    for (voice = 0u; voice < 24u; ++voice)
    {
        SOUND_VOICE *slot = sound_voices + voice;
        const sint32 *position = slot->position;
        sint32 amount, frequency, delta[3], other_delta[3];
        if (!position)
            continue;
        amount = (sint32)slot->gain;
        if (amount > 0 && !slot->muted)
        {
            sint32 first_distance = (sint32)audio_listener_delta(geometry.listener[0].t, vehicle_position[0], position, delta);
            sint32 second_distance = (sint32)audio_listener_delta(geometry.listener[1].t, vehicle_position[1], position, other_delta);
            if (first_distance != 0x7FFFFFFF || second_distance != 0x7FFFFFFF)
            {
                const sint32 *listener_velocity = vehicle_velocity[0];
                sint32 distance;
                if (second_distance < first_distance)
                {
                    uint32 index;
                    first_distance = second_distance;
                    for (index = 0u; index < 3u; ++index)
                        delta[index] = other_delta[index];
                    listener_velocity = vehicle_velocity[1];
                }
                distance = (sint32)race_sqrt_q12((uint32)first_distance);
                if (distance >= 751)
                {
                    sint32 attenuation = (sint32)(2724u - (uint32)((sint32)audio_log((uint32)distance << 12u) / 16));
                    amount = attenuation > 0 ? audio_div((uint32)attenuation * slot->gain, 1024) : 0;
                }
                frequency = (sint32)slot->pitch;
                if ((slot->flags & 1u) && slot->velocity != listener_velocity && distance >= 11)
                {
                    const sint32 *velocity = slot->velocity;
                    uint32 self_dot, other_dot, numerator, denominator;
                    if (!velocity)
                        velocity = (const sint32 *)psx_addr(0x80059BF4u, 12u);
                    self_dot = (uint32)delta[0] * (uint32)(listener_velocity[0] >> 12) + (uint32)delta[2] * (uint32)(listener_velocity[2] >> 12);
                    other_dot = (uint32)delta[0] * (uint32)(velocity[0] >> 12) + (uint32)delta[2] * (uint32)(velocity[2] >> 12);
                    numerator = (256u - (uint32)audio_div(self_dot, distance)) * (uint32)frequency;
                    denominator = 256u - (uint32)audio_div(other_dot, distance);
                    if (denominator)
                    {
                        sint32 adjusted = audio_div(numerator, (sint32)denominator);
                        sint32 maximum = (sint32)((uint32)frequency << 1u);
                        if (adjusted < frequency / 2)
                            adjusted = frequency / 2;
                        frequency = maximum < adjusted ? maximum : adjusted;
                    }
                }
                if (amount > 0)
                {
                    sint32 volume = audio_div((uint32)amount * game_settings.sfx_volume, 4096);
                    if (sound_control.alternate_mix)
                        draft_agent3_missing_8001FBE4(voice, frequency, 0u, volume);
                    else
                        sub_8001F8FC(voice, frequency, 0, volume);
                    continue;
                }
            }
        }
        sub_8001F8FC(voice, (sint32)slot->pitch, 0, 0);
    }
    return 0u;
}

extern uint32 draft_agent3_missing_8004AD94(uint32 bytes);
extern uint32 draft_agent3_missing_8004A224(uint32 mode);
extern uint32 draft_agent3_missing_8004A254(uint32 address);
extern uint32 draft_agent3_missing_8004BAC4(uint32 mode);

uint32 audio_load_main_bank(void)
{
    FUNCTION_MARKER(0x8001C958u, "SLUS_009.69");
    const char *path = sound_main_bank_path;
    uint32 buffer = r_u32(0x80065238u);
    uint32 size = data_file_size(path, 1u);
    uint32 result, data, length;
    SOUND_SAMPLE *info;
    path = sound_main_bank_path;
    data = buffer + 2048u;
    result = sub_8004225C(path, buffer, size);
    if ((sint32)size > 0)
    {
        info = sound_samples;
        for (;;)
        {
            length = r_u32(buffer);
            buffer += 8u;
            if ((sint32)length <= 0)
                break;
            result = audio_load_sample_guest(data, length, info);
            ++info;
            data += length;
        }
    }
    return result;
}

void audio_load_vehicle_bank(uint32 mode)
{
    FUNCTION_MARKER(0x8001C9F8u, "SLUS_009.69");
    uint32 selected, index, capacity, buffer, table, data;
    char *path;
    SOUND_SAMPLE *info;
    if (mode != 0u)
    {
        selected = sound_bank.selected;
        if (selected == 20u)
            return;
        sound_bank.selected = 20u;
    }
    else
    {
        selected = race_config.primary_vehicle + 1u;
        if (selected == sound_bank.selected)
            return;
        sound_bank.selected = selected;
    }
    info = sound_samples + 39u;
    for (index = 39u; index < 42u; ++index, ++info)
    {
        uint32 address = info->spu_address;
        if (address != 0u)
        {
            /* Startup binds the allocator to original guest SPU heap */
            SpuFree(address);
            info->spu_address = 0u;
        }
    }
    path = sound_bank.path;
    if (mode != 0u)
        strcpy(path + 5u, "PRES.DAT");
    else
    {
        char name[20];
        snprintf(name, sizeof(name), "CAR%d.DAT", (int32_t)sound_bank.selected);
        strcpy(path + 5u, name);
    }
    path = sound_bank.path;
    capacity = (data_file_size(path, 1u) + 2047u) & 0xFFFFFE00u;
    buffer = resource_heap_alloc_guest(capacity);
    path = sound_bank.path;
    sub_8004225C(path, buffer, capacity);
    table = buffer;
    data = buffer + 2048u;
    index = 39u;
    if ((int32_t)capacity > 0)
    {
        info = sound_samples + 39u;
        for (;;)
        {
            uint32 bytes = r_u32(table);
            table += 8u;
            if ((int32_t)bytes <= 0)
                break;
            audio_load_sample_guest(data, bytes, info);
            draft_agent1_missing_diagnostic("VAG %d Loaded\n", (int32_t)index);
            ++info;
            index += 1u;
            data += bytes;
        }
    }
    resource_heap_release_guest(buffer);
}

uint32 audio_load_sample_guest(uint32 header, uint32 total_bytes, SOUND_SAMPLE *sound_info)
{
    FUNCTION_MARKER(0x8001E20Cu, "SLUS_009.69");
    uint32 bytes = total_bytes - 80u, allocation = draft_agent3_missing_8004AD94(bytes), result;
    draft_agent3_missing_8004A224(1u);
    draft_agent3_missing_8004A254(allocation);
    sub_8004A914(header + 80u, bytes);
    draft_agent3_missing_8004BAC4(1u);
    sound_info->spu_address = allocation;
    sound_info->scaled_length = (bytes << 5) / 7u;
    result = ((uint32)r_u8(header + 18u) << 8) + r_u8(header + 19u);
    sound_info->sample_rate = result;
    return result;
}
