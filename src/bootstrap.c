#include "game.h"
#include <string.h>

void startup(void)
{
    race_results.points_step = 50;
    race_results.qualified = 1;
    race_results.reset_confirm = 1;
    race_results.confirm_choice = 1;
    card_dialog.width = 512;
    card_dialog.reset_choice = 1;
    card_dialog.choice = 1;
    hud_palette = hud_palette_defaults;
    cheats = cheats_defaults;
    unlocks = unlock_defaults;
    game_settings = settings_defaults;
    sound_menu = sound_menu_defaults;
    sound_bank = sound_bank_defaults;
    sound_control = sound_control_defaults;
    game_selection = selection_defaults;
    race_config = race_config_defaults;
    race_options = race_options_defaults;
    camera_intro_state.step = 31;
    race_camera[0].zoom_factor = 4096;
    race_camera[0].look_angle = 2048;
    race_camera[1].look_angle = 2048;
    race_flow = race_flow_defaults;
    frame_state.current = frame_state.buffers;
    frame_state.viewport_width = 320;
    frame_state.viewport_height = 256;
    frame_state.nominal_rate = 50;
    menu_session.attract_ticks = 1800;
    menu_session.show_results_background = 1;
    menu_session.unlock_notice = 0xFFFFFFFF;
    menu_session.input_enabled = 1;
    race_fonts = race_font_defaults;
    race_font_cache.font = 0xFFFFFFFF;
    vehicle_palette_origin.x = 320;
    vehicle_palette_origin.y = 240;
    vehicle_detail_pool.count = 5;
    scene_packets.subdivision_threshold = 19200;
    projection_state.far_clip = 0x8000;
    projection_state.distance = 0x100;
    projection_state.center_x = 0xa0;
    projection_state.center_y = 0x80;
    projection_state.vertical_factor = 0xe10;
    projection_state.horizontal_factor = 0x199a;
    projection_state.scale = 0x1000;
    projection_state.coordinate_shift = 0x2;
    memcpy(vehicle_paints, vehicle_paint_defaults, sizeof(vehicle_paints));
    vehicle_decals[1] = 1;
    pad_settings[0] = pad_settings_defaults[0];
    pad_settings[1] = pad_settings_defaults[1];
    pad_vibration[0] = pad_vibration[1] = 1;
    psx_bios_init_user_heap(0x8008B438, 0x0076CBC4);
    game_main_loop();
}

void race_reset_scores(void)
{
    FUNCTION_MARKER(0x800152DC, "SLUS_009.69");
    sint32 count = race_config.vehicle_count, index = 0;
    uint32 tick;
    if (count <= 0)
        return;
    tick = race_clock.tick;
    do
    {
        RACE_STANDING *standing = &race_flow.standings[index];
        ++index;
        standing->points = 0;
        standing->pending_points = 0;
        standing->score_tick = tick;
    } while (index < count);
}

uint32 race_update_scores_and_shields(void)
{
    FUNCTION_MARKER(0x80015664, "SLUS_009.69");
    uint32 result = race_config.vehicle_count;
    sint32 index = 0;
    if ((sint32)result < 0)
        return result;
    do
    {
        VEHICLE_DAMAGE *damage;
        if (index >= 16)
            return 1;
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
            else if (pending > 0 && standing->score_tick + 25 < race_clock.tick)
            {
                --pending;
                ++score;
            }
            if (pending < 0 && standing->score_tick + 50 < race_clock.tick)
                pending = 0;
            standing->points = (sint16)score;
            standing->pending_points = (sint16)pending;
        }
        if (damage->flags & 64 && damage->shield_until && race_clock.tick >= damage->shield_until)
            damage->flags &= 0xBF;
        ++index;
        result = (sint32)race_config.vehicle_count < index;
    } while (!result);
    return result;
}

void effects_advance_damage(void)
{
    FUNCTION_MARKER(0x800AEB4C, "GAME.BIN");
    sint32 player;
    for (player = 0; player < (sint32)race_config.vehicle_count; ++player)
    {
        sint32 value = race_effects.damage_stage[player];
        if (value && value < 3 && race_effects.damage_deadline[player] < race_clock.tick)
        {
            race_effects.damage_stage[player] = (sint8)(value + 1);
            race_effects.damage_deadline[player] = race_clock.tick + (race_config.last_local_player ? 3 : 7);
        }
    }
}
