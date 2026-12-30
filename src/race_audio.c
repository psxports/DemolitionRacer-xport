#include "game.h"
#include "psx_spu.h"
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

static const sint32 stationary_velocity[3] = {0, 0, 0};
SOUND_VOICE sound_voices[24];
SOUND_SAMPLE sound_samples[48];
SpuVoiceAttr sound_attributes;
static const char sound_main_bank_path[] = "VAGS\\MAIN.DAT";
const SOUND_BANK sound_bank_defaults = {0xFFFFFFFF, "VAGS\\xxxx.DAT"};
SOUND_BANK sound_bank;
SOUND_CONTROL sound_control;
const SOUND_CONTROL sound_control_defaults = {
    0,
    150,
    0,
    0x00FF00FF,
    0,
    {0, 0},
    0,
    0
};
SpuCommonAttr sound_common_attributes;
uint32 sound_spu_heap_records[49][2];
uint32 sound_next_voice;
SOUND_REVERB sound_reverb;
uint8 player_loop_sound[2];

/* original SLUS_009.69:8001ED2C */
sint32 audio_play_sound(uint32 sound, sint32 voice, uint32 mode, sint32 frequency, const sint32 *position, const sint32 *velocity)
{
    SOUND_VOICE *slot;
    uint32 mask, spu_address;
    if (voice == -1)
    {
        voice = audio_select_voice();
        if (voice == -1)
            return voice;
    }
    slot = sound_voices + voice;
    slot->sound = (uint16)sound;
    slot->position = position;
    slot->velocity = velocity;
    slot->gain = mode;
    slot->pitch = frequency;
    slot->muted = 0;
    slot->flags = 1;
    mask = 1u << (voice & 31u);
    if (frequency >= 16384)
        frequency = 16383;
    SpuSetKey(0, mask);
    spu_address = sound_samples[sound].spu_address;
    sound_attributes.voice = mask;
    sound_attributes.mask = 128;
    sound_attributes.addr = spu_address;
    SpuSetVoiceAttr(&sound_attributes);
    audio_mix_voice(voice, frequency, 0, 0);
    SpuSetKey(1, mask);
    return voice;
}

void audio_init_reverb(void)
{
    FUNCTION_MARKER(0x8001FE94, "SLUS_009.69");
    SpuReverbAttr attr = {0};
    SpuSetReverb(1);
    attr.mask = 7;
    attr.mode = 0x103;
    SpuSetReverbModeParam(&attr);
    SpuSetReverbDepth(&attr);
    SpuSetReverbVoice(1, 0xFFFFFF);
    SpuReserveReverbWorkArea(1);
}

sint32 audio_enable_reverb(void)
{
    FUNCTION_MARKER(0x8001FEF4, "SLUS_009.69");
    return SpuSetReverb(1);
}

static uint32 audio_set_reverb_depth(uint32 depth)
{
    FUNCTION_MARKER(0x8001FF14, "SLUS_009.69");
    SpuReverbAttr attr = {0};
    attr.depth.left = (sint16)depth;
    attr.depth.right = (sint16)depth;
    SpuSetReverbDepth(&attr);
    return 0;
}

static void audio_stop_voice(uint32 voice)
{
    FUNCTION_MARKER(0x8001E2E8, "SLUS_009.69");
    SpuSetKey(0, 1u << (voice & 31));
}

static const sint8 surface_loop_sounds[32] = {-1, -1, -1, -1, -1, -1, 22, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 26, -1, 25, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1};

static const sint8 tire_slip_sounds[32] = {-1, 23, 24, 23, -1, -1, -1, 23, 24, -1, -1, -1, -1, -1, -1, -1, -1, -1, 23, 24, 23, -1, 23, 23, -1, -1, -1, -1, -1, -1, -1, -1};

uint32 audio_update_surface_loop(uint32 player, uint32 vehicle, uint32 surface)
{
    FUNCTION_MARKER(0x8001CDBC, "SLUS_009.69");
    uint32 voice = player + 8, sound, volume;
    if (vehicle_motion[vehicle].recovery_mode && vehicle_ground[vehicle].airborne_mask == 15)
    {
        audio_stop_voice(voice);
        sound_voices[voice].pitch = 0;
        sound_voices[voice].gain = 0;
        player_loop_sound[player] = 255;
        return 255;
    }
    sound = surface_loop_sounds[surface];
    if ((uint32)player_loop_sound[player] != sound)
    {
        player_loop_sound[player] = (uint8)sound;
        if (sound == ~0u)
        {
            audio_stop_voice(voice);
            sound_voices[voice].pitch = 0;
            sound_voices[voice].gain = 0;
        }
        else
            audio_play_sound(sound, voice, 4096, 4096, vehicle_position[vehicle].component, vehicle_velocity[vehicle].component);
    }
    volume = (sint32)((uint32)vehicle_motion[vehicle].front_speed + (uint32)vehicle_motion[vehicle].rear_speed) >> 6;
    if ((sint32)volume < 0)
        volume = 0 - volume;
    if ((sint32)volume > 4096)
        volume = 4096;
    sound_voices[voice].pitch = 4096;
    sound_voices[voice].gain = volume;
    return 4096;
}

void audio_update_tire_sound(uint32 classification, uint32 strength, uint32 player)
{
    FUNCTION_MARKER(0x8001D070, "SLUS_009.69");
    uint32 voice = player + 4;
    sint32 third, volume, frequency, sound;
    if ((sint32)race_config.last_local_player < (sint32)player)
        return;
    third = (sint32)strength / 3;
    volume = third < 0 ? 0 : (third > 4096 ? 4096 : third);
    frequency = volume <= 0 ? 4096 : third;
    if (frequency < 3072)
        frequency = 3072;
    else if (frequency > 4096)
        frequency = 4096;
    sound = tire_slip_sounds[classification];
    if (sound != (sint16)sound_voices[voice].sound)
    {
        if (sound != -1)
            audio_play_sound(sound, voice, volume, (uint32)frequency, vehicle_position[player].component, vehicle_velocity[player].component);
        else
        {
            sound_voices[voice].sound = 0xFFFF;
            audio_stop_voice(voice);
        }
    }
    sound_voices[voice].gain = volume;
    sound_voices[voice].pitch = frequency;
}

static const LEVEL_REVERB_ZONE *audio_reverb_record(uint32 player, const LEVEL_REVERB_ZONE *record)
{
    sint32 track = vehicle_track[player].section;
    uint32 i;
    if (track >= record->first_section && track <= record->last_section)
        return record;
    record = level_info.reverb;
    for (i = 0; i < 30; ++i, ++record)
    {
        if (track >= record->first_section && track <= record->last_section)
            return record;
    }
    return level_info.reverb;
}

uint32 audio_reverb_init(uint32 player)
{
    FUNCTION_MARKER(0x8001DEDC, "SLUS_009.69");
    const LEVEL_REVERB_ZONE *record;
    uint32 depth;
    if (race_config.last_local_player || race_config.track_kind)
        return audio_set_reverb_depth(0);
    record = audio_reverb_record(player, level_info.reverb);
    depth = record->depth;
    sound_reverb.record = record;
    sound_reverb.depth = depth;
    return audio_set_reverb_depth(depth);
}

uint32 audio_reverb_update(uint32 player)
{
    FUNCTION_MARKER(0x8001DFBC, "SLUS_009.69");
    const LEVEL_REVERB_ZONE *record;
    uint32 current, target, delta;
    if (race_config.last_local_player)
        return audio_set_reverb_depth(0);
    if (race_config.track_kind)
        return player << 4;
    record = audio_reverb_record(player, sound_reverb.record);
    sound_reverb.record = record;
    current = sound_reverb.depth;
    target = record->depth;
    if (target != current)
    {
        delta = vehicle_motion[player].rear_speed;
        if ((sint32)delta < 0)
            delta = 0 - delta;
        delta = (sint32)delta >> 6;
        if ((sint32)delta < 100)
            delta = 100;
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
    return (sint32)value < 0 ? 0 - value : value;
}

static uint32 audio_distance(uint32 x, uint32 z, const sint32 camera[3], uint32 strict)
{
    uint32 dx = audio_abs(camera[0] - x), dz = audio_abs(camera[2] - z);
    if (strict ? ((sint32)dx < 32767 && (sint32)dz < 32767) : ((sint32)dx <= 32767 && (sint32)dz <= 32767))
        return dx * dx + dz * dz;
    return 0x7FFFFFFF;
}

static sint32 audio_div(uint32 numerator, sint32 denominator)
{
    XASSERT(denominator && (denominator != -1 || numerator != 0x80000000));
    return (sint32)numerator / denominator;
}

uint32 audio_update_vehicle_voices(void)
{
    FUNCTION_MARKER(0x8001D1DC, "SLUS_009.69");
    uint32 distances[16], indices[16], player, slot = 0, mode = race_config.last_local_player, pass, hazard, maximum = 0, soundmode;
    if (mode && !sound_control.split_updates)
        return 0;
    for (player = mode + 1; (sint32)player < (sint32)race_config.vehicle_count; ++player, ++slot)
    {
        uint32 x = vehicle_position[player].x >> 8, z = vehicle_position[player].z >> 8;
        indices[slot] = player;
        distances[slot] = audio_distance(x, z, race_config.last_local_player ? geometry.listener[0].t : geometry.view_rot.t, 0);
        if (race_config.last_local_player)
        {
            uint32 dx = audio_abs(geometry.listener[1].t[0] - x), dz = audio_abs(geometry.listener[1].t[2] - z);
            if ((sint32)dx < 32767 && (sint32)dz < 32767)
            {
                uint32 d = dx * dx + dz * dz;
                if ((sint32)d < (sint32)distances[slot])
                    distances[slot] = d;
            }
        }
    }
    for (pass = 0; (sint32)pass < (sint32)race_config.vehicle_count; ++pass)
    {
        uint32 limit = race_config.vehicle_count - (mode + 2), j;
        if ((sint32)limit > 1)
        {
            limit = race_config.vehicle_count - (race_config.last_local_player + 2);
            for (j = 1; (sint32)j < (sint32)limit; ++j)
            {
                if ((sint32)distances[j + 1] < (sint32)distances[j])
                {
                    uint32 t = distances[j];
                    distances[j] = distances[j + 1];
                    distances[j + 1] = t;
                    t = indices[j];
                    indices[j] = indices[j + 1];
                    indices[j + 1] = t;
                }
            }
        }
    }
    uint32 local = online_slot();
    hazard = ((online_active() ? vehicle_damage[local].flags : (vehicle_damage[0].flags | vehicle_damage[1].flags)) & 2u) ? 1 : 0;
    if (hazard != sound_control.hazard)
    {
        if (hazard)
            audio_play_sound(21, 11, 4096, 4096, vehicle_position[local].component, vehicle_velocity[local].component);
        else
            audio_stop_voice(11);
        sound_control.hazard = (uint8)hazard;
    }
    for (player = 0; (sint32)player <= (sint32)race_config.last_local_player; ++player)
    {
        uint32 voice = player * 32;
        uint32 car = online_active() ? local : player;
        sint32 speed = vehicle_drive[car].rpm, state = vehicle_drive[car].throttle;
        uint32 value = speed - 4000 - (256 - state) / 4;
        sint32 pitch = audio_div(audio_div(value << 12, 5000) * 4u, 5) + 4096;
        sint32 amount = speed / 2 + 2048;
        uint32 high = state >= 193 ? 1 : 0, ratio;
        sound_voices[voice / 32].pitch = pitch;
        if (amount >= 3073)
            amount = 3072;
        sound_voices[voice / 32].gain = amount;
        if (high && !sound_control.engine_high[player] && vehicle_motion[car].front_speed < 7680)
            audio_play_sound(40, -1, 2048, pitch, vehicle_position[car].component, NULL);
        sound_control.engine_high[player] = (uint8)high;
        ratio = audio_div((uint32)vehicle_damage[car].total << 12, vehicle_damage[car].limit);
        if ((sint32)ratio > (sint32)maximum)
            maximum = ratio;
    }
    soundmode = (sint32)maximum < 3073 ? 0 : ((sint32)maximum < 3891 ? 1 : 2);
    if (!soundmode)
        audio_stop_voice(12);
    else
    {
        uint32 amount = soundmode == 2 ? (uint32)audio_div(maximum - 3890, 206) : 3072;
        uint32 numerator = (sound_voices[0].pitch + 9000) * 2;
        uint32 frequency = (uint32)((sint32)(((sint32)(((sint64)(sint32)numerator * (sint32)0x92492493) >> 32)) + numerator) >> 2) - (uint32)((sint32)numerator >> 31);
        if (soundmode != sound_control.boost_mode)
            audio_play_sound(soundmode - 1, 12, amount, (sint32)frequency, vehicle_position[local].component, vehicle_velocity[local].component);
        sound_voices[12].pitch = frequency;
        sound_voices[12].gain = amount;
    }
    sound_control.boost_mode = (uint8)soundmode;
    if ((sint32)sound_voices[10].gain > 0)
    {
        uint32 volume = sound_voices[10].gain - sound_control.collision_decay, alternate;
        sint32 scaled, frequency = sound_voices[10].pitch;
        uint32 pan = (sint32)(sint16)sound_voices[10].pan;
        if ((sint32)volume < 0)
            volume = 0;
        alternate = sound_control.alternate_mix;
        sound_voices[10].gain = volume;
        scaled = audio_div(volume * game_settings.sfx_volume, 4096);
        if (alternate)
            audio_mix_alternate(10, frequency, pan, scaled);
        else
            audio_mix_voice(10, frequency, pan, scaled);
    }
    for (player = race_config.last_local_player + 1;; ++player)
    {
        uint32 count = race_config.vehicle_count, selected, voice = player * 32, pitch;
        sint32 speed, amount;
        if ((sint32)player >= ((sint32)count >= 5 ? 4 : (sint32)count))
            return player << 2;
        selected = indices[player - 1];
        XASSERT((sint32)selected < (sint32)count);
        speed = vehicle_drive[selected].rpm;
        pitch = audio_div((audio_div((speed - 4000u) << 12, 5000) + 4096u) * 4, 5);
        sound_voices[voice / 32].pitch = pitch;
        amount = speed / 4 + 2048;
        if (amount >= 3073)
            amount = 3072;
        sound_voices[voice / 32].gain = amount;
        sound_voices[voice / 32].position = vehicle_position[selected].component;
        sound_voices[voice / 32].velocity = vehicle_velocity[selected].component;
    }
}

static uint32 audio_leading(uint32 value)
{
    uint32 count = 0;
    if (value & 0x80000000)
        value = ~value;
    if (!value)
        return 32;
    while (!(value & 0x80000000))
    {
        ++count;
        value <<= 1;
    }
    return count;
}

static uint32 audio_square(const sint32 vector[3])
{
    uint32 leading = audio_leading(vector[0]), i, shift;
    SVECTOR input;
    VECTOR output;
    for (i = 1; i < 3; ++i)
    {
        uint32 n = audio_leading(vector[i]);
        if (n < leading)
            leading = n;
    }
    shift = leading < 17 ? 17 - leading : 0;
    input.vx = (sint16)(vector[0] >> shift);
    input.vy = (sint16)(vector[1] >> shift);
    input.vz = (sint16)(vector[2] >> shift);
    input.pad = 0;
    /* Original reduced path overwrites the first sum */
    /* SQR with sf=1 produces the squared signed halfwords shifted by twelve */
    output.vx = (input.vx * input.vx) >> 12;
    output.vy = (input.vy * input.vy) >> 12;
    output.vz = (input.vz * input.vz) >> 12;
    return (shift ? 0 : (uint32)output.vx) + output.vy + output.vz;
}

static void audio_scale(sint32 scale, sint32 vector[3])
{
    uint32 leading = audio_leading(vector[0]), i, shift = 0, scale_leading = audio_leading(scale);
    SVECTOR input;
    VECTOR output;
    for (i = 1; i < 3; ++i)
    {
        uint32 n = audio_leading(vector[i]);
        if (n < leading)
            leading = n;
    }
    if (scale_leading < 18)
    {
        shift = 18 - scale_leading;
        scale >>= shift;
    }
    i = leading < 17 ? 17 - leading : 0;
    input.vx = (sint16)(vector[0] >> i);
    input.vy = (sint16)(vector[1] >> i);
    input.vz = (sint16)(vector[2] >> i);
    input.pad = 0;
    shift += i;
    gte_gpf12(&input, scale, &output);
    vector[0] = (uint32)output.vx << (shift & 31);
    vector[1] = (uint32)output.vy << (shift & 31);
    vector[2] = (uint32)output.vz << (shift & 31);
}

static uint32 audio_log(uint32 value)
{
    static const uint32 log_steps[7] = {2839, 1661, 914, 482, 248, 126, 63};
    sint32 shift = 20 - (sint32)audio_leading(value);
    uint32 x, y = 0, i;
    x = shift >= 0 ? (uint32)((sint32)value >> (shift & 31u)) : value << (-shift & 31u);
    for (i = 1; i < 7; ++i)
    {
        uint32 next = x + ((sint32)x >> i);
        if ((sint32)next < 4096)
        {
            x = next;
            y -= log_steps[i];
        }
    }
    return y - 4096 + x + shift * log_steps[0];
}

void audio_update_spatial_voices(void)
{
    FUNCTION_MARKER(0x8001EE94, "SLUS_009.69");
    uint32 voice;
    SetRotMatrix(&geometry.view_rot);
    for (voice = 0; voice < 24; ++voice)
    {
        SOUND_VOICE *slot = sound_voices + voice;
        const sint32 *position = slot->position;
        uint32 frequency = slot->pitch, pan = 0, volume = 0;
        sint32 delta[3];
        uint32 i;
        if (!position)
            continue;
        for (i = 0; i < 3; ++i)
        {
            uint32 sum = geometry.view_rot.t[i] + (uint32)(vehicle_position[0].component[i] >> 8);
            delta[i] = (uint32)((sint32)sum >> 1) - (uint32)(position[i] >> 8);
        }
        if (delta[0] + 32767u <= 65534 && delta[2] + 32767u <= 65534)
        {
            sint32 distance = race_sqrt_q12(audio_square(delta)), amount;
            if (distance < 1000)
            {
                if (distance < 10)
                    distance = 10;
                audio_scale(audio_div(4096000, distance), delta);
                amount = slot->gain;
            }
            else
            {
                sint32 attenuation = 2798u - audio_div(audio_log((uint32)distance << 12), 16);
                amount = attenuation < 0 ? 0 : attenuation < 1025 ? audio_div(attenuation * slot->gain, 1024) : (sint32)slot->gain;
            }
            if (amount > 0)
            {
                SVECTOR input;
                VECTOR rotated;
                sint32 angle;
                input.vx = (sint16)(0u - delta[0]);
                input.vy = (sint16)(0u - delta[1]);
                input.vz = (sint16)(0u - delta[2]);
                input.pad = 0;
                xport_gte_write_data(0, (uint16)input.vx | (uint32)(uint16)input.vy << 16);
                xport_gte_write_data(1, (uint16)input.vz);
                xport_gte_execute(0x486012);
                rotated.vx = xport_gte_read_data(9);
                rotated.vy = xport_gte_read_data(10);
                rotated.vz = xport_gte_read_data(11);
                angle = race_atan2((uint32)(sint16)rotated.vz << 4, (uint32)(sint16)rotated.vx << 4);
                pan = (angle < 2049 || sound_control.alternate_mix) ? (1024u - angle) << 2 : (angle - 3072u) << 2;
                if (slot->flags & 1 && slot->velocity != vehicle_velocity[0].component && distance >= 11)
                {
                    const sint32 *velocity = slot->velocity;
                    uint32 other_dot, numerator, denominator;
                    if (!velocity)
                        velocity = stationary_velocity;
                    other_dot = delta[0] * (uint32)(velocity[0] >> 12) + delta[2] * (uint32)(velocity[2] >> 12);
                    numerator = frequency * (256u - audio_div(delta[0] * (uint32)(vehicle_velocity[0].x >> 12) + delta[2] * (uint32)(vehicle_velocity[0].z >> 12), distance));
                    denominator = 256u - audio_div(other_dot, distance);
                    if (denominator)
                    {
                        sint32 adjusted = audio_div(numerator, (sint32)denominator);
                        frequency = adjusted < 2048 ? 2048 : (uint32)adjusted;
                    }
                    else
                        frequency = slot->pitch;
                }
                volume = audio_div(amount * game_settings.sfx_volume, 4096);
                if (sound_control.alternate_mix)
                {
                    audio_mix_alternate(voice, (sint32)frequency, pan, (sint32)volume);
                    continue;
                }
            }
        }
        audio_mix_voice(voice, (sint32)frequency, (sint32)pan, (sint32)volume);
    }
}

void audio_lock_race_voices(void)
{
    FUNCTION_MARKER(0x8001CBAC, "SLUS_009.69");
    uint32 i;
    for (i = 0; i < 13; ++i)
    {
        sound_voices[i].locked = 1;
    }
}

void audio_raise_collision_gain(sint32 strength, const VECTOR *position)
{
    FUNCTION_MARKER(0x8001CF18, "SLUS_009.69");
    if ((sint32)sound_voices[10].gain <= 0)
    {
        audio_play_collision(14, 10, strength, 4096, position);
        return;
    }
    if (strength < (sint32)sound_voices[10].gain)
        strength = sound_voices[10].gain;
    sound_voices[10].gain = strength;
}

uint32 audio_reset_race_voices(void)
{
    uint32 voice;
    FUNCTION_MARKER(0x8001CD48, "SLUS_009.69");
    for (voice = 0; voice < 24; ++voice)
    {
        audio_stop_voice(voice);
        if (voice < 13)
            sound_voices[voice].locked = 0;
        audio_play_sound(37, voice, 0, 4096, NULL, NULL);
    }
    return audio_set_reverb_depth(0);
}

static uint32 audio_listener_delta(const sint32 camera[3], const sint32 player[3], const sint32 position[3], sint32 delta[3])
{
    uint32 index;
    for (index = 0; index < 3; ++index)
    {
        uint32 sum = camera[index] + (uint32)(player[index] >> 8);
        delta[index] = (uint32)((sint32)sum >> 1) - (uint32)(position[index] >> 8);
    }
    if (delta[0] + 32767u > 65534 || delta[2] + 32767u > 65534)
        return 0x7FFFFFFF;
    return audio_square(delta);
}

uint32 audio_mix_split_screen(void)
{
    uint32 voice;
    FUNCTION_MARKER(0x8001F354, "SLUS_009.69");
    if (race_config.last_local_player && !sound_control.split_updates)
        return 0;
    for (voice = 0; voice < 24; ++voice)
    {
        SOUND_VOICE *slot = sound_voices + voice;
        const sint32 *position = slot->position;
        sint32 amount, frequency, delta[3], other_delta[3];
        if (!position)
            continue;
        amount = slot->gain;
        if (amount > 0 && !slot->muted)
        {
            sint32 first_distance = audio_listener_delta(geometry.listener[0].t, vehicle_position[0].component, position, delta);
            sint32 second_distance = audio_listener_delta(geometry.listener[1].t, vehicle_position[1].component, position, other_delta);
            if (first_distance != 0x7FFFFFFF || second_distance != 0x7FFFFFFF)
            {
                const sint32 *listener_velocity = vehicle_velocity[0].component;
                sint32 distance;
                if (second_distance < first_distance)
                {
                    first_distance = second_distance;
                    delta[0] = other_delta[0];
                    delta[1] = other_delta[1];
                    delta[2] = other_delta[2];
                    listener_velocity = vehicle_velocity[1].component;
                }
                distance = race_sqrt_q12(first_distance);
                if (distance >= 751)
                {
                    sint32 attenuation = 2724u - (sint32)audio_log((uint32)distance << 12) / 16;
                    amount = attenuation > 0 ? audio_div(attenuation * slot->gain, 1024) : 0;
                }
                frequency = slot->pitch;
                if (slot->flags & 1 && slot->velocity != listener_velocity && distance >= 11)
                {
                    const sint32 *velocity = slot->velocity;
                    uint32 other_dot, numerator, denominator;
                    if (!velocity)
                        velocity = stationary_velocity;
                    other_dot = delta[0] * (uint32)(velocity[0] >> 12) + delta[2] * (uint32)(velocity[2] >> 12);
                    numerator = (256u - audio_div(delta[0] * (uint32)(listener_velocity[0] >> 12) + delta[2] * (uint32)(listener_velocity[2] >> 12), distance)) * frequency;
                    denominator = 256u - audio_div(other_dot, distance);
                    if (denominator)
                    {
                        sint32 adjusted = audio_div(numerator, (sint32)denominator);
                        sint32 maximum = (uint32)frequency << 1;
                        if (adjusted < frequency / 2)
                            adjusted = frequency / 2;
                        frequency = maximum < adjusted ? maximum : adjusted;
                    }
                }
                if (amount > 0)
                {
                    sint32 volume = audio_div(amount * game_settings.sfx_volume, 4096);
                    if (sound_control.alternate_mix)
                        audio_mix_alternate(voice, frequency, 0, volume);
                    else
                        audio_mix_voice(voice, frequency, 0, volume);
                    continue;
                }
            }
        }
        audio_mix_voice(voice, (sint32)slot->pitch, 0, 0);
    }
    return 0;
}

static uint32 audio_load_sample(const uint8 *header, uint32 total_bytes, SOUND_SAMPLE *sample)
{
    FUNCTION_MARKER(0x8001E20C, "SLUS_009.69");
    uint32 bytes = total_bytes - 80;
    uint32 allocation = SpuMalloc((sint32)bytes);
    SpuSetTransferMode(1);
    SpuSetTransferStartAddr(allocation);
    spu_write_host(header + 80, bytes);
    SpuIsTransferCompleted(1);
    sample->spu_address = allocation;
    sample->scaled_length = (bytes << 5) / 7;
    sample->sample_rate = ((uint32)header[18] << 8) + header[19];
    return sample->sample_rate;
}

static uint32 audio_read_bank(const char *path, uint32 capacity, uint32 first, uint32 limit)
{
    uint8 *buffer = first ? resource_heap_alloc(capacity) : malloc(capacity);
    uint32 bytes, result, index, offset = 2048;
    XASSERT(buffer);
    bytes = data_file_read(path, buffer, capacity);
    XASSERT(bytes >= offset);
    result = bytes;
    const RESOURCE_ENTRY *entries = (const RESOURCE_ENTRY *)buffer;
    for (index = first;; ++index)
    {
        uint32 length = entries[index - first].length;
        if ((sint32)length <= 0)
            break;
        XASSERT(index < limit && length >= 80 && length <= bytes - offset && length - 80 <= 0x7EFF0);
        result = audio_load_sample(buffer + offset, length, &sound_samples[index]);
        offset += length;
    }
    if (first)
        resource_heap_release(buffer);
    else
        free(buffer);
    return result;
}

uint32 audio_load_main_bank(void)
{
    FUNCTION_MARKER(0x8001C958, "SLUS_009.69");
    return audio_read_bank(sound_main_bank_path, data_file_size(sound_main_bank_path, 1), 0, 39);
}

void audio_load_vehicle_bank(uint32 mode)
{
    FUNCTION_MARKER(0x8001C9F8, "SLUS_009.69");
    uint32 selected, index, capacity;
    char *path;
    SOUND_SAMPLE *info;
    if (mode != 0)
    {
        if (sound_bank.selected == 20)
            return;
        sound_bank.selected = 20;
    }
    else
    {
        selected = race_config.primary_vehicle + 1;
        if (selected == sound_bank.selected)
            return;
        sound_bank.selected = selected;
    }
    info = sound_samples + 39;
    for (index = 39; index < 42; ++index, ++info)
    {
        uint32 address = info->spu_address;
        if (address != 0)
        {
            SpuFree(address);
            info->spu_address = 0;
        }
    }
    path = sound_bank.path;
    if (mode != 0)
        strcpy(path + 5, "PRES.DAT");
    else
    {
        char name[20];
        snprintf(name, sizeof(name), "CAR%d.DAT", (sint32)sound_bank.selected);
        strcpy(path + 5, name);
    }
    path = sound_bank.path;
    capacity = data_file_size(path, 1) + 2047 & 0xFFFFFE00;
    audio_read_bank(path, capacity, 39, 42);
}

void audio_play_collision(uint32 sound, sint32 voice, sint32 volume, sint32 frequency, const VECTOR *position)
{
    FUNCTION_MARKER(0x8001EA08, "SLUS_009.69");
    sint32 scaled, angle, pan, limited_frequency;
    uint32 product, mask;
    sint32 selected = voice;
    if (volume >= 4097)
        volume = 4096;
    product = volume * game_settings.sfx_volume;
    if ((sint32)product < 0)
        product += 4095;
    scaled = (sint32)product >> 12;
    if (scaled <= 0)
        return;
    angle = race_atan2(position->vz, position->vx);
    if (angle < 2049 || sound_control.alternate_mix)
        pan = (1024u - angle) << 2;
    else
        pan = (angle - 3072u) << 2;
    if (voice == -1)
    {
        selected = audio_select_voice();
        if (selected == -1)
            return;
    }
    sound_voices[selected].sound = (uint16)sound;
    sound_voices[selected].velocity = NULL;
    sound_voices[selected].position = NULL;
    sound_voices[selected].pitch = frequency;
    sound_voices[selected].pan = (uint16)pan;
    // Preserve the original retained-volume branch omitted by pseudocode
    if (scaled == -1)
        scaled = sound_voices[selected].gain;
    else
        sound_voices[selected].gain = scaled;
    mask = 1u << (selected & 31u);
    limited_frequency = frequency;
    if (limited_frequency >= 16384)
        limited_frequency = 16383;
    SpuSetKey(0, mask);
    sound_attributes.voice = mask;
    sound_attributes.mask = 128;
    sound_attributes.addr = sound_samples[sound].spu_address;
    SpuSetVoiceAttr(&sound_attributes);
    if (sound_control.alternate_mix)
        audio_mix_alternate(selected, limited_frequency, pan, scaled);
    else
        audio_mix_voice(selected, limited_frequency, pan, scaled);
    SpuSetKey(1, mask);
}
