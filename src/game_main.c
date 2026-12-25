#include "psx.h"
#include "xport.h"
#include "draft_signatures.h"
#include "psx_spu.h"
#include <string.h>

/* Original ResetGraph and SetGraphDebug share this graph type byte */
const uint32 xport_gpu_graph_type_address = 0x8005CC28u;

void dr_startup(void);

void xport_main(void)
{
    dr_startup();
}

#include <stdlib.h>
uint32 xport_missing_cd_sync_guest_callback(uint32 guest_callback);
sint32 CD_getsector(uint32 guest_destination, uint32 words);
uint32 ChangeClearPAD(uint32 mode);
uint32 _copy_memcard_patch(void);
uint32 _patch_card(void);
uint32 _patch_card2(void);
uint32 _SpuDataCallback(uint32 guest_callback);
uint32 _bu_init(void);
sint32 CdReset(sint32 mode);
sint32 CdControlBPSX(uint8 command, uint8 *parameter, uint8 *result);
sint32 CdRead(sint32 count, uint32 *destination, sint32 mode);
sint32 CdReadSync(sint32 mode, uint8 *result);
sint32 StopCallback(void);
sint32 Exec(uint32 guest_header, uint32 argc, uint32 argv);
uint32 ReadInitPadFlag(void);
sint32 sub_80047C94(uint32 first, uint32 second, uint32 third);
sint32 CdInit(void);
sint32 randPSX(void);
sint32 sub_8004BA44(uint32 position);
uint32 sub_800511F0(void);
sint32 sub_80023968(void);
void sub_8004E1A4(void);
void sub_8004DB74(uint32 mode);
void sub_8004DBE0(void);
sint32 sub_800535C8(void);
void sub_80015E38(void);
uint32 sub_80041C3C(uint32 path, uint32 destination, uint32 capacity);
uint32 sub_8002BC5C(uint32 movie_path);
uint32 sub_800237D8(void);
sint32 sub_8004B8BC(uint32 destination, uint32 words);
void sub_800437BC(void);
void sub_80047254(void);
sint32 sub_800582C8(sint32 mode);
sint32 sub_800584A8(void);
uint32 audio_init(void);
void sub_8002B88C(uint32 buffer, uint32 path);
void sub_8003BC14(void);
void sub_8003AAFC(uint32 value);
void sub_8001E320(uint32 value);
uint32 sub_8004225C(const char *path, uint32 buffer, uint32 capacity);
void dr_overlay_call(uint32 entry);
uint32 sub_8001DE6C();
uint32 sub_80014BC4();
uint32 pads_init(void);

sint32 sub_8004BA44(uint32 position)
{
    FUNCTION_MARKER(0x8004BA44u, "SLUS_009.69");
    uint32 minute = r_u8(position);
    uint32 second = r_u8(position + 1u);
    uint32 frame = r_u8(position + 2u);
    minute = 10u * (minute >> 4) + (minute & 15u);
    second = 10u * (second >> 4) + (second & 15u);
    frame = 10u * (frame >> 4) + (frame & 15u);
    return (sint32)(75u * (60u * minute + second) + frame - 150u);
}

uint32 sub_800511F0(void)
{
    FUNCTION_MARKER(0x800511F0u, "SLUS_009.69");
    uint32 previous = xport_missing_cd_sync_guest_callback(r_u32(0x8005F340u));
    w_u32(0x8005F33Cu, 0u);
    return previous;
}

sint32 sub_80023968(void)
{
    FUNCTION_MARKER(0x80023968u, "SLUS_009.69");
    CloseEventPSX(r_u32(0x800652FCu));
    CloseEventPSX(r_u32(0x80065300u));
    CloseEventPSX(r_u32(0x80065304u));
    CloseEventPSX(r_u32(0x80065308u));
    CloseEventPSX(r_u32(0x8006530Cu));
    CloseEventPSX(r_u32(0x80065310u));
    CloseEventPSX(r_u32(0x80065314u));
    return CloseEventPSX(r_u32(0x80065318u));
}

void sub_8004E1A4(void)
{
    FUNCTION_MARKER(0x8004E1A4u, "SLUS_009.69");
    if (r_u32(0x8005FF60u) == 1u)
    {
        w_u32(0x8005FF60u, 0u);
        sub_80047254();
        w_u32(0x8005FFA8u, 0u);
        w_u32(0x8005FFACu, 0u);
        _SpuDataCallback(0u);
        CloseEventPSX(r_u32(0x8005FEF8u));
        DisableEventPSX(r_u32(0x8005FEF8u));
        sub_800437BC();
    }
}

void sub_8004DB74(uint32 mode)
{
    FUNCTION_MARKER(0x8004DB74u, "SLUS_009.69");
    ChangeClearPAD(0u);
    sub_80047254();
    if (ReadInitPadFlag() == 0u)
        mode = 0u;
    sub_800582C8(mode);
    _copy_memcard_patch();
    _patch_card();
    _patch_card2();
    sub_800437BC();
}

void sub_8004DBE0(void)
{
    FUNCTION_MARKER(0x8004DBE0u, "SLUS_009.69");
    sub_80047254();
    sub_800584A8();
    ChangeClearPAD(0u);
    sub_800437BC();
}

sint32 sub_800535C8(void)
{
    FUNCTION_MARKER(0x800535C8u, "SLUS_009.69");
    uint8 result_bytes[8];
    uint32 interrupt_code, count, error = 0u, i;
    w_u8(r_u32(0x8005FE94u), 1u);
    uint32 interrupt_register = r_u32(0x8005FEA0u);
    interrupt_code = r_u8(interrupt_register) & 7u;
    if (interrupt_code == 0u)
        return 0;
    while (interrupt_code != (r_u8(interrupt_register) & 7u))
        interrupt_code = r_u8(interrupt_register) & 7u;
    count = 0u;
    do
    {
        if ((r_u8(r_u32(0x8005FE94u)) & 0x20u) == 0u)
            break;
        result_bytes[count++] = r_u8(r_u32(0x8005FE98u));
    } while (count < 8u);
    for (i = count; i < 8u; ++i)
        result_bytes[i] = 0u;
    w_u8(r_u32(0x8005FE94u), 1u);
    w_u8(r_u32(0x8005FEA0u), 7u);
    w_u8(r_u32(0x8005FE9Cu), 7u);
    if (interrupt_code != 3u || r_u32(0x8005FD94u + 4u * r_u8(0x8005FBEDu)) != 0u)
    {
        if ((r_u32(0x8005FBDCu) & 0x10u) == 0u && (result_bytes[0] & 0x10u) != 0u)
            w_u32(0x8005FBE4u, r_u32(0x8005FBE4u) + 1u);
        error = result_bytes[0] & 0x1Du;
        w_u32(0x8005FBDCu, result_bytes[0]);
        w_u32(0x8005FBE0u, result_bytes[1]);
    }
    if (interrupt_code == 5u && (sint32)r_u32(0x8005FBD8u) > 0)
    {
        draft_agent1_missing_diagnostic((const char *)psx_addr(0x80012AC4u, 1u));
        if ((sint32)r_u32(0x8005FBD8u) > 0)
        {
            uint32 command_index = r_u8(0x8005FBEDu);
            uint32 status_word = r_u32(0x8005FBDCu);
            uint32 detail_word = r_u32(0x8005FBE0u);
            uint32 command_name = r_u32(0x8005FBF4u + 4u * command_index);
            draft_agent1_missing_diagnostic((const char *)psx_addr(0x80012AD0u, 1u), (const char *)psx_addr(command_name, 1u), status_word, detail_word);
        }
    }
    switch (interrupt_code)
    {
        case 1:
            if (error != 0u && count == 1u)
                error = 0u;
            w_u8(0x8005FEADu, error != 0u ? 5u : 1u);
            for (i = 0u; i < 8u; ++i)
                w_u8(0x8008B36Cu + i, result_bytes[i]);
            w_u8(r_u32(0x8005FE94u), 0u);
            w_u8(r_u32(0x8005FEA0u), 0u);
            return 4;
        case 2:
            w_u8(0x8005FEACu, error != 0u ? 5u : 2u);
            for (i = 0u; i < 8u; ++i)
                w_u8(0x8008B364u + i, result_bytes[i]);
            return 2;
        case 3:
            if (error != 0u)
            {
                w_u8(0x8005FEACu, 5u);
                for (i = 0u; i < 8u; ++i)
                    w_u8(0x8008B364u + i, result_bytes[i]);
                return 2;
            }
            if (r_u32(0x8005FC94u + 4u * r_u8(0x8005FBEDu)) != 0u)
            {
                w_u8(0x8005FEACu, 3u);
                for (i = 0u; i < 8u; ++i)
                    w_u8(0x8008B364u + i, result_bytes[i]);
                return 1;
            }
            w_u8(0x8005FEACu, 2u);
            for (i = 0u; i < 8u; ++i)
                w_u8(0x8008B364u + i, result_bytes[i]);
            return 2;
        case 4:
            w_u8(0x8005FEAEu, 4u);
            w_u8(0x8005FEADu, r_u8(0x8005FEAEu));
            for (i = 0u; i < 8u; ++i)
                w_u8(0x8008B374u + i, result_bytes[i]);
            for (i = 0u; i < 8u; ++i)
                w_u8(0x8008B36Cu + i, result_bytes[i]);
            return 4;
        case 5:
            w_u8(0x8005FEADu, 5u);
            w_u8(0x8005FEACu, r_u8(0x8005FEADu));
            for (i = 0u; i < 8u; ++i)
                w_u8(0x8008B364u + i, result_bytes[i]);
            for (i = 0u; i < 8u; ++i)
                w_u8(0x8008B36Cu + i, result_bytes[i]);
            return 6;
        default:
            draft_agent1_missing_diagnostic("%s\n", (const char *)psx_addr(0x80012AECu, 1u));
            draft_agent1_missing_diagnostic((const char *)psx_addr(0x80012B00u, 1u), interrupt_code);
            return 0;
    }
}

void sub_80015E38(void)
{
    FUNCTION_MARKER(0x80015E38u, "SLUS_009.69");
    if (r_u32(0x8005E7F4u) == 0u)
        w_u32(0x8005E7F4u, 1u);
    sub_80047C94(0x801FFFF0u, 16u, 16u);
    ResetCallback();
#if !defined(AP_WEB)
    CdInit();
#endif
    sub_8002BC5C(0x800597C4u);
    ResetGraph(0);
    SetGraphDebug(0);
    DrawSync(0);
    InitGeom();
    audio_init();
    SetDispMask(0);
    ClearImage((PSX_RECT *)psx_addr(0x80064C28u, sizeof(PSX_RECT)), 0u, 0u, 0u);
    w_u32(0x80065238u, 0x800C8D28u);
    data_catalog_load();
    sub_8002B88C(r_u32(0x80065238u), 0x800102ACu);
    sub_8002B6CC();
    audio_load_main_bank();
    sub_8003BC14();
    sub_8003AAFC(1u);
    sub_8001E320(0x1000u);
    race_config.selection_ready = 0u;
    for (;;)
    {
        uint32 level, inverted, setting, demo_mode;
        if (r_u32(0x80064C20u) == 0u)
        {
            sub_8004225C((const char *)psx_addr(0x800102BCu, 1u), r_u32(0x80010004u), 0x64000u);
            memset(&menu_font, 0, sizeof(menu_font));
            menu_fonts = menu_font_defaults;
            menu_font_palette = menu_font_palette_defaults;
            memset(&paint_packets, 0, sizeof(paint_packets));
            memset(&menu_wave, 0, sizeof(menu_wave));
            memset(&menu_nav, 0, sizeof(menu_nav));
            memset(&menu_flow, 0, sizeof(menu_flow));
            memset(&menu_commands, 0, sizeof(menu_commands));
            memset(&menu_grid, 0, sizeof(menu_grid));
            memset(&menu_objects, 0, sizeof(menu_objects));
            if (r_u32(0x80064B64u) == 0u)
            {
                dr_overlay_call(0x8008FD38u);
                w_u32(0x80064B64u, 1u);
            }
            dr_overlay_call(0x80092410u);
        }
        if (r_u32(0x80064BE8u) != 0u)
        {
            w_u32(0x80064BE8u, 0u);
            sub_8002BC5C(0x800598E0u);
        }
        else
        {
            sub_8001DE6C();
            sub_8004225C((const char *)psx_addr(0x800102C8u, 1u), r_u32(0x80010000u), 0x7D000u);
            race_input = race_input_defaults;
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
            memset(hud_counter.digit, 0, sizeof(hud_counter.digit));
            memset(&hud_palette.normal, 0, sizeof(hud_palette.normal));
            memset(&hud_palette.filtered, 0, sizeof(hud_palette.filtered));
            hud_start = hud_start_defaults;
            race_clock.elapsed = 0u;
            memset(&flare, 0, sizeof(flare));
            memset(surface_effects.emitter, 0, sizeof(surface_effects.emitter));
            surface_effects.next_slot = 0u;
            wheel_contact_offset = 0;
            memset(&track_samples, 0, sizeof(track_samples));
            memset(&level_models, 0, sizeof(level_models));
            level_reset_water();
            effects_reset();
            level = race_config.selected_track + 1u;
            inverted = (game_selection.player_count ^ 1u) != 0u;
            setting = game_settings.split_vertical;
            demo_mode = race_flow.attract_active;
            race_config.requested_level = level;
            race_config.level = level;
            race_config.split_active = inverted;
            race_config.last_local_player = inverted;
            race_config.split_vertical = setting;
            if (demo_mode != 0u)
            {
                uint32 random, quotient, index;
                replay.attract_marker = 1u;
                random = randPSX();
                quotient = (uint32)(((uint64)random * 0xCCCCCCCDu) >> 32) >> 3;
                index = track_attract_levels[random - quotient * 10u];
                race_config.requested_level = index;
                race_config.level = index;
                random = randPSX();
                race_config.primary_vehicle = (uint32)((sint32)random % 8);
                race_config.split_active = 0u;
                game_selection.player_count = 1u;
                race_config.last_local_player = 0u;
            }
            race_config.environment_variant = r_u8(0x800599FBu + race_config.level);
            do
            {
                uint32 selection = (uint32)((sint32)(race_config.level - 1u) % 15);
                uint32 loading_buffer = r_u32(0x80065238u);
                uint32 loading_path = r_u32(0x800596FCu + (selection << 2));
                sub_8002B88C(loading_buffer, loading_path);
                sub_8002B6CC();
                race_config.reset_words[1] = 0u;
                race_apply_options();
                race_config.reset_words[0] = 0u;
                race_flow.replay_active = 0u;
                sub_80014BC4();
                w_u32(0x80064B58u, 0u);
                sub_8002B840();
                race_run();
            } while (race_flow.replay_requested == 1u || race_flow.repeat_requested == 1u);
            race_flow.attract_active = 0u;
        }
        sub_8002B88C(r_u32(0x80065238u), 0x800102D4u);
        sub_8002B6CC();
    }
}

uint32 sub_80041C3C(uint32 path, uint32 destination, uint32 capacity)
{
    FUNCTION_MARKER(0x80041C3Cu, "SLUS_009.69");
    return data_file_read((const char *)psx_addr(path, 1u), psx_addr(destination, capacity), capacity);
}

uint32 sub_800237D8(void)
{
    FUNCTION_MARKER(0x800237D8u, "SLUS_009.69");
    sub_8004DB74(0u);
    sub_8004DBE0();
    ChangeClearPAD(0u);
    _bu_init();
    sub_80047254();
    w_u32(0x800652FCu, OpenEventPSX(0xF4000001u, 4u, 0x2000u, 0u));
    w_u32(0x80065300u, OpenEventPSX(0xF4000001u, 0x8000u, 0x2000u, 0u));
    w_u32(0x80065304u, OpenEventPSX(0xF4000001u, 0x100u, 0x2000u, 0u));
    w_u32(0x80065308u, OpenEventPSX(0xF4000001u, 0x2000u, 0x2000u, 0u));
    w_u32(0x8006530Cu, OpenEventPSX(0xF0000011u, 4u, 0x2000u, 0u));
    w_u32(0x80065310u, OpenEventPSX(0xF0000011u, 0x8000u, 0x2000u, 0u));
    w_u32(0x80065314u, OpenEventPSX(0xF0000011u, 0x100u, 0x2000u, 0u));
    uint32 last_event = OpenEventPSX(0xF0000011u, 0x2000u, 0x2000u, 0u);
    uint32 first_event = r_u32(0x800652FCu);
    w_u32(0x80065318u, last_event);
    EnableEventPSX(first_event);
    EnableEventPSX(r_u32(0x80065300u));
    EnableEventPSX(r_u32(0x80065304u));
    EnableEventPSX(r_u32(0x80065308u));
    EnableEventPSX(r_u32(0x8006530Cu));
    EnableEventPSX(r_u32(0x80065310u));
    EnableEventPSX(r_u32(0x80065314u));
    EnableEventPSX(r_u32(0x80065318u));
    sub_800437BC();
    return pads_init();
}

sint32 sub_8004B8BC(uint32 destination, uint32 words)
{
    FUNCTION_MARKER(0x8004B8BCu, "SLUS_009.69");
    return CD_getsector(destination, words) == 0;
}

void sub_800437BC(void)
{
    FUNCTION_MARKER(0x800437BCu, "SLUS_009.69");
    xport_bios_exit_critical();
}

void sub_80047254(void)
{
    FUNCTION_MARKER(0x80047254u, "SLUS_009.69");
    xport_bios_enter_critical();
}

sint32 sub_800582C8(sint32 mode)
{
    FUNCTION_MARKER(0x800582C8u, "SLUS_009.69");
    return (sint32)xport_bios_init_card((uint32)mode);
}

sint32 sub_800584A8(void)
{
    FUNCTION_MARKER(0x800584A8u, "SLUS_009.69");
    return (sint32)xport_bios_start_card();
}

uint32 pads_init(void);
uint32 sub_80056C54(void);
uint32 audio_init(void);
uint32 sub_8004B294(void);
sint32 sub_8001FE94(void);
uint32 sub_80058C38(uint32 owner);
uint32 sub_8004B89C(const uint8 *volume);
void sub_8002B88C(uint32 buffer, uint32 path);
uint32 frame_set_display_mode(uint32 mode);
uint32 sub_8004F3B0(void);
uint32 projection_set_center(uint32 x, uint32 y, uint32 incoming_v0);
void sub_8004FACC(uint32 x, uint32 y);
uint32 projection_update_frustum(void);
uint32 sub_8003B674(uint32 remainder);
uint32 frame_select_next_buffer(void);
void xport_missing_pad_cleanup_callback(uint32 target, uint32 owner);
void xport_missing_guest_sprintf_format(char *destination, uint32 format_address);
uint32 xport_missing_pad_owner_callback(uint32 target, uint32 owner);
void xport_mips_break(uint32 code);

uint32 SysEnqIntRP(uint32 priority, uint32 node);
uint32 ChangeClearRCnt(uint32 counter, uint32 mode);
uint32 sub_80057160(uint32 owner, sint32 value);
uint32 sub_8004F39C(uint32 value);
uint32 frame_submit_environment(void);
uint32 sub_8004225C(const char *path, uint32 buffer, uint32 capacity);
uint32 _SpuInit(uint32 mode);
sint32 CD_vol(CdlATV *volume);
void SpuSetReverbDepth(SpuReverbAttr *attr);
sint32 SpuReserveReverbWorkArea(sint32 mode);
sint32 CdReset(sint32 mode);
sint32 CdControlBPSX(uint8 command, uint8 *parameter, uint8 *result);
sint32 CdRead(sint32 count, uint32 *destination, sint32 mode);
sint32 CdReadSync(sint32 mode, uint8 *result);



uint32 sub_80056C54(void)
{
    FUNCTION_MARKER(0x80056C54u, "SLUS_009.69");
    uint32 interrupt_control;
    uint32 record;
    uint32 callback;
    w_u32(0x800605A0u, 0u);
    sub_80047254();
    SysDeqIntRP(2u, 0x8008B3ACu);
    SysEnqIntRP(2u, 0x8008B3ACu);
    interrupt_control = r_u32(0x800605C8u);
    w_u32(interrupt_control, 0xFFFFFFFEu);
    w_u32(interrupt_control + 4u, r_u32(interrupt_control + 4u) | 1u);
    ChangeClearRCnt(3u, 0u);
    sub_800437BC();
    record = r_u32(0x8006059Cu);
    callback = r_u32(0x8006056Cu);
    xport_missing_pad_cleanup_callback(callback, record);
    record = r_u32(0x8006059Cu);
    callback = r_u32(0x8006056Cu);
    xport_missing_pad_cleanup_callback(callback, record + 0xF0u);
    w_u32(0x8008B3C0u, 0u);
    w_u32(0x8008B3BCu, 0u);
    w_u32(0x800605A0u, 1u);
    return 1u;
}

uint32 audio_init(void)
{
    FUNCTION_MARKER(0x8001E13Cu, "SLUS_009.69");
    uint32 initialized = sound_control.initialized;
    uint32 volume_word = sound_control.boot_mix_word;
    uint8 volume[4];
    uint32 voice;
    volume[0] = (uint8)volume_word;
    volume[1] = (uint8)(volume_word >> 8);
    volume[2] = (uint8)(volume_word >> 16);
    volume[3] = (uint8)(volume_word >> 24);
    if (initialized != 0u)
        return initialized;
    sound_control.initialized = 1u;
    sub_8004B294();
    SpuInitMalloc(0x30, (char *)sound_spu_heap_records);
    sound_common_attributes.mvol.left = 0x3FFC;
    sound_common_attributes.mvol.right = 0x3FFC;
    sound_common_attributes.mask = 3u;
    SpuSetCommonAttr(&sound_common_attributes);
    sub_8001FE94();
    sub_8004B89C(volume);
    for (voice = 0u; voice < 24u; ++voice)
        memset(sound_voices + voice, 0, sizeof(*sound_voices));
    return 0u;
}

uint32 sub_8004B294(void)
{
    FUNCTION_MARKER(0x8004B294u, "SLUS_009.69");
    return _SpuInit(0u);
}

sint32 sub_8001FE94(void)
{
    FUNCTION_MARKER(0x8001FE94u, "SLUS_009.69");
    SpuReverbAttr attr;
    SpuReverbControl control;
    sint32 reserved;
    SpuSetReverb(1);
    w_u32(0x8005FF04u, 1u);
    attr.mask = 7u;
    attr.mode = 0x103;
    attr.depth.left = 0;
    attr.depth.right = 0;
    if (SpuSetReverbModeParam(&attr) == 0)
    {
        spu_reverb_export(&control);
        w_u32(0x8005FF14u, (uint32)control.mode);
        w_u32(0x8005FF0Cu, control.work_address);
        w_u32(0x8005FF1Cu, (uint32)control.delay);
        w_u32(0x8005FF20u, (uint32)control.feedback);
        w_u16(0x8005FF18u, (uint16)control.depth_left);
        w_u16(0x8005FF1Au, (uint16)control.depth_right);
    }
    SpuSetReverbDepth(&attr);
    w_u16(0x8005FF18u, 0u);
    w_u16(0x8005FF1Au, 0u);
    SpuSetReverbVoice(1, 0xFFFFFFu);
    reserved = SpuReserveReverbWorkArea(1);
    w_u32(0x8005FF08u, (uint32)reserved);
    return reserved;
}

uint32 sub_80058C38(uint32 owner)
{
    FUNCTION_MARKER(0x80058C38u, "SLUS_009.69");
    uint32 callback = r_u32(0x80060580u);
    uint32 result = xport_missing_pad_owner_callback(callback, owner);
    uint32 packet = r_u32(owner + 0x3Cu);
    w_u32(0x800649F8u, result);
    w_u8(packet, 0u);
    return sub_80057160(owner, -2);
}

uint32 sub_8004B89C(const uint8 *volume)
{
    FUNCTION_MARKER(0x8004B89Cu, "SLUS_009.69");
    CD_vol((CdlATV *)volume);
    return 1u;
}

void sub_8002B88C(uint32 buffer, uint32 path)
{
    uint32 vertical, horizontal, index, image;
    uint16 value;
    char pathname[64];
    PSX_RECT rectangle;
    FUNCTION_MARKER(0x8002B88Cu, "SLUS_009.69");
    VSync(0);
    DrawSync(0);
    SetDispMask(0);
    frame_set_display_mode(0u);
    image = buffer + 0x14u;
    frame_select_next_buffer();
    vertical = game_settings.scr_y;
    horizontal = game_settings.scr_x;
    index = frame_state.buffer_index;
    frame_state.buffers[0].display.screen.y = (sint16)(uint16)((uint16)vertical);
    frame_state.buffers[1].display.screen.y = (sint16)(uint16)((uint16)vertical);
    frame_state.buffers[0].display.screen.x = (sint16)(uint16)((uint16)horizontal);
    frame_state.buffers[1].display.screen.x = (sint16)(uint16)((uint16)horizontal);
    value = (uint16)frame_state.buffers[index ^ 1u].draw.clip.y;
    frame_state.current->draw.clip.y = (sint16)value;
    value = (uint16)frame_state.buffers[index ^ 1u].draw.ofs[1];
    frame_state.current->draw.ofs[1] = (sint16)value;
    frame_submit_environment();
    strcpy(pathname, (const char *)psx_addr(path, 1u));
    sub_8004225C(pathname, buffer, 0x28800u);
    index = frame_state.buffer_index;
    rectangle.w = 320;
    rectangle.h = 256;
    rectangle.x = 0;
    rectangle.y = 0;
    w_u32(0x80065218u, index);
    LoadImagePSX(&rectangle, (uint32 *)psx_addr(image, 1u));
    rectangle.w = 320;
    rectangle.h = 256;
    rectangle.x = 0;
    rectangle.y = 256;
    LoadImagePSX(&rectangle, (uint32 *)psx_addr(image, 1u));
    DrawSync(0);
    VSync(0);
    w_u32(0x80065344u, buffer + 0x28800u);
    SetDispMask(1);
}


uint32 sub_8004F3B0(void)
{
    FUNCTION_MARKER(0x8004F3B0u, "SLUS_009.69");
    return r_u32(0x8005F2F8u);
}


void sub_8004FACC(uint32 x, uint32 y)
{
    FUNCTION_MARKER(0x8004FACCu, "SLUS_009.69");
    xport_gte_write_control(24u, x << 16);
    xport_gte_write_control(25u, y << 16);
}


uint32 sub_8003B674(uint32 remainder)
{
    FUNCTION_MARKER(0x8003B674u, "SLUS_009.69");
    uint32 root = 0u;
    uint32 trial;
    if ((sint32)remainder > 0xFFFF)
    {
        if ((sint32)remainder > 0xFFFFFF)
        {
            trial = root + 0x40000000u;
            if (remainder >= trial)
            {
                remainder -= trial;
                root = (trial + 0x40000000u) >> 1;
            }
            else
                root >>= 1;
            trial = root + 0x10000000u;
            if (remainder >= trial)
            {
                remainder -= trial;
                root = (trial + 0x10000000u) >> 1;
            }
            else
                root >>= 1;
            trial = root + 0x4000000u;
            if (remainder >= trial)
            {
                remainder -= trial;
                root = (trial + 0x4000000u) >> 1;
            }
            else
                root >>= 1;
            trial = root + 0x1000000u;
            if (remainder >= trial)
            {
                remainder -= trial;
                root = (trial + 0x1000000u) >> 1;
            }
            else
                root >>= 1;
        }
        trial = root + 0x400000u;
        if (remainder >= trial)
        {
            remainder -= trial;
            root = (trial + 0x400000u) >> 1;
        }
        else
            root >>= 1;
        trial = root + 0x100000u;
        if (remainder >= trial)
        {
            remainder -= trial;
            root = (trial + 0x100000u) >> 1;
        }
        else
            root >>= 1;
        trial = root + 0x40000u;
        if (remainder >= trial)
        {
            remainder -= trial;
            root = (trial + 0x40000u) >> 1;
        }
        else
            root >>= 1;
        trial = root + 0x10000u;
        if (remainder >= trial)
        {
            remainder -= trial;
            root = (trial + 0x10000u) >> 1;
        }
        else
            root >>= 1;
    }
    trial = root + 0x4000u;
    if (remainder >= trial)
    {
        remainder -= trial;
        root = (trial + 0x4000u) >> 1;
    }
    else
        root >>= 1;
    trial = root + 0x1000u;
    if (remainder >= trial)
    {
        remainder -= trial;
        root = (trial + 0x1000u) >> 1;
    }
    else
        root >>= 1;
    trial = root + 0x400u;
    if (remainder >= trial)
    {
        remainder -= trial;
        root = (trial + 0x400u) >> 1;
    }
    else
        root >>= 1;
    trial = root + 0x100u;
    if (remainder >= trial)
    {
        remainder -= trial;
        root = (trial + 0x100u) >> 1;
    }
    else
        root >>= 1;
    trial = root + 0x40u;
    if (remainder >= trial)
    {
        remainder -= trial;
        root = (trial + 0x40u) >> 1;
    }
    else
        root >>= 1;
    trial = root + 0x10u;
    if (remainder >= trial)
    {
        remainder -= trial;
        root = (trial + 0x10u) >> 1;
    }
    else
        root >>= 1;
    trial = root + 0x4u;
    if (remainder >= trial)
    {
        remainder -= trial;
        root = (trial + 0x4u) >> 1;
    }
    else
        root >>= 1;
    trial = root + 1u;
    if (remainder >= trial)
        root = trial + 1u;
    return root >> 1;
}
