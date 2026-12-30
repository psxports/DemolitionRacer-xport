#include "game.h"
#include "psx_gpu.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint32 race_run_single(void);
static uint32 race_run_split(void);

static uint32 race_update_standings(void);
static uint32 camera_reset_intro(void);
LEVEL_MODELS level_models;

typedef struct LEVEL_MODEL_RANGE
{
    sint32 start;
    sint32 end;
} LEVEL_MODEL_RANGE;

static const MODEL_POINT crane_pos[3] = {
    {-18083, 4230407, 71345804},
    {-12812, 4230407, 65681734},
    {-6499,  4230407, 56614199},
};

static const MODEL_POINT lift_pos[2] = {
    {3465312,  547240, 58313757},
    {11577144, 640756, 71010922},
};

static const LEVEL_MODEL_RANGE crane_visibility[3] = {
    {264, 11},
    {251, 0 },
    {246, 0 },
};

static const LEVEL_MODEL_RANGE lift_visibility[2] = {
    {0, 800},
    {0, 800},
};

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
    FUNCTION_MARKER(0x80037B18, "SLUS_009.69");
    camera_intro_state.time = 0;
    camera_intro_state.step = 31;
    camera_intro_state.previous_time = 0;
    return 31;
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
    {NULL,               NULL,                 NULL            },
    {level_pipe_init,    level_pipe_update,    level_pipe_draw },
    {NULL,               NULL,                 NULL            },
    {NULL,               NULL,                 NULL            },
    {level_texture_init, level_texture_update, NULL            },
    {NULL,               NULL,                 NULL            },
    {NULL,               NULL,                 NULL            },
    {NULL,               NULL,                 NULL            },
    {NULL,               NULL,                 NULL            },
    {NULL,               NULL,                 NULL            },
    {NULL,               NULL,                 NULL            },
    {NULL,               level_particles,      NULL            },
    {level_crane_init,   level_crane_update,   level_crane_draw},
    {NULL,               NULL,                 NULL            },
    {NULL,               NULL,                 NULL            },
};

void race_run(void)
{
    FUNCTION_MARKER(0x800151DC, "SLUS_009.69");
    if (race_config.split_active)
        race_run_split();
    else
        race_run_single();
    pads_set_rumble(0, 0, 0);
    pads_set_rumble(1, 0, 0);
}

static void level_dispatch(LEVEL_PHASE phase)
{
    uint32 index = race_config.level - 1;
    LEVEL_CALLBACK callback;
    XASSERT(index < 30);
    callback = level_callbacks[index % 15][phase];
    if (callback)
        callback();
}

static void race_copy_camera(MATRIX *dst)
{
    memcpy(dst, &geometry.view_rot, sizeof(*dst));
}

static const char *const replay_labels[5] = {"REPLAY", "REJOUER", "REPETICIyN", "WIEDERHOLUNG", "REPLAY"};

static void race_message(const char *text, uint32 width)
{
    uint32 measured = race_text_measure(5, text);
    uint32 remaining = width - measured;
    race_text_draw(5, (sint32)(remaining + (remaining >> 31)) >> 1, 24, text);
}

static void race_prepare_vehicles(void)
{
    uint32 index;
    for (index = 0; (sint32)index < (sint32)race_config.vehicle_count; ++index)
    {
        vehicle_reset_motion(index);
    }
}

static void race_count_retired(void)
{
    uint32 index;
    race_flow.retired_count = 0;
    for (index = 0; (sint32)index < (sint32)race_config.vehicle_count; ++index)
    {
        if (vehicle_damage[index].flags & 1)
            ++race_flow.retired_count;
    }
}

static uint32 race_run_single(void)
{
    FUNCTION_MARKER(0x80013A9C, "SLUS_009.69");
    FRAME_CLOCK clock;
    uint32 argument, value, music_level, pad_type;
    uint32 demo_ticks = 0;
    /* Native C uses the host stack instead of the original 46FF4 stack swap */
    race_flow.pause_exit = 0;
    race_flow.stop_single = 0;
    race_clock.tick = 0;
    race_update_standings();
    level_dispatch(LEVEL_INIT);
    race_prepare_vehicles();
    audio_reverb_init(0);
    finish_skull_init();
    race_flow.exit_single = 0;
    race_flow.skip_results = 0;
    camera_reset_intro();
    music_level = race_config.level;
    XASSERT(music_level <= sizeof(race_level_music));
    music_play_track(music_level ? race_level_music[music_level - 1] : (uint8)(race_config.split_active >> 24));
    pad_type = pad_calibrated_type[0];
    frame_clock_init(&clock, FRAME_SINGLE);
    while (!race_flow.exit_single)
    {
        if (!frame_step(&clock, 0))
            continue;
        if (race_flow.pause_exit || race_flow.stop_single)
            race_flow.fade_requested = 1;
        vehicle_reset_visibility();
        race_intro_tick();
        vehicle_update_surface_pixels();
        race_count_retired();
        pads_sample();
        value = pad_inputs[0].type;
        if (pad_type != value)
        {
            pad_apply_settings(0);
            value = pad_inputs[0].type;
        }
        pad_type = value;
        if ((race_flow.attract_active || race_flow.replay_active == 1) && (pad_inputs[0].pressed || pad_inputs[1].pressed))
            race_flow.fade_requested = 1;
        if (race_flow.attract_active && (race_clock.tick & 15) < 8)
        {
            race_font_set_color(3);
            race_message("DEMO", 320);
        }
        else if (race_flow.replay_active == 1 && (race_clock.tick & 15) < 8)
        {
            race_font_set_color(3);
            race_message(replay_labels[game_settings.language], 320);
        }
        if (!online_active())
            cheats_update();
        race_font_packets_begin();
        race_input_encode(0);
        if (!race_flow.attract_active)
        {
            if ((uint8)pad_inputs[0].type == 255)
            {
                race_flow.disconnected_ticks += 1;
                if ((sint32)race_flow.disconnected_ticks >= 31)
                    race_flow.disconnected_ticks = 0;
            }
            else
            {
                race_flow.disconnected_ticks = 0;
            }
        }
        frame_select_next_buffer();
        frame_begin_draw();
        scene_packets_begin();
        if (online_active())
            online_drive();
        else
            race_input_apply(0, 0);
        if (race_config.track_kind)
        {
            arena_update_drivers();
            collision_update_arena();
        }
        else
        {
            race_update_track_drivers();
            collision_update_track();
        }
        value = race_flow.pending_pickup;
        if (value)
        {
            pickup_apply(0, value, vehicle_position[0].component);
            race_flow.pending_pickup = 0;
        }
        track_map_vehicles();
        audio_reverb_update(online_slot());
        audio_update_vehicle_voices();
        audio_update_spatial_voices();
        race_update_scores_and_shields();
        race_flow.exit_single = race_fade_draw(0);
        effects_advance_damage();
        race_update_standings();
        car_parts_update_all();
        camera_update(online_slot(), 0);
        vehicle_apply_surface_effect(0);
        audio_update_surface_loop(0, 0, vehicle_ground[0].surface_type);
        debris_update();
        flare_build();
        hud_draw_single(online_slot());
        if (online_pause_label())
        {
            race_font_set_color(3);
            race_message(online_pause_label(), 320);
        }
        if (race_flow.attract_active || race_flow.replay_active == 1 || !pad_vibration[0])
            pads_set_rumble(0, 0, 0);
        else
            vehicle_update_rumble(0, 0);
        argument = ~0;
        if (!vehicle_ground[online_slot()].airborne_mask && race_flow.replay_active != 1 && !race_flow.attract_active)
            argument = 0;
        sky_draw(argument);
        surface_update_trails();
        surface_draw_trails();
        if (race_config.track_kind)
            arena_draw_models();
        else
        {
            circuit_update_sections(0, (sint32)vehicle_track[online_slot()].next_section, (sint32)vehicle_track[online_slot()].progress);
            circuit_draw_sections(0);
        }
        level_dispatch(LEVEL_UPDATE);
        level_dispatch(LEVEL_DRAW);
        vehicle_assign_detail_models();
        vehicle_draw_active();
        vehicle_deactivate_hidden_effects();
        scene_update_objects();
        scene_draw_objects();
        debris_draw(0);
        effects_update_and_draw();
        fragments_update_and_draw();
        scene_packets_track_usage();
        DrawSync(0);
        flare_sample();
        DrawSync(0);
        music_poll();
        frame_submit_environment();
        frame_submit_ordering_table();
        race_clock.tick += 1;
        race_check_finish();
        if (race_flow.attract_active || race_flow.replay_active == 1)
        {
            if (pad_inputs[0].buttons)
                race_flow.stop_single = 1;
            if (pad_inputs[1].buttons)
                race_flow.stop_single = 1;
            if (race_flow.attract_active)
            {
                demo_ticks += 1;
                if ((sint32)demo_ticks >= 901)
                    race_flow.stop_single = 1;
            }
        }
        else if (!race_flow.finish_state)
        {
            if (!online_active() && pause_run())
                frame_clock_reset(&clock);
            if (race_clock.tick >= 0x4651)
                race_flow.stop_single = 1;
        }
        finish_skull_draw();
        if (race_flow.voice_lock_mode == 2)
            audio_lock_race_voices();
        frame_step_end();
    }
    frame_clock_close();
    audio_reset_race_voices();
    audio_pause_voices();
    pads_set_rumble(0, 0, 0);
    resource_stream_shutdown();
    if (!online_active() && !race_flow.skip_results && !race_flow.attract_active && !race_flow.repeat_requested)
        results_run();
    DrawSync(0);
    VSync(0);
    audio_pause_voices();
    return audio_reset_race_voices();
}

static LINE_F2 split_divider;

uint32 race_set_split_view(uint32 mode)
{
    FUNCTION_MARKER(0x8001B9A4, "SLUS_009.69");
    race_config.split_vertical = mode;
    frame_state.viewport_width = mode ? 160 : 320;
    frame_state.viewport_height = mode ? 240 : 120;
    projection_update_frustum();
    {
        sint32 registered = gpu_register_packet_range(&split_divider, sizeof(split_divider));
        XASSERT(registered);
    }
    setLineF2(&split_divider);
    setRGB0(&split_divider, 0, 0, 0);
    setXY2(&split_divider, mode ? 159 : 0, mode ? 0 : 119, mode ? 159 : 320, mode ? 256 : 119);
    return mode ? 256 : 320;
}

static uint32 race_player_viewport(uint32 buffer, uint32 player)
{
    uint32 vertical = race_config.split_vertical, width = vertical ? 160 : 320;
    uint32 height = vertical ? 240 : 120;
    uint32 x = vertical ? player * 160 : 0;
    uint32 y = buffer << 8 | (vertical ? 0 : player * 120);
    SetDefDrawEnv(&frame_state.buffers[buffer].draw, (sint32)x, (sint32)y, width, height);
    frame_state.viewport_width = width;
    frame_state.viewport_height = height;
    return projection_set_center(width / 2, height / 2, width);
}

static void race_render_screen(uint32 player, uint32 buffer)
{
    uint32 argument;
    race_player_viewport(buffer, player);
    frame_select_next_buffer();
    frame_begin_draw();
    if (!player)
    {
        AddPrim(frame_state.current->ot, &split_divider);
    }
    scene_packets_begin();
    if (!player)
        race_font_packets_begin();
    camera_update(player, player);
    race_copy_camera(geometry.listener + player);
    if (player)
        sound_control.split_updates = 1;
    hud_draw_split(player, player);
    hud_start_draw(player);
    if (race_config.track_kind)
        arena_draw_models();
    else
    {
        circuit_update_sections(player, (sint32)vehicle_track[player].next_section, (sint32)vehicle_track[player].progress);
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
    argument = 0;
    if (vehicle_ground[player].airborne_mask || race_flow.replay_active == 1 || race_flow.attract_active)
        argument = ~0;
    sky_draw(argument);
    if (race_flow.replay_active == 1 && (race_clock.tick & 15) < 8)
    {
        if (!player)
            race_font_set_color(3);
        race_message(replay_labels[game_settings.language], race_config.split_vertical ? 160 : 320);
    }
    if (player)
        vehicle_deactivate_hidden_effects();
    else
        music_poll();
    race_flow.exit_split = race_fade_draw(player);
    frame_submit_buffer(buffer);
    frame_submit_ordering_table();
}

static uint32 race_run_split(void)
{
    FUNCTION_MARKER(0x8001BCAC, "SLUS_009.69");
    FRAME_CLOCK clock;
    uint32 viewport, buffer, first_type, second_type, music_level;
    /* Native C uses the host stack instead of the original 46FF4 stack swap */
    viewport = race_config.split_vertical;
    race_flow.pause_exit = 0;
    race_flow.stop_split = 0;
    race_clock.tick = 0;
    race_set_split_view(viewport);
    buffer = frame_state.buffer_index;
    race_flow.pause_exit = 0;
    level_dispatch(LEVEL_INIT);
    race_prepare_vehicles();
    camera_apply_preset(vehicle_orientation[0].euler.component, 1, 0);
    camera_apply_preset(vehicle_orientation[1].euler.component, 1, 1);
    audio_reverb_init(0);
    finish_skull_init();
    race_flow.exit_split = 0;
    race_flow.skip_results = 0;
    camera_reset_intro();
    music_level = race_config.level;
    XASSERT(music_level <= sizeof(race_level_music));
    music_play_track(music_level ? race_level_music[music_level - 1] : (uint8)(race_config.split_active >> 24));
    first_type = pad_calibrated_type[0];
    second_type = pad_calibrated_type[1];
    frame_clock_init(&clock, FRAME_SPLIT);
    while (!race_flow.exit_split)
    {
        if (!frame_step(&clock, 0))
            continue;
        if (race_flow.pause_exit || race_flow.stop_split)
            race_flow.fade_requested = 1;
        race_intro_tick();
        vehicle_update_surface_pixels();
        race_count_retired();
        pads_sample();
        if (first_type != pad_inputs[0].type)
            pad_apply_settings(0);
        if (second_type != pad_inputs[1].type)
            pad_apply_settings(1);
        first_type = pad_inputs[0].type;
        second_type = pad_inputs[1].type;
        race_input_encode(0);
        race_input_encode(1);
        race_input_apply(0, 0);
        race_input_apply(1, 1);
        race_input_balance_throttle();
        cheats_update();
        buffer ^= 1;
        if (race_config.track_kind)
        {
            arena_update_drivers();
            collision_update_arena();
        }
        else
        {
            race_update_track_drivers();
            collision_update_track();
        }
        track_map_vehicles();
        audio_reverb_update(0);
        audio_update_vehicle_voices();
        audio_mix_split_screen();
        race_update_scores_and_shields();
        race_check_finish();
        if (race_flow.replay_active == 1)
        {
            if (pad_inputs[0].buttons)
                race_flow.stop_split = 1;
            if (pad_inputs[1].buttons)
                race_flow.stop_split = 1;
        }
        else
        {
            if (pause_run())
                frame_clock_reset(&clock);
            if (race_clock.tick >= 0x4651)
                race_flow.stop_split = 1;
        }
        frame_state.buffer_index = 1;
        race_update_standings();
        car_parts_update_all();
        debris_update();
        effects_advance_damage();
        if (race_flow.attract_active || race_flow.replay_active == 1 || !pad_vibration[0])
            pads_set_rumble(0, 0, 0);
        else
            vehicle_update_rumble(0, 0);
        if (race_flow.attract_active || race_flow.replay_active == 1 || !pad_vibration[1])
            pads_set_rumble(1, 0, 0);
        else
            vehicle_update_rumble(1, 1);
        level_dispatch(LEVEL_UPDATE);
        race_clock.tick += 1;
        DrawSync(0);
        vehicle_reset_visibility();
        race_render_screen(0, buffer);
        race_render_screen(1, buffer);
        finish_skull_draw();
        frame_step_end();
    }
    frame_clock_close();
    audio_reset_race_voices();
    audio_pause_voices();
    pads_set_rumble(0, 0, 0);
    pads_set_rumble(1, 0, 0);
    resource_stream_shutdown();
    if (!race_flow.skip_results && !race_flow.repeat_requested)
        results_run();
    DrawSync(0);
    return VSync(0);
}

static uint32 race_update_standings(void)
{
    FUNCTION_MARKER(0x80016C68, "SLUS_009.69");
    uint16 progress_cache[44];
    uint32 result = race_config.track_kind;
    uint32 count, index, swaps, first, second;
    uint32 first_distance, second_distance, first_progress, second_progress;
    uint32 baseline, lap, next_lap, crossed, sum, previous_laps;
    if (result == 1)
        return result;
    result = race_flow.finish_state;
    if (result == 1)
        return result;
    count = race_config.vehicle_count;
    for (index = 0; (sint32)index < (sint32)count; ++index)
    {
        progress_cache[index] = 0xC001;
    }
    do
    {
        swaps = 0;
        for (index = 0; (sint32)index < (sint32)(race_config.vehicle_count - 1); ++index)
        {
            first = race_flow.order[index];
            if (race_flow.standings[first].finished)
                continue;
            second = race_flow.order[index + 1];
            first_distance = (uint16)vehicle_track[first].progress;
            second_distance = (uint16)vehicle_track[second].progress;
            if (game_selection.mode == 2)
            {
                if (online_driver(first) || (sint32)race_config.last_local_player >= (sint32)first)
                    first_distance = level_info.start_section - first_distance;
                if (online_driver(second) || (sint32)race_config.last_local_player >= (sint32)second)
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
                first_progress = track_section_fraction(&vehicle_track[first], vehicle_position[first].component);
                if (game_selection.mode == 2 && (online_driver(first) || (sint32)first < (sint32)game_selection.player_count))
                    first_progress = 256 - first_progress;
                progress_cache[first] = (uint16)first_progress;
            }
            else
                first_progress = (sint32)(sint16)progress_cache[first];
            if ((sint16)progress_cache[second] == -16383)
            {
                second_progress = track_section_fraction(&vehicle_track[second], vehicle_position[second].component);
                if (game_selection.mode == 2 && (online_driver(second) || (sint32)second < (sint32)game_selection.player_count))
                    second_progress = 256 - second_progress;
                progress_cache[second] = (uint16)second_progress;
            }
            else
                second_progress = (sint32)(sint16)progress_cache[second];
            if ((sint32)first_progress >= (sint32)second_progress)
                continue;
        swap_pair:
            swaps += 1;
            race_flow.order[index] = (uint8)second;
            race_flow.order[index + 1] = (uint8)first;
        }
    } while (swaps);
    for (index = 0; (sint32)index < (sint32)race_config.vehicle_count; ++index)
    {
        race_flow.standings[race_flow.order[index]].rank = (uint8)index;
    }
    baseline = track_map_section(level_info.start_section);
    for (index = 0; (sint32)index < (sint32)race_config.vehicle_count; ++index)
    {
        RACE_STANDING *standing = &race_flow.standings[index];
        lap = (sint32)(sint16)standing->lap_index;
        next_lap = lap + 1;
        if (game_selection.mode == 2)
        {
            if (online_driver(index) || index == 0 || game_selection.player_count == game_selection.mode && index == 1)
            {
                crossed = (sint32)((vehicle_track[index].progress) - baseline) < (sint32)(0 - next_lap * track_world.lap_period);
            }
            else
            {
                crossed = (sint32)(baseline + next_lap * track_world.lap_period) < (vehicle_track[index].max_progress);
            }
        }
        else
        {
            crossed = (sint32)(baseline + next_lap * track_world.lap_period) < (vehicle_track[index].progress);
        }
        if (!crossed)
            continue;
        if ((sint32)lap >= (sint32)(race_config.lap_count - 1))
        {
            if (!standing->finished)
            {
                standing->finished = 1;
                standing->finish_ticks = (uint16)race_clock.elapsed;
            }
            continue;
        }
        standing->lap_index = (uint16)next_lap;
        hud_set_lap(index, next_lap + 1, race_config.lap_count);
        previous_laps = next_lap - 1;
        XASSERT(previous_laps < LAP_HISTORY_SIZE);
        sum = 0;
        for (count = 0; (sint32)count < (sint32)previous_laps; ++count)
        {
            sum += standing->lap_ticks[count];
        }
        standing->lap_ticks[previous_laps] = (uint16)(race_clock.elapsed - sum);
    }
    result = cheats.flags[CHEAT_FINISH];
    if (result)
    {
        result = 1;
        if (!race_flow.standings[0].finished)
        {
            uint32 elapsed = race_clock.elapsed;
            uint32 score = (uint16)race_flow.standings[0].points;
            race_flow.standings[0].finished = 1;
            cheats.flags[CHEAT_FINISH] = 0;
            race_flow.standings[0].finish_ticks = (uint16)elapsed;
            race_flow.standings[0].points = (sint16)(score + 10000);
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
    FUNCTION_MARKER(0x800162D8, "SLUS_009.69");
    MODEL_MESH mesh;
    uint32 size = data_file_aligned_size(name, 1);
    mesh.data = resource_heap_alloc(size);
    mesh.bytes = data_file_read(name, mesh.data, size);
    const MODEL_HEADER *header = (const MODEL_HEADER *)mesh.data;
    XASSERT(mesh.bytes >= sizeof(*header) && header->signature == 0x00585350 && header->renderer == 1);
    return mesh;
}

/* Original BD548 */
static void level_pipe_init(void)
{
    FUNCTION_MARKER(0x800BD548, "GAME.BIN");
    uint32 index;
    LEVEL_MODEL *record;
    level_models.pipe[0].mesh = level_load_model("ANIMS\\PIPEIN.GRR");
    level_models.pipe[1].mesh = level_load_model("ANIMS\\PIPEOUT.GRR");
    level_models.pipe[2].mesh = level_load_model("ANIMS\\PIPEIN.GRR");
    level_models.pipe[3].mesh = level_load_model("ANIMS\\PIPEOUT.GRR");
    for (index = 0; index < 4; ++index)
    {
        record = level_models.pipe + index;
        record->phase = 0;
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
        phase = (sint32)record->phase < 4096 ? record->phase + 16 : 0;
        record->phase = phase;
        delta = rsin((sint32)phase) / 512;
        angle = rotate_z ? &record->angle.vz : &record->angle.vy;
        *angle = (sint16)((uint32)(uint16)*angle + delta);
    }
}

/* Original BD7B8 */
static void level_pipe_update(void)
{
    FUNCTION_MARKER(0x800BD7B8, "GAME.BIN");
    uint32 index;
    level_oscillate(level_models.pipe, 4, 0);
    for (index = 0; index < 3; ++index)
    {
        level_models.sail[index].angle.vx = (sint16)((uint32)(uint16)level_models.sail[index].angle.vx + 24);
    }
}

static void level_draw_model(const LEVEL_MODEL *record, uint32 all_axes)
{
    MATRIX matrix;
    MODEL_HEADER model_header;
    memcpy(&model_header, record->mesh.data, sizeof(model_header));
    sint32 visible = model_visible(&record->pos, &model_header.center, model_header.radius);
    PsxGteContext saved;
    GEOMETRY_STATE state;
    if (!visible)
    {
        if (xport_is_headless())
            return;
        state = geometry;
        psx_gte_save_context(&saved);
    }
    memset(&matrix, 0, sizeof(matrix));
    matrix.m[0][0] = matrix.m[1][1] = matrix.m[2][2] = 4096;
    if (all_axes)
        RotMatrixX(record->angle.vx, &matrix);
    RotMatrixY(record->angle.vy, &matrix);
    if (all_axes)
        RotMatrixZ(record->angle.vz, &matrix);
    light_apply_object(&matrix);
    geometry_set_object_view(&matrix, &record->pos);
    if (visible)
        model_draw_mesh(record->mesh);
    else
    {
        hd_mesh(record->mesh);
        geometry = state;
        psx_gte_restore_context(&saved);
    }
}

/* Original BD88C */
static void level_pipe_draw(void)
{
    FUNCTION_MARKER(0x800BD88C, "GAME.BIN");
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
    water[1].x = 32;
}

static void level_texture_init(void)
{
    FUNCTION_MARKER(0x800BDAEC, "GAME.BIN");
    static const char *const paths[2] = {"ANIMS\\WATRF1.TIM", "ANIMS\\WATRF2.TIM"};
    const TEXTURE_RECORD *texture = texture_find("animtex");
    uint32 x, y, index;
    if (!texture)
        return;
    x = ((uint32)texture->tpage << 6 & 1023) + (texture->u >> 2);
    y = ((uint32)texture->tpage << 4 & 256) + ((uint32)texture->tpage >> 2 & 512) + texture->v;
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
    FUNCTION_MARKER(0x800BDC58, "GAME.BIN");
    uint32 index;
    for (index = 0; index < 2; ++index)
    {
        LEVEL_WATER *layer = &water[index];
        if (++layer->ticks != 5u)
            continue;
        layer->ticks = 0;
        layer->frame = (sint32)layer->frame < 4 ? layer->frame + 1 : 0;
    }
}

static uint32 level_visible(const VECTOR *position)
{
    FUNCTION_MARKER(0x800BDE40, "GAME.BIN");
    VECTOR input = {0}, output;
    sint32 x, y, product;
    input.vx = (uint32)(position->vx >> 8) - (uint32)geometry.view_rot.t[0];
    input.vy = (uint32)(position->vy >> 8) - (uint32)geometry.view_rot.t[1];
    input.vz = (uint32)(position->vz >> 8) - (uint32)geometry.view_rot.t[2];
    ApplyMatrixLV(&geometry.view_rot, &input, &output);
    if (output.vz <= 0 || output.vz >= (sint32)projection_state.far_clip >> (projection_state.coordinate_shift & 31))
        return 0;
    x = (uint32)output.vx * (uint32)projection_state.clip_normal[0][0];
    product = (uint32)output.vz * (uint32)projection_state.clip_normal[0][2];
    if ((sint32)((uint32)x + (uint32)product) >= 0 || (sint32)(0 - (uint32)x + (uint32)product) >= 0)
        return 0;
    y = (uint32)output.vy * (uint32)projection_state.clip_normal[1][1];
    product = (uint32)output.vz * (uint32)projection_state.clip_normal[1][2];
    if ((sint32)((uint32)y + (uint32)product) >= 0)
        return 0;
    return (0 - (uint32)y + product) >> 31;
}

/* Original BDF88 advances the CRT RNG even on frames without particles */
static void level_particles(void)
{
    FUNCTION_MARKER(0x800BDF88, "GAME.BIN");
    static const VECTOR sources[9] = {
        {18112000, -64000,  3520000,   0},
        {7873300,  654800,  -4191600,  0},
        {16832000, -64000,  -4608000,  0},
        {10432000, 640000,  -11648000, 0},
        {32814000, -390000, -9508000,  0},
        {34880000, -704000, -9280000,  0},
        {35584000, 448000,  66048000,  0},
        {24960000, 1312000, 67200000,  0},
        {8448000,  352000,  47360000,  0},
    };
    static const SVECTOR acceleration = {0};
    SVECTOR velocity = {0};
    sint32 random = randPSX();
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
    FUNCTION_MARKER(0x800BE0E4, "GAME.BIN");
    uint32 index;
    LEVEL_MODEL *record;
    for (index = 0; index < 3; ++index)
    {
        level_models.crane[index].mesh = level_load_model("ANIMS\\CRANE.GRR");
    }
    for (index = 0; index < 3; ++index)
    {
        record = level_models.crane + index;
        record->phase = 0;
        record->angle.vx = 0;
        record->angle.vy = (sint16)(randPSX() % 1024 + 2048);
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
        record->phase = 0;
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
    FUNCTION_MARKER(0x800BE2E4, "GAME.BIN");
    level_oscillate(level_models.crane, 3, 0);
    level_oscillate(level_models.lift, 2, 1);
}

/* Original BE40C */
static void level_crane_draw(void)
{
    FUNCTION_MARKER(0x800BE40C, "GAME.BIN");
    uint32 player = game_selection.player_count == 2 ? frame_state.buffer_index : 0, index;
    sint32 progress = vehicle_track[player].next_section;
    for (index = 0; index < 3; ++index)
    {
        if (progress < crane_visibility[index].start && crane_visibility[index].end < progress)
            continue;
        level_draw_model(level_models.crane + index, 0);
    }
    for (index = 0; index < 2; ++index)
    {
        if (progress < lift_visibility[index].start || lift_visibility[index].end < progress)
            continue;
        level_draw_model(level_models.lift + index, 1);
    }
}
