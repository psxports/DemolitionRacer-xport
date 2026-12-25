#include "draft_signatures.h"
#include "psx_spu.h"
#include "psx_gpu.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if defined(_WIN32)
#include <direct.h>
#include <windows.h>
#endif

uint32 psx_bios_init_kernel_heap(uint32 base, uint32 bytes);
uint32 psx_bios_kernel_malloc(uint32 bytes);
uint32 psx_bios_init_rcnt(uint32 priority);
uint32 psx_bios_init_default_interrupts(uint32 priority);
uint32 psx_bios_enqueue_timer_vblank(uint32 priority);
uint32 psx_bios_reset_entry_interrupt(void);
uint32 psx_bios_init_user_heap(uint32 base, uint32 bytes);

static sint32 dr_native_exec(void *context, uint32 entry, uint32 argc, uint32 argv)
{
    if (entry == 0x800C14B8u)
        return dr_movie_entry();
    draft_agent1_missing_diagnostic("Unsupported native PS-X EXE entry %08X\n", entry);
    abort();
}

static sint32 dr_guest_callback(void *context, uint32 address)
{
    if (address == 0x8002B6ACu)
    {
        sub_8002B6AC();
        return 1;
    }
    draft_agent1_missing_diagnostic("Unsupported game callback %08X\n", address);
    abort();
}

static uint32 dr_pad_owner_begin(uint32 owner)
{
    return psx_pad_owner_begin(owner, 0x8004F5ACu);
}

void xport_bind_native_spu_transfer(void)
{
    SpuNativeTransferGuestBinding binding = {0x8005FF00u, 0x8005FF8Cu, 0x8005FF88u, 0x8005FFA4u, 0x8005FFA8u, 0x8005FFC4u, 0x8005FFC8u, 0u};
    binding.address_shift = r_u32(0x8005FF98u) & 31u;
    if (!spu_bind_native_transfer_guest(&binding))
        abort();
}

static uint32 dr_kernel_alloc(uint32 bytes)
{
    uint32 result = psx_bios_kernel_malloc(bytes);
    return result == 0xFFFFFFFFu ? 0u : result;
}

uint32 sub_8004F39C(uint32 mode)
{
    uint32 previous = r_u32(0x8005F2F8u);
    w_u32(0x8005F2F8u, mode);
    return previous;
}

void sub_8002B2FC(void)
{
    uint32 index;
    w_u32(0x80065334u, 3000u);
    for (index = 0u; index < 32u; ++index)
        menu_last_sel[31u - index] = 0u;
    for (index = 0u; index < 32u; ++index)
        w_u8(0x80078A67u - index, 0u);
    w_u8(0x80078A4Cu, 0u);
    for (index = 0u; index < 16u; ++index)
        w_u8(0x80078A77u - index, 0u);
    w_u8(0x80078A68u, 0u);
    for (index = 0u; index < 32u; ++index)
        w_u8(0x80078A47u - index, 0u);
    w_u8(0x80078A2Bu, 0u);
    for (index = 0u; index < 32u; ++index)
        menu_last_sel[31u - index] = 0u;
    paint_gradient.start[0][0] = 255u;
    paint_gradient.start[0][1] = 255u;
    paint_gradient.start[0][2] = 255u;
    paint_gradient.start[1][1] = 24u;
    paint_gradient.start[1][0] = 0u;
    paint_gradient.start[1][2] = 248u;
    paint_gradient.end[0][0] = 0u;
    paint_gradient.end[0][1] = 0u;
    paint_gradient.end[0][2] = 0u;
    paint_gradient.end[1][0] = 0u;
    paint_gradient.end[1][1] = 0u;
    paint_gradient.end[1][2] = 0u;
}

uint32 sub_800200B0(void)
{
#if defined(AP_WEB)
    return (uint32)CdControl(CdlStop, NULL, NULL);
#else
    uint8 parameter = 0x80u;
    return (uint32)CdControlBPSX(14u, &parameter, NULL);
#endif
}

uint32 sub_8001DE6C(void)
{
    uint32 original = game_settings.music_volume;
    uint32 volume = original;
    uint32 result;
    while ((sint32)volume >= 0)
    {
        (game_settings.music_volume = volume - 32u);
        music_update_volume();
        VSync(0);
        volume = game_settings.music_volume;
    }
    result = sub_800200B0();
    (game_settings.music_volume = original);
    return result;
}


sint32 sub_80047C94(uint32 first, uint32 second, uint32 third)
{
    uint32 block, descriptor, bytes, end, current, events, threads, table;
    psx_bios_init_kernel_heap(0xA000E800u, 0x1000u);
    block = dr_kernel_alloc(32u);
    if (!block)
        return 0;
    for (current = 0u; current < 32u; ++current)
        w_u8(block + current, 0u);
    descriptor = r_u32(0x8005E818u);
    w_u32(descriptor, block);
    w_u32(descriptor + 4u, 32u);
    psx_bios_init_rcnt(0u);
    psx_bios_init_default_interrupts(3u);
    bytes = 28u * first;
    events = dr_kernel_alloc(bytes);
    if (!events)
        return 0;
    descriptor = r_u32(0x8005E818u);
    w_u32(descriptor + 36u, bytes);
    w_u32(descriptor + 32u, events);
    end = events + bytes;
    for (current = events; current < end; current += 28u)
        w_u32(current + 4u, 0u);
    if (!bytes)
        return 0;
    descriptor = r_u32(0x8005E818u);
    w_u32(descriptor + 12u, 8u);
    bytes = 192u * second;
    w_u32(descriptor + 20u, bytes);
    table = dr_kernel_alloc(8u);
    if (!table)
        return 0;
    threads = dr_kernel_alloc(bytes);
    if (!threads)
        return 0;
    w_u32(table, 0u);
    end = threads + 192u * second;
    for (current = threads; current < end; current += 192u)
        w_u32(current, 0x1000u);
    w_u32(threads, 0x4000u);
    w_u32(table, threads);
    descriptor = r_u32(0x8005E818u);
    w_u32(descriptor + 8u, table);
    w_u32(descriptor + 16u, threads);
    if (8u + bytes == 0u)
        return 0;
    psx_bios_enqueue_timer_vblank(1u);
    psx_bios_reset_entry_interrupt();
    block = r_u32(0x474u);
    current = ((uint32)r_u16(block) << 16) - 8u + (uint32)(sint32)(sint16)r_u16(block + 4u);
    w_u32(current, second);
    w_u32(current + 4u, first);
    w_u32(current + 8u, third);
    return 1;
}

void dr_startup(void)
{
    static const PsxPadCallbackBinding pad_callbacks[] = {{0x8004F5ACu, psx_pad_owner_cleanup}, {0x800585CCu, dr_pad_owner_begin}};
    SpuMallocGuestBinding heap_binding = {0x8005FF98u, 0x8005FFA0u, 0x8005FFD0u, 0x8005FFD4u, 0x8005FFD8u, 0x8005FF08u, 0x8005FF0Cu};
    SpuNativeTransferGuestBinding transfer_binding = {0x8005FF00u, 0x8005FF8Cu, 0x8005FF88u, 0x8005FFA4u, 0x8005FFA8u, 0x8005FFC4u, 0x8005FFC8u, 0u};
#if defined(_WIN32)
    char directory[1024];
    char *separator;
    DWORD directory_length;
#endif
#if !defined(AP_WEB)
    CdlFILE initial_stream;
#endif
    const PSX_EXE executable = {"DATA/SLUS_009.69", 0x80010000u, 0x80065194u, 0x8008B434u, 0x8005E7F8u, 0x8008B434u, 0x0076CBC4u};
#if defined(_WIN32)
    directory_length = GetModuleFileNameA(NULL, directory, sizeof(directory));
    if (!directory_length || directory_length >= sizeof(directory))
    {
        xport_set_exit_code(2);
        return;
    }
    {
        separator = strrchr(directory, '\\');
        if (separator)
        {
            *separator = 0;
            if (!SetCurrentDirectoryA(directory))
            {
                xport_set_exit_code(2);
                return;
            }
        }
    }
#endif
    /* Disable frame skipping for this project */
#if defined(_WIN32) && !defined(XPORT_XCRT)
    _set_abort_behavior(0u, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
#endif
    if (!xport_psx_exe_load(&executable))
    {
        xport_set_exit_code(2);
        xport_message_error("Demolition Racer", "Cannot load DATA/SLUS_009.69");
        return;
    }
    memset(&texture_catalog, 0, sizeof(texture_catalog));
    controls_icon_tex = NULL;
    memset(&pause_screen, 0, sizeof(pause_screen));
    memset(&hud_textures, 0, sizeof(hud_textures));
    hud_layout = NULL;
    memset(&hud_lap_flash, 0, sizeof(hud_lap_flash));
    memset(&hud_wrong_way, 0, sizeof(hud_wrong_way));
    memset(&hud_popups, 0, sizeof(hud_popups));
    memset(&hud_timer, 0, sizeof(hud_timer));
    memset(&hud_stats_packets, 0, sizeof(hud_stats_packets));
    memset(&hud_panel_packets, 0, sizeof(hud_panel_packets));
    memset(&hud_speed_packets, 0, sizeof(hud_speed_packets));
    memset(hud_backdrop, 0, sizeof(hud_backdrop));
    hud_health_flash_tick = 0u;
    memset(&hud_counter, 0, sizeof(hud_counter));
    hud_palette = hud_palette_defaults;
    cheats = cheats_defaults;
    memset(&hud_start, 0, sizeof(hud_start));
    memset(&finish_skull, 0, sizeof(finish_skull));
    memset(&race_fade, 0, sizeof(race_fade));
    memset(&league_session, 0, sizeof(league_session));
    memset(&league_progress, 0, sizeof(league_progress));
    memset(&high_scores, 0, sizeof(high_scores));
    unlocks = unlock_defaults;
    game_settings = settings_defaults;
    sound_menu = sound_menu_defaults;
    memset(&music, 0, sizeof(music));
    memset(pause_voice_levels, 0, sizeof(pause_voice_levels));
    memset(sound_voices, 0, sizeof(sound_voices));
    sound_next_voice = 0u;
    memset(&sound_reverb, 0, sizeof(sound_reverb));
    memset(sound_local, 0, sizeof(sound_local));
    sound_bank = sound_bank_defaults;
    sound_control = sound_control_defaults;
    memset(&sound_common_attributes, 0, sizeof(sound_common_attributes));
    memset(sound_spu_heap_records, 0, sizeof(sound_spu_heap_records));
    memset(sound_samples, 0, sizeof(sound_samples));
    memset(&sound_attributes, 0, sizeof(sound_attributes));
    game_selection = selection_defaults;
    race_config = race_config_defaults;
    race_options = race_options_defaults;
    memset(race_camera, 0, sizeof(race_camera));
    memset(&camera_scripts, 0, sizeof(camera_scripts));
    camera_intro_state.time = 0u;
    camera_intro_state.step = 31u;
    camera_intro_state.previous_time = 0u;
    race_camera[0].zoom_factor = 4096u;
    race_camera[0].look_angle = 2048u;
    race_camera[1].look_angle = 2048u;
    memset(camera_presets, 0, sizeof(camera_presets));
    race_flow = race_flow_defaults;
    memset(&race_clock, 0, sizeof(race_clock));
    memset(&resource_heap, 0, sizeof(resource_heap));
    memset(&resource_stream_heap, 0, sizeof(resource_stream_heap));
    memset(&replay, 0, sizeof(replay));
    memset(&frame_state, 0, sizeof(frame_state));
    frame_state.current = frame_state.buffers;
    frame_state.viewport_width = 320u;
    frame_state.viewport_height = 256u;
    frame_state.nominal_rate = 50u;
    memset(&menu_wave, 0, sizeof(menu_wave));
    memset(&menu_nav, 0, sizeof(menu_nav));
    memset(&menu_flow, 0, sizeof(menu_flow));
    memset(&menu_commands, 0, sizeof(menu_commands));
    memset(&menu_grid, 0, sizeof(menu_grid));
    memset(&menu_objects, 0, sizeof(menu_objects));
    memset(&menu_object_packets, 0, sizeof(menu_object_packets));
    memset(&selection_packets, 0, sizeof(selection_packets));
    memset(menu_last_sel, 0, sizeof(menu_last_sel));
    memset(&paint_packets, 0, sizeof(paint_packets));
    memset(&paint_gradient, 0, sizeof(paint_gradient));
    memset(&race_font, 0, sizeof(race_font));
    race_fonts = race_font_defaults;
    memset(&menu_font, 0, sizeof(menu_font));
    memset(&menu_fonts, 0, sizeof(menu_fonts));
    memset(&menu_font_palette, 0, sizeof(menu_font_palette));
    memset(&race_font_cache, 0, sizeof(race_font_cache));
    race_font_cache.font = 0xFFFFFFFFu;
    memset(&flare, 0, sizeof(flare));
    memset(&surface_effects, 0, sizeof(surface_effects));
    memset(&car_part_geometry, 0, sizeof(car_part_geometry));
    memset(vehicle_panel_packets, 0, sizeof(vehicle_panel_packets));
    memset(wheel_tiles, 0, sizeof(wheel_tiles));
    memset(wheel_packets, 0, sizeof(wheel_packets));
    memset(wheel_tread_packets, 0, sizeof(wheel_tread_packets));
    memset(wheel_tread_vertices, 0, sizeof(wheel_tread_vertices));
    memset(car_part_specs, 0, sizeof(car_part_specs));
    memset(&wheel_geometry, 0, sizeof(wheel_geometry));
    memset(&vehicle_bounds, 0, sizeof(vehicle_bounds));
    memset(vehicle_collision_points, 0, sizeof(vehicle_collision_points));
    memset(vehicle_effect_origins, 0, sizeof(vehicle_effect_origins));
    vehicle_clear_deformation();
    memset(damage_uv_rects, 0, sizeof(damage_uv_rects));
    memset(car_part_sounds, 0, sizeof(car_part_sounds));
    memset(&track_samples, 0, sizeof(track_samples));
    memset(vehicle_track, 0, sizeof(vehicle_track));
    memset(vehicle_contacts, 0, sizeof(vehicle_contacts));
    memset(vehicle_velocity, 0, sizeof(vehicle_velocity));
    memset(vehicle_position, 0, sizeof(vehicle_position));
    wheel_contact_offset = 0;
    memset(vehicle_damage, 0, sizeof(vehicle_damage));
    memset(&vehicle_damage_materials, 0, sizeof(vehicle_damage_materials));
    memset(&vehicle_destruction, 0, sizeof(vehicle_destruction));
    memset(race_roster, 0, sizeof(race_roster));
    memset(vehicle_appearance, 0, sizeof(vehicle_appearance));
    vehicle_palette_origin.x = 320u;
    vehicle_palette_origin.y = 240u;
    memset(vehicle_models, 0, sizeof(vehicle_models));
    memset(&vehicle_detail_pool, 0, sizeof(vehicle_detail_pool));
    vehicle_detail_pool.count = 5u;
    memset(&local_drive_spec, 0, sizeof(local_drive_spec));
    memset(&opponent_drive_spec, 0, sizeof(opponent_drive_spec));
    memset(vehicle_drive, 0, sizeof(vehicle_drive));
    memset(vehicle_motion, 0, sizeof(vehicle_motion));
    memset(vehicle_ground, 0, sizeof(vehicle_ground));
    memset(vehicle_orientation, 0, sizeof(vehicle_orientation));
    memset(vehicle_angles, 0, sizeof(vehicle_angles));
    memset(vehicle_angular_velocity, 0, sizeof(vehicle_angular_velocity));
    memset(&track_world, 0, sizeof(track_world));
    memset(&level_models, 0, sizeof(level_models));
    level_reset_water();
    effects_reset();
    debris_serial = 0u;
    memset(&level_info, 0, sizeof(level_info));
    memset(vehicle_light_zone, 0, sizeof(vehicle_light_zone));
    memset(fog_palette, 0, sizeof(fog_palette));
    memset(&track_grid_workspace, 0, sizeof(track_grid_workspace));
    memset(&scene_packets, 0, sizeof(scene_packets));
    memset(&geometry, 0, sizeof(geometry));
    memset(&projection_state, 0, sizeof(projection_state));
    projection_state.far_clip = 0x8000u;
    projection_state.distance = 0x100u;
    projection_state.center_x = 0xa0u;
    projection_state.center_y = 0x80u;
    projection_state.vertical_factor = 0xe10u;
    projection_state.horizontal_factor = 0x199au;
    projection_state.scale = 0x1000u;
    projection_state.coordinate_shift = 0x2u;
    memset(&race_input, 0, sizeof(race_input));
    memset(pad_inputs, 0, sizeof(pad_inputs));
    memset(pad_actuators, 0, sizeof(pad_actuators));
    memset(pad_packet_bytes, 0, sizeof(pad_packet_bytes));
    memcpy(vehicle_paints, vehicle_paint_defaults, sizeof(vehicle_paints));
    vehicle_decals[0] = 0u;
    vehicle_decals[1] = 1u;
    paint_edit = NULL;
    race_paints[0] = race_paints[1] = NULL;
    memset(player_names, 0, sizeof(player_names));
    memset(player_name_edits, 0, sizeof(player_name_edits));
    active_name_edit = NULL;
    pad_settings[0] = pad_settings_defaults[0];
    pad_settings[1] = pad_settings_defaults[1];
    pad_calibrated_type[0] = pad_calibrated_type[1] = 0;
    pad_vibration[0] = pad_vibration[1] = 1;
    if (!spu_bind_malloc_guest(&heap_binding))
    {
        xport_set_exit_code(2);
        return;
    }
    transfer_binding.address_shift = r_u32(0x8005FF98u) & 31u;
    if (!spu_bind_native_transfer_guest(&transfer_binding))
    {
        xport_set_exit_code(2);
        return;
    }
    psx_bios_init_user_heap(0x8008B438u, 0x0076CBC4u);
    psx_bios_bind_native_exec(dr_native_exec, NULL);
    psx_bios_bind_guest_callback_service(dr_guest_callback, NULL);
    psx_pad_bind_callbacks(pad_callbacks, sizeof(pad_callbacks) / sizeof(pad_callbacks[0]));
    /* Original card patch destinations derived from the active BIOS handlers */
    psx_bios_bind_card_patches(0x800582D8u, 0x80058348u, 0x8005835Cu, 0x6444u, 0x4D98u);
#if !defined(AP_WEB)
    /* Provide the CD API with an extracted stream before CdInit */
    dr_data_stream(&initial_stream, "PRES.XA");
#endif
    sub_80015E38();
}

uint32 fog_build_palette(const SVECTOR *far_input, const SVECTOR *color_input)
{
    FUNCTION_MARKER(0x80040640u, "SLUS_009.69");
    uint32 index;
    SVECTOR color, far_color;
    VECTOR interpolated;
    xport_gte_write_data(6u, r_u32(0x80065178u));
    for (index = 0u; index < 256u; ++index)
    {
        far_color.vx = far_input->vx;
        far_color.vy = far_input->vy;
        far_color.vz = far_input->vz;
        far_color.pad = 0;
        color.vx = color_input->vx;
        color.vy = color_input->vy;
        color.vz = color_input->vz;
        color.pad = 0;
        gte_intpl12(&color, &far_color, (sint32)(index << 4), &interpolated);
        fog_palette[index] = xport_gte_read_data(22u);
    }
    return 0u;
}

uint32 race_reset_scores(void)
{
    FUNCTION_MARKER(0x800152DCu, "SLUS_009.69");
    sint32 count = (sint32)race_config.vehicle_count, index = 0;
    uint32 tick;
    if (count <= 0)
        return 0x80066D14u;
    tick = race_clock.tick;
    do
    {
        RACE_STANDING *standing = &race_flow.standings[index];
        ++index;
        standing->points = 0;
        standing->pending_points = 0;
        standing->score_tick = tick;
    } while (index < count);
    return 0u;
}

uint32 sub_80019F30(void)
{
    uint32 result = race_config.split_active ? 60u : 120u;
    w_u32(0x80064CB0u, result);
    return result;
}

uint32 race_update_scores_and_shields(void)
{
    FUNCTION_MARKER(0x80015664u, "SLUS_009.69");
    uint32 result = race_config.vehicle_count;
    sint32 index = 0;
    if ((sint32)result < 0)
        return result;
    do
    {
        VEHICLE_DAMAGE *damage;
        if (index >= 16)
            return 1u;
        damage = &vehicle_damage[index];
        if ((sint32)race_config.last_local_player >= index)
        {
            RACE_STANDING *standing = &race_flow.standings[index];
            sint32 score = standing->points;
            sint32 pending = standing->pending_points;
            if (standing->finished)
            {
                if (pending > 0)
                {
                    score += pending;
                    pending = 0;
                }
            }
            else if (pending > 0 && standing->score_tick + 25u < race_clock.tick)
            {
                --pending;
                ++score;
            }
            if (pending < 0 && standing->score_tick + 50u < race_clock.tick)
                pending = 0;
            standing->points = (sint16)score;
            standing->pending_points = (sint16)pending;
        }
        if ((damage->flags & 64u) && damage->shield_until && race_clock.tick >= damage->shield_until)
            damage->flags &= 0xBFu;
        ++index;
        result = (uint32)((sint32)race_config.vehicle_count < index);
    } while (!result);
    return result;
}

/* Original GAME leaf returns without work */
void game_800AE17C(void)
{
}

void effects_advance_damage(void)
{
    FUNCTION_MARKER(0x800AEB4Cu, "GAME.BIN");
    sint32 player;
    for (player = 0; player < (sint32)race_config.vehicle_count; ++player)
    {
        sint32 value = race_effects.damage_stage[player];
        if (value && value < 3 && race_effects.damage_deadline[player] < race_clock.tick)
        {
            race_effects.damage_stage[player] = (sint8)(value + 1);
            race_effects.damage_deadline[player] = race_clock.tick + (race_config.last_local_player ? 3u : 7u);
        }
    }
}

#define R32(a) (*(uint32 *)psx_addr((a), 4u))
#define R16(a) (*(uint16 *)psx_addr((a), 2u))
#define R8(a) (*(uint8 *)psx_addr((a), 1u))

uint32 sub_8001E2E8(uint32 voice);

uint32 sub_8001CDBC(uint32 player, uint32 object, uint32 view)
{
    uint32 voice = player + 8u, offset = voice * 32u, sound, volume;
    if (vehicle_motion[(object - 0x80066D14u) / 952u].recovery_mode && vehicle_ground[(object - 0x80066D14u) / 952u].airborne_mask == 15u)
    {
        sub_8001E2E8(voice);
        sound_voices[voice].pitch = 0u;
        sound_voices[voice].gain = 0u;
        sound_local[player].loop_sound = 255u;
        return 255u;
    }
    sound = (uint32)(sint32)(sint8)R8(0x80059BACu + view);
    if ((uint32)sound_local[player].loop_sound != sound)
    {
        sound_local[player].loop_sound = (uint8)sound;
        if (sound == ~0u)
        {
            sub_8001E2E8(voice);
            sound_voices[voice].pitch = 0u;
            sound_voices[voice].gain = 0u;
        }
        else
            audio_play_sound(sound, voice, 4096u, 4096, vehicle_position[((object - 0x80066D14u) / 952u)], vehicle_velocity[((object - 0x80066D14u) / 952u)]);
    }
    volume = (uint32)((sint32)((uint32)vehicle_motion[(object - 0x80066D14u) / 952u].front_speed + (uint32)vehicle_motion[(object - 0x80066D14u) / 952u].rear_speed) >> 6);
    if ((sint32)volume < 0)
        volume = 0u - volume;
    if ((sint32)volume > 4096)
        volume = 4096u;
    sound_voices[voice].pitch = 4096u;
    sound_voices[voice].gain = volume;
    return 4096u;
}

uint32 sub_8001D070(uint32 classification, uint32 strength, uint32 player)
{
    uint32 voice = player + 4u, offset = voice * 32u;
    sint32 third, volume, frequency, sound;
    if ((sint32)race_config.last_local_player < (sint32)player)
        return 1u;
    third = (sint32)strength / 3;
    volume = third < 0 ? 0 : (third > 4096 ? 4096 : third);
    frequency = volume <= 0 ? 4096 : third;
    if (frequency < 3072)
        frequency = 3072;
    else if (frequency > 4096)
        frequency = 4096;
    sound = (sint8)r_u8(0x80059BD0u + classification);
    if (sound != (sint16)sound_voices[voice].sound)
    {
        if (sound != -1)
            audio_play_sound((uint32)sound, voice, (uint32)volume, (uint32)frequency, vehicle_position[player], vehicle_velocity[player]);
        else
        {
            sound_voices[voice].sound = 0xFFFFu;
            sub_8001E2E8(voice);
        }
    }
    sound_voices[voice].gain = (uint32)volume;
    sound_voices[voice].pitch = (uint32)frequency;
    return offset;
}
