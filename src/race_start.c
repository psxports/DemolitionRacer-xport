#include "game.h"
#include "race_scene_packets.h"
#include "psx_gpu.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void fragments_init(void);
static uint32 vehicle_upload_roster_colors(void);
static uint32 race_init_arena_drivers(void);
static uint32 race_init_track_drivers(void);
static uint32 audio_start_vehicle_voices(void);

TRACK_WORLD track_world;
AI_ROUTE ai_left_route, ai_right_route;
LEVEL_INFO level_info;
uint32 fog_palette[256];

static void fog_build_palette(const SVECTOR *far_input, const SVECTOR *color_input)
{
    FUNCTION_MARKER(0x80040640, "SLUS_009.69");
    uint32 index;
    SVECTOR color, far_color;
    VECTOR interpolated;
    xport_gte_write_data(6, 0);
    for (index = 0; index < 256; ++index)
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
        fog_palette[index] = xport_gte_read_data(22);
    }
}

static void arena_load_models(void);
static void circuit_init_sections(void);

typedef struct TRACK_DIRECTORY
{
    uint32 sections_offset, lap_period, vertices_offset, vertex_count;
    uint32 section_count, branch_count, surfaces_offset, section_data_offset;
} TRACK_DIRECTORY;

typedef struct LEVEL_START_RECORD
{
    uint32 track_kind;
    SVECTOR fog_colors[7];
    uint32 section, lateral, side;
} LEVEL_START_RECORD;

typedef struct ARENA_MARKER
{
    sint32 x, reserved, z, angle;
} ARENA_MARKER;

typedef char TRACK_DIRECTORY_SIZE_CHECK[sizeof(TRACK_DIRECTORY) == 32 ? 1 : -1];
typedef char ARENA_MARKER_SIZE_CHECK[sizeof(ARENA_MARKER) == 16 ? 1 : -1];
typedef char TRACK_BRANCH_SIZE_CHECK[sizeof(TRACK_BRANCH) == 6 ? 1 : -1];
typedef char LEVEL_START_SIZE_CHECK[sizeof(LEVEL_START_RECORD) == 72 ? 1 : -1];
typedef char LEVEL_ARRAY_SIZE_CHECK[sizeof(LEVEL_ROUTE_EVENT) == 4 && sizeof(LEVEL_REVERB_ZONE) == 6 && sizeof(LEVEL_HEALTH) == 4 && sizeof(LEVEL_RESULT_RULE) == 4 ? 1 : -1];

typedef struct TRACK_INPUT
{
    uint8 *geometry;
    uint32 geometry_bytes;
    const uint8 *arena;
    uint32 arena_bytes;
} TRACK_INPUT;

static const uint8 *race_load_level_resources(TRACK_INPUT *track);
static void track_init_world(const TRACK_INPUT *track);
static uint32 race_assign_drivers(void);
static uint32 vehicle_clear_active_slots(void);
static uint32 vehicle_init_active_slots(void);
static uint32 vehicle_set_detail_distances(void);
static void vehicle_init_panel_packets(void);
static void vehicle_reset_detail_order(void);
static uint32 race_position_grid(void);
static uint32 wheel_init_contact_offset(void);
static uint32 vehicle_init_shadow_packets(void);

static void race_lookup_flares(void)
{
    FUNCTION_MARKER(0x80041694, "SLUS_009.69");
    /* the lookups emit diagnostics even though the results have no readers */
    texture_lookup("Flare2");
    texture_lookup("Flare7");
}

void race_prepare(void)
{
    FUNCTION_MARKER(0x80014BC4, "SLUS_009.69");
    const uint8 *metadata;
    TRACK_INPUT track = {0};
    uint32 value, other, capacity, index;
    resource_heap_init(RACE_RESOURCE_BYTES);
    if (race_config.split_active != 0)
    {
        race_clock.step = 320;
        value = 8000;
    }
    else
    {
        race_clock.step = 256;
        value = 19200;
    }
    scene_packets.subdivision_threshold = value;
    metadata = race_load_level_resources(&track);
    frame_init_ordering_tables(0x1201);
    projection_set_ot_depth_shift(2);
    frame_set_display_mode(0);
    value = game_settings.scr_x;
    other = game_settings.scr_y;
    frame_state.buffers[0].display.screen.x = (sint16)value;
    frame_state.buffers[1].display.screen.x = (sint16)value;
    frame_state.buffers[0].display.screen.y = (sint16)other;
    frame_state.buffers[1].display.screen.y = (sint16)other;
    projection_set_distance(144);
    if (race_config.split_active != 0)
    {
        scene_packets_init(0xE000);
        value = 44000;
    }
    else
    {
        scene_packets_init(0x16000);
        value = 0x10000;
    }
    projection_set_far_clip(value);
    if (race_config.track_kind != 0)
    {
        capacity = 0x48000;
    }
    else if (race_config.split_active != 0)
    {
        capacity = 0x58000;
    }
    else
    {
        capacity = 0x3C000;
    }
    resource_stream_init(resource_heap_alloc(capacity), capacity);
    fragments_init();
    level_init_lighting(metadata);
    track_init_world(&track);
    race_lookup_flares();
    audio_load_vehicle_bank(0);
    race_assign_drivers();
    vehicle_clear_active_slots();
    vehicle_load_models();
    vehicle_init_active_slots();
    vehicle_set_detail_distances();
    vehicle_init_wheel_packets();
    car_parts_init_geometry();
    for (index = 0; (sint32)index < (sint32)race_config.vehicle_count; ++index)
    {
        uint32 count;
        wheel_mesh_init(index, &wheel_geometry);
        count = race_config.vehicle_count;
        vehicle_motion[index].random_seed = 0xEB312789;
        if ((sint32)(index + 1) >= (sint32)count)
            break;
    }
    vehicle_init_materials(47);
    vehicle_upload_roster_colors();
    vehicle_init_panel_packets();
    vehicle_reset_detail_order();
    if (race_config.track_kind != 0)
        race_init_arena_drivers();
    else
        race_init_track_drivers();
    race_position_grid();
    vehicle_init_surface_palette();
    hud_init();
    race_camera[0].preset_idx = 2;
    race_camera[1].preset_idx = 2;
    camera_apply_preset(vehicle_orientation[0].euler.component, 1, 0);
    camera_apply_preset(vehicle_orientation[1].euler.component, 1, 1);
    flare_init();
    collision_grid_init();
    surface_trails_init();
    scene_init_objects();
    race_reset_scores();
    fog_build_palette(&level_info.fog[race_config.environment_variant].far_color, &level_info.fog[race_config.environment_variant].color);
    effects_init();
    vehicle_effects_init();
    race_font_packets_init();
    replay_init();
    debris_init();
    race_intro_start();
    race_fade_init();
    value = race_config.track_kind;
    race_flow.fade_requested = 0;
    race_flow.finish_state = 0;
    race_flow.finish_input_ticks = 60;
    race_flow.finish_hold_ticks = 60;
    frame_state.environment_submits = 0;
    if (value != 0)
        arena_load_models();
    else
        circuit_init_sections();
    race_camera[0].preset_idx = 2;
    camera_apply_preset(vehicle_orientation[0].euler.component, 1, 0);
    camera_init_scripts(metadata);
    /* Finish native loading without the timed CD fade and thirteen idle fields */
    value = game_settings.music_volume;
    game_settings.music_volume = 0;
    music_update_volume();
    music_end_stream();
    game_settings.music_volume = value;
    audio_start_vehicle_voices();
    audio_lock_race_voices();
    race_flow.repeat_requested = 0;
    pad_apply_settings(0);
    pad_apply_settings(1);
    loading_screen_clear();
    race_results.reset_menu = 1;
}

static const uint8 *level_read_directory(TRACK_INPUT *track, uint8 *data, uint32 bytes)
{
    uint32 entries, index, geometry, info, previous;
    XASSERT(bytes >= 12);
    const uint32 *directory = (const uint32 *)data;
    entries = directory[0];
    XASSERT(entries >= 2 && entries <= (bytes - 4) / 4);
    previous = 4 + entries * 4;
    for (index = 1; index <= entries; ++index)
    {
        uint32 offset = directory[index];
        XASSERT(offset >= previous && offset <= bytes);
        previous = offset;
    }
    geometry = directory[1];
    info = directory[2];
    XASSERT(!((entries > 2 ? directory[3] : bytes) - info < 2852));
    track->geometry = data + geometry;
    track->geometry_bytes = info - geometry;
    if (entries >= 20)
    {
        uint32 arena = directory[20];
        track->arena = data + arena;
        track->arena_bytes = bytes - arena;
    }
    memset(level_models.objects, 0, sizeof(level_models.objects));
    for (index = 0; index < 16 && index + 4 <= entries; ++index)
    {
        uint32 start = directory[3 + index];
        uint32 limit = directory[4 + index];
        SCENE_MODEL *model = level_models.objects + index;
        if (limit - start < sizeof(MODEL_HEADER))
            continue;
        model->data = data + start;
        model->bytes = limit - start;
        MODEL_HEADER header;
        memcpy(&header, model->data, sizeof(header));
        XASSERT(header.signature == 0x00585350 && header.vertices_offset == sizeof(header) && header.vertex_count <= (model->bytes - sizeof(header)) / sizeof(SVECTOR));
    }
    return data + info;
}

static void sky_load_model(SKY_MODEL *model, uint8 *data, uint32 bytes)
{
    MODEL_HEADER header;
    uint32 group, bank, used = 0, face = 0;
    XASSERT(bytes >= sizeof(header));
    memcpy(&header, data, sizeof(header));
    group = header.groups_offset;
    bank = header.packet_offset[0];
    XASSERT(header.signature == 0x00585350 && header.renderer == 8 && header.vertices_offset == sizeof(header) && group == sizeof(header) + header.vertex_count * sizeof(SVECTOR) && group <= bank && bank <= header.packet_offset[1] && header.packet_offset[1] <= bytes && header.packet_offset[1] - bank == bytes - header.packet_offset[1]);
    model->pos = header.pos;
    model->center = header.center;
    model->radius = header.radius;
    for (;;)
    {
        uint32 count, kind, packet_bytes;
        XASSERT(bank - group >= 4);
        uint16 face_count;
        memcpy(&face_count, data + group, sizeof(face_count));
        count = face_count;
        kind = data[group + 2];
        group += 4;
        if (!count)
            break;
        packet_bytes = kind ? 40 : 32;
        XASSERT(kind <= 1 && count <= 16 - face && count <= (bank - group) / 20 && count <= (header.packet_offset[1] - bank - used) / packet_bytes);
        while (count--)
        {
            SKY_FACE *polygon = model->faces + face++;
            uint32 i;
            uint16 indices[4];
            memcpy(indices, data + group, sizeof(indices));
            polygon->vertices[3] = NULL;
            for (i = 0; i < 3 + kind; ++i)
            {
                uint32 vertex = indices[i];
                XASSERT(vertex < header.vertex_count);
                polygon->vertices[i] = (const SVECTOR *)(data + header.vertices_offset + vertex * sizeof(SVECTOR));
            }
            polygon->packet[0] = data + bank + used;
            polygon->packet[1] = data + header.packet_offset[1] + used;
            used += packet_bytes;
            group += 20;
        }
    }
    XASSERT(face == 16 && group == bank && used == header.packet_offset[1] - bank);
}

static void race_load_static_assets(uint8 *data, uint32 bytes)
{
    uint32 start, end, i;
    const uint32 *directory = (const uint32 *)data;
    XASSERT(bytes >= 80 && directory[0] == 19);
    start = directory[1];
    end = directory[2];
    XASSERT(start >= 80 && start <= end && end <= bytes);
    texture_catalog_set(data + start, resource_texture_code(data + start), end - start);
    for (i = 0; i < 18; ++i)
    {
        start = end;
        end = i == 17 ? bytes : directory[3 + i];
        XASSERT(end >= start && end <= bytes && !(start & 3));
        sky_load_model(&level_models.sky[i / 6][i % 6], data + start, end - start);
    }
}

static const uint8 *race_load_level_resources(TRACK_INPUT *track)
{
    FUNCTION_MARKER(0x8001488C, "SLUS_009.69");
    static const char sky_names[16][8] = {
        "T1SKY1A",
        "T1SKY1B",
        "T1SKY1C",
        "T1SKY1D",
        "T1SKY2A",
        "T1SKY2B",
        "T1SKY2C",
        "T1SKY2D",
        "T1SKY3A",
        "T1SKY3B",
        "T1SKY3C",
        "T1SKY3D",
        "T1SKY4A",
        "T1SKY4B",
        "T1SKY4C",
        "T1SKY4D",
    };
    uint8 *sky_data;
    char path[64];
    const uint8 *data;
    uint32 bytes, index;
    uint8 *vram;
    uint8 *static_data;
    uint32 level_bytes;
    uint8 *level_data;
    vram = resource_heap_alloc(0xB0000);
    snprintf(path, sizeof(path), "%sSTREAM.VRM", race_config.level_path);
    texture_upload_vram(vram, data_file_read(path, vram, 0xB0000));
    resource_heap_release(vram);
    vram = resource_heap_alloc(0xB0000);
    strcpy(path, "STATIC\\STATIC.VRM");
    texture_upload_vram(vram, data_file_read(path, vram, 0xB0000));
    resource_heap_release(vram);
    snprintf(path, sizeof(path), "%sLEVEL.DAT", race_config.level_path);
    bytes = data_file_aligned_size(path, 1);
    level_data = resource_heap_alloc(bytes);
    level_bytes = data_file_read(path, level_data, bytes);
    strcpy(path, "STATIC\\STATIC.DAT");
    bytes = data_file_aligned_size(path, 1);
    static_data = resource_heap_alloc(bytes);
    bytes = data_file_read(path, static_data, bytes);
    data = level_read_directory(track, level_data, level_bytes);
    LEVEL_START_RECORD start;
    memcpy(&start, data, sizeof(start));
    race_config.track_kind = start.track_kind;
    level_info.start_section = start.section;
    level_info.start_lateral = start.lateral;
    level_info.start_side = start.side;
    /* the last far color is also the first near color */
    for (index = 0; index < 4; ++index)
    {
        LEVEL_FOG *fog = &level_info.fog[index];
        fog->far_color = start.fog_colors[index];
        fog->far_color.pad = 0;
        fog->color = start.fog_colors[index + 3];
        fog->color.pad = 0;
    }
    memcpy(level_info.route_event, data + 72, sizeof(level_info.route_event));
    memcpy(level_info.reverb, data + 2600, sizeof(level_info.reverb));
    memcpy(level_info.health, data + 2780, sizeof(level_info.health));
    memcpy(level_info.results, data + 2812, sizeof(level_info.results));
    memcpy(level_info.damage_threshold, data + 2844, sizeof(level_info.damage_threshold));
    race_load_static_assets(static_data, bytes);
    snprintf(path, sizeof(path), "%sSKY%1d.DAT", race_config.level_path, (sint32)race_config.environment_variant);
    bytes = data_file_aligned_size(path, 1);
    sky_data = resource_heap_alloc(bytes);
    bytes = data_file_read(path, sky_data, bytes);
    for (index = 0; index < 16; ++index)
    {
        TIM_IMAGE image = texture_tim_entry(sky_data, bytes, index + 1);
        const TEXTURE_RECORD *texture = texture_lookup(sky_names[index]);
        texture_upload_tim(image, texture->x, texture->y, texture->clut_x, texture->clut_y, 1);
        DrawSync(0);
    }
    resource_heap_release(sky_data);
    return data;
}

FRAGMENT_POOL fragments;

static void fragments_init(void)
{
    FUNCTION_MARKER(0x800BB568, "GAME.BIN");
    uint32 i;
    {
        sint32 registered = gpu_register_packet_range(fragments.packets, sizeof(fragments.packets));
        XASSERT(registered);
    }
    fragments.active = NULL;
    fragments.available = NULL;
    for (i = FRAGMENT_CAPACITY; i > 0; --i)
    {
        SCENE_FRAGMENT *node = &fragments.nodes[i - 1];
        node->packets = fragments.packets[i - 1];
        node->next = fragments.available;
        fragments.available = node;
    }
}

/* Full original MIPS and complete canonical pseudocode 8002BF28 */
static void track_init_world(const TRACK_INPUT *track)
{
    FUNCTION_MARKER(0x8002BF28, "SLUS_009.69");
    const uint8 *block = track->geometry;
    uint32 index;
    if (race_config.track_kind != 0)
    {
        const uint8 *records = track->arena;
        uint32 arena_bytes = track->arena_bytes;
        uint32 first;
        XASSERT(arena_bytes >= 36 && track->geometry_bytes >= 4);
        track_world.branch_count = 0;
        track_world.sections = NULL;
        track_world.vertices = NULL;
        track_world.vertex_count = 0;
        track_world.section_count = 0;
        track_world.surfaces = NULL;
        track_world.surface_bytes = 0;
        sint16 dimensions[2];
        memcpy(dimensions, block, sizeof(dimensions));
        track_world.grid_spacing = dimensions[0];
        track_world.grid_width = dimensions[1];
        XASSERT((sint32)track_world.grid_spacing > 0 && (sint32)track_world.grid_width >= 2 && track->geometry_bytes - 4u == track_world.grid_width * track_world.grid_width * sizeof(sint16));
        track_world.grid_samples = track_world.grid_width * track_world.grid_width;
        track_world.grid_heights = (const sint16 *)(block + 4);
        memcpy(&first, records, sizeof(first));
        XASSERT(first <= 0x7FFF && first <= (arena_bytes - 4) / 16 - 2);
        free(track_world.arena_sections);
        track_world.arena_section_count = first + 2;
        track_world.arena_sections = (TRACK_ARENA_SECTION *)malloc((size_t)track_world.arena_section_count * sizeof(*track_world.arena_sections));
        XASSERT(track_world.arena_sections);
        for (index = 0; index < track_world.arena_section_count; ++index)
        {
            TRACK_ARENA_SECTION *section = track_world.arena_sections + index;
            ARENA_MARKER marker;
            memcpy(&marker, records + 4 + index * sizeof(marker), sizeof(marker));
            section->x = marker.x;
            section->z = marker.z;
            section->angle = marker.angle;
        }
        track_world.arena_last_section = first;
    }
    else
    {
        uint32 geometry_bytes = track->geometry_bytes;
        track_world.grid_heights = NULL;
        track_world.grid_samples = 0;
        TRACK_DIRECTORY directory;
        XASSERT(geometry_bytes >= sizeof(directory));
        memcpy(&directory, block, sizeof(directory));
        uint32 sections = directory.sections_offset;
        uint32 vertices = directory.vertices_offset;
        uint32 surfaces = directory.surfaces_offset;
        uint32 count = directory.lap_period;
        XASSERT(count && count <= directory.section_count && sections == directory.section_data_offset && sections >= surfaces && !(sections & 3) && sections <= vertices && vertices <= geometry_bytes && directory.section_count == (vertices - sections) / sizeof(TRACK_SECTION) && !((vertices - sections) % sizeof(TRACK_SECTION)));
        XASSERT(surfaces <= geometry_bytes && surfaces >= sizeof(directory) && directory.branch_count <= TRACK_BRANCH_LIMIT && directory.branch_count <= (surfaces - sizeof(directory)) / sizeof(TRACK_BRANCH));
        track_world.branch_count = directory.branch_count;
        memcpy(track_world.branches, block + sizeof(directory), directory.branch_count * sizeof(TRACK_BRANCH));
        track_world.sections = (TRACK_SECTION *)(track->geometry + sections);
        track_world.vertex_count = directory.vertex_count;
        XASSERT(track_world.vertex_count && track_world.vertex_count <= (geometry_bytes - vertices) / sizeof(TRACK_VERTEX));
        track_world.vertices = (const TRACK_VERTEX *)(block + vertices);
        track_world.lap_period = count;
        track_world.section_count = directory.section_count;
        track_world.surfaces = block + surfaces;
        track_world.surface_bytes = sections - surfaces;
        track_world.sections[0].type = 9;
        track_world.sections[0].link = (sint16)(count - 1);
        track_world.sections[count - 1].link = 0;
        track_world.sections[count - 1].type = 10;
    }
}

/* Full original MIPS and complete canonical pseudocode 8001C9F8 */

/* Full GAME MIPS CFG 800B4340 through 800B4428 */
static uint32 race_assign_drivers(void)
{
    FUNCTION_MARKER(0x800B4340, "GAME.BIN");
    uint32 index;
    uint32 count;
    if (race_config.split_active == 0)
    {
        uint32 mode = race_flow.attract_active;
        race_config.vehicle_count = online_active() ? online_field_size() : 16;
        race_flow.control_kind[0] = mode != 0 ? 1 : 0;
        index = 1;
        if ((sint32)race_config.vehicle_count > 1)
        {
            do
            {
                race_flow.control_kind[index] = 2;
                count = race_config.vehicle_count;
                index += 1;
            } while ((sint32)index < (sint32)count);
        }
    }
    else
    {
        race_config.vehicle_count = 12;
        race_flow.control_kind[0] = 0;
        race_flow.control_kind[1] = 0;
        index = 2;
        do
        {
            race_flow.control_kind[index] = 2;
            count = race_config.vehicle_count;
            index += 1;
        } while ((sint32)index < (sint32)count);
    }
    count = race_config.vehicle_count;
    collision_grid.object_base = count;
    return count;
}

/* Full original MIPS and complete canonical pseudocode 80016A54 */
static uint32 vehicle_clear_active_slots(void)
{
    FUNCTION_MARKER(0x80016A54, "SLUS_009.69");
    uint32 result = race_config.vehicle_count;
    uint32 index = 0;
    if ((sint32)result > 0)
    {
        do
        {
            memset(&vehicle_models[index], 0, sizeof(vehicle_models[index]));
            memset(&race_flow.standings[index], 0, sizeof(race_flow.standings[index]));
            vehicle_light_zone[index] = 0;
            memset(vehicle_track + index, 0, sizeof(*vehicle_track));
            memset(vehicle_contacts[index], 0, sizeof(vehicle_contacts[index]));
            memset(vehicle_velocity[index].component, 0, sizeof(vehicle_velocity[index].component));
            memset(vehicle_position[index].component, 0, sizeof(vehicle_position[index].component));
            memset(&vehicle_damage[index], 0, sizeof(vehicle_damage[index]));
            memset(&vehicle_appearance[index], 0, sizeof(vehicle_appearance[index]));
            memset(&vehicle_drive[index], 0, sizeof(vehicle_drive[index]));
            memset(&vehicle_motion[index], 0, sizeof(vehicle_motion[index]));
            memset(&vehicle_ground[index], 0, sizeof(vehicle_ground[index]));
            memset(&vehicle_orientation[index], 0, sizeof(vehicle_orientation[index]));
            memset(vehicle_angles[index].component, 0, sizeof(vehicle_angles[index].component));
            memset(vehicle_angular_velocity[index].component, 0, sizeof(vehicle_angular_velocity[index].component));
            index += 1;
            result = (sint32)index < (sint32)race_config.vehicle_count ? 1 : 0;
        } while (result != 0);
    }
    return result;
}

/* Full original MIPS and complete canonical pseudocode 80016AB4 */
static uint32 vehicle_init_active_slots(void)
{
    FUNCTION_MARKER(0x80016AB4, "SLUS_009.69");
    uint32 index = 0;
    if ((sint32)race_config.vehicle_count > 0)
    {
        do
        {
            uint32 part;
            vehicle_motion[index].owner = (uint8)index;
            if (race_flow.control_kind[index] != 0 && !online_driver(index))
            {
                vehicle_drive[index].spec = &opponent_drive_spec;
                vehicle_motion[index].mass = 32;
            }
            else
            {
                vehicle_drive[index].spec = &local_drive_spec;
                vehicle_motion[index].mass = 13;
            }
            vehicle_drive[index].gear = 2;
            vehicle_motion[index].collision_partner = -1;
            vehicle_motion[index].distant = 0;
            vehicle_ground[index].surface_type = 1;
            for (part = 0; part < 4; ++part)
            {
                vehicle_ground[index].surface_emitter[part] = 255;
                vehicle_ground[index].wheel_mount[part] = wheel_geometry.mount[part];
            }
            race_flow.order[index] = (uint8)index;
            vehicle_integrate_motion(index);
            index += 1;
        } while ((sint32)index < (sint32)race_config.vehicle_count);
    }
    return wheel_init_contact_offset();
}

/* Full original MIPS and complete canonical pseudocode 80017B74 */
static uint32 vehicle_set_detail_distances(void)
{
    FUNCTION_MARKER(0x80017B74, "SLUS_009.69");
    uint32 first, second, result;
    vehicle_init_shadow_packets();
    if (race_flow.replay_active == 1 || race_flow.attract_active != 0)
    {
        first = 1000000;
        second = 16000000;
        result = second;
    }
    else if (race_config.split_active != 0)
    {
        first = 15625;
        second = 1000000;
        result = first;
    }
    else
    {
        first = 190969;
        second = 1000000;
        result = second;
    }
    vehicle_detail_pool.full_detail_distance_squared = first;
    vehicle_detail_pool.simple_wheel_distance_squared = second;
    return result;
}

/* Full original MIPS and complete canonical pseudocode 80017C14 */
static uint32 vehicle_upload_roster_colors(void)
{
    FUNCTION_MARKER(0x80017C14, "SLUS_009.69");
    uint32 result = race_config.vehicle_count;
    uint32 index = 0;
    if ((sint32)result > 0)
    {
        do
        {
            vehicle_upload_lights(index, 0);
            vehicle_upload_paint(index, race_roster[index].colors[0], race_roster[index].colors[1]);
            result = race_config.vehicle_count;
            index += 1;
            result = (sint32)index < (sint32)result ? 1 : 0;
        } while (result != 0);
    }
    return result;
}

/* Full GAME MIPS CFG 8009AE08 through 8009AE48 */
static uint32 wheel_init_contact_offset(void)
{
    FUNCTION_MARKER(0x8009AE08, "GAME.BIN");
    uint32 result = wheel_geometry.radius * 181 / 256;
    wheel_contact_offset = result;
    return result;
}

/* Full GAME MIPS CFG 8009EEE8 through 8009F02C */
static uint32 vehicle_init_shadow_packets(void)
{
    const TEXTURE_RECORD *texture;
    uint32 u, v, group, buffer_index, column;
    FUNCTION_MARKER(0x8009EEE8, "GAME.BIN");
    {
        sint32 registered = sizeof(POLY_FT4) == 40u && gpu_register_packet_range(vehicle_shadow_packets, sizeof(vehicle_shadow_packets));
        XASSERT(registered);
    }
    /* retain both packet reservations in the race memory budget */
    resource_heap_alloc(0x500);
    resource_heap_alloc(0x500);
    texture = texture_lookup("Shadow");
    u = texture->u;
    v = texture->v;
    for (group = 0; group < 16; ++group)
    {
        for (buffer_index = 0; buffer_index < 2; ++buffer_index)
        {
            for (column = 0; column < 2; ++column)
            {
                POLY_FT4 *packet = &vehicle_shadow_packets[buffer_index][group][column];
                uint32 left = u + column * 32;
                uint32 right = left + 31;
                setPolyFT4(packet);
                setSemiTrans(packet, 1);
                setRGB0(packet, 128u, 128u, 128u);
                setUV4(packet, left, v, left, v + 31u, right, v, right, v + 31u);
                packet->p[1].attr = (uint16)(texture->tpage | 0x40);
                packet->p[0].attr = texture->clut;
            }
        }
    }
    return 0;
}

/* Full original MIPS and complete canonical pseudocode 80033DC8 */
static void vehicle_init_panel_packets(void)
{
    FUNCTION_MARKER(0x80033DC8, "SLUS_009.69");
    uint16 tpage = texture_lookup("Hicar2")->tpage;
    uint32 group, buffer;
    {
        sint32 registered = sizeof(POLY_FT4) == 40u && gpu_register_packet_range(vehicle_panel_packets, sizeof(vehicle_panel_packets));
        XASSERT(registered);
    }
    for (group = 0; group < 16; ++group)
    {
        uint32 palette = (vehicle_palette_origin.y + group) << 6 | vehicle_palette_origin.x >> 4 & 63;
        for (buffer = 0; buffer < 2; ++buffer)
        {
            VEHICLE_PANEL_PACKETS *panels = &vehicle_panel_packets[buffer][group];
            uint32 side;
            for (side = 0; side < 2; ++side)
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
    car_part_geometry.seam[1][1].vx = (sint16)0;
    car_part_geometry.seam[1][0].vx = (sint16)0;
    car_part_geometry.seam[0][1].vx = (sint16)0;
    car_part_geometry.seam[0][0].vx = (sint16)0;
}

static void vehicle_reset_detail_order(void)
{
    FUNCTION_MARKER(0x80017E44, "SLUS_009.69");
    uint32 index;
    for (index = 16; index > 0; --index)
    {
        vehicle_detail_pool.order[index - 1] = index - 1;
    }
}

static uint32 race_signed_divide(uint32 numerator, uint32 denominator)
{
    XASSERT(denominator && (numerator != 0x80000000 || denominator != 0xFFFFFFFF));
    return (uint32)((sint32)numerator / (sint32)denominator);
}

/* Player positioning preserves the original fifth argument */
static uint32 race_position_vehicle(uint32 order, uint32 track, uint32 lateral, uint32 flag, uint32 sequence);

static uint32 race_position_grid(void)
{
    FUNCTION_MARKER(0x80014544, "SLUS_009.69");
    static const sint8 lane_before[12] = {0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0};
    static const sint8 lane_after[12] = {0, 0, 0, -1, -1, 0, 0, 0, 0, 0, 0, 0};
    uint32 result = race_config.track_kind;
    uint32 index = 0;
    if (result != 0)
    {
        uint32 count = race_config.vehicle_count;
        if ((sint32)count > 0)
        {
            do
            {
                uint32 vehicle = index;
                uint32 numerator = index << 12;
                uint32 angle = race_signed_divide(numerator, count);
                uint32 s = rsin((sint32)angle);
                uint32 c;
                index += 1;
                angle = race_signed_divide(numerator, race_config.vehicle_count);
                vehicle_position[vehicle].y = 0;
                vehicle_position[vehicle].x = s * 800;
                c = rcos((sint32)angle);
                count = race_config.vehicle_count;
                angle = race_signed_divide(numerator, count);
                result = (sint32)index < (sint32)count ? 1 : 0;
                vehicle_position[vehicle].z = c * 800;
                vehicle_angles[vehicle].y = (angle + 2048) << 8;
            } while (result != 0);
        }
    }
    else
    {
        uint32 track = level_info.start_section;
        uint32 sequence = track_map_section(track);
        uint32 lateral = level_info.start_lateral;
        result = sequence;
        if ((sint32)race_config.vehicle_count > 0)
        {
            do
            {
                uint32 type, order, flag = 0;
                if ((sint32)track < 0)
                    track += track_world.lap_period;
                type = track_section(track)->type;
                XASSERT(type < sizeof(lane_before));
                lateral += lane_before[type];
                order = race_config.vehicle_count - (index + 1);
                if (game_selection.mode == 2)
                {
                    flag = order == 0 ? 1 : 0;
                    if (online_driver(order) || (game_selection.player_count == 2 && order == 1))
                        flag = 1;
                }
                race_position_vehicle(order, track, lateral + (order & 1), flag, sequence);
                type = track_section(track)->type;
                index += 1;
                track -= 1;
                sequence -= 1;
                result = (sint32)index < (sint32)race_config.vehicle_count ? 1 : 0;
                XASSERT(type < sizeof(lane_after));
                lateral += lane_after[type];
            } while (result != 0);
        }
    }
    return result;
}

uint32 track_heading(uint32 track)
{
    FUNCTION_MARKER(0x800B5790, "GAME.BIN");
    const TRACK_SECTION *record = track_section(track);
    sint32 x = 0, z = 0;
    if ((uint32)record->type >= 1 && (uint32)record->type <= 11)
    {
        uint32 first = record->first_vertex + ((uint32)record->type == 6 || (uint32)record->type == 7);
        uint32 second = record->second_vertex + ((uint32)record->type == 3 || (uint32)record->type == 4);
        const TRACK_VERTEX *a = track_vertex(first), *b = track_vertex(second);
        const TRACK_VERTEX *c = track_vertex(first + 1), *d = track_vertex(second + 1);
        x = b->coord[0] - a->coord[0] + d->coord[0] - c->coord[0];
        z = b->coord[2] - a->coord[2] + d->coord[2] - c->coord[2];
        x /= 4;
        z /= 4;
    }
    return race_atan2(x, z);
}

/* Full original GAME 9A114 object-reset writes and renderer call */
void vehicle_reset_motion(uint32 vehicle)
{
    hd_reset_motion();
    FUNCTION_MARKER(0x8009A114, "GAME.BIN");
    uint32 i, angle, x, y, z;
    vehicle_position[vehicle].y = 0xC0000000;
    vehicle_drive[vehicle].gear = 2;
    vehicle_drive[vehicle].wheelspin_mask = 0;
    vehicle_motion[vehicle].recovery_mode = 0;
    vehicle_angular_velocity[vehicle].x = 0;
    vehicle_angular_velocity[vehicle].y = 0;
    vehicle_angular_velocity[vehicle].z = 0;
    vehicle_velocity[vehicle].x = 0;
    vehicle_velocity[vehicle].y = 0;
    vehicle_velocity[vehicle].z = 0;
    vehicle_motion[vehicle].recovery_ticks = 0;
    vehicle_ground[vehicle].airborne_mask = 0;
    vehicle_drive[vehicle].rpm = 400;
    for (i = 0; i < 4; ++i)
    {
        vehicle_ground[vehicle].travel_velocity[i] = 0;
        vehicle_ground[vehicle].travel[i] = 0;
    }
    angle = vehicle_angles[vehicle].y;
    x = vehicle_position[vehicle].x;
    y = vehicle_position[vehicle].y;
    z = vehicle_position[vehicle].z;
    vehicle_orientation[vehicle].euler.x = 0;
    vehicle_angles[vehicle].x = 0;
    vehicle_orientation[vehicle].euler.z = 0;
    vehicle_angles[vehicle].z = 0;
    vehicle_orientation[vehicle].transform.t[1] = (sint32)y >> 8;
    vehicle_orientation[vehicle].euler.y = (sint16)((sint32)angle >> 8);
    vehicle_orientation[vehicle].transform.t[0] = (sint32)x >> 8;
    vehicle_orientation[vehicle].transform.t[2] = (sint32)z >> 8;
    vehicle_integrate_motion(vehicle);
    for (i = 4; i != 0; --i)
    {
        vehicle_ground[vehicle].clearance[i - 1] = 0;
    }
    vehicle_angular_velocity[vehicle].x = 0;
    vehicle_angular_velocity[vehicle].z = 0;
    vehicle_velocity[vehicle].y = 0;
}

/* Full original GAME B4BEC cache window update */
void ai_update_lookahead(AI_DRIVER *cache)
{
    FUNCTION_MARKER(0x800B4BEC, "GAME.BIN");
    sint32 distance = cache->forward_speed / 64;
    uint32 track, count;
    sint32 result;
    if (distance < 2)
        distance = 2;
    else if (distance >= 5)
        distance = 4;
    track = (uint32)vehicle_track[cache->car].next_section + (uint32)distance;
    count = track_world.lap_period;
    if ((sint32)track >= (sint32)count)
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
        cache->target_section = result == -1 ? (sint16)track : (sint16)result;
    }
}

/* Full original GAME B5D68 projected along-track coordinate */
uint32 track_project_progress(uint32 track, const sint32 position[3])
{
    FUNCTION_MARKER(0x800B5D68, "GAME.BIN");
    const TRACK_SECTION *record;
    const TRACK_VERTEX *first, *second;
    uint32 index, dx, dz, squares, dot;
    if (race_config.track_kind == 1)
        return 0;
    record = track_section(track);
    index = record->second_vertex;
    first = track_vertex(index);
    second = track_vertex(index + (record->lanes & 15) + track_edge_rules[record->type].outer_second_bias);
    dx = second->coord[0] - first->coord[0];
    dz = second->coord[2] - first->coord[2];
    squares = dx * dx + dz * dz;
    dot = ((position[0] >> 8) - (record->origin[0] + first->coord[0])) * dx;
    dot += ((position[2] >> 8) - (record->origin[2] + first->coord[2])) * dz;
    if ((sint32)squares < 0)
        squares += 255;
    return race_signed_divide(dot, ((uint32)((sint32)squares >> 8)));
}

/* Full original GAME B5EA4 length-scaled along-track difference */
uint32 track_lateral_distance(uint32 track, uint32 along, uint32 baseline)
{
    FUNCTION_MARKER(0x800B5EA4, "GAME.BIN");
    const TRACK_SECTION *record = track_section(track);
    uint32 index = record->second_vertex;
    const TRACK_VERTEX *first = track_vertex(index);
    const TRACK_VERTEX *second = track_vertex(index + (record->lanes & 15) + track_edge_rules[record->type].outer_second_bias);
    uint32 dx = second->coord[0] - first->coord[0];
    uint32 dz = second->coord[2] - first->coord[2];
    uint32 result = integer_square_root(dx * dx + dz * dz) * (along - baseline);
    if ((sint32)result < 0)
        result += 255;
    return (uint32)((sint32)result >> 8);
}

/* Full original GAME B5B7C player cache update */
uint32 ai_project_car(uint32 order)
{
    FUNCTION_MARKER(0x800B5B7C, "GAME.BIN");
    AI_DRIVER *cache = &ai_drivers[order];
    uint32 result, mapped;
    ai_update_lookahead(cache);
    cache->projection_center = (sint16)track_project_progress((uint32)vehicle_track[order].section, vehicle_position[order].component);
    mapped = (sint32)vehicle_track[order].next_section;
    result = track_lateral_distance((uint32)vehicle_track[order].section, (uint32)cache->projection_center, ai_route_point(cache->route, mapped)->lateral);
    cache->offset = (sint16)result;
    return result;
}

static uint32 race_position_vehicle(uint32 order, uint32 track, uint32 lateral, uint32 flag, uint32 sequence)
{
    FUNCTION_MARKER(0x800B5C60, "GAME.BIN");
    vehicle_track[order].section = (sint16)track;
    vehicle_track[order].lane = ((uint8)lateral);
    track_place((TRACK_LOCATION *)&vehicle_track[order], vehicle_position[order].component);
    vehicle_angles[order].y = track_heading((uint32)vehicle_track[order].section) << 8;
    if (flag != 0)
    {
        vehicle_angles[order].y += 0x80000u;
    }
    track_map_location((TRACK_LOCATION *)&vehicle_track[order]);
    vehicle_track[order].progress = (sint16)sequence;
    vehicle_track[order].max_progress = (sint16)sequence;
    vehicle_reset_motion(order);
    return ai_project_car(order);
}

/* Full original GAME B7E20 alternate-race cache initialization */
static uint32 race_init_arena_drivers(void)
{
    FUNCTION_MARKER(0x800B7E20, "GAME.BIN");
    uint32 result, index = 0;
    memset(ai_drivers, 0, sizeof(ai_drivers));
    ai_left_route.count = ai_right_route.count = 0;
    result = race_config.vehicle_count;
    if ((sint32)result > 0)
    {
        do
        {
            uint32 count, numerator, height;
            AI_DRIVER *cache = &ai_drivers[index];
            cache->throttle = (sint16)ai_levels[race_roster[index].ai[1]].arena_throttle;
            cache->player_divisor = (uint8)ai_levels[race_roster[index].ai[4]].arena_player_divisor;
            height = ai_levels[race_roster[index].ai[2]].arena_wander_divisor;
            cache->car = (uint8)index;
            cache->action = 1;
            count = race_config.vehicle_count;
            numerator = index + (sint32)count / 2;
            race_signed_divide(numerator, count);
            cache->target = (uint8)((sint32)numerator % (sint32)count);
            count = race_config.vehicle_count;
            ++index;
            result = 600;
            cache->action_timer = (sint16)result;
            cache->wander_divisor = (sint16)height;
            if ((sint32)index >= (sint32)count)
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
    bytes = data_file_size(path, 1);
    {
        sint32 loaded = bytes && !(bytes % 3) && bytes <= sizeof(data) && data_file_read(path, data, sizeof(data)) == bytes;
        XASSERT(loaded);
    }
    route->count = bytes / 3;
    for (i = 0; i < route->count; ++i)
    {
        route->points[i].lateral = data[i * 3];
        route->points[i].heading = data[i * 3 + 1];
        route->points[i].speed = data[i * 3 + 2];
    }
}

const AI_ROUTE_POINT *ai_route_point(const AI_ROUTE *route, uint32 section)
{
    XASSERT(route && section < route->count);
    return &route->points[section];
}

/* Full original GAME B44F0 track-file loading and player cache initialization */
static uint32 race_init_track_drivers(void)
{
    FUNCTION_MARKER(0x800B44F0, "GAME.BIN");
    uint32 result, index = 0;
    memset(ai_drivers, 0, sizeof(ai_drivers));
    ai_left_route.count = ai_right_route.count = 0;
    if (race_config.track_kind == 0)
    {
        ai_load_route(&ai_left_route, "LEFT.TRK");
        ai_load_route(&ai_right_route, "RIGHT.TRK");
    }
    result = race_config.vehicle_count;
    if ((sint32)result > 0)
    {
        do
        {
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
            cache->action = 5;
            cache->action_timer = 360;
            if (level_info.start_side == 0)
            {
                cache->right = 0;
                cache->route = &ai_left_route;
            }
            else if (level_info.start_side == 1)
            {
                cache->right = 1;
                cache->route = &ai_right_route;
            }
            ai_section_order[index].car = (sint16)index;
            result = race_config.vehicle_count;
            ++index;
            result = (sint32)index < (sint32)result;
        } while (result != 0);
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
    capacity = data_file_aligned_size(path, 1);
    buffer = resource_heap_alloc(capacity);
    bytes = data_file_read(path, buffer, capacity);
    XASSERT(bytes >= 4);
    const uint32 *directory = (const uint32 *)buffer;
    count = directory[0];
    XASSERT(count <= CIRCUIT_ENTRY_CAPACITY && count <= (bytes - 4) / 4);
    memset(&circuit_stream, 0, sizeof(circuit_stream));
    circuit_stream.count = count;
    for (i = 0; i < count; ++i)
    {
        uint32 offset = directory[1 + i];
        uint32 end = i + 1 < count ? directory[2 + i] : bytes;
        XASSERT(offset >= 4 + count * 4 && end <= bytes && offset <= end && end - offset >= 28);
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
    FUNCTION_MARKER(0x800B8AA0, "GAME.BIN");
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
    FUNCTION_MARKER(0x800B88D0, "GAME.BIN");
    uint32 port, i;
    race_load_circuit(1);
    XASSERT(circuit_stream.count == (track_world.lap_period + 11) / 12 && circuit_stream.count);
    circuit_stream.distance = race_config.split_active == 1 ? 35 : 47;
    circuit_stream.slot_count = (circuit_stream.distance + 1) / 6 + 1;
    for (i = 0; i < circuit_stream.slot_count; ++i)
    {
        for (port = 0; port < 2; ++port)
        {
            CIRCUIT_SLOT *slot = &circuit_stream.slots[port][i];
            slot->section = -1;
        }
    }
}

/* Full original MIPS and complete canonical pseudocode 8001CBE8 */
static uint32 audio_start_vehicle_voices(void)
{
    FUNCTION_MARKER(0x8001CBE8, "SLUS_009.69");
    uint32 voice = 0, count = race_config.vehicle_count, result, index = 0;
    while ((sint32)voice < ((sint32)count >= 5 ? 4 : (sint32)count))
    {
        audio_play_sound(39, voice, 0, 4096, vehicle_position[voice].component, vehicle_velocity[voice].component);
        count = race_config.vehicle_count;
        ++voice;
    }
    result = race_config.last_local_player;
    if ((sint32)result >= 0)
    {
        voice = 4;
        do
        {
            uint32 limit;
            audio_play_sound(23, voice, 0, 4096, vehicle_position[index].component, NULL);
            player_loop_sound[index] = 0;
            limit = race_config.last_local_player;
            ++voice;
            ++index;
            result = (sint32)limit < (sint32)index;
        } while (result == 0);
    }
    sound_control.split_updates = 0;
    return result;
}
