#include "draft_signatures.h"
#include "game_race_scene_packets.h"
#include "psx_gpu.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

TRACK_WORLD track_world;
AI_ROUTE ai_left_route, ai_right_route;
LEVEL_INFO level_info;
uint32 fog_palette[256];

#define RACE_GP 0x80064A10u

uint32 race_init_arena_drivers(void);
uint32 race_init_track_drivers(void);
void game_800BCB60(void);
static void arena_load_models(void);
static void circuit_init_sections(void);
uint32 sub_8001CBE8(void);
void flare_init(void);
void game_800B3630(void);
void game_800BB4FC(void);

extern uint32 sub_8001DE6C(void);
uint32 sub_800200B0(void);

typedef struct TRACK_INPUT
{
    uint8 *geometry;
    uint32 geometry_bytes;
    const uint8 *arena;
    uint32 arena_bytes;
} TRACK_INPUT;

static const uint8 *race_load_level_resources(TRACK_INPUT *track);
static void track_init_world(const TRACK_INPUT *track);
uint32 scene_packets_init(uint32 bytes);
uint32 game_800B4340(void);
static uint32 vehicle_clear_active_slots(void);
uint32 vehicle_load_models(void);
static uint32 vehicle_init_active_slots(void);
static uint32 vehicle_set_detail_distances(void);
uint32 vehicle_upload_roster_colors(void);
void game_8009A200(uint32 object);
static void vehicle_init_panel_packets(void);
static void vehicle_reset_detail_order(void);
uint32 sub_80014544(void);
extern sint32 draft_agent3_missing_8004388C(uint32 angle);
extern sint32 draft_agent3_missing_800437EC(uint32 angle);
static uint32 wheel_init_contact_offset(void);
uint32 game_8009EEE8(void);


static void race_lookup_flares(void)
{
    FUNCTION_MARKER(0x80041694u, "SLUS_009.69");
    /* the lookups emit diagnostics even though the results have no readers */
    texture_lookup("Flare2");
    texture_lookup("Flare7");
}

uint32 sub_80014BC4(void)
{
    const uint8 *metadata;
    TRACK_INPUT track = {0};
    uint32 value, other, buffer, capacity, index;
    resource_heap_init_guest(0x800C8D28u);
    if (race_config.split_active != 0u)
    {
        race_clock.step = 320u;
        value = 8000u;
    }
    else
    {
        race_clock.step = 256u;
        value = 19200u;
    }
    w_u32(0x80065190u, value);
    metadata = race_load_level_resources(&track);
    frame_init_ordering_tables(0x1201u);
    projection_set_ot_depth_shift(2u);
    frame_set_display_mode(0u);
    value = game_settings.scr_x;
    other = game_settings.scr_y;
    frame_state.buffers[0].display.screen.x = (sint16)(uint16)((uint16)value);
    frame_state.buffers[1].display.screen.x = (sint16)(uint16)((uint16)value);
    frame_state.buffers[0].display.screen.y = (sint16)(uint16)((uint16)other);
    frame_state.buffers[1].display.screen.y = (sint16)(uint16)((uint16)other);
    projection_set_distance(144u);
    if (race_config.split_active != 0u)
    {
        scene_packets_init(0xE000u);
        value = 44000u;
    }
    else
    {
        scene_packets_init(0x16000u);
        value = 0x10000u;
    }
    projection_set_far_clip(value);
    if (race_config.track_kind != 0u)
    {
        buffer = resource_heap_alloc_guest(0x48000u);
        capacity = 0x48000u;
    }
    else if (race_config.split_active != 0u)
    {
        buffer = resource_heap_alloc_guest(0x58000u);
        capacity = 0x58000u;
    }
    else
    {
        buffer = resource_heap_alloc_guest(0x3C000u);
        capacity = 0x3C000u;
    }
    resource_stream_init(buffer, capacity);
    fragments_init();
    level_init_lighting(metadata);
    track_init_world(&track);
    race_lookup_flares();
    audio_load_vehicle_bank(0u);
    game_800B4340();
    vehicle_clear_active_slots();
    vehicle_load_models();
    vehicle_init_active_slots();
    vehicle_set_detail_distances();
    vehicle_init_wheel_packets();
    car_parts_init_geometry();
    for (index = 0u; (sint32)index < (sint32)race_config.vehicle_count; ++index)
    {
        uint32 count;
        wheel_mesh_init(index, &wheel_geometry);
        count = race_config.vehicle_count;
        vehicle_motion[index].random_seed = 0xEB312789u;
        if ((int32_t)(index + 1u) >= (int32_t)count)
            break;
    }
    vehicle_init_materials(47u);
    vehicle_upload_roster_colors();
    vehicle_init_panel_packets();
    vehicle_reset_detail_order();
    if (race_config.track_kind != 0u)
        race_init_arena_drivers();
    else
        race_init_track_drivers();
    sub_80014544();
    game_800BCB60();
    hud_init();
    race_camera[0].preset_idx = 2u;
    race_camera[1].preset_idx = 2u;
    camera_apply_preset(vehicle_orientation[0].euler, 1u, 0u);
    camera_apply_preset(vehicle_orientation[1].euler, 1u, 1u);
    flare_init();
    collision_grid_init();
    surface_trails_init();
    scene_init_objects();
    game_800B3630();
    race_reset_scores();
    game_800BB4FC();
    fog_build_palette(&level_info.fog[race_config.environment_variant].far_color, &level_info.fog[race_config.environment_variant].color);
    effects_init();
    vehicle_effects_init();
    race_font_packets_init();
    replay_init();
    debris_init();
    sub_80019F30();
    race_fade_init();
    value = race_config.track_kind;
    race_flow.fade_requested = 0u;
    race_flow.finish_state = 0u;
    race_flow.finish_input_ticks = 60u;
    race_flow.finish_hold_ticks = 60u;
    frame_state.environment_submits = 0u;
    if (value != 0u)
        arena_load_models();
    else
        circuit_init_sections();
    race_camera[0].preset_idx = 2u;
    camera_apply_preset(vehicle_orientation[0].euler, 1u, 0u);
    camera_init_scripts(metadata);
    /* Finish native loading without the timed CD fade and thirteen idle fields */
    value = game_settings.music_volume;
    (game_settings.music_volume = 0);
    music_update_volume();
    sub_800200B0();
    (game_settings.music_volume = value);
    sub_8001CBE8();
    audio_lock_race_voices();
    value = r_u32(RACE_GP + 0x2Cu);
    race_flow.repeat_requested = 0u;
    w_u32(RACE_GP + 0x2Cu, value + 1u);
    pad_apply_settings(0u);
    pad_apply_settings(1u);
    sub_8002B840();
    w_u32(0x80064ED8u, 1u);
    return 1u;
}

extern uint32 draft_agent3_missing_8003D9AC(uint32 mode);

static const uint8 *level_read_directory(TRACK_INPUT *track, uint8 *data, uint32 bytes)
{
    uint32 entries, index, geometry, info, end, previous;
    if (bytes < 12u)
        abort();
    entries = xport_load_le32(data);
    if (entries < 2u || entries > (bytes - 4u) / 4u)
        abort();
    previous = 4u + entries * 4u;
    for (index = 1u; index <= entries; ++index)
    {
        uint32 offset = xport_load_le32(data + index * 4u);
        if (offset < previous || offset > bytes)
            abort();
        previous = offset;
    }
    geometry = xport_load_le32(data + 4u);
    info = xport_load_le32(data + 8u);
    end = entries > 2u ? xport_load_le32(data + 12u) : bytes;
    if (end - info < 2852u)
        abort();
    track->geometry = data + geometry;
    track->geometry_bytes = info - geometry;
    if (entries >= 20u)
    {
        uint32 arena = xport_load_le32(data + 80u);
        track->arena = data + arena;
        track->arena_bytes = bytes - arena;
    }
    memset(level_models.objects, 0, sizeof(level_models.objects));
    for (index = 0u; index < 16u && index + 4u <= entries; ++index)
    {
        uint32 start = xport_load_le32(data + 12u + index * 4u);
        uint32 limit = xport_load_le32(data + 16u + index * 4u);
        SCENE_MODEL *model = level_models.objects + index;
        if (limit - start < sizeof(MODEL_HEADER))
            continue;
        model->data = data + start;
        model->bytes = limit - start;
        if (xport_load_le32(model->data) != 0x00585350u ||
            xport_load_le32(model->data + 44u) != sizeof(MODEL_HEADER) ||
            xport_load_le16(model->data + 14u) > (model->bytes - sizeof(MODEL_HEADER)) / sizeof(SVECTOR))
            abort();
    }
    return data + info;
}

static void sky_load_model(SKY_MODEL *model, uint8 *data, uint32 bytes)
{
    MODEL_HEADER header;
    uint32 group, bank, used = 0u, face = 0u;
    if (bytes < sizeof(header))
        abort();
    memcpy(&header, data, sizeof(header));
    group = header.groups_offset;
    bank = header.packet_offset[0];
    if (header.signature != 0x00585350u || header.renderer != 8 ||
        header.vertices_offset != sizeof(header) || group != sizeof(header) + header.vertex_count * sizeof(SVECTOR) ||
        group > bank || bank > header.packet_offset[1] || header.packet_offset[1] > bytes ||
        header.packet_offset[1] - bank != bytes - header.packet_offset[1])
        abort();
    model->pos = header.pos;
    model->center = header.center;
    model->radius = header.radius;
    for (;;)
    {
        uint32 count, kind, packet_bytes;
        if (bank - group < 4u)
            abort();
        count = xport_load_le16(data + group);
        kind = data[group + 2u];
        group += 4u;
        if (!count)
            break;
        packet_bytes = kind ? 40u : 32u;
        if (kind > 1u || count > 16u - face || count > (bank - group) / 20u ||
            count > (header.packet_offset[1] - bank - used) / packet_bytes)
            abort();
        while (count--)
        {
            SKY_FACE *polygon = model->faces + face++;
            uint32 i;
            polygon->vertices[3] = NULL;
            for (i = 0u; i < 3u + kind; ++i)
            {
                uint32 vertex = xport_load_le16(data + group + i * 2u);
                if (vertex >= header.vertex_count)
                    abort();
                polygon->vertices[i] = (const SVECTOR *)(data + header.vertices_offset + vertex * sizeof(SVECTOR));
            }
            polygon->packet[0] = data + bank + used;
            polygon->packet[1] = data + header.packet_offset[1] + used;
            used += packet_bytes;
            group += 20u;
        }
    }
    if (face != 16u || group != bank || used != header.packet_offset[1] - bank)
        abort();
}

static void race_load_static_assets(uint8 *data, uint32 allocation, uint32 bytes)
{
    uint32 start, end, i;
    if (bytes < 80u || xport_load_le32(data) != 19u)
        abort();
    start = xport_load_le32(data + 4u);
    end = xport_load_le32(data + 8u);
    if (start < 80u || start > end || end > bytes)
        abort();
    texture_catalog_set(data + start, allocation + start, end - start);
    for (i = 0u; i < 18u; ++i)
    {
        start = end;
        end = i == 17u ? bytes : xport_load_le32(data + 12u + i * 4u);
        if (end < start || end > bytes || (start & 3u))
            abort();
        sky_load_model(&level_models.sky[i / 6u][i % 6u], data + start, end - start);
    }
}

static const uint8 *race_load_level_resources(TRACK_INPUT *track)
{
    FUNCTION_MARKER(0x8001488Cu, "SLUS_009.69");
    static const char sky_names[16][8] = {
        "T1SKY1A", "T1SKY1B", "T1SKY1C", "T1SKY1D",
        "T1SKY2A", "T1SKY2B", "T1SKY2C", "T1SKY2D",
        "T1SKY3A", "T1SKY3B", "T1SKY3C", "T1SKY3D",
        "T1SKY4A", "T1SKY4B", "T1SKY4C", "T1SKY4D",
    };
    uint8 *sky_data;
    char path[64];
    const uint8 *data;
    uint32 allocation, bytes, sky, index;
    uint8 *static_data;
    uint32 level_bytes;
    uint8 *level_data;
    allocation = resource_heap_alloc_guest(0xB0000u);
    snprintf(path, sizeof(path), "%sSTREAM.VRM", race_config.level_path);
    bytes = sub_8004225C(path, allocation, 0xB0000u);
    texture_upload_vram(psx_addr(allocation, bytes), bytes);
    resource_heap_release_guest(allocation);
    allocation = resource_heap_alloc_guest(0xB0000u);
    strcpy(path, "STATIC\\STATIC.VRM");
    bytes = sub_8004225C(path, allocation, 0xB0000u);
    texture_upload_vram(psx_addr(allocation, bytes), bytes);
    resource_heap_release_guest(allocation);
    snprintf(path, sizeof(path), "%sLEVEL.DAT", race_config.level_path);
    bytes = data_file_aligned_size(path, 1u);
    allocation = resource_heap_alloc_guest(bytes);
    level_data = psx_addr(allocation, bytes);
    draft_agent1_missing_diagnostic("LOADING %s\n", path);
    level_bytes = data_file_read(path, level_data, bytes);
    strcpy(path, "STATIC\\STATIC.DAT");
    bytes = data_file_aligned_size(path, 1u);
    allocation = resource_heap_alloc_guest(bytes);
    static_data = psx_addr(allocation, bytes);
    draft_agent1_missing_diagnostic("LOADING %s\n", path);
    bytes = data_file_read(path, static_data, bytes);
    data = level_read_directory(track, level_data, level_bytes);
    race_config.track_kind = xport_load_le32(data);
    level_info.start_section = xport_load_le32(data + 60u);
    level_info.start_lateral = xport_load_le32(data + 64u);
    level_info.start_side = xport_load_le32(data + 68u);
    for (index = 0u; index < 4u; ++index)
    {
        LEVEL_FOG *fog = level_info.fog + index;
        fog->far_color.vx = (sint16)xport_load_le16(data + 4u + index * 8u);
        fog->far_color.vy = (sint16)xport_load_le16(data + 6u + index * 8u);
        fog->far_color.vz = (sint16)xport_load_le16(data + 8u + index * 8u);
        fog->far_color.pad = 0;
        fog->color.vx = (sint16)xport_load_le16(data + 28u + index * 8u);
        fog->color.vy = (sint16)xport_load_le16(data + 30u + index * 8u);
        fog->color.vz = (sint16)xport_load_le16(data + 32u + index * 8u);
        fog->color.pad = 0;
    }
    for (index = 0u; index < 40u; ++index)
    {
        LEVEL_ROUTE_EVENT *event = &level_info.route_event[index / 8u][index % 8u];
        event->section = (sint16)xport_load_le16(data + 72u + index * 4u);
        event->right = xport_load_le16(data + 74u + index * 4u);
    }

    for (index = 0u; index < 30u; ++index)
    {
        level_info.reverb[index].first_section = (sint16)xport_load_le16(data + 2600u + index * 6u);
        level_info.reverb[index].last_section = (sint16)xport_load_le16(data + 2602u + index * 6u);
        level_info.reverb[index].depth = (sint16)xport_load_le16(data + 2604u + index * 6u);
    }
    for (index = 0u; index < 8u; ++index)
    {
        level_info.health[index].local = xport_load_le16(data + 2780u + index * 4u);
        level_info.health[index].opponent = xport_load_le16(data + 2782u + index * 4u);
        level_info.results[index].scale = xport_load_le16(data + 2812u + index * 4u);
        level_info.results[index].addition = xport_load_le16(data + 2814u + index * 4u);
    }
    for (index = 0u; index < 4u; ++index)
    {
        level_info.damage_threshold[index] = xport_load_le16(data + 2844u + index * 2u);
    }

    race_load_static_assets(static_data, allocation, bytes);
    snprintf(path, sizeof(path), "%sSKY%1d.DAT", race_config.level_path, (int32_t)race_config.environment_variant);
    bytes = data_file_aligned_size(path, 1u);
    sky = resource_heap_alloc_guest(bytes);
    sky_data = psx_addr(sky, bytes);
    draft_agent1_missing_diagnostic("LOADING %s\n", path);
    bytes = data_file_read(path, sky_data, bytes);
    for (index = 0u; index < 16u; ++index)
    {
        TIM_IMAGE image = texture_tim_entry(sky_data, bytes, index + 1u);
        const TEXTURE_RECORD *texture = texture_lookup(sky_names[index]);
        texture_upload_tim(image, texture->x, texture->y, texture->clut_x, texture->clut_y, 1u);
        draft_agent3_missing_8003D9AC(0u);
    }
    resource_heap_release_guest(sky);
    return data;
}




FRAGMENT_POOL fragments;

void fragments_init(void)
{
    FUNCTION_MARKER(0x800BB568u, "GAME.BIN");
    uint32 i;
    if (!gpu_register_packet_range(fragments.packets, sizeof(fragments.packets)))
        abort();
    fragments.active = NULL;
    fragments.available = NULL;
    for (i = FRAGMENT_CAPACITY; i > 0u; --i)
    {
        SCENE_FRAGMENT *node = &fragments.nodes[i - 1u];
        node->packets = fragments.packets[i - 1u];
        node->next = fragments.available;
        fragments.available = node;
    }
}

/* Full original MIPS and complete canonical pseudocode 8002BF28 */
static void track_init_world(const TRACK_INPUT *track)
{
    FUNCTION_MARKER(0x8002BF28u, "SLUS_009.69");
    const uint8 *block = track->geometry;
    uint32 index;
    if (race_config.track_kind != 0u)
    {
        const uint8 *records = track->arena;
        uint32 arena_bytes = track->arena_bytes;
        uint32 first;
        if (arena_bytes < 36u || track->geometry_bytes < 4u)
            abort();
        track_world.branch_count = 0u;
        track_world.sections = NULL;
        track_world.vertices = NULL;
        track_world.vertex_count = 0u;
        track_world.section_count = 0u;
        track_world.surfaces = NULL;
        track_world.surface_bytes = 0u;
        track_world.grid_spacing = (uint32)(sint32)(sint16)xport_load_le16(block);
        track_world.grid_width = (uint32)(sint32)(sint16)xport_load_le16(block + 2u);
        if ((sint32)track_world.grid_spacing <= 0 || (sint32)track_world.grid_width < 2 ||
            (track->geometry_bytes - 4u) != track_world.grid_width * track_world.grid_width * sizeof(sint16))
            abort();
        track_world.grid_samples = track_world.grid_width * track_world.grid_width;
        track_world.grid_heights = (const sint16 *)(block + 4u);
        first = xport_load_le32(records);
        if (first > 0x7FFFu || first > (arena_bytes - 4u) / 16u - 2u)
            abort();
        free(track_world.arena_sections);
        track_world.arena_section_count = first + 2u;
        track_world.arena_sections = (TRACK_ARENA_SECTION *)malloc((size_t)track_world.arena_section_count * sizeof(*track_world.arena_sections));
        if (!track_world.arena_sections)
            abort();
        for (index = 0u; index < track_world.arena_section_count; ++index)
        {
            TRACK_ARENA_SECTION *section = track_world.arena_sections + index;
            const uint8 *source = records + 4u + index * 16u;
            section->x = (sint32)xport_load_le32(source);
            section->z = (sint32)xport_load_le32(source + 8u);
            section->angle = (sint32)xport_load_le32(source + 12u);
        }
        track_world.arena_last_section = first;
    }
    else
    {
        uint32 geometry_bytes = track->geometry_bytes;
        track_world.grid_heights = NULL;
        track_world.grid_samples = 0u;
        uint32 map_count;
        if (geometry_bytes < 32u)
            abort();
        uint32 first_offset = xport_load_le32(block);
        uint32 third_offset = xport_load_le32(block + 8u);
        uint32 count = xport_load_le32(block + 4u);
        uint32 fifth = xport_load_le32(block + 16u);
        uint32 seventh_offset = xport_load_le32(block + 24u);
        uint32 eighth_offset = xport_load_le32(block + 28u);
        if (!count || count > fifth || first_offset != eighth_offset || first_offset < seventh_offset ||
            (first_offset & 3u) || first_offset > third_offset || third_offset > geometry_bytes ||
            fifth != (third_offset - first_offset) / sizeof(TRACK_SECTION) ||
            (third_offset - first_offset) % sizeof(TRACK_SECTION))
            abort();
        map_count = xport_load_le32(block + 20u);
        if (seventh_offset > geometry_bytes || seventh_offset < 32u ||
            map_count > TRACK_BRANCH_LIMIT || map_count > (seventh_offset - 32u) / 6u)
            abort();
        track_world.branch_count = map_count;
        for (index = 0u; index < map_count; ++index)
        {
            TRACK_BRANCH *branch = track_world.branches + index;
            const uint8 *source = block + 32u + index * 6u;
            branch->first_section = xport_load_le16(source);
            branch->last_section = xport_load_le16(source + 2u);
            branch->mapped_section = xport_load_le16(source + 4u);
        }
        track_world.sections = (TRACK_SECTION *)(track->geometry + first_offset);
        track_world.vertex_count = xport_load_le32(block + 12u);
        if (!track_world.vertex_count || track_world.vertex_count > (geometry_bytes - third_offset) / sizeof(TRACK_VERTEX))
            abort();
        track_world.vertices = (const TRACK_VERTEX *)(block + third_offset);
        track_world.lap_period = count;
        track_world.section_count = fifth;
        track_world.surfaces = block + seventh_offset;
        track_world.surface_bytes = first_offset - seventh_offset;
        track_world.sections[0].type = 9u;
        track_world.sections[0].link = (sint16)(count - 1u);
        track_world.sections[count - 1u].link = 0;
        track_world.sections[count - 1u].type = 10u;
    }
}

/* Full original MIPS and complete canonical pseudocode 8001C9F8 */


/* Full GAME MIPS CFG 800B4340 through 800B4428 */
uint32 game_800B4340(void)
{
    uint32 index;
    uint32 count;
    if (race_config.split_active == 0u)
    {
        uint32 mode = race_flow.attract_active;
        race_config.vehicle_count = 16u;
        race_flow.control_kind[0] = mode != 0u ? 1u : 0u;
        index = 1u;
        if ((int32_t)race_config.vehicle_count > 1)
        {
            do
            {
                race_flow.control_kind[index] = 2u;
                count = race_config.vehicle_count;
                index += 1u;
            } while ((int32_t)index < (int32_t)count);
        }
    }
    else
    {
        race_config.vehicle_count = 12u;
        race_flow.control_kind[0] = 0u;
        race_flow.control_kind[1] = 0u;
        index = 2u;
        do
        {
            race_flow.control_kind[index] = 2u;
            count = race_config.vehicle_count;
            index += 1u;
        } while ((int32_t)index < (int32_t)count);
    }
    count = race_config.vehicle_count;
    collision_grid.object_base = count;
    return count;
}

/* Full original MIPS and complete canonical pseudocode 80016A54 */
static uint32 vehicle_clear_active_slots(void)
{
    FUNCTION_MARKER(0x80016A54u, "SLUS_009.69");
    uint32 result = race_config.vehicle_count;
    uint32 index = 0u;
    uint32 object = 0x80066D14u;
    if ((int32_t)result > 0)
    {
        do
        {
            memset(psx_addr(object, 952u), 0, 952u);
            memset(&vehicle_models[index], 0, sizeof(vehicle_models[index]));
            memset(&race_flow.standings[index], 0, sizeof(race_flow.standings[index]));
            vehicle_light_zone[index] = 0u;
            memset(vehicle_track + index, 0, sizeof(*vehicle_track));
            memset(vehicle_contacts[index], 0, sizeof(vehicle_contacts[index]));
            memset(vehicle_velocity[index], 0, sizeof(vehicle_velocity[index]));
            memset(vehicle_position[index], 0, sizeof(vehicle_position[index]));
            memset(&vehicle_damage[index], 0, sizeof(vehicle_damage[index]));
            memset(&vehicle_appearance[index], 0, sizeof(vehicle_appearance[index]));
            memset(&vehicle_drive[index], 0, sizeof(vehicle_drive[index]));
            memset(&vehicle_motion[index], 0, sizeof(vehicle_motion[index]));
            memset(&vehicle_ground[index], 0, sizeof(vehicle_ground[index]));
            memset(&vehicle_orientation[index], 0, sizeof(vehicle_orientation[index]));
            memset(vehicle_angles[index], 0, sizeof(vehicle_angles[index]));
            memset(vehicle_angular_velocity[index], 0, sizeof(vehicle_angular_velocity[index]));
            index += 1u;
            result = (int32_t)index < (int32_t)race_config.vehicle_count ? 1u : 0u;
            object += 952u;
        } while (result != 0u);
    }
    return result;
}

/* Full original MIPS and complete canonical pseudocode 80016AB4 */
static uint32 vehicle_init_active_slots(void)
{
    FUNCTION_MARKER(0x80016AB4u, "SLUS_009.69");
    uint32 index = 0u, offset = 0u;
    if ((int32_t)race_config.vehicle_count > 0)
    {
        do
        {
            uint32 object = 0x80066D14u + offset;
            uint32 part;
            vehicle_motion[index].owner = (uint8)index;
            if (race_flow.control_kind[index] != 0u)
            {
                vehicle_drive[index].spec = &opponent_drive_spec;
                vehicle_motion[index].mass = 32u;
            }
            else
            {
                vehicle_drive[index].spec = &local_drive_spec;
                vehicle_motion[index].mass = 13u;
            }
            vehicle_drive[index].gear = 2u;
            vehicle_motion[index].collision_partner = -1;
            vehicle_motion[index].distant = 0u;
            vehicle_ground[index].surface_type = 1u;
            for (part = 0u; part < 4u; ++part)
            {
                vehicle_ground[index].surface_emitter[part] = 255u;
                vehicle_ground[index].wheel_mount[part] = wheel_geometry.mount[part];
            }
            race_flow.order[index] = (uint8)index;
            game_8009A200(object);
            index += 1u;
            offset += 952u;
        } while ((int32_t)index < (int32_t)race_config.vehicle_count);
    }
    return wheel_init_contact_offset();
}

/* Full original MIPS and complete canonical pseudocode 80017B74 */
static uint32 vehicle_set_detail_distances(void)
{
    FUNCTION_MARKER(0x80017B74u, "SLUS_009.69");
    uint32 first, second, result;
    game_8009EEE8();
    if (race_flow.replay_active == 1u || race_flow.attract_active != 0u)
    {
        first = 1000000u;
        second = 16000000u;
        result = second;
    }
    else if (race_config.split_active != 0u)
    {
        first = 15625u;
        second = 1000000u;
        result = first;
    }
    else
    {
        first = 190969u;
        second = 1000000u;
        result = second;
    }
    vehicle_detail_pool.full_detail_distance_squared = (sint32)first;
    vehicle_detail_pool.simple_wheel_distance_squared = (sint32)second;
    return result;
}

/* Full original MIPS and complete canonical pseudocode 80017C14 */
uint32 vehicle_upload_roster_colors(void)
{
    FUNCTION_MARKER(0x80017C14u, "SLUS_009.69");
    uint32 result = race_config.vehicle_count;
    uint32 index = 0u;
    if ((int32_t)result > 0)
    {
        do
        {
            vehicle_upload_lights(index, 0u);
            vehicle_upload_paint(index, race_roster[index].colors[0], race_roster[index].colors[1]);
            result = race_config.vehicle_count;
            index += 1u;
            result = (int32_t)index < (int32_t)result ? 1u : 0u;
        } while (result != 0u);
    }
    return result;
}

/* Full GAME MIPS CFG 8009AE08 through 8009AE48 */
static uint32 wheel_init_contact_offset(void)
{
    FUNCTION_MARKER(0x8009AE08u, "GAME.BIN");
    sint32 value = (sint32)wheel_geometry.radius * 181;
    uint32 result = (uint32)(value / 256);
    wheel_contact_offset = (sint32)result;
    return result;
}

/* Full GAME MIPS CFG 8009EEE8 through 8009F02C */
uint32 game_8009EEE8(void)
{
    const TEXTURE_RECORD *texture;
    uint32 u, v, group, buffer_index, column;
    w_u32(0x800C0A18u, resource_heap_alloc_guest(0x500u));
    w_u32(0x800C0A1Cu, resource_heap_alloc_guest(0x500u));
    texture = texture_lookup("Shadow");
    u = texture->u;
    v = texture->v;
    for (group = 0u; group < 16u; ++group)
    {
        for (buffer_index = 0u; buffer_index < 2u; ++buffer_index)
        {
            for (column = 0u; column < 2u; ++column)
            {
                uint32 packet = r_u32(0x800C0A18u + buffer_index * 4u) + (group * 2u + column) * 40u;
                uint32 left = u + column * 32u;
                uint32 right = left + 31u;
                uint16 clut;
                uint8 command;
                w_u8(packet + 3u, 9u);
                w_u8(packet + 7u, 0x2Cu);
                w_u16(packet + 22u, (uint16)(texture->tpage | 0x40u));
                clut = texture->clut;
                command = r_u8(packet + 7u);
                w_u8(packet + 12u, (uint8)left);
                w_u8(packet + 20u, (uint8)left);
                w_u8(packet + 4u, 128u);
                w_u8(packet + 5u, 128u);
                w_u8(packet + 6u, 128u);
                w_u8(packet + 13u, (uint8)v);
                w_u8(packet + 21u, (uint8)(v + 31u));
                w_u8(packet + 28u, (uint8)right);
                w_u8(packet + 29u, (uint8)v);
                w_u8(packet + 36u, (uint8)right);
                w_u8(packet + 37u, (uint8)(v + 31u));
                w_u8(packet + 7u, (uint8)((command & 0xFEu) | 2u));
                w_u16(packet + 14u, clut);
            }
        }
    }
    return 0u;
}

/* Full original MIPS and complete canonical pseudocode 80033DC8 */
static void vehicle_init_panel_packets(void)
{
    FUNCTION_MARKER(0x80033DC8u, "SLUS_009.69");
    uint16 tpage = texture_lookup("Hicar2")->tpage;
    uint32 group, buffer;
    if (sizeof(POLY_FT4) != 40u || !gpu_register_packet_range(vehicle_panel_packets, sizeof(vehicle_panel_packets)))
        abort();
    for (group = 0u; group < 16u; ++group)
    {
        uint32 palette = ((vehicle_palette_origin.y + group) << 6u) | ((vehicle_palette_origin.x >> 4u) & 63u);
        for (buffer = 0u; buffer < 2u; ++buffer)
        {
            VEHICLE_PANEL_PACKETS *panels = &vehicle_panel_packets[buffer][group];
            uint32 side;
            for (side = 0u; side < 2u; ++side)
            {
                POLY_FT4 *first = &panels->first[side];
                POLY_FT4 *second = &panels->second[side];
                setPolyFT4(first);
                setRGB0(first, 128, 128, 128);
                first->p[0].attr = (uint16)palette;
                first->p[1].attr = tpage;
                setPolyFT4(second);
                setRGB0(second, 128, 128, 128);
                second->p[0].attr = (uint16)palette;
                second->p[1].attr = tpage;
            }
            setUV4(&panels->first[0], 100, 72, 100, 96, 127, 72, 127, 96);
            setUV4(&panels->second[0], 100, 96, 100, 120, 127, 96, 127, 120);
            setUV4(&panels->first[1], 8, 128, 32, 128, 8, 192, 32, 192);
            setUV4(&panels->second[1], 32, 128, 56, 128, 32, 192, 56, 192);
        }
    }
    car_part_geometry.seam[1][1].vx = (sint16)(0u);
    car_part_geometry.seam[1][0].vx = (sint16)(0u);
    car_part_geometry.seam[0][1].vx = (sint16)(0u);
    car_part_geometry.seam[0][0].vx = (sint16)(0u);
}

static void vehicle_reset_detail_order(void)
{
    FUNCTION_MARKER(0x80017E44u, "SLUS_009.69");
    uint32 index;
    for (index = 16u; index > 0u; --index)
    {
        vehicle_detail_pool.order[index - 1u] = index - 1u;
    }
}

static uint32 race_signed_divide(uint32 numerator, uint32 denominator)
{
    if (denominator == 0u || (numerator == 0x80000000u && denominator == 0xFFFFFFFFu))
        abort();
    return (uint32)((int32_t)numerator / (int32_t)denominator);
}

/* Player positioning preserves the original fifth argument */
uint32 game_800B5C60(uint32 order, uint32 track, uint32 lateral, uint32 flag, uint32 sequence);

/* Full original MIPS and complete canonical pseudocode 80014544 */
uint32 sub_80014544(void)
{
    uint32 result = race_config.track_kind;
    uint32 index = 0u;
    if (result != 0u)
    {
        uint32 count = race_config.vehicle_count;
        uint32 offset = 0u;
        if ((int32_t)count > 0)
        {
            do
            {
                uint32 numerator = index << 12u;
                uint32 angle = race_signed_divide(numerator, count);
                uint32 sine = (uint32)draft_agent3_missing_8004388C(angle);
                uint32 cosine;
                index += 1u;
                count = race_config.vehicle_count;
                angle = race_signed_divide(numerator, count);
                vehicle_position[offset / 952u][1] = (sint32)(uint32)(0u);
                vehicle_position[offset / 952u][0] = (sint32)(uint32)(sine * 800u);
                cosine = (uint32)draft_agent3_missing_800437EC(angle);
                count = race_config.vehicle_count;
                angle = race_signed_divide(numerator, count);
                result = (int32_t)index < (int32_t)count ? 1u : 0u;
                vehicle_position[offset / 952u][2] = (sint32)(uint32)(cosine * 800u);
                vehicle_angles[offset / 952u][1] = (sint32)((angle + 2048u) << 8u);
                offset += 952u;
            } while (result != 0u);
        }
    }
    else
    {
        uint32 track = level_info.start_section;
        uint32 sequence = track_map_section(track);
        uint32 count = race_config.vehicle_count;
        uint32 lateral = level_info.start_lateral;
        result = sequence;
        if ((int32_t)count > 0)
        {
            do
            {
                uint32 type, order, flag = 0u;
                if ((int32_t)track < 0)
                    track += track_world.lap_period;
                type = track_section(track)->type;
                lateral += (uint32)(int32_t)(sint8)r_u8(0x80059464u + type);
                order = race_config.vehicle_count - (index + 1u);
                if (game_selection.mode == 2u)
                {
                    flag = order == 0u ? 1u : 0u;
                    if (game_selection.player_count == 2u && order == 1u)
                        flag = 1u;
                }
                game_800B5C60(order, track, lateral + (order & 1u), flag, sequence);
                type = track_section(track)->type;
                index += 1u;
                count = race_config.vehicle_count;
                track -= 1u;
                sequence -= 1u;
                result = (int32_t)index < (int32_t)count ? 1u : 0u;
                lateral += (uint32)(int32_t)(sint8)r_u8(0x80059458u + type);
            } while (result != 0u);
        }
    }
    return result;
}

/* Full original 80043450 octants and signed table lookup */
uint32 sub_80043450(uint32 x, uint32 z)
{
    uint32 numerator, denominator, origin;
    int subtract;
    if (x == 0u && z == 0u)
        return 0u;
    if ((int32_t)x >= 0)
    {
        if ((int32_t)z > 0)
        {
            if ((int32_t)x < (int32_t)z)
            {
                numerator = (x << 10) + (uint32)((int32_t)z / 2);
                denominator = z;
                origin = 0u;
                subtract = 0;
            }
            else
            {
                numerator = (z << 10) + (uint32)((int32_t)x / 2);
                denominator = x;
                origin = 1024u;
                subtract = 1;
            }
        }
        else if ((int32_t)z < (int32_t)(0u - x))
        {
            numerator = (uint32)((int32_t)z / 2) - (x << 10);
            denominator = z;
            origin = 2048u;
            subtract = 1;
        }
        else
        {
            numerator = (uint32)((int32_t)x / 2) - (z << 10);
            denominator = x;
            origin = 1024u;
            subtract = 0;
        }
    }
    else if ((int32_t)z > 0)
    {
        if ((int32_t)(0u - x) < (int32_t)z)
        {
            numerator = (uint32)((int32_t)z / 2) - (x << 10);
            denominator = z;
            origin = 4096u;
            subtract = 1;
        }
        else
        {
            numerator = (uint32)((int32_t)x / 2) - (z << 10);
            denominator = x;
            origin = 3072u;
            subtract = 0;
        }
    }
    else if ((int32_t)z < (int32_t)x)
    {
        numerator = (x << 10) + (uint32)((int32_t)z / 2);
        denominator = z;
        origin = 2048u;
        subtract = 0;
    }
    else
    {
        numerator = (z << 10) + (uint32)((int32_t)x / 2);
        denominator = x;
        origin = 3072u;
        subtract = 1;
    }
    {
        uint32 index = race_signed_divide(numerator, denominator);
        uint32 value = (uint32)(int32_t)(int16_t)r_u16(0x8005CDB0u + index * 2u);
        return subtract ? origin - value : origin + value;
    }
}

/* Full original GAME B5790 eleven-entry switch */
uint32 game_800B5790(uint32 track)
{
    const TRACK_SECTION *record = track_section(track);
    uint32 type = record->type;
    sint32 x = 0, z = 0;
    if (type >= 1u && type <= 11u)
    {
        uint32 first = record->first_vertex + (type == 6u || type == 7u);
        uint32 second = record->second_vertex + (type == 3u || type == 4u);
        const TRACK_VERTEX *a = track_vertex(first), *b = track_vertex(second);
        const TRACK_VERTEX *c = track_vertex(first + 1u), *d = track_vertex(second + 1u);
        x = b->coord[0] - a->coord[0] + d->coord[0] - c->coord[0];
        z = b->coord[2] - a->coord[2] + d->coord[2] - c->coord[2];
        x /= 4;
        z /= 4;
    }
    return sub_80043450((uint32)x, (uint32)z);
}

/* Full original GAME 9A114 object-reset writes and renderer call */
uint32 game_8009A114(uint32 object)
{
    uint32 i, angle, x, y, z;
    vehicle_position[((object - 0x80066D14u) / 952u)][1] = (sint32)(uint32)(0xC0000000u);
    vehicle_drive[(object - 0x80066D14u) / 952u].gear = 2u;
    vehicle_drive[(object - 0x80066D14u) / 952u].wheelspin_mask = 0u;
    vehicle_motion[(object - 0x80066D14u) / 952u].recovery_mode = 0u;
    vehicle_angular_velocity[(object - 0x80066D14u) / 952u][0] = 0;
    vehicle_angular_velocity[(object - 0x80066D14u) / 952u][1] = 0;
    vehicle_angular_velocity[(object - 0x80066D14u) / 952u][2] = 0;
    vehicle_velocity[((object - 0x80066D14u) / 952u)][0] = (sint32)(uint32)(0u);
    vehicle_velocity[((object - 0x80066D14u) / 952u)][1] = (sint32)(uint32)(0u);
    vehicle_velocity[((object - 0x80066D14u) / 952u)][2] = (sint32)(uint32)(0u);
    vehicle_motion[(object - 0x80066D14u) / 952u].recovery_ticks = 0u;
    vehicle_ground[(object - 0x80066D14u) / 952u].airborne_mask = 0u;
    vehicle_drive[(object - 0x80066D14u) / 952u].rpm = 400u;
    for (i = 0u; i < 4u; ++i)
    {
        vehicle_ground[(object - 0x80066D14u) / 952u].travel_velocity[i] = 0;
        vehicle_ground[(object - 0x80066D14u) / 952u].travel[i] = 0;
    }
    angle = (uint32)vehicle_angles[(object - 0x80066D14u) / 952u][1];
    x = (uint32)vehicle_position[((object - 0x80066D14u) / 952u)][0];
    y = (uint32)vehicle_position[((object - 0x80066D14u) / 952u)][1];
    z = (uint32)vehicle_position[((object - 0x80066D14u) / 952u)][2];
    vehicle_orientation[(object - 0x80066D14u) / 952u].euler[0] = 0;
    vehicle_angles[(object - 0x80066D14u) / 952u][0] = 0;
    vehicle_orientation[(object - 0x80066D14u) / 952u].euler[2] = 0;
    vehicle_angles[(object - 0x80066D14u) / 952u][2] = 0;
    vehicle_orientation[(object - 0x80066D14u) / 952u].transform.t[1] = (sint32)y >> 8;
    vehicle_orientation[(object - 0x80066D14u) / 952u].euler[1] = (sint16)((uint16)((sint32)angle >> 8));
    vehicle_orientation[(object - 0x80066D14u) / 952u].transform.t[0] = (sint32)x >> 8;
    vehicle_orientation[(object - 0x80066D14u) / 952u].transform.t[2] = (sint32)z >> 8;
    game_8009A200(object);
    for (i = 4u; i != 0u; --i)
    {
        vehicle_ground[(object - 0x80066D14u) / 952u].clearance[i - 1u] = 0;
    }
    vehicle_angular_velocity[(object - 0x80066D14u) / 952u][0] = 0;
    vehicle_angular_velocity[(object - 0x80066D14u) / 952u][2] = 0;
    vehicle_velocity[((object - 0x80066D14u) / 952u)][1] = (sint32)(uint32)(0u);
    return object - 4u;
}

/* Full original GAME B4BEC cache window update */
void ai_update_lookahead(AI_DRIVER *cache)
{
    FUNCTION_MARKER(0x800B4BECu, "GAME.BIN");
    int32_t distance = (int16_t)(uint16)cache->forward_speed / 64;
    uint32 track, count, result;
    if (distance < 2)
        distance = 2;
    else if (distance >= 5)
        distance = 4;
    track = (uint32)(int32_t)(int16_t)(uint16)vehicle_track[cache->car].next_section + (uint32)distance;
    count = track_world.lap_period;
    if ((int32_t)track >= (int32_t)count)
        track -= count;
    if (cache->route == &ai_left_route)
    {
        cache->target_section = (sint16)track;
        cache->target_sample = (sint16)track;
    }
    else
    {
        result = track_unmap_section(track);
        cache->target_sample = (sint16)track;
        cache->target_section = (sint16)((result == 0xFFFFFFFFu ? track : result));
    }
}

/* Full original GAME B5D68 projected along-track coordinate */
uint32 track_project_progress(uint32 track, const sint32 position[3])
{
    FUNCTION_MARKER(0x800B5D68u, "GAME.BIN");
    const TRACK_SECTION *record;
    const TRACK_VERTEX *first, *second;
    uint32 index, dx, dz, x, z, squares, dot, denominator;
    if (race_config.track_kind == 1u)
        return 0u;
    record = track_section(track);
    index = record->second_vertex;
    first = track_vertex(index);
    second = track_vertex((index + (record->lanes & 15u) + (uint32)(sint32)track_edge_rules[record->type].outer_second_bias));
    x = (uint32)(sint32)first->coord[0];
    z = (uint32)(sint32)first->coord[2];
    dx = (uint32)(sint32)second->coord[0] - x;
    dz = (uint32)(sint32)second->coord[2] - z;
    squares = dx * dx + dz * dz;
    dot = ((uint32)(position[0] >> 8) - (record->origin[0] + x)) * dx;
    dot += ((uint32)(position[2] >> 8) - (record->origin[2] + z)) * dz;
    if ((int32_t)squares < 0)
        squares += 255u;
    denominator = (uint32)((int32_t)squares >> 8);
    return race_signed_divide(dot, denominator);
}

/* Full original GAME B5EA4 length-scaled along-track difference */
uint32 game_800B5EA4(uint32 track, uint32 along, uint32 baseline)
{
    const TRACK_SECTION *record = track_section(track);
    uint32 index = record->second_vertex;
    const TRACK_VERTEX *first = track_vertex(index);
    const TRACK_VERTEX *second = track_vertex((index + (record->lanes & 15u) + (uint32)(sint32)track_edge_rules[record->type].outer_second_bias));
    uint32 dx = (uint32)(sint32)second->coord[0] - (uint32)(sint32)first->coord[0];
    uint32 dz = (uint32)(sint32)second->coord[2] - (uint32)(sint32)first->coord[2];
    uint32 result = sub_8003B674(dx * dx + dz * dz) * (along - baseline);
    if ((int32_t)result < 0)
        result += 255u;
    return (uint32)((int32_t)result >> 8);
}

/* Full original GAME B5B7C player cache update */
uint32 ai_project_car(uint32 order)
{
    FUNCTION_MARKER(0x800B5B7Cu, "GAME.BIN");
    AI_DRIVER *cache = &ai_drivers[order];
    uint32 result, mapped;
    ai_update_lookahead(cache);
    result = track_project_progress((uint32)(int32_t)(int16_t)(uint16)vehicle_track[order].section, vehicle_position[order]);
    cache->projection_center = (sint16)result;
    mapped = (uint32)(int32_t)(int16_t)(uint16)vehicle_track[order].next_section;
    result = game_800B5EA4((uint32)(int32_t)(int16_t)(uint16)vehicle_track[order].section, (uint32)(int32_t)(int16_t)(uint16)cache->projection_center, ai_route_point(cache->route, mapped)->lateral);
    cache->offset = (sint16)result;
    return result;
}

/* Full original GAME B5C60 five-argument player positioning */
uint32 game_800B5C60(uint32 order, uint32 track, uint32 lateral, uint32 flag, uint32 sequence)
{
    uint32 offset = order * 952u;
    (vehicle_track[order].section = (sint16)(uint16)((uint16)track));
    (vehicle_track[order].lane = (uint8)((uint8)lateral));
    track_place((TRACK_LOCATION *)&vehicle_track[order], vehicle_position[order]);
    vehicle_angles[offset / 952u][1] = (sint32)(game_800B5790((uint32)(int32_t)(int16_t)(uint16)vehicle_track[order].section) << 8);
    if (flag != 0u)
    {
        draft_agent1_missing_diagnostic("%s", (const char *)psx_addr(0x8008BC9Cu, 1u));
        vehicle_angles[offset / 952u][1] = (sint32)((uint32)vehicle_angles[offset / 952u][1] + 0x80000u);
    }
    track_map_location((TRACK_LOCATION *)&vehicle_track[order]);
    (vehicle_track[order].progress = (sint16)(uint16)((uint16)sequence));
    (vehicle_track[order].max_progress = (sint16)(uint16)((uint16)sequence));
    game_8009A114(0x80066D14u + offset);
    return ai_project_car(order);
}

/* Full original GAME B7E20 alternate-race cache initialization */
uint32 race_init_arena_drivers(void)
{
    FUNCTION_MARKER(0x800B7E20u, "GAME.BIN");
    uint32 result, index = 0u;
    memset(ai_drivers, 0, sizeof(ai_drivers));
    ai_left_route.count = ai_right_route.count = 0u;
    result = race_config.vehicle_count;
    if ((int32_t)result > 0)
    {
        do
        {
            uint32 count, numerator, remainder, height;
            AI_DRIVER *cache = &ai_drivers[index];
            cache->throttle = (sint16)ai_levels[race_roster[index].ai[1]].arena_throttle;
            cache->player_divisor = (uint8)ai_levels[race_roster[index].ai[4]].arena_player_divisor;
            height = ai_levels[race_roster[index].ai[2]].arena_wander_divisor;
            cache->car = (uint8)index;
            cache->action = 1u;
            count = race_config.vehicle_count;
            numerator = index + (uint32)((int32_t)count / 2);
            race_signed_divide(numerator, count);
            remainder = (uint32)((int32_t)numerator % (int32_t)count);
            cache->target = (uint8)remainder;
            count = race_config.vehicle_count;
            ++index;
            result = 600u;
            cache->action_timer = (sint16)result;
            cache->wander_divisor = (sint16)height;
            if ((int32_t)index >= (int32_t)count)
                break;
        } while (1);
    }
    return result;
}

static void ai_load_route(AI_ROUTE *route, const char *filename)
{
    char path[256];
    uint8 data[AI_ROUTE_CAPACITY * 3];
    uint32 bytes, i;
    snprintf(path, sizeof(path), "%s%s", race_config.level_path, filename);
    bytes = data_file_size(path, 1u);
    draft_agent1_missing_diagnostic("LOADING %s\n", path);
    if (!bytes || bytes % 3u || bytes > sizeof(data) || data_file_read(path, data, sizeof(data)) != bytes)
        abort();
    route->count = bytes / 3u;
    for (i = 0; i < route->count; ++i)
    {
        route->points[i].lateral = data[i * 3u];
        route->points[i].heading = data[i * 3u + 1u];
        route->points[i].speed = data[i * 3u + 2u];
    }
}

const AI_ROUTE_POINT *ai_route_point(const AI_ROUTE *route, uint32 section)
{
    XASSERT(route && section < route->count);
    if (!route || section >= route->count)
        abort();
    return &route->points[section];
}

/* Full original GAME B44F0 track-file loading and player cache initialization */
uint32 race_init_track_drivers(void)
{
    FUNCTION_MARKER(0x800B44F0u, "GAME.BIN");
    uint32 result, index = 0u;
    memset(ai_drivers, 0, sizeof(ai_drivers));
    ai_left_route.count = ai_right_route.count = 0u;
    if (race_config.track_kind == 0u)
    {
        ai_load_route(&ai_left_route, "LEFT.TRK");
        ai_load_route(&ai_right_route, "RIGHT.TRK");
    }
    result = race_config.vehicle_count;
    if ((int32_t)result > 0)
    {
        do
        {
            uint32 side;
            AI_DRIVER *cache = &ai_drivers[index];
            cache->pursuit_divisor = (sint16)ai_levels[race_roster[index].ai[0]].pursuit_divisor;
            cache->speed_scale = (sint16)ai_levels[race_roster[index].ai[1]].speed_scale;
            cache->throttle = (sint16)ai_levels[race_roster[index].ai[1]].throttle;
            cache->impact_delay = (sint16)ai_levels[race_roster[index].ai[1]].impact_delay;
            cache->wander_divisor = (sint16)ai_levels[race_roster[index].ai[2]].wander_divisor;
            cache->catch_up = (uint8)ai_levels[race_roster[index].ai[5]].catch_up;
            cache->slowdown = (uint8)ai_levels[race_roster[index].ai[6]].slowdown;
            cache->player_divisor = (uint8)ai_levels[race_roster[index].ai[4]].pursuit_divisor;
            cache->penalty_duration = (sint16)ai_levels[race_roster[index].ai[7]].penalty_duration;
            cache->car = (uint8)index;
            cache->action = 5u;
            cache->action_timer = 360u;
            side = level_info.start_side;
            if (side == 0u)
            {
                cache->right = 0u;
                cache->route = &ai_left_route;
            }
            else if (side == 1u)
            {
                cache->right = 1u;
                cache->route = &ai_right_route;
            }
            ai_section_order[index].car = (sint16)index;
            result = race_config.vehicle_count;
            ++index;
            result = (uint32)((int32_t)index < (int32_t)result);
        } while (result != 0u);
    }
    return result;
}

CIRCUIT_STREAM circuit_stream;

static void race_load_circuit(int compressed)
{
    char path[256];
    uint32 capacity, bytes, i, count;
    uint8 *buffer;
    snprintf(path, sizeof(path), "%sCIR%d.DAT", race_config.level_path, (sint32)race_config.level);
    capacity = data_file_aligned_size(path, 1u);
    buffer = psx_addr(resource_heap_alloc_guest(capacity), capacity);
    draft_agent1_missing_diagnostic("LOADING %s\n", path);
    bytes = data_file_read(path, buffer, capacity);
    if (bytes < 4u)
        abort();
    count = xport_load_le32(buffer);
    if (count > CIRCUIT_ENTRY_CAPACITY || count > (bytes - 4u) / 4u)
        abort();
    memset(&circuit_stream, 0, sizeof(circuit_stream));
    circuit_stream.count = count;
    for (i = 0; i < count; ++i)
    {
        uint32 offset = xport_load_le32(buffer + 4u + i * 4u);
        uint32 end = i + 1u < count ? xport_load_le32(buffer + 8u + i * 4u) : bytes;
        if (offset < 4u + count * 4u || end > bytes || offset > end || end - offset < 28u)
            abort();
        if (compressed)
            circuit_stream.sections[i] = rnc_record(buffer + offset, end - offset);
        else
        {
            MODEL_MESH *model = &circuit_stream.arena_models[i];
            model->data = buffer + offset;
            model->bytes = end - offset;
            scene_validate_packed(*model);
        }
    }
}

static void arena_load_models(void)
{
    FUNCTION_MARKER(0x800B8AA0u, "GAME.BIN");
    uint32 i;
    race_load_circuit(0);
    for (i = 0; i < circuit_stream.count; ++i)
    {
        MODEL_HEADER *header = (MODEL_HEADER *)circuit_stream.arena_models[i].data;
        header->pos.x /= 256;
        header->pos.y /= 256;
        header->pos.z /= 256;
    }
}

static void circuit_init_sections(void)
{
    FUNCTION_MARKER(0x800B88D0u, "GAME.BIN");
    uint32 port, i;
    race_load_circuit(1);
    if (circuit_stream.count != (track_world.lap_period + 11u) / 12u || !circuit_stream.count)
        abort();
    circuit_stream.distance = race_config.split_active == 1u ? 35u : 47u;
    circuit_stream.slot_count = (circuit_stream.distance + 1u) / 6u + 1u;
    for (i = 0; i < circuit_stream.slot_count; ++i)
    {
        for (port = 0; port < 2u; ++port)
        {
            CIRCUIT_SLOT *slot = &circuit_stream.slots[port][i];
            slot->section = -1;
        }
    }
}

/* Full original MIPS and complete canonical pseudocode 8001CBE8 */
uint32 sub_8001CBE8(void)
{
    uint32 voice = 0u, count = race_config.vehicle_count, result, index = 0u, offset = 0u;
    while ((int32_t)voice < ((int32_t)count >= 5 ? 4 : (int32_t)count))
    {
        audio_play_sound(39u, voice, 0u, 4096, vehicle_position[voice], vehicle_velocity[voice]);
        count = race_config.vehicle_count;
        ++voice;
    }
    result = race_config.last_local_player;
    if ((int32_t)result >= 0)
    {
        voice = 4u;
        do
        {
            uint32 frame, limit;
            audio_play_sound(23u, voice, 0u, 4096, vehicle_position[offset / 952u], NULL);
            sound_local[voice - 4u].loop_sound = 0u;
            sound_local[voice - 4u].reset_flag = 0u;
            sound_local[index].reset_word = 0u;
            frame = race_clock.tick;
            limit = race_config.last_local_player;
            offset += 952u;
            ++voice;
            ++index;
            sound_local[index - 1u].start_tick = frame;
            result = (uint32)((int32_t)limit < (int32_t)index);
        } while (result == 0u);
    }
    sound_control.split_updates = 0u;
    return result;
}
