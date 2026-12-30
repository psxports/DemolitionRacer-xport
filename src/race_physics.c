#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

#include "game.h"

typedef char VEHICLE_MATRIX_LAYOUT_CHECK[sizeof(MATRIX) == 32 && offsetof(MATRIX, t) == 20 ? 1 : -1];

/* columns from GAME.BIN at 0x800BF9F8 through 0x800BFAD3 */
const AI_LEVEL ai_levels[10] = {
    {7500, 700,  180, 30, 7500, 0,   0,   0,   20, 60,  100},
    {2500, 750,  200, 25, 250,  20,  15,  16,  18, 90,  50 },
    {1250, 800,  210, 22, 100,  40,  30,  32,  16, 140, 5  },
    {500,  850,  230, 20, 800,  60,  45,  48,  14, 190, 4  },
    {250,  1050, 250, 18, 70,   80,  60,  64,  12, 240, 3  },
    {125,  1060, 255, 16, 60,   100, 75,  96,  10, 270, 3  },
    {75,   1065, 259, 14, 50,   120, 90,  128, 8,  300, 2  },
    {50,   1070, 262, 12, 40,   140, 105, 160, 6,  320, 2  },
    {25,   1075, 264, 6,  30,   160, 120, 208, 3,  340, 1  },
    {12,   1080, 265, 0,  25,   180, 135, 256, 1,  360, 1  },
};

AI_DRIVER ai_drivers[16];
AI_SECTION_ORDER ai_section_order[16];
VEHICLE_DAMAGE vehicle_damage[16];
VEHICLE_DRIVE vehicle_drive[16];
VEHICLE_MOTION vehicle_motion[16];
sint32 wheel_contact_offset;
VEHICLE_GROUND vehicle_ground[16];
VEHICLE_ORIENTATION vehicle_orientation[16];
GAME_VECTOR vehicle_velocity[16];
GAME_VECTOR vehicle_position[16];
GAME_VECTOR vehicle_angles[16];
GAME_VECTOR vehicle_angular_velocity[16];

static sint32 physics_multiply_divide(sint32 first, sint32 second, sint32 divisor);

uint32 vehicle_free_rev(VEHICLE_DRIVE *drive)
{
    FUNCTION_MARKER(0x80016340, "SLUS_009.69");
    sint32 maximum = drive->spec->max_rpm, target = 400;
    sint32 current = drive->rpm, step;
    if (!drive->braking)
    {
        sint32 control = drive->throttle;
        if (control >= 0)
        {
            sint32 scaled = physics_multiply_divide(maximum - 400, control, 256);
            target = (scaled < maximum ? scaled : maximum) + 400;
        }
    }
    step = (target - current) / 16;
    if (current < target)
    {
        if (step > 400)
            step = 400;
    }
    else if (step > 200)
        step = 200;
    current += step;
    drive->rpm = (sint16)current;
    return current;
}

void vehicle_rev_at_start(uint32 car)
{
    FUNCTION_MARKER(0x8009ABC4, "GAME.BIN");
    const DRIVE_SPEC *spec = vehicle_drive[car].spec;
    sint32 threshold;
    vehicle_free_rev(&vehicle_drive[car]);
    vehicle_drive[car].wheelspin_mask = 0;
    threshold = physics_multiply_divide(spec->max_rpm, 3, 4);
    if (threshold < vehicle_drive[car].rpm)
        vehicle_drive[car].wheelspin_mask = (uint8)spec->driven_axles;
}

static uint32 ai_forward_speed(uint32 car)
{
    FUNCTION_MARKER(0x800B5688, "GAME.BIN");
    AI_DRIVER *cache = &ai_drivers[car];
    uint32 track = (sint32)vehicle_track[car].next_section;
    uint32 angle = ai_route_point(cache->route, track)->heading * 4140 / 256;
    sint32 s = rsin(angle), c = rcos(angle);
    uint32 x = vehicle_velocity[car].x >> 8, z = vehicle_velocity[car].z >> 8;
    return (uint32)((sint32)(x * s + z * c) / 4096);
}

void vehicle_update_full_physics(uint32 car)
{
    FUNCTION_MARKER(0x8009AC50, "GAME.BIN");
    uint32 i, count = 0, action;
    sint32 threshold;
    if (vehicle_damage[car].flags & 1)
        vehicle_drive[car].throttle = 0;
    vehicle_motion[car].wall_hit = 0;
    ++vehicle_motion[car].recovery_ticks;
    threshold = -vehicle_drive[car].spec->travel_limit;
    for (i = 0; i < 4; ++i)
    {
        if (threshold >= vehicle_ground[car].travel[i])
            ++count;
    }
    if (count)
    {
        audio_play_sound((randPSX() & 1) + 19, -1, 4096, 4096, vehicle_position[car].component, NULL);
        vehicle_set_impact_rumble(vehicle_motion[car].owner, 2048);
    }
    action = vehicle_motion[car].recovery_mode;
    if (!action)
    {
        vehicle_check_rollover(car);
        if (vehicle_ground[car].airborne_mask == 15)
            vehicle_update_free_wheels(car);
        else
            vehicle_apply_tire_forces(car);
        vehicle_integrate_motion(car);
        vehicle_resolve_track_contacts(car, vehicle_refresh_wheel_contacts, vehicle_contact_order[0]);
    }
    else if (action == 1)
    {
        vehicle_sync_airborne_rotation(car);
        vehicle_angles[car].x = (uint32)vehicle_orientation[car].euler.x << 8;
        vehicle_angles[car].y = (uint32)vehicle_orientation[car].euler.y << 8;
        vehicle_angles[car].z = (uint32)vehicle_orientation[car].euler.z << 8;
        vehicle_free_rev(&vehicle_drive[car]);
        vehicle_update_airborne(car);
        vehicle_resolve_track_contacts(car, vehicle_refresh_body_contacts, vehicle_contact_order[1]);
    }
}

static sint32 physics_multiply_divide(sint32 first, sint32 second, sint32 divisor)
{
    return (sint32)((uint32)first * (uint32)second) / divisor;
}

static void ai_sort_by_section(void)
{
    FUNCTION_MARKER(0x800B4DC0, "GAME.BIN");
    uint32 count = race_config.vehicle_count, i, changed;
    sint32 limit;
    for (i = 0; (sint32)i < (sint32)count; ++i)
    {
        uint32 state = ai_section_order[i].car;
        ai_section_order[i].section = vehicle_track[state].next_section;
    }
    limit = race_config.vehicle_count - 1;
    do
    {
        changed = 0;
        for (i = 0; (sint32)i < limit; ++i)
        {
            if (ai_section_order[i + 1].section < ai_section_order[i].section)
            {
                AI_SECTION_ORDER previous = ai_section_order[i];
                ai_section_order[i] = ai_section_order[i + 1];
                ai_section_order[i + 1] = previous;
                changed = 1;
            }
        }
        --limit;
    } while (changed);
    for (i = 0; (sint32)i < (sint32)race_config.vehicle_count; ++i)
    {
        uint32 state = ai_section_order[i].car;
        ai_drivers[state].order = (uint8)i;
    }
}

static void ai_adjust_pace(void)
{
    FUNCTION_MARKER(0x800B7628, "GAME.BIN");
    sint32 leader = vehicle_track[0].progress;
    uint32 i;
    for (i = 0; (sint32)i < (sint32)race_config.vehicle_count; ++i)
    {
        AI_DRIVER *cache = &ai_drivers[i];
        sint32 delta, factor, timer;
        if (!race_flow.control_kind[i] || online_driver(i))
            continue;
        delta = vehicle_track[i].progress - leader;
        if (delta < -32)
            delta = -32;
        else if (delta > 32)
            delta = 32;
        factor = 256 - physics_multiply_divide(delta, (delta < 0 ? cache->catch_up : cache->slowdown), 32);
        cache->throttle = (sint16)physics_multiply_divide((sint16)ai_levels[race_roster[i].ai[1]].throttle, factor, 256);
        cache->speed_scale = (sint16)physics_multiply_divide((sint16)ai_levels[race_roster[i].ai[1]].speed_scale, factor, 256);
        timer = cache->penalty_timer;
        if (timer > 0)
        {
            cache->throttle = (sint16)physics_multiply_divide(256 - timer, cache->throttle, 256);
            cache->speed_scale = (sint16)physics_multiply_divide(256 - timer, cache->speed_scale, 256);
            cache->penalty_timer = (sint16)(cache->penalty_timer - 1u);
        }
    }
}

static void ai_reset_ground_motion(uint32 vehicle)
{
    FUNCTION_MARKER(0x8009C508, "GAME.BIN");
    uint32 i;
    vehicle_drive[vehicle].wheelspin_mask = 0;
    vehicle_motion[vehicle].recovery_mode = 0;
    vehicle_motion[vehicle].recovery_ticks = 0;
    vehicle_ground[vehicle].airborne_mask = 0;
    vehicle_position[vehicle].y = 0xc0000000;
    for (i = 0; i < 4; ++i)
    {
        vehicle_ground[vehicle].travel_velocity[i] = 0;
        vehicle_ground[vehicle].travel[i] = 0;
    }
    vehicle_velocity[vehicle].y = 0;
    vehicle_integrate_motion(vehicle);
    vehicle_velocity[vehicle].y = 0;
    for (i = 0; i < 4; ++i)
    {
        vehicle_ground[vehicle].clearance[3 - i] = 0;
    }
}

static sint32 physics_track_distance(sint32 first, sint32 second)
{
    sint32 length = track_world.lap_period;
    sint32 numerator = (uint32)first - (uint32)second + (uint32)((sint32)(length * 3u) / 2);
    sint32 value;
    XASSERT(length && (length != -1 || numerator != -2147483647 - 1));
    value = numerator % length - length / 2;
    return value < 0 ? -value : value;
}

static void vehicle_update_distance_modes(void)
{
    FUNCTION_MARKER(0x800B47FC, "GAME.BIN");
    uint32 split = race_config.split_active, i = split ? 2 : 1;
    sint32 first = vehicle_track[0].next_section, second = vehicle_track[1].next_section;
    for (; (sint32)i < (sint32)race_config.vehicle_count; ++i)
    {
        sint32 track = vehicle_track[i].next_section, distance;
        if (!split)
            distance = physics_track_distance(first, track);
        else
        {
            sint32 left = physics_track_distance(first, track), right = physics_track_distance(second, track);
            distance = physics_track_distance(left < right ? first : second, track);
        }
        vehicle_motion[i].player_distance = (uint16)distance;
        if (distance < 30 || online_driver(i))
        {
            if (vehicle_motion[i].distant)
            {
                vehicle_motion[i].distant = 0;
                ai_reset_ground_motion(i);
            }
        }
        else if (distance >= 32 && vehicle_motion[i].distant != 1)
            vehicle_motion[i].distant = 1;
    }
}

static uint32 physics_track_length(uint32 vehicle)
{
    uint32 track = (sint32)vehicle_track[vehicle].section;
    const TRACK_SECTION *record = track_section(track);
    uint32 index = record->second_vertex;
    uint32 other = index + (record->lanes & 15) + track_edge_rules[record->type].outer_second_bias;
    const TRACK_VERTEX *first = track_vertex(index), *second = track_vertex(other);
    uint32 dx = second->coord[0] - first->coord[0];
    uint32 dz = second->coord[2] - first->coord[2];
    return integer_square_root(dx * dx + dz * dz);
}

static void ai_project_bounds(uint32 car)
{
    FUNCTION_MARKER(0x800B6F94, "GAME.BIN");
    AI_DRIVER *cache = &ai_drivers[car];
    uint32 i, track;
    sint32 minimum, maximum;
    for (i = 0; i < 4; ++i)
    {
        cache->projection[i] = (sint16)track_project_progress((uint32)vehicle_track[car].section, vehicle_ground[car].body_point[i].component);
    }
    minimum = maximum = cache->projection[0];
    for (i = 1; i < 4; ++i)
    {
        sint32 value = cache->projection[i];
        if (value < minimum)
            minimum = value;
        else if (value > maximum)
            maximum = value;
    }
    cache->min_projection = (sint16)minimum;
    cache->max_projection = (sint16)maximum;
    track = (sint32)vehicle_track[car].next_section;
    cache->left_min = (sint16)physics_multiply_divide((sint32)physics_track_length(car), cache->min_projection - ai_route_point(&ai_left_route, track)->lateral, 256);
    cache->left_max = (sint16)physics_multiply_divide((sint32)physics_track_length(car), cache->max_projection - ai_route_point(&ai_left_route, track)->lateral, 256);
    cache->right_min = (sint16)physics_multiply_divide((sint32)physics_track_length(car), cache->min_projection - ai_route_point(&ai_right_route, track)->lateral, 256);
    cache->right_max = (sint16)physics_multiply_divide((sint32)physics_track_length(car), cache->max_projection - ai_route_point(&ai_right_route, track)->lateral, 256);
}

static void physics_offset_position(uint32 track, uint32 lateral, sint32 output[3], uint32 distance)
{
    const TRACK_SECTION *record = track_section(track);
    uint32 index = record->first_vertex;
    uint32 second_index = index + (record->lanes & 15) + track_edge_rules[record->type].outer_first_bias;
    const TRACK_VERTEX *first = track_vertex(index), *second = track_vertex(second_index);
    uint32 x = record->origin[0] + first->coord[0];
    uint32 z = record->origin[2] + first->coord[2];
    uint32 dx = record->origin[0] + second->coord[0] - x;
    uint32 dz = record->origin[2] + second->coord[2] - z;
    VECTOR direction = {0};
    SVECTOR normal = {0};
    output[0] = (x << 8) + lateral * dx;
    output[2] = (z << 8) + lateral * dz;
    direction.vx = (sint16)dx;
    direction.vz = (sint16)dz;
    vector_normalize_short(&direction, &normal);
    output[0] = (uint32)output[0] + ((uint32)physics_multiply_divide(normal.vx, (sint32)distance, 4096) << 8);
    output[2] = (uint32)output[2] + ((uint32)physics_multiply_divide(normal.vz, (sint32)distance, 4096) << 8);
}

uint32 ai_route_boundary(AI_DRIVER *cache)
{
    FUNCTION_MARKER(0x800B752C, "GAME.BIN");
    sint32 position[3] = {0};
    uint32 track = (sint32)cache->target_section;
    uint32 lateral = ai_route_point(cache->route, cache->target_sample)->lateral;
    sint32 speed = cache->offset;
    physics_offset_position(track, lateral, position, (uint32)(speed + vehicle_collision_points[1].vx));
    if ((sint32)track_project_progress((uint32)cache->target_section, position) >= 251)
        return 1;
    track = (sint32)cache->target_section;
    lateral = ai_route_point(cache->route, cache->target_sample)->lateral;
    physics_offset_position(track, lateral, position, (uint32)(speed + vehicle_collision_points[0].vx));
    return (sint32)track_project_progress((uint32)cache->target_section, position) < 5 ? 2 : 0;
}

void race_update_track_drivers(void)
{
    FUNCTION_MARKER(0x800B77CC, "GAME.BIN");
    uint32 i, j;
    ai_sort_by_section();
    ai_adjust_pace();
    vehicle_update_distance_modes();
    for (i = 0; (sint32)i < (sint32)race_config.vehicle_count; ++i)
    {
        AI_DRIVER *cache = &ai_drivers[i];
        uint32 track = (sint32)vehicle_track[i].next_section;
        sint32 factor;
        if ((sint32)track_world.lap_period < vehicle_track[i].section)
        {
            cache->right = 1;
            cache->route = &ai_right_route;
        }
        else if (track_unmap_section(track) != -1)
        {
            cache->right = 0;
            cache->route = &ai_left_route;
        }
        else
            cache->right = 0;
        ai_update_lookahead(cache);
        for (j = 0; j < 8; ++j)
        {
            const LEVEL_ROUTE_EVENT *entry = &level_info.route_event[(uint32)((sint32)(race_config.vehicle_count - i) / 4)][j];
            if (entry->section == -1)
                break;
            if ((sint32)track == entry->section)
            {
                cache->right = (uint8)(entry->right ? 1 : 0);
                cache->route = entry->right ? &ai_right_route : &ai_left_route;
                ai_project_car(i);
            }
        }
        cache->forward_speed = (sint16)ai_forward_speed(i);
        cache->projection_center = (sint16)track_project_progress((uint32)vehicle_track[i].section, vehicle_position[i].component);
        ai_project_bounds(i);
        if ((sint32)track_surface_type(&vehicle_track[i]) >= 16)
            cache->offset = 0;
        if (ai_route_boundary(cache) || vehicle_motion[i].wall_hit)
            cache->offset = (sint16)physics_multiply_divide(cache->offset, 3, 4);
        if (cache->route == &ai_left_route)
        {
            cache->left_offset = cache->offset;
            factor = cache->projection_center - ai_route_point(&ai_right_route, track)->lateral;
            cache->right_offset = (sint16)physics_multiply_divide((sint32)physics_track_length(i), factor, 256);
            cache->route_min = cache->left_min;
            cache->route_max = cache->left_max;
        }
        else
        {
            cache->right_offset = cache->offset;
            factor = cache->projection_center - ai_route_point(&ai_left_route, track)->lateral;
            cache->left_offset = (sint16)physics_multiply_divide((sint32)physics_track_length(i), factor, 256);
            cache->route_min = cache->right_min;
            cache->route_max = cache->right_max;
        }
    }
    for (i = 0; (sint32)i < (sint32)race_config.vehicle_count; ++i)
    {
        AI_DRIVER *cache = &ai_drivers[i];
        uint32 type;
        if (!hud_start.released)
        {
            vehicle_rev_at_start(i);
            continue;
        }
        type = online_driver(i) ? 0 : race_flow.control_kind[i];
        if (!type)
        {
            if (race_flow.standings[i].finished)
            {
                if (game_selection.mode == 2)
                {
                    vehicle_drive[i].braking = 1;
                    vehicle_drive[i].handbrake = 0;
                    vehicle_drive[i].throttle = -256;
                    vehicle_drive[i].steering_q8 = 0x18000;
                }
                else if (!online_active())
                    race_flow.control_kind[i] = 1;
            }
            vehicle_update_full_physics(i);
        }
        else if (type < 3)
        {
            if (!cache->action)
                ai_drive_route(i);
            else if ((uint32)cache->action == 1)
                ai_recover_heading(i);
            else if ((uint32)cache->action == 2)
                ai_pursue_car(i);
            else if ((uint32)cache->action == 5)
                ai_drive_start(i);
            ai_apply_steering(cache, 0x20000);
            if (vehicle_motion[i].distant)
                ai_update_planar_vehicle(i);
            else
                ai_update_suspended_vehicle(i);
        }
    }
}

void collision_set_bounds(uint32 index, const sint32 position[3], sint32 radius)
{
    COLLISION_ENTRY *entry = &collision_grid.entries[index];
    uint32 x = position[0] >> 8, z = position[2] >> 8;
    entry->min_x = x - radius;
    entry->min_z = z - radius;
    entry->max_x = x + radius;
    entry->max_z = z + radius;
}

sint32 collision_bounds_overlap(uint32 first, uint32 second)
{
    const COLLISION_ENTRY *a = &collision_grid.entries[first];
    const COLLISION_ENTRY *b = &collision_grid.entries[second];
    return a->min_x < b->max_x && b->min_x < a->max_x && a->min_z < b->max_z && b->min_z < a->max_z;
}

static void collision_insert(uint32 index, uint32 bucket)
{
    XASSERT(bucket < COLLISION_BUCKETS);
    collision_grid.entries[index].next = collision_grid.heads[bucket];
    collision_grid.heads[bucket] = (uint8)index;
}

static void collision_vehicle_contacts(uint32 first, uint32 second);

void collision_vehicle_pair(uint32 first, uint32 second)
{
    if (!vehicle_motion[first].recovery_mode && vehicle_ground[first].airborne_mask < 15 && !vehicle_motion[second].recovery_mode && vehicle_ground[second].airborne_mask < 15)
        collision_vehicle_contacts(first, second);
    else
        vehicle_resolve_vertical_contact(first, second);
}

void collision_update_track(void)
{
    FUNCTION_MARKER(0x8009564C, "GAME.BIN");
    uint32 i, j;
    for (i = 0; (sint32)i < (sint32)race_config.vehicle_count; ++i)
    {
        uint32 bucket = (vehicle_track[i].next_section >> 2) + 1;
        collision_set_bounds(i, vehicle_position[i].component, vehicle_bounds.radius);
        collision_insert(i, bucket);
        if (vehicle_motion[i].impact.tracking_spin)
            vehicle_update_spin_score(i);
        vehicle_motion[i].collision_partner = -1;
    }
    for (i = 0; i < SCENE_OBJECT_CAPACITY; ++i)
    {
        if (scene_objects[i].active_flags && !scene_objects[i].release_ticks)
        {
            uint32 index = i + collision_grid.object_base;
            uint32 bucket = (scene_objects[i].track.next_section >> 2) + 1;
            const MODEL_HEADER *model = (const MODEL_HEADER *)scene_objects[i].model.data;
            sint32 position[3] = {model->pos.x, model->pos.y, model->pos.z};
            collision_set_bounds(index, position, (sint32)scene_objects[i].radius);
            collision_insert(index, bucket);
        }
    }
    collision_grid.visits = 0;
    for (i = 0; (sint32)i < (sint32)race_config.vehicle_count; ++i)
    {
        uint32 bucket = vehicle_track[i].next_section >> 2;
        XASSERT(bucket < COLLISION_BUCKETS - 2u);
        for (j = 0; j < 3; ++j, ++bucket)
        {
            uint32 other = collision_grid.heads[bucket], visited = 0;
            while (other != 255 && visited < 17)
            {
                XASSERT(other < collision_grid.count);
                if (i < other && other < race_config.vehicle_count)
                    collision_vehicle_pair(i, other);
                if (!collision_grid.entries[i].is_object && collision_grid.entries[other].is_object == 1 && i < other)
                    collision_track_object(i, other);
                ++collision_grid.visits;
                ++visited;
                other = collision_grid.entries[other].next;
            }
        }
    }
    for (i = 0; (sint32)i < (sint32)race_config.vehicle_count; ++i)
    {
        uint32 bucket = (vehicle_track[i].next_section >> 2) + 1;
        XASSERT(bucket < COLLISION_BUCKETS);
        collision_grid.heads[bucket] = 255;
        collision_grid.entries[i].next = 255;
    }
    /* cleanup uses the raw section and unshifted entry index */
    for (i = 0; i < SCENE_OBJECT_CAPACITY; ++i)
    {
        uint32 bucket = (scene_objects[i].track.section >> 2) + 1;
        XASSERT(bucket < COLLISION_BUCKETS);
        collision_grid.heads[bucket] = 255;
        collision_grid.entries[i].next = 255;
    }
}

/* Native packed position pairs preserve the original three-word stride */
typedef struct PhysicsPosition
{
    sint32 x, y, z;
} PhysicsPosition;

typedef struct PhysicsContact
{
    sint16 x, z, offset_x, offset_z;
} PhysicsContact;

static sint32 collision_add(sint32 a, sint32 b)
{
    return (sint32)((uint32)a + (uint32)b);
}

static sint32 collision_sub(sint32 a, sint32 b)
{
    return (sint32)((uint32)a - (uint32)b);
}

static sint32 collision_mul(sint32 a, sint32 b)
{
    return (sint32)((uint32)a * (uint32)b);
}

static uint32 physics_collision_geometry(const PhysicsPosition positions[2], const sint32 angles[2], PhysicsContact contacts[8])
{
    sint32 relative = (sint16)((uint32)collision_sub(angles[0], angles[1]) >> 8);
    sint32 relative_c = rcos(relative);
    sint32 relative_s = rsin(relative);
    sint32 dx = collision_sub(positions[1].x, positions[0].x) >> 8;
    sint32 dz = collision_sub(positions[1].z, positions[0].z) >> 8;
    uint32 mask = 0, side, corner;
    for (side = 0; side < 2; ++side)
    {
        sint32 width = vehicle_collision_points[1].vx, front = vehicle_collision_points[0].vz;
        sint32 back = -vehicle_collision_points[2].vz;
        sint32 cw = collision_mul(relative_c, width) >> 12;
        sint32 sw = collision_mul(relative_s, width) >> 12;
        sint32 cf = collision_mul(relative_c, front) >> 12;
        sint32 sf = collision_mul(relative_s, front) >> 12;
        sint32 cb = collision_mul(relative_c, back) >> 12;
        sint32 sb = collision_mul(relative_s, back) >> 12;
        sint32 own_width = vehicle_collision_points[1].vx, own_front = vehicle_collision_points[0].vz;
        sint32 own_rear = vehicle_collision_points[2].vz;
        sint32 rotation = angles[side] >> 8;
        sint32 c = rcos(rotation);
        sint32 s = rsin(rotation);
        sint32 center_x, center_z, offsets_x[4], offsets_z[4];
        if (side == 0)
        {
            center_x = collision_sub(collision_mul(dx, c), collision_mul(dz, s)) >> 12;
            center_z = collision_add(collision_mul(dx, s), collision_mul(dz, c)) >> 12;
            offsets_x[0] = collision_sub(-cw, sf);
            offsets_x[1] = collision_sub(cw, sf);
            offsets_x[2] = collision_sub(sb, cw);
            offsets_x[3] = collision_add(cw, sb);
            offsets_z[0] = collision_sub(cf, sw);
            offsets_z[1] = collision_add(sw, cf);
            offsets_z[2] = collision_sub(-sw, cb);
            offsets_z[3] = collision_sub(sw, cb);
        }
        else
        {
            center_x = collision_add(collision_mul(-dx, c), collision_mul(dz, s)) >> 12;
            center_z = collision_sub(collision_mul(-dx, s), collision_mul(dz, c)) >> 12;
            sint32 negative_sw = collision_mul(-relative_s, width) >> 12;
            sint32 negative_sf = collision_mul(-relative_s, front) >> 12;
            sint32 negative_sb = collision_mul(-relative_s, back) >> 12;
            offsets_x[0] = collision_sub(-cw, negative_sf);
            offsets_x[1] = collision_sub(cw, negative_sf);
            offsets_x[2] = collision_sub(negative_sb, cw);
            offsets_x[3] = collision_add(cw, negative_sb);
            offsets_z[0] = collision_sub(cf, negative_sw);
            offsets_z[1] = collision_add(cf, negative_sw);
            offsets_z[2] = collision_sub(-negative_sw, cb);
            offsets_z[3] = collision_sub(negative_sw, cb);
        }
        for (corner = 0; corner < 4; ++corner)
        {
            sint32 x = collision_add(center_x, offsets_x[corner]);
            sint32 z = collision_add(center_z, offsets_z[corner]);
            if (x <= own_width && x >= -own_width && z <= own_front && z >= own_rear)
            {
                uint32 index = side * 4 + corner;
                mask |= 1u << index;
                contacts[index].x = (sint16)x;
                contacts[index].z = (sint16)z;
                contacts[index].offset_x = (sint16)offsets_x[corner];
                contacts[index].offset_z = (sint16)offsets_z[corner];
            }
        }
    }
    return mask;
}

static void physics_collision_response(uint32 first, uint32 second, const PhysicsContact *contact, sint32 angle, sint32 fraction, uint32 corner)
{
    sint16 components[4] = {contact->x, contact->z, contact->offset_x, contact->offset_z};
    vehicle_resolve_pair_impact(first, second, components, angle, fraction, corner);
}

static void collision_vehicle_contacts(uint32 first, uint32 second)
{
    FUNCTION_MARKER(0x800946D4, "GAME.BIN");
    const uint32 vehicles[2] = {first, second};
    uint32 side, iteration, mask, selected;
    PhysicsPosition positions[2];
    PhysicsContact contacts[8];
    sint32 angles[2], delta[2][3];
    sint32 fraction = 128, step = 128;
    if (!collision_bounds_overlap(first, second))
        return;
    for (side = 0; side < 2; ++side)
    {
        positions[side].x = (uint32)vehicle_position[vehicles[side]].x;
        positions[side].y = (uint32)vehicle_position[vehicles[side]].y;
        positions[side].z = (uint32)vehicle_position[vehicles[side]].z;
        angles[side] = vehicle_angles[vehicles[side]].y;
    }
    mask = physics_collision_geometry(positions, angles, contacts);
    if (!mask)
        return;
    for (side = 0; side < 2; ++side)
    {
        delta[side][0] = physics_multiply_divide(vehicle_velocity[vehicles[side]].x / 2, (sint32)race_clock.step, 256);
        delta[side][1] = physics_multiply_divide(vehicle_velocity[vehicles[side]].z / 2, (sint32)race_clock.step, 256);
        delta[side][2] = physics_multiply_divide(vehicle_angular_velocity[vehicles[side]].y / 2, (sint32)race_clock.step, 256);
        positions[side].x = collision_sub(positions[side].x, delta[side][0]);
        positions[side].z = collision_sub(positions[side].z, delta[side][1]);
        angles[side] = collision_sub(angles[side], delta[side][2]);
    }
    for (iteration = 0; iteration < 7; ++iteration)
    {
        uint32 current;
        step /= 2;
        for (side = 0; side < 2; ++side)
        {
            delta[side][0] /= 2;
            delta[side][1] /= 2;
            delta[side][2] /= 2;
        }
        current = physics_collision_geometry(positions, angles, contacts);
        if (current)
        {
            fraction -= step;
            mask = current;
        }
        else
            fraction += step;
        for (side = 0; side < 2; ++side)
        {
            sint32 direction = current ? -1 : 1;
            positions[side].x = collision_add(positions[side].x, collision_mul(direction, delta[side][0]));
            positions[side].z = collision_add(positions[side].z, collision_mul(direction, delta[side][1]));
            angles[side] = collision_add(angles[side], collision_mul(direction, delta[side][2]));
        }
    }
    fraction -= 16;
    if (!(mask & mask - 1))
    {
        for (selected = 0; !(mask & 1u << selected); ++selected)
        {
        }
        side = selected / 4;
        physics_collision_response(vehicles[side], vehicles[1 - side], &contacts[selected], angles[side] >> 8, fraction, selected & 3);
        return;
    }
    {
        selected = vehicle_random(first) & 7;
    }
    while (!(mask & 1u << selected))
    {
        selected = selected + 1 & 7;
    }
    side = selected / 4;
    physics_collision_response(vehicles[side], vehicles[1 - side], &contacts[selected], angles[side] >> 8, fraction, selected & 3);
    for (iteration = 0; iteration < 8; ++iteration)
    {
        if (iteration != selected && mask & 1u << iteration)
        {
            side = iteration / 4;
            physics_collision_response(vehicles[side], vehicles[1 - side], &contacts[iteration], angles[side] >> 8, fraction, 256);
        }
    }
}
