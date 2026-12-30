#include "psx.h"
#include "xport.h"
#include "game.h"
#include "psx_spu.h"
#include <string.h>
#include <stdlib.h>

static uint32 audio_init(void);

static const char *const track_loading_images[15] = {
    "FRONTEND\\LOADING\\USS.TIM",
    "FRONTEND\\LOADING\\RED.TIM",
    "FRONTEND\\LOADING\\MOTOR.TIM",
    "FRONTEND\\LOADING\\PIT.TIM",
    "FRONTEND\\LOADING\\MELT.TIM",
    "FRONTEND\\LOADING\\CHEM.TIM",
    "FRONTEND\\LOADING\\LYON.TIM",
    "FRONTEND\\LOADING\\GRASSY.TIM",
    "FRONTEND\\LOADING\\SAN.TIM",
    "FRONTEND\\LOADING\\H.TIM",
    "FRONTEND\\LOADING\\PARK.TIM",
    "FRONTEND\\LOADING\\CHEM.TIM",
    "FRONTEND\\LOADING\\JUNK.TIM",
    "FRONTEND\\LOADING\\KART.TIM",
    "FRONTEND\\LOADING\\PELTON.TIM",
};

static const uint8 track_environment[30] = {1, 3, 1, 1, 1, 1, 3, 1, 3, 1, 1, 3, 1, 1, 1, 3, 3, 1, 1, 1, 1, 2, 1, 3, 1, 1, 3, 1, 1, 1};

const uint32 xport_gpu_graph_type_address = 0;
const uint32 xport_cd_ready_callback_address = 0;
const uint32 xport_cd_sync_callback_address = 0;
const uint32 xport_cd_status_address = 0;
const uint32 xport_cd_setloc_table_address = 0;

void xport_main(void)
{
    online_init();
    startup();
}

uint32 _bu_init(void);

void game_main_loop(void)
{
    FUNCTION_MARKER(0x80015E38, "SLUS_009.69");
    psx_bios_init_kernel_heap(0xA000E800, 0x1000);
    if (psx_bios_init_interrupt_queues())
    {
        psx_bios_init_rcnt(0);
        psx_bios_init_default_interrupts(3);
        /* 28 times 0x801ffff0 wraps to a request larger than the kernel heap */
        psx_bios_kernel_malloc(0x037FFE40);
    }
    ResetCallback();
#if !defined(AP_WEB)
    sint32 mounted = cd_mount_stream_file("DATA/PRES.XA");
    XASSERT(mounted);
    CdInit();
    if (!online_quick())
    {
        (void)xport_fmv_play("DATA/INTRO.STR");
        (void)xport_fmv_play_range("DATA/TATOU.STR", 86u, 0);
        (void)xport_fmv_play_range("DATA/PIT.STR", 403u, 0);
    }
#endif
    ResetGraph(0);
    SetGraphDebug(0);
    DrawSync(0);
    InitGeom();
    audio_init();
    SetDispMask(0);
    PSX_RECT vram = {0, 0, 1024, 512};
    ClearImage(&vram, 0, 0, 0);
    data_catalog_load();
    loading_screen_show("PRES\\LEGAL.TIM");
    audio_load_main_bank();
    for (;;)
    {
        uint32 level, inverted, setting, demo_mode;
        if (menu_session.skip_menu == 0)
        {
            memset(&menu_font, 0, sizeof(menu_font));
            menu_fonts = menu_font_defaults;
            menu_font_palette = menu_font_palette_defaults;
            memset(&paint_packets, 0, sizeof(paint_packets));
            memset(&menu_wave, 0, sizeof(menu_wave));
            memset(&menu_nav, 0, sizeof(menu_nav));
            memset(&menu_flow, 0, sizeof(menu_flow));
            menu_flow.paint_mode = PAINT_NAVIGATION;
            memset(&menu_commands, 0, sizeof(menu_commands));
            memset(&menu_grid, 0, sizeof(menu_grid));
            memset(&menu_objects, 0, sizeof(menu_objects));
            if (menu_session.records_initialized == 0)
            {
                records_init_defaults();
                menu_session.records_initialized = 1;
            }
            menu_enter();
        }
        if (menu_session.credits_requested != 0)
        {
            menu_session.credits_requested = 0;
#if !defined(AP_WEB)
            (void)xport_fmv_play_range("DATA/CREDIT.STR", 1050u, 0);
#endif
        }
        else
        {
            music_fade_out();
            race_input = race_input_defaults;
            memset(&pause_screen, 0, sizeof(pause_screen));
            memset(&hud_wrong_way, 0, sizeof(hud_wrong_way));
            memset(&hud_popups, 0, sizeof(hud_popups));
            memset(&hud_timer, 0, sizeof(hud_timer));
            memset(&hud_stats_packets, 0, sizeof(hud_stats_packets));
            memset(&hud_panel_packets, 0, sizeof(hud_panel_packets));
            memset(&hud_speed_packets, 0, sizeof(hud_speed_packets));
            memset(hud_backdrop, 0, sizeof(hud_backdrop));
            memset(hud_counter.digit, 0, sizeof(hud_counter.digit));
            memset(&hud_palette.normal, 0, sizeof(hud_palette.normal));
            memset(&hud_palette.filtered, 0, sizeof(hud_palette.filtered));
            hud_start = hud_start_defaults;
            memset(&flare, 0, sizeof(flare));
            memset(surface_effects.emitter, 0, sizeof(surface_effects.emitter));
            surface_effects.next_slot = 0;
            wheel_contact_offset = 0;
            memset(&track_samples, 0, sizeof(track_samples));
            memset(&level_models, 0, sizeof(level_models));
            level_reset_water();
            effects_reset();
            level = race_config.selected_track + 1;
            inverted = (game_selection.player_count ^ 1) != 0;
            setting = game_settings.split_vertical;
            demo_mode = race_flow.attract_active;
            race_config.requested_level = level;
            race_config.level = level;
            race_config.split_active = inverted;
            race_config.last_local_player = inverted;
            race_config.split_vertical = setting;
            if (demo_mode != 0)
            {
                uint32 random;
                replay.attract_marker = 1;
                random = randPSX();
                race_config.requested_level = track_attract_levels[random - ((uint32)(((uint64)random * 0xCCCCCCCD) >> 32) >> 3) * 10];
                race_config.level = race_config.requested_level;
                random = randPSX();
                race_config.primary_vehicle = (sint32)random % 8;
                race_config.split_active = 0;
                game_selection.player_count = 1;
                race_config.last_local_player = 0;
            }
            XASSERT(race_config.level && race_config.level <= 30);
            race_config.environment_variant = track_environment[race_config.level - 1];
            do
            {
                loading_screen_show(track_loading_images[(race_config.level - 1) % 15]);
                race_apply_options();
                race_flow.replay_active = 0;
                race_prepare();
                loading_screen_clear();
                race_run();
            } while (race_flow.replay_requested == 1 || race_flow.repeat_requested == 1);
            online_end();
            race_flow.attract_active = 0;
        }
        loading_screen_show("PRES\\LOADING.TIM");
    }
}

void card_events_init(void)
{
    FUNCTION_MARKER(0x800237D8, "SLUS_009.69");
    ChangeClearPAD(0);
    xport_bios_enter_critical();
    xport_bios_init_card(0);
    xport_bios_exit_critical();
    xport_bios_enter_critical();
    xport_bios_start_card();
    ChangeClearPAD(0);
    xport_bios_exit_critical();
    ChangeClearPAD(0);
    _bu_init();
    xport_bios_enter_critical();
    static const uint32 spec[4] = {4, 0x8000, 0x100, 0x2000};
    uint32 i;
    for (i = 0; i < 4; ++i)
    {
        card_dialog.software_event[i] = OpenEventPSX(0xF4000001, spec[i], 0x2000, 0);
    }
    for (i = 0; i < 4; ++i)
    {
        card_dialog.hardware_event[i] = OpenEventPSX(0xF0000011, spec[i], 0x2000, 0);
    }
    for (i = 0; i < 4; ++i)
    {
        EnableEventPSX(card_dialog.software_event[i]);
    }
    for (i = 0; i < 4; ++i)
    {
        EnableEventPSX(card_dialog.hardware_event[i]);
    }
    xport_bios_exit_critical();
    pads_init();
}

uint32 _SpuInit(uint32 mode);

static uint32 audio_init(void)
{
    FUNCTION_MARKER(0x8001E13C, "SLUS_009.69");
    uint32 initialized = sound_control.initialized;
    uint32 volume_word = sound_control.boot_mix_word;
    CdlATV volume;
    volume.val0 = (uint8)volume_word;
    volume.val1 = (uint8)(volume_word >> 8);
    volume.val2 = (uint8)(volume_word >> 16);
    volume.val3 = (uint8)(volume_word >> 24);
    if (initialized != 0)
        return initialized;
    sound_control.initialized = 1;
    _SpuInit(0);
    SpuInitMalloc(0x30, (char *)sound_spu_heap_records);
    sound_common_attributes.mvol.left = 0x3FFC;
    sound_common_attributes.mvol.right = 0x3FFC;
    sound_common_attributes.mask = 3;
    SpuSetCommonAttr(&sound_common_attributes);
    audio_init_reverb();
    CdMix(&volume);
    return 0;
}
