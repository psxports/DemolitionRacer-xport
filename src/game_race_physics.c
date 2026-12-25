#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

#include "draft_signatures.h"

typedef char VEHICLE_MATRIX_LAYOUT_CHECK[sizeof(MATRIX) == 32 && offsetof(MATRIX, t) == 20 ? 1 : -1];

/* columns from GAME.BIN at 0x800BF9F8 through 0x800BFAD3 */
const AI_LEVEL ai_levels[10] = {
    {7500, 700, 180, 30, 7500, 0, 0, 0, 20, 60, 100},
    {2500, 750, 200, 25, 250, 20, 15, 16, 18, 90, 50},
    {1250, 800, 210, 22, 100, 40, 30, 32, 16, 140, 5},
    {500, 850, 230, 20, 800, 60, 45, 48, 14, 190, 4},
    {250, 1050, 250, 18, 70, 80, 60, 64, 12, 240, 3},
    {125, 1060, 255, 16, 60, 100, 75, 96, 10, 270, 3},
    {75, 1065, 259, 14, 50, 120, 90, 128, 8, 300, 2},
    {50, 1070, 262, 12, 40, 140, 105, 160, 6, 320, 2},
    {25, 1075, 264, 6, 30, 160, 120, 208, 3, 340, 1},
    {12, 1080, 265, 0, 25, 180, 135, 256, 1, 360, 1},
};

AI_DRIVER ai_drivers[16];
AI_SECTION_ORDER ai_section_order[16];
VEHICLE_DAMAGE vehicle_damage[16];
VEHICLE_DRIVE vehicle_drive[16];
VEHICLE_MOTION vehicle_motion[16];
sint32 wheel_contact_offset;
VEHICLE_GROUND vehicle_ground[16];
VEHICLE_ORIENTATION vehicle_orientation[16];
sint32 vehicle_velocity[16][3];
sint32 vehicle_position[16][3];
sint32 vehicle_angles[16][3];
sint32 vehicle_angular_velocity[16][3];

extern void game_8009A200(uint32 state);
extern void ai_update_lookahead(AI_DRIVER *cache);
extern uint32 ai_project_car(uint32 order);
extern sint32 draft_agent3_missing_8004388C(uint32 angle);
extern sint32 draft_agent3_missing_800437EC(uint32 angle);
uint32 ai_route_boundary(AI_DRIVER *cache);
static sint32 physics_multiply_divide(sint32 first, sint32 second, sint32 divisor);

uint32 vehicle_free_rev(VEHICLE_DRIVE *drive)
{
    FUNCTION_MARKER(0x80016340u, "SLUS_009.69");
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
    return (uint32)current;
}

void game_8009ABC4(uint32 car)
{
    const DRIVE_SPEC *spec = vehicle_drive[car].spec;
    sint32 threshold;
    vehicle_free_rev(&vehicle_drive[car]);
    vehicle_drive[car].wheelspin_mask = 0u;
    threshold = physics_multiply_divide(spec->max_rpm, 3, 4);
    if (threshold < vehicle_drive[car].rpm)
        vehicle_drive[car].wheelspin_mask = (uint8)spec->driven_axles;
}

uint32 ai_forward_speed(uint32 car)
{
    FUNCTION_MARKER(0x800B5688u, "GAME.BIN");
    uint32 state = 0x80066D14u + car * 952u;
    AI_DRIVER *cache = &ai_drivers[car];
    uint32 track = (uint32)(sint32)(sint16)(uint16)vehicle_track[(((state) - 0x80066D14u) / 952u)].next_section;
    uint32 angle = (uint32)(((sint32)((uint32)ai_route_point(cache->route, track)->heading * 4140u)) / 256);
    sint32 sine = draft_agent3_missing_8004388C(angle), cosine = draft_agent3_missing_800437EC(angle);
    uint32 x = (uint32)((sint32)(uint32)vehicle_velocity[((state - 0x80066D14u) / 952u)][0] >> 8), z = (uint32)((sint32)(uint32)vehicle_velocity[((state - 0x80066D14u) / 952u)][2] >> 8);
    return (uint32)((sint32)(x * (uint32)sine + z * (uint32)cosine) / 4096);
}

void game_8009AC50(uint32 car)
{
    uint32 state = 0x80066D14u + car * 952u, i, count = 0u, action;
    sint32 threshold;
    if (vehicle_damage[car].flags & 1u)
        vehicle_drive[(state - 0x80066D14u) / 952u].throttle = 0u;
    vehicle_motion[(state - 0x80066D14u) / 952u].wall_hit = 0u;
    ++vehicle_motion[(state - 0x80066D14u) / 952u].recovery_ticks;
    threshold = -(sint32)vehicle_drive[car].spec->travel_limit;
    for (i = 0; i < 4u; ++i)
    {
        if (threshold >= vehicle_ground[(state - 0x80066D14u) / 952u].travel[i])
            ++count;
    }
    if (count)
    {
        audio_play_sound(((uint32)randPSX() & 1u) + 19u, 0xffffffffu, 4096u, 4096, vehicle_position[((state - 0x80066D14u) / 952u)], NULL);
        game_8009082C(vehicle_motion[car].owner, 2048u);
    }
    action = vehicle_motion[(state - 0x80066D14u) / 952u].recovery_mode;
    if (!action)
    {
        game_80099F74(state);
        if (vehicle_ground[(state - 0x80066D14u) / 952u].airborne_mask == 15u)
            game_80097AA0(state);
        else
            game_80097EC4(state);
        game_8009A200(state);
        vehicle_resolve_track_contacts(car, 0x8009A8E8u, vehicle_contact_order[0]);
    }
    else if (action == 1u)
    {
        game_80096CA0(state);
        vehicle_angles[(state - 0x80066D14u) / 952u][0] = (sint32)((uint32)(sint32)vehicle_orientation[(state - 0x80066D14u) / 952u].euler[0] << 8);
        vehicle_angles[(state - 0x80066D14u) / 952u][1] = (sint32)((uint32)(sint32)vehicle_orientation[(state - 0x80066D14u) / 952u].euler[1] << 8);
        vehicle_angles[(state - 0x80066D14u) / 952u][2] = (sint32)((uint32)(sint32)vehicle_orientation[(state - 0x80066D14u) / 952u].euler[2] << 8);
        vehicle_free_rev(&vehicle_drive[car]);
        game_80096E10(state);
        vehicle_resolve_track_contacts(car, 0x80096D84u, vehicle_contact_order[1]);
    }
}

static sint32 physics_multiply_divide(sint32 first, sint32 second, sint32 divisor)
{
    return (sint32)((uint32)first * (uint32)second) / divisor;
}

void ai_sort_by_section(void)
{
    FUNCTION_MARKER(0x800B4DC0u, "GAME.BIN");
    uint32 count = race_config.vehicle_count, i, changed;
    sint32 limit;
    for (i = 0; (sint32)i < (sint32)count; ++i)
    {
        uint32 state = (uint32)ai_section_order[i].car;
        ai_section_order[i].section = (sint16)vehicle_track[state].next_section;
    }
    limit = (sint32)(race_config.vehicle_count - 1u);
    do
    {
        changed = 0u;
        for (i = 0; (sint32)i < limit; ++i)
        {
            if (ai_section_order[i + 1].section < ai_section_order[i].section)
            {
                AI_SECTION_ORDER previous = ai_section_order[i];
                ai_section_order[i] = ai_section_order[i + 1];
                ai_section_order[i + 1] = previous;
                changed = 1u;
            }
        }
        --limit;
    } while (changed);
    for (i = 0; (sint32)i < (sint32)race_config.vehicle_count; ++i)
    {
        uint32 state = (uint32)ai_section_order[i].car;
        ai_drivers[state].order = (uint8)i;
    }
}

void ai_adjust_pace(void)
{
    FUNCTION_MARKER(0x800B7628u, "GAME.BIN");
    sint32 leader = (sint16)(uint16)vehicle_track[0u].progress;
    uint32 i;
    for (i = 0; (sint32)i < (sint32)race_config.vehicle_count; ++i)
    {
        AI_DRIVER *cache = &ai_drivers[i];
        sint32 delta, factor, timer;
        if (!race_flow.control_kind[i])
            continue;
        delta = (sint16)(uint16)vehicle_track[i].progress - leader;
        if (delta < -32)
            delta = -32;
        else if (delta > 32)
            delta = 32;
        factor = 256 - physics_multiply_divide(delta, (delta < 0 ? cache->catch_up : cache->slowdown), 32);
        cache->throttle = (sint16)(physics_multiply_divide((sint16)ai_levels[race_roster[i].ai[1]].throttle, factor, 256));
        cache->speed_scale = (sint16)(physics_multiply_divide((sint16)ai_levels[race_roster[i].ai[1]].speed_scale, factor, 256));
        timer = (sint16)(uint16)cache->penalty_timer;
        if (timer > 0)
        {
            cache->throttle = (sint16)(physics_multiply_divide(256 - timer, (sint16)(uint16)cache->throttle, 256));
            cache->speed_scale = (sint16)(physics_multiply_divide(256 - timer, (sint16)(uint16)cache->speed_scale, 256));
            cache->penalty_timer = (sint16)(cache->penalty_timer - 1u);
        }
    }
}

void game_8009C508(uint32 state)
{
    uint32 i;
    vehicle_drive[(state - 0x80066D14u) / 952u].wheelspin_mask = 0u;
    vehicle_motion[(state - 0x80066D14u) / 952u].recovery_mode = 0u;
    vehicle_motion[(state - 0x80066D14u) / 952u].recovery_ticks = 0u;
    vehicle_ground[(state - 0x80066D14u) / 952u].airborne_mask = 0u;
    vehicle_position[((state - 0x80066D14u) / 952u)][1] = (sint32)(uint32)(0xc0000000u);
    for (i = 0; i < 4u; ++i)
    {
        vehicle_ground[(state - 0x80066D14u) / 952u].travel_velocity[i] = 0;
        vehicle_ground[(state - 0x80066D14u) / 952u].travel[i] = 0;
    }
    vehicle_velocity[((state - 0x80066D14u) / 952u)][1] = (sint32)(uint32)(0u);
    game_8009A200(state);
    vehicle_velocity[((state - 0x80066D14u) / 952u)][1] = (sint32)(uint32)(0u);
    for (i = 0; i < 4u; ++i)
    {
        vehicle_ground[(state - 0x80066D14u) / 952u].clearance[3u - i] = 0;
    }
}

static sint32 physics_track_distance(sint32 first, sint32 second)
{
    sint32 length = (sint32)track_world.lap_period;
    sint32 numerator = (sint32)((uint32)first - (uint32)second + (uint32)((sint32)((uint32)length * 3u) / 2));
    sint32 value;
    if (!length || (length == -1 && numerator == (-2147483647 - 1)))
        abort();
    value = numerator % length - length / 2;
    return value < 0 ? -value : value;
}

static void vehicle_update_distance_modes(void)
{
    FUNCTION_MARKER(0x800B47FCu, "GAME.BIN");
    uint32 split = race_config.split_active, i = split ? 2u : 1u;
    sint32 first = (sint16)(uint16)vehicle_track[0u].next_section, second = (sint16)(uint16)vehicle_track[1u].next_section;
    for (; (sint32)i < (sint32)race_config.vehicle_count; ++i)
    {
        uint32 state = 0x80066D14u + i * 952u;
        sint32 track = (sint16)(uint16)vehicle_track[(((state) - 0x80066D14u) / 952u)].next_section, distance;
        if (!split)
            distance = physics_track_distance(first, track);
        else
        {
            sint32 left = physics_track_distance(first, track), right = physics_track_distance(second, track);
            distance = physics_track_distance(left < right ? first : second, track);
        }
        vehicle_motion[i].player_distance = (uint16)distance;
        if (distance < 30)
        {
            if (vehicle_motion[i].distant)
            {
                vehicle_motion[i].distant = 0u;
                game_8009C508(state);
            }
        }
        else if (distance >= 32 && vehicle_motion[i].distant != 1u)
            vehicle_motion[i].distant = 1u;
    }
}

static uint32 physics_track_length(uint32 state)
{
    uint32 track = (uint32)(sint32)(sint16)(uint16)vehicle_track[(((state) - 0x80066D14u) / 952u)].section;
    const TRACK_SECTION *record = track_section(track);
    uint32 index = record->second_vertex;
    uint32 other = index + (record->lanes & 15u) + (uint32)(sint32)track_edge_rules[record->type].outer_second_bias;
    const TRACK_VERTEX *first = track_vertex(index), *second = track_vertex(other);
    uint32 dx = (uint32)(sint32)second->coord[0] - (uint32)(sint32)first->coord[0];
    uint32 dz = (uint32)(sint32)second->coord[2] - (uint32)(sint32)first->coord[2];
    return sub_8003B674(dx * dx + dz * dz);
}

void ai_project_bounds(uint32 car)
{
    FUNCTION_MARKER(0x800B6F94u, "GAME.BIN");
    uint32 state = 0x80066D14u + car * 952u;
    AI_DRIVER *cache = &ai_drivers[car];
    uint32 i, track;
    sint32 minimum, maximum;
    for (i = 0; i < 4u; ++i)
    {
        cache->projection[i] = (sint16)track_project_progress((uint32)(sint32)(sint16)(uint16)vehicle_track[(((state) - 0x80066D14u) / 952u)].section, vehicle_ground[car].body_point[i]);
    }
    minimum = maximum = (sint16)(uint16)cache->projection[0];
    for (i = 1; i < 4u; ++i)
    {
        sint32 value = (sint16)cache->projection[i];
        if (value < minimum)
            minimum = value;
        else if (value > maximum)
            maximum = value;
    }
    cache->min_projection = (sint16)minimum;
    cache->max_projection = (sint16)maximum;
    track = (uint32)(sint32)(sint16)(uint16)vehicle_track[(((state) - 0x80066D14u) / 952u)].next_section;
    cache->left_min = (sint16)(physics_multiply_divide((sint32)physics_track_length(state), (sint16)(uint16)cache->min_projection - ai_route_point(&ai_left_route, track)->lateral, 256));
    cache->left_max = (sint16)(physics_multiply_divide((sint32)physics_track_length(state), (sint16)(uint16)cache->max_projection - ai_route_point(&ai_left_route, track)->lateral, 256));
    cache->right_min = (sint16)(physics_multiply_divide((sint32)physics_track_length(state), (sint16)(uint16)cache->min_projection - ai_route_point(&ai_right_route, track)->lateral, 256));
    cache->right_max = (sint16)(physics_multiply_divide((sint32)physics_track_length(state), (sint16)(uint16)cache->max_projection - ai_route_point(&ai_right_route, track)->lateral, 256));
}

void dr_physics_offset_position(uint32 track, uint32 lateral, sint32 output[3], uint32 distance)
{
    const TRACK_SECTION *record = track_section(track);
    uint32 index = record->first_vertex;
    uint32 second_index = index + (record->lanes & 15u) + (uint32)(sint32)track_edge_rules[record->type].outer_first_bias;
    const TRACK_VERTEX *first = track_vertex(index), *second = track_vertex(second_index);
    uint32 x = record->origin[0] + (uint32)(sint32)first->coord[0];
    uint32 z = record->origin[2] + (uint32)(sint32)first->coord[2];
    uint32 dx = record->origin[0] + (uint32)(sint32)second->coord[0] - x;
    uint32 dz = record->origin[2] + (uint32)(sint32)second->coord[2] - z;
    VECTOR direction = {0};
    SVECTOR normal = {0};
    output[0] = (sint32)((x << 8) + lateral * dx);
    output[2] = (sint32)((z << 8) + lateral * dz);
    direction.vx = (sint16)dx;
    direction.vz = (sint16)dz;
    vector_normalize_short(&direction, &normal);
    output[0] = (sint32)((uint32)output[0] + ((uint32)physics_multiply_divide(normal.vx, (sint32)distance, 4096) << 8));
    output[2] = (sint32)((uint32)output[2] + ((uint32)physics_multiply_divide(normal.vz, (sint32)distance, 4096) << 8));
}

uint32 ai_route_boundary(AI_DRIVER *cache)
{
    FUNCTION_MARKER(0x800B752Cu, "GAME.BIN");
    sint32 position[3] = {0};
    uint32 track = (uint32)(sint32)(sint16)(uint16)cache->target_section;
    uint32 lateral = ai_route_point(cache->route, (uint32)cache->target_sample)->lateral;
    sint32 speed = (sint16)(uint16)cache->offset;
    dr_physics_offset_position(track, lateral, position, (uint32)(speed + vehicle_collision_points[1].vx));
    if ((sint32)track_project_progress((uint32)(sint32)(sint16)(uint16)cache->target_section, position) >= 251)
        return 1u;
    track = (uint32)(sint32)(sint16)(uint16)cache->target_section;
    lateral = ai_route_point(cache->route, (uint32)cache->target_sample)->lateral;
    dr_physics_offset_position(track, lateral, position, (uint32)(speed + vehicle_collision_points[0].vx));
    return (sint32)track_project_progress((uint32)(sint32)(sint16)(uint16)cache->target_section, position) < 5 ? 2u : 0u;
}

void race_update_track_drivers(void)
{
    FUNCTION_MARKER(0x800B77CCu, "GAME.BIN");
    uint32 i, j;
    ai_sort_by_section();
    ai_adjust_pace();
    vehicle_update_distance_modes();
    for (i = 0; (sint32)i < (sint32)race_config.vehicle_count; ++i)
    {
        uint32 state = 0x80066D14u + i * 952u;
        AI_DRIVER *cache = &ai_drivers[i];
        uint32 track = (uint32)(sint32)(sint16)(uint16)vehicle_track[(((state) - 0x80066D14u) / 952u)].next_section;
        sint32 factor;
        if ((sint32)track_world.lap_period < (sint16)(uint16)vehicle_track[(((state) - 0x80066D14u) / 952u)].section)
        {
            cache->right = 1u;
            cache->route = &ai_right_route;
        }
        else if (track_unmap_section(track) != 0xffffffffu)
        {
            cache->right = 0u;
            cache->route = &ai_left_route;
        }
        else
            cache->right = 0u;
        ai_update_lookahead(cache);
        for (j = 0; j < 8u; ++j)
        {
            const LEVEL_ROUTE_EVENT *entry = &level_info.route_event[(uint32)((sint32)(race_config.vehicle_count - i) / 4)][j];
            sint32 event = entry->section;
            if (event == -1)
                break;
            if ((sint32)track == event)
            {
                cache->right = (uint8)(entry->right ? 1u : 0u);
                cache->route = entry->right ? &ai_right_route : &ai_left_route;
                ai_project_car(i);
            }
        }
        cache->forward_speed = (sint16)(ai_forward_speed(i));
        cache->projection_center = (sint16)(track_project_progress((uint32)(sint32)(sint16)(uint16)vehicle_track[(((state) - 0x80066D14u) / 952u)].section, vehicle_position[((state - 0x80066D14u) / 952u)]));
        ai_project_bounds(i);
        if ((sint32)track_surface_type((const TRACK_LOCATION *)&vehicle_track[(((state) - 0x80066D14u) / 952u)]) >= 16)
            cache->offset = 0u;
        if (ai_route_boundary(cache) || vehicle_motion[(state - 0x80066D14u) / 952u].wall_hit)
            cache->offset = (sint16)(physics_multiply_divide((sint16)(uint16)cache->offset, 3, 4));
        if (cache->route == &ai_left_route)
        {
            cache->left_offset = cache->offset;
            factor = (sint16)(uint16)cache->projection_center - ai_route_point(&ai_right_route, track)->lateral;
            cache->right_offset = (sint16)(physics_multiply_divide((sint32)physics_track_length(state), factor, 256));
            cache->route_min = cache->left_min;
            cache->route_max = cache->left_max;
        }
        else
        {
            cache->right_offset = cache->offset;
            factor = (sint16)(uint16)cache->projection_center - ai_route_point(&ai_left_route, track)->lateral;
            cache->left_offset = (sint16)(physics_multiply_divide((sint32)physics_track_length(state), factor, 256));
            cache->route_min = cache->right_min;
            cache->route_max = cache->right_max;
        }
    }
    for (i = 0; (sint32)i < (sint32)race_config.vehicle_count; ++i)
    {
        uint32 state = 0x80066D14u + i * 952u;
        AI_DRIVER *cache = &ai_drivers[i];
        uint32 type;
        if (!hud_start.released)
        {
            game_8009ABC4(i);
            continue;
        }
        type = race_flow.control_kind[i];
        if (!type)
        {
            if (race_flow.standings[i].finished)
            {
                if (game_selection.mode == 2u)
                {
                    vehicle_drive[(state - 0x80066D14u) / 952u].braking = 1u;
                    vehicle_drive[(state - 0x80066D14u) / 952u].handbrake = 0u;
                    vehicle_drive[(state - 0x80066D14u) / 952u].throttle = -256;
                    vehicle_drive[(state - 0x80066D14u) / 952u].steering_q8 = 0x18000u;
                }
                else
                    race_flow.control_kind[i] = 1u;
            }
            game_8009AC50(i);
        }
        else if (type < 3u)
        {
            uint32 action = cache->action;
            if (!action)
                ai_drive_route(i);
            else if (action == 1u)
                ai_recover_heading(i);
            else if (action == 2u)
                ai_pursue_car(i);
            else if (action == 5u)
                ai_drive_start(i);
            ai_apply_steering(cache, 0x20000);
            if (vehicle_motion[i].distant)
                game_8009CE54(i);
            else
                game_8009C35C(i);
        }
    }
}

void collision_set_bounds(uint32 index, const sint32 position[3], sint32 radius)
{
    COLLISION_ENTRY *entry = &collision_grid.entries[index];
    uint32 x = (uint32)(position[0] >> 8), z = (uint32)(position[2] >> 8);
    entry->min_x = (sint32)(x - (uint32)radius);
    entry->min_z = (sint32)(z - (uint32)radius);
    entry->max_x = (sint32)(x + (uint32)radius);
    entry->max_z = (sint32)(z + (uint32)radius);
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
    if (bucket >= COLLISION_BUCKETS)
        abort();
    collision_grid.entries[index].next = collision_grid.heads[bucket];
    collision_grid.heads[bucket] = (uint8)index;
}

static void collision_vehicle_contacts(uint32 first, uint32 second);

void collision_vehicle_pair(uint32 first, uint32 second)
{
    if (!vehicle_motion[first].recovery_mode && vehicle_ground[first].airborne_mask < 15u &&
        !vehicle_motion[second].recovery_mode && vehicle_ground[second].airborne_mask < 15u)
        collision_vehicle_contacts(first, second);
    else
        game_80095054(first, second);
}

void collision_update_track(void)
{
    FUNCTION_MARKER(0x8009564Cu, "GAME.BIN");
    uint32 i, j;
    for (i = 0; (sint32)i < (sint32)race_config.vehicle_count; ++i)
    {
        uint32 bucket = (uint32)(vehicle_track[i].next_section >> 2) + 1u;
        collision_set_bounds(i, vehicle_position[i], vehicle_bounds.radius);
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
            uint32 bucket = (uint32)(scene_objects[i].track.next_section >> 2) + 1u;
            const MODEL_HEADER *model = (const MODEL_HEADER *)scene_objects[i].model.data;
            sint32 position[3] = {model->pos.x, model->pos.y, model->pos.z};
            collision_set_bounds(index, position, (sint32)scene_objects[i].radius);
            collision_insert(index, bucket);
        }
    }
    collision_grid.visits = 0;
    for (i = 0; (sint32)i < (sint32)race_config.vehicle_count; ++i)
    {
        uint32 bucket = (uint32)(vehicle_track[i].next_section >> 2);
        XASSERT(bucket < COLLISION_BUCKETS - 2u);
        if (bucket >= COLLISION_BUCKETS - 2u)
            abort();
        for (j = 0; j < 3u; ++j, ++bucket)
        {
            uint32 other = collision_grid.heads[bucket], visited = 0u;
            while (other != 255u && visited < 17u)
            {
                XASSERT(other < collision_grid.count);
                if (i < other && other < race_config.vehicle_count)
                    collision_vehicle_pair(i, other);
                if (!collision_grid.entries[i].is_object && collision_grid.entries[other].is_object == 1u && i < other)
                    collision_track_object(i, other);
                ++collision_grid.visits;
                ++visited;
                other = collision_grid.entries[other].next;
            }
        }
    }
    for (i = 0; (sint32)i < (sint32)race_config.vehicle_count; ++i)
    {
        uint32 bucket = (uint32)(vehicle_track[i].next_section >> 2) + 1u;
        XASSERT(bucket < COLLISION_BUCKETS);
        if (bucket >= COLLISION_BUCKETS)
            abort();
        collision_grid.heads[bucket] = 255u;
        collision_grid.entries[i].next = 255u;
    }
    /* cleanup uses the raw section and unshifted entry index */
    for (i = 0; i < SCENE_OBJECT_CAPACITY; ++i)
    {
        uint32 bucket = (uint32)(scene_objects[i].track.section >> 2) + 1u;
        XASSERT(bucket < COLLISION_BUCKETS);
        if (bucket >= COLLISION_BUCKETS)
            abort();
        collision_grid.heads[bucket] = 255u;
        collision_grid.entries[i].next = 255u;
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

static uint32 physics_collision_geometry(uint32 first, uint32 second, const PhysicsPosition positions[2], const sint32 angles[2], PhysicsContact contacts[8])
{
    sint32 relative = (sint16)((uint32)collision_sub(angles[0], angles[1]) >> 8);
    sint32 cosine = draft_agent3_missing_800437EC((uint32)relative);
    sint32 sine = draft_agent3_missing_8004388C((uint32)relative);
    sint32 dx = collision_sub(positions[1].x, positions[0].x) >> 8;
    sint32 dz = collision_sub(positions[1].z, positions[0].z) >> 8;
    uint32 mask = 0, side, corner;
    for (side = 0; side < 2; ++side)
    {
        sint32 width = vehicle_collision_points[1].vx, front = vehicle_collision_points[0].vz;
        sint32 back = -vehicle_collision_points[2].vz;
        sint32 cw = collision_mul(cosine, width) >> 12;
        sint32 sw = collision_mul(sine, width) >> 12;
        sint32 cf = collision_mul(cosine, front) >> 12;
        sint32 sf = collision_mul(sine, front) >> 12;
        sint32 cb = collision_mul(cosine, back) >> 12;
        sint32 sb = collision_mul(sine, back) >> 12;
        sint32 own_width = vehicle_collision_points[1].vx, own_front = vehicle_collision_points[0].vz;
        sint32 own_rear = vehicle_collision_points[2].vz;
        sint32 rotation = angles[side] >> 8;
        sint32 c = draft_agent3_missing_800437EC((uint32)rotation);
        sint32 sn = draft_agent3_missing_8004388C((uint32)rotation);
        sint32 center_x, center_z, offsets_x[4], offsets_z[4];
        if (side == 0)
        {
            center_x = collision_sub(collision_mul(dx, c), collision_mul(dz, sn)) >> 12;
            center_z = collision_add(collision_mul(dx, sn), collision_mul(dz, c)) >> 12;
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
            center_x = collision_add(collision_mul(-dx, c), collision_mul(dz, sn)) >> 12;
            center_z = collision_sub(collision_mul(-dx, sn), collision_mul(dz, c)) >> 12;
            sint32 negative_sw = collision_mul(-sine, width) >> 12;
            sint32 negative_sf = collision_mul(-sine, front) >> 12;
            sint32 negative_sb = collision_mul(-sine, back) >> 12;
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
                uint32 index = side * 4u + corner;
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
    game_80092450(first, second, components, angle, fraction, corner);
}

static void collision_vehicle_contacts(uint32 first, uint32 second)
{
    FUNCTION_MARKER(0x800946D4u, "GAME.BIN");
    uint32 states[2] = {0x80066D14u + first * 952u, 0x80066D14u + second * 952u}, side, iteration, mask, selected;
    PhysicsPosition positions[2];
    PhysicsContact contacts[8];
    sint32 angles[2], delta[2][3];
    sint32 fraction = 128, step = 128;
    if (!collision_bounds_overlap(first, second))
        return;
    for (side = 0; side < 2; ++side)
    {
        positions[side].x = (sint32)(uint32)vehicle_position[((states[side] - 0x80066D14u) / 952u)][0];
        positions[side].y = (sint32)(uint32)vehicle_position[((states[side] - 0x80066D14u) / 952u)][1];
        positions[side].z = (sint32)(uint32)vehicle_position[((states[side] - 0x80066D14u) / 952u)][2];
        angles[side] = (sint32)vehicle_angles[(states[side] - 0x80066D14u) / 952u][1];
    }
    mask = physics_collision_geometry(states[0], states[1], positions, angles, contacts);
    if (!mask)
        return;
    for (side = 0; side < 2; ++side)
    {
        delta[side][0] = physics_multiply_divide((sint32)(uint32)vehicle_velocity[((states[side] - 0x80066D14u) / 952u)][0] / 2, (sint32)race_clock.step, 256);
        delta[side][1] = physics_multiply_divide((sint32)(uint32)vehicle_velocity[((states[side] - 0x80066D14u) / 952u)][2] / 2, (sint32)race_clock.step, 256);
        delta[side][2] = physics_multiply_divide((sint32)vehicle_angular_velocity[(states[side] - 0x80066D14u) / 952u][1] / 2, (sint32)race_clock.step, 256);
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
        current = physics_collision_geometry(states[0], states[1], positions, angles, contacts);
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
    if (!(mask & (mask - 1u)))
    {
        for (selected = 0; !(mask & (1u << selected)); ++selected)
        {
        }
        side = selected / 4u;
        physics_collision_response(states[side], states[1u - side], &contacts[selected], angles[side] >> 8, fraction, selected & 3u);
        return;
    }
    {
        selected = vehicle_random(first) & 7u;
    }
    while (!(mask & (1u << selected)))
        selected = (selected + 1u) & 7u;
    side = selected / 4u;
    physics_collision_response(states[side], states[1u - side], &contacts[selected], angles[side] >> 8, fraction, selected & 3u);
    for (iteration = 0; iteration < 8; ++iteration)
        if (iteration != selected && (mask & (1u << iteration)))
        {
            side = iteration / 4u;
            physics_collision_response(states[side], states[1u - side], &contacts[iteration], angles[side] >> 8, fraction, 256u);
        }
}
