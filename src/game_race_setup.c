#include "draft_signatures.h"
#include "psx_gpu.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define R32(a) (*(uint32 *)psx_addr((a), 4u))
#define R16(a) (*(uint16 *)psx_addr((a), 2u))
#define R8(a) (*(uint8 *)psx_addr((a), 1u))

static uint32 race_update_standings(void);
uint32 game_8009A114(uint32 object);
static uint32 camera_reset_intro(void);
uint32 vehicle_reset_visibility(void);
uint32 sub_80019F54(void);
void game_800BD4B8(void);
uint32 audio_reverb_init(uint32 player);
uint32 audio_reverb_update(uint32 player);
uint32 sub_8001D1DC(void);
uint32 sub_8001EE94(void);
uint32 race_text_draw(uint32 font, sint32 x, sint32 y, const char *text);
void game_800AE17C(void);
void race_update_track_drivers(void);
void race_input_encode(uint32 port);
uint32 scene_packets_begin(void);
void race_input_apply(uint32 player, uint32 port);
void flare_build(void);
void game_800A7098(uint32 player);
void game_800B8704(void);
extern sint32 draft_agent3_missing_8004388C(uint32 angle);
LEVEL_MODELS level_models;

typedef struct LEVEL_MODEL_RANGE
{
    sint32 start;
    sint32 end;
} LEVEL_MODEL_RANGE;

static const MODEL_POINT crane_pos[3] = {
    {-18083, 4230407, 71345804},
    {-12812, 4230407, 65681734},
    {-6499, 4230407, 56614199}};

static const MODEL_POINT lift_pos[2] = {
    {3465312, 547240, 58313757},
    {11577144, 640756, 71010922}};

static const LEVEL_MODEL_RANGE crane_visibility[3] = {
    {264, 11},
    {251, 0},
    {246, 0}};

static const LEVEL_MODEL_RANGE lift_visibility[2] = {
    {0, 800},
    {0, 800}};

static void level_pipe_init(void);
static void level_pipe_update(void);
static void level_pipe_draw(void);
static void level_texture_init(void);
static void level_texture_update(void);
static void level_particles(void);
static void level_crane_init(void);
static void level_crane_update(void);
static void level_crane_draw(void);



static uint32 camera_reset_intro(void)
{
    FUNCTION_MARKER(0x80037B18u, "SLUS_009.69");
    camera_intro_state.time = 0u;
    camera_intro_state.step = 31u;
    camera_intro_state.previous_time = 0u;
    return 31u;
}

typedef void (*LEVEL_CALLBACK)(void);

typedef enum LEVEL_PHASE
{
    LEVEL_INIT,
    LEVEL_UPDATE,
    LEVEL_DRAW
} LEVEL_PHASE;

/* table in GAME.BIN 0x800BFD60 repeats these rows for reverse tracks */
static const LEVEL_CALLBACK level_callbacks[15][3] = {
    {NULL, NULL, NULL},
    {level_pipe_init, level_pipe_update, level_pipe_draw},
    {NULL, NULL, NULL},
    {NULL, NULL, NULL},
    {level_texture_init, level_texture_update, NULL},
    {NULL, NULL, NULL},
    {NULL, NULL, NULL},
    {NULL, NULL, NULL},
    {NULL, NULL, NULL},
    {NULL, NULL, NULL},
    {NULL, NULL, NULL},
    {NULL, level_particles, NULL},
    {level_crane_init, level_crane_update, level_crane_draw},
    {NULL, NULL, NULL},
    {NULL, NULL, NULL},
};

static void race_empty1E310(const sint32 *argument)
{
}

static void race_empty1E318(const sint32 *argument)
{
}

static void race_empty42C44(void)
{
}



uint32 race_run(void)
{
    FUNCTION_MARKER(0x800151DCu, "SLUS_009.69");
    if (race_config.split_active)
        race_run_split();
    else
        race_run_single();
    pads_set_rumble(0u, 0u, 0u);
    return pads_set_rumble(1u, 0u, 0u);
}

static void level_dispatch(LEVEL_PHASE phase)
{
    uint32 index = race_config.level - 1u;
    LEVEL_CALLBACK callback;
    if (index >= 30u)
        abort();
    callback = level_callbacks[index % 15u][phase];
    if (callback)
        callback();
}

static void race_copy_camera(MATRIX *dst)
{
    memcpy(dst, &geometry.view_rot, sizeof(*dst));
}

static void race_message(uint32 messages, uint32 width)
{
    uint32 measured = race_text_measure(5u, (const char *)psx_addr(R32(messages + game_settings.language * 4u), 1u));
    uint32 remaining = width - measured;
    uint32 text = R32(messages + game_settings.language * 4u);
    race_text_draw(5u, (sint32)(remaining + (remaining >> 31)) >> 1, 24, (const char *)psx_addr(text, 1u));
}

uint32 race_run_single(void)
{
    FUNCTION_MARKER(0x80013A9Cu, "SLUS_009.69");
    uint32 players, index, count, result, argument, value, pointer, music_level;
    /* Native C uses the host stack instead of the original 46FF4 stack swap */
    R32(0x800651B0u) = 0u;
    resource_stream_heap.reset_word = 0u;
    race_flow.pause_exit = 0u;
    R32(0x800651D8u) = 0u;
    R32(0x800651DCu) = 1u;
    race_flow.stop_single = 0u;
    race_clock.tick = 0u;
    R32(0x80064A38u) = 0u;
    R32(0x800651B8u) = 0u;
    race_empty1E318(vehicle_position[0]);
    race_empty1E310(vehicle_velocity[R32(0x800651D8u)]);
    race_update_standings();
    value = frame_state.viewport_width;
    pointer = frame_state.viewport_height;
    R32(0x8006522Cu) = 0u;
    R32(0x80065230u) = 0u;
    R32(0x80065240u) = value;
    R32(0x8006524Cu) = pointer;
    R32(0x80065198u) = (uint32)VSync(-1);
    level_dispatch(LEVEL_INIT);
    players = race_config.vehicle_count;
    R32(0x800651A0u) = 0u;
    if ((sint32)players > 0)
    {
        do
        {
            game_8009A114(0x80066D14u + R32(0x800651A0u) * 952u);
            index = R32(0x800651A0u) + 1u;
            count = race_config.vehicle_count;
            R32(0x800651A0u) = index;
        } while ((sint32)index < (sint32)count);
    }
    audio_reverb_init(0u);
    finish_skull_init();
    race_flow.exit_single = 0u;
    R32(0x80064A2Cu) = 0u;
    camera_reset_intro();
    music_level = race_config.level;
    if (music_level > sizeof(race_level_music))
        abort();
    music_play_track(music_level ? race_level_music[music_level - 1u] : (uint8)(race_config.split_active >> 24));
    value = pad_calibrated_type[0];
    result = race_flow.exit_single;
    R32(0x800651A4u) = value;
    while (!result)
    {
        if (race_flow.pause_exit || race_flow.stop_single)
            race_flow.fade_requested = 1u;
        race_empty42C44();
        vehicle_reset_visibility();
        sub_80019F54();
        game_800BD4B8();
        players = race_config.vehicle_count;
        R32(0x80064A34u) = 0u;
        R32(0x800651A0u) = 0u;
        if ((sint32)players > 0)
        {
            do
            {
                index = R32(0x800651A0u);
                if (vehicle_damage[index].flags & 1u)
                    R32(0x80064A34u) += 1u;
                R32(0x800651A0u) = index + 1u;
            } while ((sint32)(index + 1u) < (sint32)players);
        }
        pads_sample();
        value = pad_inputs[0].type;
        if (R32(0x800651A4u) != value)
        {
            pad_apply_settings(0u);
            value = pad_inputs[0].type;
        }
        pointer = race_flow.attract_active;
        R32(0x800651A4u) = value;
        if ((pointer || race_flow.replay_active == 1u) && (pad_inputs[0].pressed || pad_inputs[1].pressed))
            race_flow.fade_requested = 1u;
        if (race_flow.attract_active && (race_clock.tick & 15u) < 8u)
        {
            race_font_set_color(3u);
            race_message(0x80059378u, 320u);
        }
        else if (race_flow.replay_active == 1u && (race_clock.tick & 15u) < 8u)
        {
            race_font_set_color(3u);
            race_message(0x8005938Cu, 320u);
        }
        cheats_update();
        race_font_packets_begin();
        race_input_encode(0u);
        if (!race_flow.attract_active)
        {
            if ((uint8)pad_inputs[0].type == 255u)
            {
                R32(0x80064A80u) += 1u;
                if ((sint32)R32(0x80064A80u) >= 31)
                    R32(0x80064A80u) = 0u;
            }
            else
            {
                R32(0x80064A80u) = 0u;
                R32(0x8006519Cu) = 0u;
            }
        }
        frame_select_next_buffer();
        frame_begin_draw();
        scene_packets_begin();
        race_input_apply(0u, 0u);
        if (race_config.track_kind)
        {
            game_800B8704();
            collision_update_arena();
        }
        else
        {
            race_update_track_drivers();
            collision_update_track();
        }
        value = R32(0x80064A54u);
        if (value)
        {
            sub_80015780(0u, value, vehicle_position[0]);
            R32(0x80064A54u) = 0u;
        }
        track_map_vehicles();
        audio_reverb_update(0u);
        sub_8001D1DC();
        sub_8001EE94();
        race_update_scores_and_shields();
        game_800AE17C();
        race_flow.exit_single = race_fade_draw(0u);
        effects_advance_damage();
        race_update_standings();
        car_parts_update_all();
        camera_update(0x80066D14u + R32(0x800651D8u) * 952u, 0u);
        game_80090C50(0x80066D14u, vehicle_ground[0].surface_type);
        sub_8001CDBC(0u, 0x80066D14u, vehicle_ground[0].surface_type);
        debris_update();
        flare_build();
        game_800A7098(0x80066D14u + R32(0x800651D8u) * 952u);
        if (race_flow.attract_active || race_flow.replay_active == 1u || !pad_vibration[0])
            pads_set_rumble(0u, 0u, 0u);
        else
            game_80090858(0u, 0u);
        argument = ~0u;
        if (!vehicle_ground[0].airborne_mask && race_flow.replay_active != 1u && !race_flow.attract_active)
            argument = 0u;
        sky_draw(argument);
        surface_update_trails();
        surface_draw_trails();
        game_800B3638(0x80066D14u + R32(0x800651D8u) * 952u);
        if (race_config.track_kind)
            arena_draw_models();
        else
        {
            circuit_update_sections(0u, (sint32)(sint16)(uint16)vehicle_track[0u].next_section, (sint32)(sint16)(uint16)vehicle_track[0u].progress);
            circuit_draw_sections(0u);
        }
        level_dispatch(LEVEL_UPDATE);
        level_dispatch(LEVEL_DRAW);
        vehicle_assign_detail_models();
        vehicle_draw_active();
        vehicle_deactivate_hidden_effects();
        scene_update_objects();
        scene_draw_objects();
        debris_draw(0u);
        effects_update_and_draw();
        fragments_update_and_draw();
        game_800BB558();
        scene_packets_track_usage();
        DrawSync(0);
        flare_sample();
        DrawSync(0);
        do
        {
            value = (uint32)VSync(-1);
        } while ((sint32)(value - R32(0x80065198u)) < 2);
        R32(0x80065198u) = (uint32)VSync(-1);
        music_poll();
        frame_submit_environment();
        frame_submit_ordering_table();
        race_clock.tick += 1u;
        sub_8001372C();
        if (race_flow.attract_active || race_flow.replay_active == 1u)
        {
            if (pad_inputs[0].buttons)
                race_flow.stop_single = 1u;
            if (pad_inputs[1].buttons)
                race_flow.stop_single = 1u;
            if (race_flow.attract_active)
            {
                R32(0x800651B8u) += 1u;
                if ((sint32)R32(0x800651B8u) >= 901)
                    race_flow.stop_single = 1u;
            }
        }
        else if (!race_flow.finish_state)
        {
            pause_run();
            if (race_clock.tick >= 0x4651u)
                race_flow.stop_single = 1u;
        }
        finish_skull_draw();
        if (R32(0x80064A84u) == 2u)
            audio_lock_race_voices();
        result = race_flow.exit_single;
    }
    sub_8001CD48();
    audio_pause_voices();
    pads_set_rumble(0u, 0u, 0u);
    resource_stream_shutdown();
    if (!R32(0x80064A2Cu) && !race_flow.attract_active && !race_flow.repeat_requested)
        sub_8002AD28();
    DrawSync(0);
    VSync(0);
    audio_pause_voices();
    return sub_8001CD48();
}

static void race_render_screen(uint32 player)
{
    uint32 object = player ? 0x800670CCu : 0x80066D14u;
    uint32 argument;
    if (player)
        sub_8001BBB4(R32(0x8006527Cu));
    else
        sub_8001BAC0(R32(0x8006527Cu));
    frame_select_next_buffer();
    frame_begin_draw();
    if (!player)
    {
        uint8 *ordering_table = (uint8 *)frame_state.current->ot;
        uint8 *slot = ordering_table;
        R32(0x80073D70u) = (R32(0x80073D70u) & 0xFF000000u) | (xport_load_le32(slot) & 0xFFFFFFu);
        slot = ordering_table;
        xport_store_le32(slot, (xport_load_le32(slot) & 0xFF000000u) | 0x00073D70u);
    }
    scene_packets_begin();
    if (!player)
        race_font_packets_begin();
    camera_update(object, player);
    race_copy_camera(geometry.listener + player);
    if (player)
        sound_control.split_updates = 1u;
    game_800A730C(object, player);
    hud_start_draw(player);
    if (race_config.track_kind)
        arena_draw_models();
    else
    {
        circuit_update_sections(player, (sint32)(sint16)(uint16)vehicle_track[(((object) - 0x80066D14u) / 952u)].next_section, (sint32)(sint16)(uint16)vehicle_track[(((object) - 0x80066D14u) / 952u)].progress);
        circuit_draw_sections(player);
    }
    vehicle_draw_active();
    scene_packets_track_usage();
    level_dispatch(LEVEL_DRAW);
    fragments_update_and_draw();
    if (player)
        effects_draw_second_view();
    else
        effects_update_and_draw();
    debris_draw(player);
    argument = 0u;
    if (vehicle_ground[(object - 0x80066D14u) / 952u].airborne_mask || race_flow.replay_active == 1u || race_flow.attract_active)
        argument = ~0u;
    sky_draw(argument);
    if (race_flow.replay_active == 1u && (race_clock.tick & 15u) < 8u)
    {
        if (!player)
            race_font_set_color(3u);
        race_message(0x8005938Cu, race_config.split_vertical ? 160u : 320u);
    }
    if (player)
        vehicle_deactivate_hidden_effects();
    else
        music_poll();
    race_flow.exit_split = race_fade_draw(player);
    frame_submit_buffer(R32(0x8006527Cu));
    frame_submit_ordering_table();
}

uint32 race_run_split(void)
{
    FUNCTION_MARKER(0x8001BCACu, "SLUS_009.69");
    uint32 viewport, players, index, count, first, second, result, music_level;
    /* Native C uses the host stack instead of the original 46FF4 stack swap */
    viewport = race_config.split_vertical;
    resource_stream_heap.reset_word = 0u;
    race_flow.pause_exit = 0u;
    R32(0x800651D8u) = 0u;
    R32(0x800651DCu) = 1u;
    race_flow.stop_split = 0u;
    race_clock.tick = 0u;
    race_config.split_vertical = viewport;
    if (viewport)
    {
        frame_state.viewport_width = 160u;
        frame_state.viewport_height = 240u;
        projection_update_frustum();
        R8(0x80073D73u) = 3u;
        R8(0x80073D77u) = 64u;
        R16(0x80073D78u) = 159u;
        R16(0x80073D7Cu) = 159u;
        R8(0x80073D74u) = 0u;
        R8(0x80073D75u) = 0u;
        R8(0x80073D76u) = 0u;
        R16(0x80073D7Au) = 0u;
        R16(0x80073D7Eu) = 256u;
    }
    else
    {
        frame_state.viewport_width = 320u;
        frame_state.viewport_height = 120u;
        projection_update_frustum();
        R8(0x80073D73u) = 3u;
        R8(0x80073D77u) = 64u;
        R8(0x80073D74u) = 0u;
        R8(0x80073D75u) = 0u;
        R8(0x80073D76u) = 0u;
        R16(0x80073D78u) = 0u;
        R16(0x80073D7Au) = 119u;
        R16(0x80073D7Cu) = 320u;
        R16(0x80073D7Eu) = 119u;
    }
    R32(0x8006527Cu) = frame_state.buffer_index;
    R32(0x8006526Cu) = (uint32)VSync(-1);
    race_flow.pause_exit = 0u;
    level_dispatch(LEVEL_INIT);
    players = race_config.vehicle_count;
    R32(0x80065274u) = 0u;
    if ((sint32)players > 0)
    {
        do
        {
            game_8009A114(0x80066D14u + R32(0x80065274u) * 952u);
            count = race_config.vehicle_count;
            index = R32(0x80065274u) + 1u;
            R32(0x80065274u) = index;
        } while ((sint32)index < (sint32)count);
    }
    camera_apply_preset(vehicle_orientation[0].euler, 1u, 0u);
    camera_apply_preset(vehicle_orientation[1].euler, 1u, 1u);
    race_empty1E318(vehicle_position[R32(0x800651D8u)]);
    race_empty1E310(vehicle_velocity[R32(0x800651D8u)]);
    audio_reverb_init(0u);
    finish_skull_init();
    race_flow.exit_split = 0u;
    R32(0x80064A2Cu) = 0u;
    camera_reset_intro();
    music_level = race_config.level;
    if (music_level > sizeof(race_level_music))
        abort();
    music_play_track(music_level ? race_level_music[music_level - 1u] : (uint8)(race_config.split_active >> 24));
    first = pad_calibrated_type[0];
    second = pad_calibrated_type[1];
    result = race_flow.exit_split;
    R32(0x80065280u) = first;
    R32(0x80065284u) = second;
    while (!result)
    {
        if (race_flow.pause_exit || race_flow.stop_split)
            race_flow.fade_requested = 1u;
        sub_80019F54();
        game_800BD4B8();
        players = race_config.vehicle_count;
        R32(0x80064A34u) = 0u;
        R32(0x80065274u) = 0u;
        if ((sint32)players > 0)
        {
            do
            {
                index = R32(0x80065274u);
                if (vehicle_damage[index].flags & 1u)
                    R32(0x80064A34u) += 1u;
                R32(0x80065274u) = index + 1u;
            } while ((sint32)(index + 1u) < (sint32)players);
        }
        pads_sample();
        if (R32(0x80065280u) != pad_inputs[0].type)
            pad_apply_settings(0u);
        if (R32(0x80065284u) != pad_inputs[1].type)
            pad_apply_settings(1u);
        first = pad_inputs[0].type;
        second = pad_inputs[1].type;
        R32(0x80065280u) = first;
        R32(0x80065284u) = second;
        race_input_encode(0u);
        race_input_encode(1u);
        race_input_apply(0u, 0u);
        race_input_apply(1u, 1u);
        race_input_balance_throttle();
        cheats_update();
        first = race_config.track_kind;
        R32(0x8006527Cu) ^= 1u;
        if (first)
        {
            game_800B8704();
            collision_update_arena();
        }
        else
        {
            race_update_track_drivers();
            collision_update_track();
        }
        track_map_vehicles();
        audio_reverb_update(0u);
        sub_8001D1DC();
        sub_8001F354();
        race_update_scores_and_shields();
        game_800AE17C();
        sub_8001372C();
        if (race_flow.replay_active == 1u)
        {
            if (pad_inputs[0].buttons)
                race_flow.stop_split = 1u;
            if (pad_inputs[1].buttons)
                race_flow.stop_split = 1u;
        }
        else
        {
            pause_run();
            if (race_clock.tick >= 0x4651u)
                race_flow.stop_split = 1u;
        }
        frame_state.buffer_index = 1u;
        race_update_standings();
        car_parts_update_all();
        debris_update();
        effects_advance_damage();
        if (race_flow.attract_active || race_flow.replay_active == 1u || !pad_vibration[0])
            pads_set_rumble(0u, 0u, 0u);
        else
            game_80090858(0u, 0u);
        if (race_flow.attract_active || race_flow.replay_active == 1u || !pad_vibration[1])
            pads_set_rumble(1u, 0u, 0u);
        else
            game_80090858(1u, 1u);
        level_dispatch(LEVEL_UPDATE);
        race_clock.tick += 1u;
        race_empty42C44();
        DrawSync(0);
        vehicle_reset_visibility();
        race_render_screen(0u);
        race_render_screen(1u);
        /* Service host events after both viewports are complete */
        psx_native_poll_events();
        finish_skull_draw();
        result = race_flow.exit_split;
    }
    sub_8001CD48();
    audio_pause_voices();
    pads_set_rumble(0u, 0u, 0u);
    pads_set_rumble(1u, 0u, 0u);
    resource_stream_shutdown();
    if (!R32(0x80064A2Cu) && !race_flow.repeat_requested)
        sub_8002AD28();
    DrawSync(0);
    return (uint32)VSync(0);
}

static uint32 race_update_standings(void)
{
    FUNCTION_MARKER(0x80016C68u, "SLUS_009.69");
    uint16 progress_cache[44];
    uint32 result = race_config.track_kind;
    uint32 count, index, swaps, first, second;
    uint32 first_distance, second_distance, first_progress, second_progress;
    uint32 length, baseline, object, lap, next_lap, threshold, crossed, sum, previous_laps;
    if (result == 1u)
        return result;
    result = race_flow.finish_state;
    if (result == 1u)
        return result;
    count = race_config.vehicle_count;
    for (index = 0u; (sint32)index < (sint32)count; ++index)
    {
        progress_cache[index] = 0xC001u;
    }
    do
    {
        swaps = 0u;
        for (index = 0u; (sint32)index < (sint32)(race_config.vehicle_count - 1u); ++index)
        {
            first = race_flow.order[index];
            if (race_flow.standings[first].finished)
                continue;
            second = race_flow.order[index + 1u];
            first_distance = (uint16)vehicle_track[first].progress;
            second_distance = (uint16)vehicle_track[second].progress;
            if (game_selection.mode == 2u)
            {
                uint32 turnaround = race_config.last_local_player;
                if ((sint32)turnaround >= (sint32)first)
                    first_distance = level_info.start_section - first_distance;
                if ((sint32)turnaround >= (sint32)second)
                    second_distance = level_info.start_section - second_distance;
            }
            if (race_flow.standings[first].finished || race_flow.standings[second].finished)
                continue;
            if ((sint16)first_distance < (sint16)second_distance)
                goto swap_pair;
            if ((sint16)first_distance != (sint16)second_distance)
                continue;
            if ((sint16)progress_cache[first] == -16383)
            {
                first_progress = track_section_fraction(&vehicle_track[first], vehicle_position[first]);
                if (game_selection.mode == 2u && (sint32)first < (sint32)game_selection.player_count)
                    first_progress = 256u - first_progress;
                progress_cache[first] = (uint16)first_progress;
            }
            else
                first_progress = (uint32)(sint32)(sint16)progress_cache[first];
            if ((sint16)progress_cache[second] == -16383)
            {
                second_progress = track_section_fraction(&vehicle_track[second], vehicle_position[second]);
                if (game_selection.mode == 2u && (sint32)second < (sint32)game_selection.player_count)
                    second_progress = 256u - second_progress;
                progress_cache[second] = (uint16)second_progress;
            }
            else
                second_progress = (uint32)(sint32)(sint16)progress_cache[second];
            if ((sint32)first_progress >= (sint32)second_progress)
                continue;
        swap_pair:
            swaps += 1u;
            race_flow.order[index] = (uint8)second;
            race_flow.order[index + 1u] = (uint8)first;
        }
    } while (swaps);
    for (index = 0u; (sint32)index < (sint32)race_config.vehicle_count; ++index)
    {
        race_flow.standings[race_flow.order[index]].rank = (uint8)index;
    }
    length = level_info.start_section;
    baseline = track_map_section(length);
    for (index = 0u; (sint32)index < (sint32)race_config.vehicle_count; ++index)
    {
        uint32 mode;
        object = 0x80066D14u + index * 952u;
        mode = game_selection.mode;
        lap = (uint32)(sint32)(sint16)R16(object + 928u);
        next_lap = lap + 1u;
        if (mode == 2u)
        {
            if (index == 0u || (game_selection.player_count == mode && index == 1u))
            {
                threshold = next_lap * track_world.lap_period;
                crossed = (sint32)((uint32)(sint32)(sint16)(uint16)vehicle_track[index].progress - baseline) < (sint32)(0u - threshold);
            }
            else
            {
                threshold = next_lap * track_world.lap_period;
                crossed = (sint32)(baseline + threshold) < (sint32)(sint16)(uint16)vehicle_track[index].max_progress;
            }
        }
        else
        {
            threshold = next_lap * track_world.lap_period;
            crossed = (sint32)(baseline + threshold) < (sint32)(sint16)(uint16)vehicle_track[index].progress;
        }
        if (!crossed)
            continue;
        if ((sint32)lap >= (sint32)(race_config.lap_count - 1u))
        {
            if (!race_flow.standings[index].finished)
            {
                race_flow.standings[index].finished = 1u;
                race_flow.standings[index].finish_ticks = (uint16)race_clock.elapsed;
            }
            continue;
        }
        R16(object + 928u) = (uint16)next_lap;
        hud_set_lap(index, next_lap + 1u, race_config.lap_count);
        previous_laps = next_lap - 1u;
        sum = 0u;
        for (count = 0u; (sint32)count < (sint32)previous_laps; ++count)
        {
            sum += R16(object + 912u + count * 2u);
        }
        R16(object + 912u + previous_laps * 2u) = (uint16)(race_clock.elapsed - sum);
    }
    result = cheats.flags[CHEAT_FINISH];
    if (result)
    {
        result = 1u;
        if (!race_flow.standings[0].finished)
        {
            uint32 elapsed = race_clock.elapsed;
            uint32 score = (uint16)race_flow.standings[0].points;
            race_flow.standings[0].finished = 1u;
            cheats.flags[CHEAT_FINISH] = 0u;
            race_flow.standings[0].finish_ticks = (uint16)elapsed;
            race_flow.standings[0].points = (sint16)(score + 10000u);
        }
    }
    return result;
}

static void level_set_position(LEVEL_MODEL *record, sint32 x, sint32 y, sint32 z)
{
    record->pos.x = x;
    record->pos.y = y;
    record->pos.z = z;
}

static MODEL_MESH level_load_model(const char *name)
{
    FUNCTION_MARKER(0x800162D8u, "SLUS_009.69");
    MODEL_MESH mesh;
    uint32 size = data_file_aligned_size(name, 1u);
    uint32 buffer = resource_heap_alloc_guest(size);
    draft_agent1_missing_diagnostic("LOADING %s\n", name);
    mesh.data = psx_addr(buffer, size);
    mesh.bytes = data_file_read(name, mesh.data, size);
    if (mesh.bytes < sizeof(MODEL_HEADER) || xport_load_le32(mesh.data) != 0x00585350u ||
        xport_load_le16(mesh.data + 10u) != 1u)
        abort();
    return mesh;
}

/* Original BD548 */
static void level_pipe_init(void)
{
    FUNCTION_MARKER(0x800BD548u, "GAME.BIN");
    uint32 index;
    LEVEL_MODEL *record;
    level_models.pipe[0].mesh = level_load_model("ANIMS\\PIPEIN.GRR");
    level_models.pipe[1].mesh = level_load_model("ANIMS\\PIPEOUT.GRR");
    level_models.pipe[2].mesh = level_load_model("ANIMS\\PIPEIN.GRR");
    level_models.pipe[3].mesh = level_load_model("ANIMS\\PIPEOUT.GRR");
    for (index = 0; index < 4; ++index)
    {
        record = level_models.pipe + index;
        record->phase = 0u;
        record->angle.vx = 0;
        record->angle.vy = 0;
        record->angle.vz = 0;
        if (index < 2)
            level_set_position(record, 0x027B94FC, 0x000315D8, 0x029C3680);
        else
            level_set_position(record, 0x01CDD100, 0x0014EAB0, 0x017A15D8);
    }
    for (index = 0; index < 3; ++index)
    {
        record = level_models.sail + index;
        record->mesh = level_load_model("ANIMS\\SAIL.GRR");
        record->angle.vx = 0;
        record->angle.vy = 0;
        record->angle.vz = 0;
    }
    level_models.sail[0].angle.vy = 1024;
    level_set_position(level_models.sail, 0x02449FD8, 0x002F7FC4, 0x005CBBD8);
    level_set_position(level_models.sail + 1, 0x00CFDED8, 0x0019B3B0, 0x01F107D8);
    level_set_position(level_models.sail + 2, 0x02C037B0, 0x001E81C4, 0x00BE68EC);
}

static void level_oscillate(LEVEL_MODEL *models, uint32 count, uint32 rotate_z)
{
    uint32 index, phase;
    LEVEL_MODEL *record;
    sint16 *angle;
    sint32 delta;
    for (index = 0; index < count; ++index)
    {
        record = models + index;
        phase = (sint32)record->phase < 4096 ? record->phase + 16u : 0u;
        record->phase = phase;
        delta = draft_agent3_missing_8004388C(phase) / 512;
        angle = rotate_z ? &record->angle.vz : &record->angle.vy;
        *angle = (sint16)((uint32)(uint16)*angle + (uint32)delta);
    }
}

/* Original BD7B8 */
static void level_pipe_update(void)
{
    FUNCTION_MARKER(0x800BD7B8u, "GAME.BIN");
    uint32 index;
    level_oscillate(level_models.pipe, 4, 0);
    for (index = 0; index < 3; ++index)
    {
        level_models.sail[index].angle.vx = (sint16)((uint32)(uint16)level_models.sail[index].angle.vx + 24u);
    }
}

static void level_draw_model(const LEVEL_MODEL *record, uint32 all_axes)
{
    MATRIX matrix;
    MODEL_HEADER model_header;
    memcpy(&model_header, record->mesh.data, sizeof(model_header));
    if (!model_visible(&record->pos, &model_header.center, model_header.radius))
        return;
    memset(&matrix, 0, sizeof(matrix));
    matrix.m[0][0] = matrix.m[1][1] = matrix.m[2][2] = 4096;
    if (all_axes)
        RotMatrixX(record->angle.vx, &matrix);
    RotMatrixY(record->angle.vy, &matrix);
    if (all_axes)
        RotMatrixZ(record->angle.vz, &matrix);
    light_apply_object(&matrix);
    geometry_set_object_view(&matrix, &record->pos);
    model_draw_mesh(record->mesh);
}

/* Original BD88C */
static void level_pipe_draw(void)
{
    FUNCTION_MARKER(0x800BD88Cu, "GAME.BIN");
    uint32 index;
    for (index = 0; index < 4; ++index)
    {
        level_draw_model(level_models.pipe + index, 0);
    }
    for (index = 0; index < 3; ++index)
    {
        level_draw_model(level_models.sail + index, 1);
    }
}



static LEVEL_WATER water[2];

void level_reset_water(void)
{
    memset(water, 0, sizeof(water));
    water[1].x = 32u;
}

static void level_texture_init(void)
{
    FUNCTION_MARKER(0x800BDAECu, "GAME.BIN");
    static const char *const paths[2] = {"ANIMS\\WATRF1.TIM", "ANIMS\\WATRF2.TIM"};
    const TEXTURE_RECORD *texture = texture_find("animtex");
    uint32 page, x, y, index;
    if (!texture)
        return;
    page = texture->tpage;
    x = ((page << 6) & 1023u) + (texture->u >> 2);
    y = ((page << 4) & 256u) + ((page >> 2) & 512u) + texture->v;
    for (index = 0; index < 2; ++index)
    {
        PSX_RECT rectangle;
        LEVEL_WATER *layer = &water[index];
        layer->x += x;
        layer->y += y;
        rectangle.x = (sint16)layer->x;
        rectangle.y = (sint16)layer->y;
        rectangle.w = 32;
        rectangle.h = 64;
        texture_upload_4bit_tim(paths[index], &rectangle);
    }
}

static void level_texture_update(void)
{
    FUNCTION_MARKER(0x800BDC58u, "GAME.BIN");
    uint32 index;
    for (index = 0; index < 2; ++index)
    {
        LEVEL_WATER *layer = &water[index];
        if (++layer->ticks != 5u)
            continue;
        layer->ticks = 0u;
        layer->frame = (sint32)layer->frame < 4 ? layer->frame + 1u : 0u;
    }
}

static uint32 level_visible(const VECTOR *position)
{
    FUNCTION_MARKER(0x800BDE40u, "GAME.BIN");
    VECTOR input = {0}, output;
    sint32 depth, x, y, product;
    input.vx = (sint32)((uint32)(position->vx >> 8) - (uint32)geometry.view_rot.t[0]);
    input.vy = (sint32)((uint32)(position->vy >> 8) - (uint32)geometry.view_rot.t[1]);
    input.vz = (sint32)((uint32)(position->vz >> 8) - (uint32)geometry.view_rot.t[2]);
    ApplyMatrixLV(&geometry.view_rot, &input, &output);
    depth = output.vz;
    if (depth <= 0 || depth >= ((sint32)projection_state.far_clip >> (projection_state.coordinate_shift & 31)))
        return 0;
    x = (sint32)((uint32)output.vx * (uint32)(sint32)projection_state.clip_normal[0][0]);
    product = (sint32)((uint32)depth * (uint32)(sint32)projection_state.clip_normal[0][2]);
    if ((sint32)((uint32)x + (uint32)product) >= 0 || (sint32)((uint32)(0 - (uint32)x) + (uint32)product) >= 0)
        return 0;
    y = (sint32)((uint32)output.vy * (uint32)(sint32)projection_state.clip_normal[1][1]);
    product = (sint32)((uint32)depth * (uint32)(sint32)projection_state.clip_normal[1][2]);
    if ((sint32)((uint32)y + (uint32)product) >= 0)
        return 0;
    return ((0 - (uint32)y) + (uint32)product) >> 31;
}


/* Original BDF88 advances the CRT RNG even on frames without particles */
static void level_particles(void)
{
    FUNCTION_MARKER(0x800BDF88u, "GAME.BIN");
    static const VECTOR sources[9] = {
        {18112000, -64000, 3520000, 0},
        {7873300, 654800, -4191600, 0},
        {16832000, -64000, -4608000, 0},
        {10432000, 640000, -11648000, 0},
        {32814000, -390000, -9508000, 0},
        {34880000, -704000, -9280000, 0},
        {35584000, 448000, 66048000, 0},
        {24960000, 1312000, 67200000, 0},
        {8448000, 352000, 47360000, 0},
    };
    static const SVECTOR acceleration = {0};
    SVECTOR velocity = {0};
    sint32 random = (sint32)randPSX();
    uint32 index;
    velocity.vy = (sint16)(random % 400 + 1000);
    if ((race_clock.tick & 7) >= 3)
        return;
    for (index = 0; index < 9; ++index)
    {
        const VECTOR *position = &sources[index];
        if (level_visible(position))
            effect_spawn_sprite(race_effects.frames.level_smoke, position, &velocity, &acceleration, 60);
    }
}

/* Original BE0E4 */
static void level_crane_init(void)
{
    FUNCTION_MARKER(0x800BE0E4u, "GAME.BIN");
    uint32 index;
    LEVEL_MODEL *record;
    for (index = 0; index < 3; ++index)
    {
        level_models.crane[index].mesh = level_load_model("ANIMS\\CRANE.GRR");
    }
    for (index = 0; index < 3; ++index)
    {
        record = level_models.crane + index;
        record->phase = 0u;
        record->angle.vx = 0;
        record->angle.vy = (sint16)((sint32)randPSX() % 1024 + 2048);
        record->angle.vz = 0;
        record->pos.x = crane_pos[index].x;
        record->pos.y = crane_pos[index].y;
        record->pos.z = crane_pos[index].z;
    }
    for (index = 0; index < 2; ++index)
    {
        level_models.lift[index].mesh = level_load_model("ANIMS\\LIFT.GRR");
    }
    for (index = 0; index < 2; ++index)
    {
        record = level_models.lift + index;
        record->phase = 0u;
        record->angle.vx = 0;
        record->angle.vy = 0;
        record->angle.vz = 0;
        record->pos.x = lift_pos[index].x;
        record->pos.y = lift_pos[index].y;
        record->pos.z = lift_pos[index].z;
    }
    level_models.lift[0].angle.vy = 2000;
    level_models.lift[1].angle.vy = 2600;
}

/* Original BE2E4 */
static void level_crane_update(void)
{
    FUNCTION_MARKER(0x800BE2E4u, "GAME.BIN");
    level_oscillate(level_models.crane, 3, 0);
    level_oscillate(level_models.lift, 2, 1);
}

/* Original BE40C */
static void level_crane_draw(void)
{
    FUNCTION_MARKER(0x800BE40Cu, "GAME.BIN");
    uint32 player = game_selection.player_count == 2 ? frame_state.buffer_index : 0, index;
    sint32 progress = (sint16)vehicle_track[player].next_section, low, high;
    for (index = 0; index < 3; ++index)
    {
        low = crane_visibility[index].start;
        high = crane_visibility[index].end;
        if (progress < low && high < progress)
            continue;
        level_draw_model(level_models.crane + index, 0);
    }
    for (index = 0; index < 2; ++index)
    {
        low = lift_visibility[index].start;
        high = lift_visibility[index].end;
        if (progress < low || high < progress)
            continue;
        level_draw_model(level_models.lift + index, 1);
    }
}
