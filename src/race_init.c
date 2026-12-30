#include "game.h"
#include <stdio.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

static uint32 vehicle_update_bounds(MODEL_MESH model);

static const char damage_texture_names[4][8] = {"Hicar", "Hicar2", "Hicar3", "Hicar4"};

VEHICLE_DAMAGE_MATERIALS vehicle_damage_materials;
VEHICLE_BOUNDS vehicle_bounds;
SVECTOR vehicle_collision_points[VEHICLE_COLLISION_POINT_COUNT];
static void vehicle_init_damage(const VEHICLE_ASSET *asset);
static void vehicle_load_damage_pages(void);

static uint32 motion_product8(uint32 left, uint32 right)
{
    uint32 product = left * right;
    if ((sint32)product < 0)
        product += 255;
    return (uint32)((sint32)product >> 8);
}

static uint32 motion_divide(uint32 numerator, uint32 denominator)
{
    if (denominator == 0)
        xport_mips_break(7);
    if (numerator == 0x80000000 && denominator == 0xFFFFFFFF)
        xport_mips_break(6);
    return (uint32)((sint32)numerator / (sint32)denominator);
}

static void motion_velocity(sint16 angle, sint16 previous, sint32 *velocity, uint32 scale)
{
    uint32 delta = angle - previous;
    delta = (delta + 2048 & 4095) - 2048;
    *velocity = delta;
    *velocity = delta * scale;
    if (*velocity > 6000)
        *velocity = 6000;
    if (*velocity < -6000)
        *velocity = -6000;
}

void vehicle_integrate_motion(uint32 vehicle)
{
    FUNCTION_MARKER(0x8009A200, "GAME.BIN");
    uint32 time, gravity, kind, scale, index, sum = 0, contacts = 0, average;
    sint16 previous_pitch, previous_roll;
    vehicle_ground[vehicle].surface_height = (uint32)vehicle_position[vehicle].y;
    time = race_clock.step;
    previous_pitch = vehicle_orientation[vehicle].euler.x;
    previous_roll = vehicle_orientation[vehicle].euler.z;
    gravity = time * 3000;
    if ((sint32)gravity < 0)
        gravity += 255;
    vehicle_velocity[vehicle].y = (uint32)vehicle_velocity[vehicle].y - ((uint32)((sint32)gravity >> 8));
    vehicle_angles[vehicle].x = vehicle_angles[vehicle].x + motion_product8(vehicle_angular_velocity[vehicle].x, time);
    vehicle_angles[vehicle].y = vehicle_angles[vehicle].y + motion_product8(vehicle_angular_velocity[vehicle].y, time);
    vehicle_angles[vehicle].z = vehicle_angles[vehicle].z + motion_product8(vehicle_angular_velocity[vehicle].z, time);
    vehicle_position[vehicle].y = vehicle_position[vehicle].y + motion_product8(vehicle_velocity[vehicle].y, time);
    vehicle_position[vehicle].x = vehicle_position[vehicle].x + motion_product8(vehicle_velocity[vehicle].x, time);
    vehicle_position[vehicle].z = vehicle_position[vehicle].z + motion_product8(vehicle_velocity[vehicle].z, time);
    vehicle_orientation[vehicle].euler.z = (sint16)(vehicle_angles[vehicle].z >> 8);
    vehicle_orientation[vehicle].transform.t[0] = vehicle_position[vehicle].x >> 8;
    vehicle_orientation[vehicle].transform.t[1] = vehicle_position[vehicle].y >> 8;
    vehicle_orientation[vehicle].euler.x = (sint16)(vehicle_angles[vehicle].x >> 8);
    vehicle_orientation[vehicle].euler.y = (sint16)(vehicle_angles[vehicle].y >> 8);
    vehicle_orientation[vehicle].transform.t[2] = vehicle_position[vehicle].z >> 8;
    rotation_matrix_from_angles((sint16 *)vehicle_orientation[vehicle].transform.m, vehicle_orientation[vehicle].euler.component);
    track_find(&vehicle_track[vehicle], vehicle_position[vehicle].component);
    track_normal(&vehicle_track[vehicle], vehicle_position[vehicle].component, vehicle_ground[vehicle].normal.component);
    vehicle_sample_wheels(vehicle);
    kind = vehicle_ground[vehicle].airborne_mask;
    switch (kind)
    {
        case 0u:
        case 1u:
        case 2u:
        case 4u:
        case 6u:
        case 8u:
        case 9u:
            vehicle_align_pitch_roll(vehicle_orientation[vehicle].euler.component, &vehicle_ground[vehicle]);
            if (vehicle_ground[vehicle].airborne_mask == vehicle_ground[vehicle].previous_airborne_mask)
            {
                scale = motion_divide(65536, race_clock.step);
                motion_velocity(vehicle_orientation[vehicle].euler.x, previous_pitch, &vehicle_angular_velocity[vehicle].x, scale);
                motion_velocity(vehicle_orientation[vehicle].euler.z, previous_roll, &vehicle_angular_velocity[vehicle].z, scale);
            }
            vehicle_angles[vehicle].x = (uint32)vehicle_orientation[vehicle].euler.x << 8;
            vehicle_angles[vehicle].z = (uint32)vehicle_orientation[vehicle].euler.z << 8;
            break;
        case 3u:
        case 12u:
            vehicle_align_roll(vehicle_orientation[vehicle].euler.component, &vehicle_ground[vehicle]);
            if (vehicle_ground[vehicle].airborne_mask == vehicle_ground[vehicle].previous_airborne_mask)
            {
                scale = motion_divide(65536, race_clock.step);
                motion_velocity(vehicle_orientation[vehicle].euler.z, previous_roll, &vehicle_angular_velocity[vehicle].z, scale);
            }
            vehicle_angles[vehicle].z = (uint32)vehicle_orientation[vehicle].euler.z << 8;
            break;
        case 5u:
        case 10u:
            vehicle_align_pitch(vehicle_orientation[vehicle].euler.component, &vehicle_ground[vehicle]);
            if (vehicle_ground[vehicle].airborne_mask == vehicle_ground[vehicle].previous_airborne_mask)
            {
                scale = motion_divide(65536, race_clock.step);
                motion_velocity(vehicle_orientation[vehicle].euler.x, previous_pitch, &vehicle_angular_velocity[vehicle].x, scale);
            }
            vehicle_angles[vehicle].x = (uint32)vehicle_orientation[vehicle].euler.x << 8;
            break;
        default:
            break;
    }
    rotation_matrix_from_angles((sint16 *)vehicle_orientation[vehicle].transform.m, vehicle_orientation[vehicle].euler.component);
    vehicle_quaternion_from_angles(vehicle_orientation[vehicle].euler.component, vehicle_orientation[vehicle].quaternion.component);
    SetRotMatrix(&vehicle_orientation[vehicle].transform);
    for (index = 0; index < 4; ++index)
    {
        if ((vehicle_ground[vehicle].airborne_mask >> index & 1u) == 0u)
        {
            uint32 suspension = vehicle_ground[vehicle].travel[index];
            SVECTOR *vector = &vehicle_ground[vehicle].wheel_mount[index];
            sint16 *output = vehicle_ground[vehicle].rotated_mount[index].component;
            uint32 height = ((uint16)wheel_geometry.mount[index].vy);
            if ((sint32)suspension < 0)
                suspension += 255;
            height -= (uint32)((sint32)suspension >> 8);
            height -= wheel_contact_offset;
            vector->vy = (sint16)height;
            xport_gte_write_data(0, ((uint16)vector->vx) | (uint32)(uint16)vector->vy << 16);
            xport_gte_write_data(1, ((uint16)vector->vz) | (uint32)(uint16)vector->pad << 16);
            xport_gte_mvmva(0x486012);
            output[0] = (sint16)xport_gte_read_data(9);
            output[1] = (sint16)xport_gte_read_data(10);
            output[2] = (sint16)xport_gte_read_data(11);
            vector->vy = (sint16)((uint16)vector->vy + (uint32)wheel_contact_offset);
            ++contacts;
            sum += vehicle_ground[vehicle].wheel_point[index].y - ((uint32)output[1] << 8);
        }
    }
    if ((sint32)contacts > 0)
    {
        average = motion_divide(sum, contacts);
        kind = vehicle_ground[vehicle].airborne_mask;
        vehicle_position[vehicle].y = average;
        if (vehicle_landing_mask[kind] != 0 && (vehicle_ground[vehicle].previous_airborne_mask & (kind ^ 15)) == 0)
        {
            uint32 numerator = (average - vehicle_ground[vehicle].surface_height - 3000) << 8;
            vehicle_velocity[vehicle].y = motion_divide(numerator, race_clock.step);
        }
    }
    vehicle_apply_suspension(vehicle);
}

static uint32 motion_shift(uint32 value, uint32 bits)
{
    if ((sint32)value < 0)
        value += (1u << bits) - 1u;
    return (uint32)((sint32)value >> bits);
}

static void motion_transform(const SVECTOR *source, sint32 destination[3], uint32 command, uint32 shift)
{
    uint32 component;
    xport_gte_write_data(0, ((uint16)source->vx) | (uint32)(uint16)source->vy << 16);
    xport_gte_write_data(1, ((uint16)source->vz) | (uint32)(uint16)source->pad << 16);
    xport_gte_mvmva(command);
    for (component = 0; component < 3; ++component)
    {
        destination[component] = xport_gte_read_data(25 + component) << shift;
    }
}

void vehicle_sample_wheels(uint32 player)
{
    FUNCTION_MARKER(0x80097080, "GAME.BIN");
    VEHICLE_GROUND *samples = &vehicle_ground[player];
    uint32 index, mask = 0;
    TRACK_LOCATION *contacts = vehicle_contacts[player];
    uint16 track = vehicle_track[player].section;
    uint8 sector = vehicle_track[player].lane;
    uint32 offset = motion_shift(wheel_geometry.radius * 181, 8);
    SetTransMatrix(&vehicle_orientation[player].transform);
    SetRotMatrix(&vehicle_orientation[player].transform);
    vehicle_ground[player].previous_airborne_mask = vehicle_ground[player].airborne_mask;
    for (index = 0; index < 4; ++index)
    {
        sint32 *position = samples->wheel_point[index].component;
        SVECTOR *vector = &vehicle_ground[player].wheel_mount[index];
        TRACK_LOCATION *context = contacts + 4 + index;
        uint32 previous[3], component, height, ground, suspension;
        memcpy(previous, position, sizeof(previous));
        context->section = (sint16)track;
        context->lane = sector;
        height = ((uint16)wheel_geometry.mount[index].vy);
        height -= motion_shift(vehicle_ground[player].travel[index], 8);
        vector->vy = (sint16)(height - offset);
        motion_transform(vector, position, 0x480012, 0);
        vector->vy = (sint16)((uint16)vector->vy + offset);
        motion_transform(vector, samples->wheel_center[index].component, 0x480012, 0);
        for (component = 0; component < 3; ++component)
        {
            position[component] = (uint32)position[component] << 8;
        }
        track_find(context, position);
        ground = track_surface(context, position, samples->wheel_normal[index], 0);
        suspension = position[1] - ground + 3000;
        samples->clearance[index] = suspension;
        for (component = 0; component < 3; ++component)
        {
            samples->wheel_motion[index].component[component] = (sint16)motion_shift(position[component] - previous[component], 8);
        }
        if ((sint32)((sint32)suspension < 0 ? 0 - suspension : suspension) < 512)
            samples->clearance[index] = 0;
        if (samples->clearance[index] >= 2049)
        {
            mask |= 1u << index;
            samples->clearance[index] = 12000;
        }
        else
            position[1] = ground;
    }
    vehicle_ground[player].airborne_mask = (uint8)mask;
    for (index = 0; index < 4; ++index)
    {
        TRACK_LOCATION *context = contacts + index;
        sint32 *position = samples->body_point[index].component;
        context->section = (sint16)track;
        context->lane = sector;
        motion_transform(vehicle_collision_points + index, position, 0x480012, 8);
        track_find(context, position);
        track_height(context, position, &position[1]);
    }
}

void vehicle_quaternion_from_angles(const sint16 *angles, sint16 *output)
{
    FUNCTION_MARKER(0x8009D5F0, "GAME.BIN");
    sint32 x = angles[0] >> 1;
    sint32 y = angles[1] >> 1;
    sint32 z = angles[2] >> 1;
    uint32 cx = rcos(x), sx = 0u - rsin(x);
    uint32 cy = rcos(y), sy = 0u - rsin(y);
    uint32 cz = rcos(z), sz = 0u - rsin(z);
    sint16 quaternion[4];
    quaternion[3] = (sint16)((sint32)(cx * cz) >> 12);
    quaternion[0] = (sint16)((sint32)(sx * cz) >> 12);
    quaternion[1] = (sint16)((sint32)(sx * sz) >> 12);
    quaternion[2] = (sint16)((sint32)(cx * sz) >> 12);
    output[3] = (sint16)cy;
    output[0] = 0;
    output[1] = (sint16)sy;
    output[2] = 0;
    quaternion_multiply(output, quaternion, output);
    output[3] = (sint16)(0 - (uint32)(uint16)output[3]);
}

void vehicle_apply_suspension(uint32 vehicle)
{
    FUNCTION_MARKER(0x80099A78, "GAME.BIN");
    uint32 kind = vehicle_ground[vehicle].airborne_mask, previous = vehicle_ground[vehicle].previous_airborne_mask;
    uint32 index, torque_x = 0, torque_z = 0, impact_x = 0, impact_z = 0;
    uint32 impulse = 0, count = 0, impacts = 0, time, scale, component;
    MATRIX transpose;
    if (kind == 15)
        return;
    TransposeMatrix(&vehicle_orientation[vehicle].transform, &transpose);
    SetRotMatrix(&transpose);
    for (index = 0; index < 4; ++index)
    {
        if ((kind >> index & 1u) == 0u)
        {
            const sint16 *contact = vehicle_ground[vehicle].wheel_normal[index];
            SVECTOR *vector = &vehicle_ground[vehicle].wheel_mount[index];
            const sint16 *movement = vehicle_ground[vehicle].wheel_motion[index].component;
            uint32 x = vector->vx;
            uint32 z = vector->vz;
            uint32 transformed[3], force, dot, rate;
            xport_gte_write_data(0, ((uint16)contact[0]) | (uint32)(uint16)contact[1] << 16);
            xport_gte_write_data(1, ((uint16)contact[2]) | (uint32)(uint16)contact[3] << 16);
            xport_gte_mvmva(0x486012);
            for (component = 0; component < 3; ++component)
            {
                transformed[component] = (sint32)(sint16)xport_gte_read_data(9 + component);
            }
            force = motion_shift(transformed[1] * 3000, 12);
            torque_x += force * z;
            torque_z -= force * x;
            ++count;
            if ((previous >> index & 1u) != 0u)
            {
                dot = movement[0] * contact[0];
                dot += movement[1] * contact[1];
                dot += movement[2] * contact[2];
                if ((sint32)dot < 0)
                    dot += 4095;
                rate = (sint32)dot >> 12;
                ++impacts;
                impulse += (uint32)((sint32)(rate + (dot >> 31)) >> 1);
                impact_x -= (rate * z) << 8;
                impact_z += (rate * x) << 8;
            }
        }
    }
    torque_x = motion_divide(torque_x, count);
    torque_z = motion_divide(torque_z, count);
    if ((sint32)impacts > 0)
    {
        impact_x = motion_divide(impact_x, impacts);
        impulse = motion_divide(impulse, impacts);
        impact_z = motion_divide(impact_z, impacts);
    }
    time = race_clock.step;
    scale = motion_divide(307200, time);
    impact_x = motion_divide(torque_x + impact_x, scale);
    scale = motion_divide(140800, time);
    impact_z = motion_divide(torque_z + impact_z, scale);
    vehicle_angular_velocity[vehicle].x += impact_x;
    vehicle_velocity[vehicle].y += impulse + 3000;
    vehicle_angular_velocity[vehicle].z += impact_z;
    if ((sint32)impacts > 0 && previous < 16)
    {
        switch (previous)
        {
            case 0u:
            case 1u:
            case 2u:
            case 4u:
            case 6u:
            case 8u:
            case 9u:
                if (vehicle_angular_velocity[vehicle].x > 4000)
                    vehicle_angular_velocity[vehicle].x = 4000;
                if (vehicle_angular_velocity[vehicle].x < -4000)
                    vehicle_angular_velocity[vehicle].x = ((uint32)-4000);
                if (vehicle_angular_velocity[vehicle].z > 4000)
                    vehicle_angular_velocity[vehicle].z = 4000;
                if (vehicle_angular_velocity[vehicle].z < -4000)
                    vehicle_angular_velocity[vehicle].z = ((uint32)-4000);
                break;
            case 3u:
            case 12u:
                if (vehicle_angular_velocity[vehicle].x > 4000)
                    vehicle_angular_velocity[vehicle].x = 4000;
                if (vehicle_angular_velocity[vehicle].x < -4000)
                    vehicle_angular_velocity[vehicle].x = ((uint32)-4000);
                break;
            case 5u:
            case 10u:
                if (vehicle_angular_velocity[vehicle].z > 4000)
                    vehicle_angular_velocity[vehicle].z = 4000;
                if (vehicle_angular_velocity[vehicle].z < -4000)
                    vehicle_angular_velocity[vehicle].z = ((uint32)-4000);
                break;
            default:
                break;
        }
    }
}

DRIVE_SPEC local_drive_spec, opponent_drive_spec;

/* the last two bytes of each 132-byte slot are outside the driving fields */
enum
{
    DRIVE_SPEC_BYTES = 130
};

typedef char DRIVE_SPEC_LAYOUT_CHECK[offsetof(DRIVE_SPEC, inertia) == 32 && offsetof(DRIVE_SPEC, ratio) == 46 && offsetof(DRIVE_SPEC, stiffness) == 94 && offsetof(DRIVE_SPEC, turn_limit) + sizeof(sint16) == DRIVE_SPEC_BYTES ? 1 : -1];

void vehicle_read_directory(VEHICLE_ASSET *asset, uint8 *data, uint32 bytes, int race)
{
    uint32 count, header, metadata, end, i;
    uint32 models = race ? 5 : 1;
    XASSERT(bytes >= 4);
    const uint32 *directory = (const uint32 *)data;
    count = directory[0];
    XASSERT(!(count < (race ? 41 : 14u) || count > (bytes - 4) / 4));
    header = (count + 1) * 4;
    metadata = directory[14];
    end = bytes;
    for (i = 1; i <= count; ++i)
    {
        uint32 offset = directory[i];
        if (offset > metadata && offset < end)
            end = offset;
    }
    XASSERT(!(metadata < header || metadata > end || end - metadata < (race ? 488 : 222u)));
    memset(asset, 0, sizeof(*asset));
    asset->metadata = data + metadata;
    asset->metadata_bytes = end - metadata;
    for (i = 0; i < models; ++i)
    {
        uint32 start = directory[1 + i];
        uint32 limit = directory[2 + i];
        XASSERT(start >= header && limit >= start && limit <= bytes);
        asset->models[i].data = data + start;
        asset->models[i].bytes = limit - start;
        asset->textures[i] = texture_tim_entry(data, bytes, 6 + i);
    }
    asset->hub = texture_tim_entry(data, bytes, 12);
    if (race)
    {
        for (i = 0; i < 27; ++i)
        {
            uint32 offset = directory[15 + i];
            XASSERT(offset >= header && offset <= bytes);
            asset->deformation[i] = data + offset;
        }
    }
}

static MODEL_MESH vehicle_copy_model(MODEL_MESH source)
{
    MODEL_MESH copy;
    copy.data = resource_heap_alloc(source.bytes);
    copy.bytes = source.bytes;
    memcpy(copy.data, source.data, source.bytes);
    return copy;
}

void vehicle_load_models(void)
{
    FUNCTION_MARKER(0x80019F70, "SLUS_009.69");
    static const char *const paths[UNLOCK_VEHICLE_COUNT] = {"CARS\\DDCAR1.RNC", "CARS\\DDCAR2.RNC", "CARS\\DDCAR3.RNC", "CARS\\DDCAR4.RNC", "CARS\\DDCAR5.RNC", "CARS\\DDCAR6.RNC", "CARS\\DDCAR7.RNC", "CARS\\DDCAR8.RNC"};
    static uint8 packed_vehicle[0x20000];
    RNC_RECORD record;
    VEHICLE_ASSET asset;
    uint8 *data;
    uint32 index, slot, bytes;
    MODEL_MESH local[2], simple[16];
    uint32 decoded_bytes;
    const TEXTURE_RECORD *palette, *chassis, *slot_tex;
    TEXTURE_RECORD *textures[5];
    uint32 player_count, pool_count, human_count, ai_count, human_index, ai_index, extra_offset;
    sint32 x, y, palette_x, palette_y;
    int extra_a, extra_b;
    const char *path;
    XASSERT(resource_heap.search < RESOURCE_UNIT_LIMIT);
    XASSERT(race_config.primary_vehicle < UNLOCK_VEHICLE_COUNT);
    path = paths[race_config.primary_vehicle];
    data_file_aligned_size(path, 1);
    bytes = data_file_read(path, packed_vehicle, sizeof(packed_vehicle));
    record = rnc_record(packed_vehicle, bytes);
    decoded_bytes = record.decoded_bytes;
    XASSERT(decoded_bytes >= 60 && decoded_bytes <= 0x40000 && decoded_bytes <= (resource_heap.blocks[resource_heap.search].units - 1) * 16);
    data = malloc(decoded_bytes);
    XASSERT(data);
    rnc_unpack(&record, data, decoded_bytes);
    vehicle_read_directory(&asset, data, decoded_bytes, 1);
    palette = texture_lookup("carclut");
    textures[0] = texture_lookup(damage_texture_names[0]);
    palette_x = (sint16)palette->x;
    x = (sint16)textures[0]->x;
    y = (sint16)textures[0]->y;
    textures[0]->clut_x = (uint16)palette_x;
    palette_y = (sint16)palette->y;
    textures[0]->clut_y = (uint16)palette_y;
    textures[0]->clut = GetClut(palette_x, palette_y);
    texture_upload_tim(asset.textures[0], x, y, palette_x, palette_y, 1);
    textures[1] = texture_lookup(damage_texture_names[1]);
    texture_upload_tim(asset.textures[1], (uint32)(sint16)textures[1]->x, (uint32)(sint16)textures[1]->y, 0, 0, 0);
    textures[2] = texture_lookup(damage_texture_names[2]);
    texture_upload_tim(asset.textures[2], (uint32)(sint16)textures[2]->x, (uint32)(sint16)textures[2]->y, 0, 0, 0);
    textures[3] = texture_lookup(damage_texture_names[3]);
    texture_upload_tim(asset.textures[3], (uint32)(sint16)textures[3]->x, (uint32)(sint16)textures[3]->y, 0, 0, 0);
    textures[4] = texture_lookup("Locar");
    palette_x = (sint16)palette->x;
    x = (sint16)textures[4]->x;
    y = (sint16)textures[4]->y;
    textures[4]->clut_x = (uint16)palette_x;
    palette_y = (sint16)palette->y;
    textures[4]->clut_y = (uint16)palette_y;
    textures[4]->clut = GetClut(palette_x, palette_y);
    texture_upload_tim(asset.textures[4], x, y, 0, 0, 0);
    slot_tex = texture_lookup("stanhub");
    texture_upload_tim(asset.hub, (uint32)(sint16)slot_tex->x, (uint32)(sint16)slot_tex->y, (uint32)(sint16)slot_tex->clut_x, (uint32)(sint16)slot_tex->clut_y, 1);
    DrawSync(0);
    for (index = 0; index < 5; ++index)
    {
        textures[index]->w = 128;
        textures[index]->h = 0;
    }
    chassis = texture_lookup("Chassis");
    vehicle_read_geometry(asset.metadata, asset.metadata_bytes);
    memcpy(&local_drive_spec, asset.metadata + 224, DRIVE_SPEC_BYTES);
    memcpy(&opponent_drive_spec, asset.metadata + 356, DRIVE_SPEC_BYTES);
    if (race_config.track_kind == 1)
        slot = 568;
    else if (race_config.last_local_player == 0 || race_config.split_vertical != 0)
        slot = 488;
    else
        slot = 648;
    XASSERT(slot <= asset.metadata_bytes && 80 <= asset.metadata_bytes - slot);
    XASSERT(sizeof(CAMERA_PRESET) == 16u);
    memcpy(camera_presets, asset.metadata + slot, 80);
    extra_b = car_part_specs[1].depth > 0;
    extra_a = car_part_specs[0].depth > 0;
    vehicle_prepare_model(asset.models[0], chassis, textures[0]);
    vehicle_prepare_model(asset.models[1], chassis, textures[0]);
    vehicle_prepare_model(asset.models[2], chassis, textures[4]);
    if (extra_a)
    {
        vehicle_prepare_model(asset.models[3], chassis, textures[1]);
    }
    if (extra_b)
    {
        vehicle_prepare_model(asset.models[4], chassis, textures[1]);
    }
    hd_vehicle_source(asset.models[1], extra_a ? asset.models[3] : (MODEL_MESH){0}, extra_b ? asset.models[4] : (MODEL_MESH){0});
    player_count = race_config.vehicle_count;
    human_count = 0;
    ai_count = 0;
    for (index = 0; (sint32)index < (sint32)player_count; ++index)
    {
        uint32 kind = race_flow.control_kind[index];
        if (kind < 2)
            ++human_count;
        else if (kind == 2)
            ++ai_count;
    }
    pool_count = race_config.vehicle_count - human_count;
    if ((sint32)pool_count >= 6)
        pool_count = 5;
    else if ((sint32)pool_count <= 0)
        pool_count = 1;
    XASSERT(human_count <= 2 && ai_count <= 16 && player_count <= 16);
    vehicle_detail_pool.count = pool_count;
    memset(vehicle_detail_pool.panels, 0, sizeof(vehicle_detail_pool.panels));
    for (index = 0; index < human_count; ++index)
    {
        local[index] = vehicle_copy_model(asset.models[0]);
    }
    for (index = 0; index < pool_count; ++index)
    {
        vehicle_detail_pool.detailed[index] = vehicle_copy_model(asset.models[1]);
        vehicle_detail_pool.occupant[index] = 255;
    }
    for (index = 0; index < ai_count; ++index)
    {
        simple[index] = vehicle_copy_model(asset.models[2]);
    }
    for (index = 0; index < pool_count + human_count; ++index)
    {
        if (extra_a)
            vehicle_detail_pool.panels[0][index] = vehicle_copy_model(asset.models[3]);
        if (extra_b)
            vehicle_detail_pool.panels[1][index] = vehicle_copy_model(asset.models[4]);
    }
    ai_index = 0;
    human_index = 0;
    extra_offset = pool_count;
    for (index = 0; index < player_count; ++index)
    {
        VEHICLE_MODELS *models = &vehicle_models[index];
        uint32 kind;
        vehicle_update_bounds(asset.models[0]);
        kind = race_flow.control_kind[index];
        if (kind < 2)
        {
            models->base = local[human_index++];
            models->current = models->base;
            models->panel[0] = vehicle_detail_pool.panels[0][extra_offset];
            models->panel[1] = vehicle_detail_pool.panels[1][extra_offset];
            if (extra_b)
                ++extra_offset;
        }
        else if (kind == 2)
        {
            models->base = simple[ai_index++];
            models->current = models->base;
        }
    }
    vehicle_init_damage(&asset);
    free(data);
}

static uint32 vehicle_update_bounds(MODEL_MESH model)
{
    FUNCTION_MARKER(0x800172A4, "SLUS_009.69");
    sint32 maximum_x = 0, maximum_y = 0, maximum_z = 0;
    const MODEL_HEADER *header = (const MODEL_HEADER *)model.data;
    const SVECTOR *vertices = (const SVECTOR *)(model.data + header->vertices_offset);
    sint32 count = (sint16)header->vertex_count, index, value, difference, vertical;
    uint32 width, depth, radius;
    for (index = 0; index < count; ++index)
    {
        value = vertices[index].vx;
        if (maximum_x < value)
            maximum_x = value;
        if (maximum_x < -value)
            maximum_x = -value;
        value = vertices[index].vy;
        if (maximum_y < value)
            maximum_y = value;
        if (maximum_y < -value)
            maximum_y = -value;
        value = vertices[index].vz;
        if (maximum_z < value)
            maximum_z = value;
        if (maximum_z < -value)
            maximum_z = -value;
    }
    difference = wheel_geometry.half_width - wheel_geometry.mount[0].vx;
    if (maximum_x < difference)
        maximum_x = difference;
    width = maximum_x + 20u;
    depth = maximum_z - 20u;
    vehicle_collision_points[4].vx = (sint16)(0 - width);
    vehicle_collision_points[4].vy = (sint16)maximum_y;
    vehicle_collision_points[4].vz = (sint16)depth;
    vehicle_collision_points[5].vx = (sint16)width;
    vehicle_collision_points[5].vy = (sint16)maximum_y;
    vehicle_collision_points[5].vz = (sint16)depth;
    vehicle_collision_points[6].vx = (sint16)(0 - width);
    vehicle_collision_points[6].vy = (sint16)maximum_y;
    vehicle_collision_points[6].vz = (sint16)(0 - depth);
    vehicle_collision_points[7].vx = (sint16)width;
    vehicle_collision_points[7].vy = (sint16)maximum_y;
    vehicle_collision_points[7].vz = (sint16)(0 - depth);
    vertical = wheel_geometry.radius * 181 / 256;
    vertical -= wheel_geometry.mount[0].vy;
    vehicle_collision_points[0].vx = (sint16)(0 - width);
    vehicle_collision_points[0].vz = (sint16)depth;
    vehicle_collision_points[1].vx = (sint16)width;
    vehicle_collision_points[1].vz = (sint16)depth;
    vehicle_collision_points[2].vx = (sint16)(0 - width);
    vehicle_collision_points[2].vz = (sint16)(0 - depth);
    vehicle_collision_points[3].vx = (sint16)width;
    vehicle_collision_points[3].vz = (sint16)(0 - depth);
    vehicle_collision_points[0].vy = (sint16)(0u - vertical);
    vehicle_collision_points[1].vy = (sint16)(0u - vertical);
    vehicle_collision_points[2].vy = (sint16)(0u - vertical);
    vehicle_collision_points[3].vy = (sint16)(0u - vertical);
    vehicle_bounds.lower_height = (sint16)vertical;
    radius = integer_square_root(width * width + vertical * (uint32)vertical + depth * depth);
    vehicle_bounds.radius = (sint16)radius;
    return radius;
}

static void vehicle_init_damage(const VEHICLE_ASSET *asset)
{
    FUNCTION_MARKER(0x8002F934, "SLUS_009.69");
    uint32 index;
    memset(car_part_sounds, 0, sizeof(car_part_sounds));
    vehicle_destruction.count = 0;
    vehicle_destruction.sound_player = -1;
    debris_serial = 0;
    vehicle_load_damage_pages();
    {
        uint32 count = race_config.vehicle_count, pool = vehicle_detail_pool.count;
        for (index = 0; (sint32)index < (sint32)count; ++index)
        {
            vehicle_damage[index].displayed = 0;
            if ((sint32)index < (sint32)pool)
                vehicle_detail_pool.previous[index] = NULL;
        }
    }
    vehicle_build_deformation(asset, 0, vehicle_models[0].current);
    vehicle_build_deformation(asset, 1, vehicle_detail_pool.detailed[0]);
    vehicle_reset_damage(65535);
}

static void vehicle_load_damage_pages(void)
{
    FUNCTION_MARKER(0x8002FCE0, "SLUS_009.69");
    uint32 index;
    const TEXTURE_RECORD *texture;
    /* These immutable strings equal the original formatter results Hicar through Hicar4 */
    for (index = 0; index < 4; ++index)
    {
        texture = texture_lookup(damage_texture_names[index]);
        vehicle_damage_materials.page[index] = texture->tpage;
    }
    texture = texture_lookup("Locar");
    vehicle_damage_materials.page[DAMAGE_LOW_DETAIL_PAGE] = texture->tpage;
    texture = texture_lookup("Chassis");
    vehicle_damage_materials.chassis = texture->tpage;
}

void vehicle_reset_damage(uint32 mask)
{
    FUNCTION_MARKER(0x8002FDA4, "SLUS_009.69");
    uint32 index;
    for (index = 0; (sint32)index < (sint32)race_config.vehicle_count; ++index)
    {
        if ((1u << (index & 31u) & mask) != 0u)
        {
            uint32 value, offset;
            vehicle_damage[index].flags = 0;
            vehicle_damage[index].light_mask = 255;
            vehicle_damage[index].total = 0;
            if (!online_driver(index) && (sint32)race_config.last_local_player < (sint32)index)
            {
                value = level_info.health[race_config.primary_vehicle].opponent * race_roster[index].health_scale;
                if ((sint32)value < 0)
                    value += 127;
                value >>= 7;
            }
            else
                value = level_info.health[race_config.primary_vehicle].local;
            vehicle_damage[index].limit = (sint16)value;
            for (offset = 0; offset < 13; ++offset)
            {
                vehicle_damage[index].region[12 - offset] = 0;
            }
            for (offset = 0; offset < 13; ++offset)
            {
                vehicle_damage[index].stage[12 - offset] = 0;
            }
            vehicle_damage[index].panels[0].angle = car_part_specs[0].min_angle;
            vehicle_damage[index].panels[1].angle = car_part_specs[1].min_angle;
        }
    }
    vehicle_destruction.count = 0;
    vehicle_destruction.sound_player = -1;
}
