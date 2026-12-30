#include <stdlib.h>
#include <string.h>

#include "game.h"
#include "save.h"

typedef struct SAVE_BLOCK
{
    uint8 header[512];
    uint32 checksum;
    uint8 payload[7676];
} SAVE_BLOCK;

typedef char SAVE_BLOCK_LAYOUT_CHECK[sizeof(SAVE_BLOCK) == 8192 && offsetof(SAVE_BLOCK, checksum) == 512 && offsetof(SAVE_BLOCK, payload) == 516 ? 1 : -1];

static SAVE_BLOCK save_block;
static uint32 save_offset;
/* Preserve unused serialized snapshot bytes outside decoded runtime state */
static uint8 league_save_padding[60];

static const char save_title[] = "DEMOLITION RACER";
static const uint8 save_icon_palette[32] = {
    0x00, 0x00, 0x63, 0x0c, 0xa5, 0x14, 0x08, 0x00, 0x08, 0x21, 0x0f, 0x00, 0xce, 0x39, 0xef, 0x3d, 0x14, 0x00, 0x19, 0x00, 0x1f, 0x00, 0x52, 0x4a, 0x94, 0x52, 0x18, 0x63, 0x9c, 0x73, 0xde, 0x7b,
};

static const uint8 save_icon[128] = {
    0x00, 0x00, 0x00, 0x11, 0x11, 0x00, 0x00, 0x00, 0x00, 0x00, 0x61, 0xcc, 0xcc, 0x16, 0x00, 0x00, 0x00, 0x10, 0xdc, 0xed, 0xee, 0xce, 0x01, 0x00, 0x00, 0x71, 0xdc, 0xed, 0xee, 0xcd, 0x1c, 0x00, 0x00, 0xc4, 0xdb, 0xee, 0xee, 0xbd, 0x4c, 0x00, 0x00, 0x64, 0xcb, 0xdc, 0xcd, 0x4d, 0x46, 0x00, 0x00, 0xc4, 0x2c, 0xc4, 0x4d, 0xc2, 0x4c, 0x00, 0x00, 0x74, 0x2d, 0x24, 0x42, 0xd2, 0x47, 0x00, 0x00, 0x41, 0xdb, 0x2d, 0xd2, 0xbd, 0x14, 0x00, 0x00, 0x10, 0xe4, 0xde, 0xed, 0x4e, 0x01, 0x00, 0x00, 0x00, 0xb1, 0xb4, 0xc4, 0x14, 0x00, 0x00, 0x00, 0x00, 0x11, 0x11, 0x11, 0x11, 0x00, 0x00, 0x00, 0x00, 0xc2, 0xc4, 0xc4, 0x14, 0x00, 0x00, 0x00, 0x00, 0xd2, 0xec, 0xee, 0x1d, 0x00, 0x00, 0x00, 0x00, 0x10, 0x11, 0x11, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};

static void copy_field(uint32 load, void *field, uint32 bytes)
{
    uint8 *cursor;
    XASSERT(save_offset <= sizeof(save_block.payload) && bytes <= sizeof(save_block.payload) - save_offset);
    cursor = save_block.payload + save_offset;
    uint8 *destination = load ? field : cursor;
    const uint8 *source = load ? cursor : field;
    uint32 index;
    for (index = 0; index < bytes; ++index)
    {
        destination[index] = source[index];
    }
    save_offset += bytes;
}

static uint32 save_transfer_fields(uint32 load)
{
    FUNCTION_MARKER(0x8002409C, "SLUS_009.69");
    uint32 index, group, row;
    HIGH_SCORE *const record_groups[5] = {high_scores.demolition, high_scores.chase, high_scores.chicken, high_scores.last_man_standing, high_scores.suicide};
    static const uint32 record_counts[5] = {10, 10, 10, 3, 3};
    copy_field(load, &game_settings.scr_x, 4);
    copy_field(load, &game_settings.scr_y, 4);
    copy_field(load, &game_settings.sfx_volume, 4);
    copy_field(load, &game_settings.music_volume, 4);
    for (index = 0; index < 2; ++index)
    {
        PAD_SETTINGS *cfg = pad_settings + index;
        copy_field(load, &cfg->mode_available, 2);
        copy_field(load, &cfg->saved_reserved0, 2);
        copy_field(load, &cfg->pad_type, 4);
        copy_field(load, &cfg->detected_pad_type, 4);
        copy_field(load, &cfg->preset_pad_type, 4);
        copy_field(load, &cfg->preset, 2);
        copy_field(load, &cfg->deadzone, 2);
        copy_field(load, &cfg->sensitivity, 2);
        copy_field(load, &cfg->vibration, 2);
        copy_field(load, &cfg->sel_row, 2);
        copy_field(load, &cfg->stage, 2);
        copy_field(load, &cfg->axis_center, 2);
        copy_field(load, &cfg->axis_min, 2);
        copy_field(load, &cfg->axis_max, 2);
        copy_field(load, &cfg->saved_reserved1, 2);
    }
    copy_field(load, &game_settings.powerups_enabled, 4);
    copy_field(load, &game_settings.chase_laps, 4);
    copy_field(load, &game_settings.split_vertical, 4);
    copy_field(load, pad_vibration, sizeof(pad_vibration));
    copy_field(load, player_names[0], 10);
    copy_field(load, &vehicle_decals[0], 4);
    for (index = 0; index < 8; ++index)
    {
        VEHICLE_PAINT *paint = vehicle_paints[0] + index;
        copy_field(load, paint->colors[0], 4);
        copy_field(load, paint->colors[1], 4);
        for (group = 0; group < 2; ++group)
        {
            copy_field(load, &paint->parameters[group].palette_index, 4);
            copy_field(load, &paint->parameters[group].blend, 4);
            copy_field(load, &paint->parameters[group].fade, 4);
        }
    }
    copy_field(load, unlocks.tracks.routes.normal, UNLOCK_TRACK_COUNT);
    copy_field(load, unlocks.tracks.routes.reverse, UNLOCK_TRACK_COUNT);
    copy_field(load, unlocks.vehicle_locked, UNLOCK_VEHICLE_COUNT);
    copy_field(load, unlocks.mode_locked, UNLOCK_MODE_COUNT);
    copy_field(load, unlocks.league_locked, sizeof(unlocks.league_locked));
    for (group = 0; group < 5; ++group)
    {
        for (row = 0; row < record_counts[group]; ++row)
        {
            HIGH_SCORE *rec = record_groups[group] + row;
            copy_field(load, rec->name, 20);
            copy_field(load, &rec->ticks, 4);
            copy_field(load, &rec->points, 4);
            copy_field(load, &rec->track, 4);
        }
    }
    copy_field(load, &league_progress.valid, 4);
    copy_field(load, league_save_padding, 20);
    copy_field(load, &league_progress.vehicle, 4);
    copy_field(load, league_save_padding + 20, 32);
    copy_field(load, &league_progress.mode, 4);
    copy_field(load, league_save_padding + 52, 4);
    for (row = 0; row < 16; ++row)
    {
        LEAGUE_ENTRY *rec = league_progress.entries + row;
        copy_field(load, &rec->id, 1);
        copy_field(load, rec->name, 23);
        copy_field(load, &rec->last_points, 4);
        copy_field(load, &rec->total_points, 4);
    }
    copy_field(load, &league_progress.stage, 4);
    copy_field(load, league_save_padding + 56, 4);
    return 1;
}

uint32 save_load(void)
{
    FUNCTION_MARKER(0x800246B0, "SLUS_009.69");
    uint32 index, checksum = 0;
    if (online_active())
        return 0;
    /* Keep the original save block and validate it before applying settings */
    memset(&save_block, 0, sizeof(save_block));
    if (xport_load(&save_block, sizeof(save_block)) != sizeof(save_block) || save_block.header[0] != 'S' || save_block.header[1] != 'C')
        return 0;
    for (index = 0; index < sizeof(save_block.payload); ++index)
    {
        checksum += save_block.payload[index];
    }
    if (checksum != save_block.checksum)
        return 0;
    save_offset = 0;
    if (save_transfer_fields(1) == 1)
    {
        music_update_volume();
        {
            sint32 valid = memchr(player_names[0], 0, sizeof(player_names[0])) != NULL;
            XASSERT(valid);
        }
        strcpy(player_name_edits[0].text, player_names[0]);
    }
    return 1;
}

uint32 save_write(void)
{
    FUNCTION_MARKER(0x800247DC, "SLUS_009.69");
    uint32 idx;
    if (online_active())
        return 0;
    memset(&save_block, 0, sizeof(save_block));
    save_block.header[0] = 'S';
    save_block.header[1] = 'C';
    save_block.header[2] = 0x11;
    save_block.header[3] = 1;
    for (idx = 0; idx < sizeof(save_title) - 1; ++idx)
    {
        save_block.header[4 + idx * 2] = save_title[idx] == ' ' ? 0x81 : 0x82;
        save_block.header[5 + idx * 2] = save_title[idx] == ' ' ? 0x40 : (uint8)(save_title[idx] + 31);
    }
    memcpy(save_block.header + 0x60, save_icon_palette, sizeof(save_icon_palette));
    memcpy(save_block.header + 0x80, save_icon, sizeof(save_icon));
    save_offset = 0;
    save_transfer_fields(0);
    for (idx = 0; idx < sizeof(save_block.payload); ++idx)
    {
        save_block.checksum += save_block.payload[idx];
    }
    return xport_save(&save_block, sizeof(save_block)) == 1;
}

LEAGUE_SESSION league_session;
LEAGUE_PROGRESS league_progress;

uint32 league_transfer_snapshot(uint32 restore)
{
    FUNCTION_MARKER(0x8002BDE8, "SLUS_009.69");
    uint32 idx, result;
    if (restore)
    {
        game_selection.vehicle = league_progress.vehicle;
        game_selection.mode = league_progress.mode;
        for (idx = 0; idx < 16; ++idx)
        {
            league_session.entries[idx] = league_progress.entries[idx];
        }
        result = league_progress.stage;
        league_session.stage = result;
        return result;
    }
    league_progress.vehicle = game_selection.vehicle;
    league_progress.mode = game_selection.mode;
    for (idx = 0; idx < 16; ++idx)
    {
        league_progress.entries[idx] = league_session.entries[idx];
    }
    result = league_session.save_stage;
    league_progress.stage = result;
    return result;
}
