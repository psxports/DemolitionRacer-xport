#ifndef GAME_VEHICLE_H
#define GAME_VEHICLE_H

#include "psx.h"
#include "vectors.h"
#include "data.h"
#include "textures.h"
#include "track.h"

enum
{
    COLLISION_BUCKETS = 1024,
    COLLISION_ENTRIES = 64,
    SCENE_OBJECT_CAPACITY = 30,
    SCENE_ID_COUNT = 229
};

enum
{
    DEBRIS_CAPACITY = 10,
    DEBRIS_FREE = 0,
    DEBRIS_ACTIVE = 1,
    DEBRIS_RESERVED = 2,
    DEBRIS_EXPIRED = 3
};

typedef struct DEBRIS_STATE
{
    GAME_VECTOR position, velocity;
    GAME_QUATERNION orientation;
    SVECTOR angular;
} DEBRIS_STATE;

typedef struct DEBRIS_POSE
{
    GAME_VECTOR position;
    GAME_QUATERNION orientation;
} DEBRIS_POSE;

typedef struct DEBRIS_PLANE
{
    GAME_SHORT_VECTOR normal;
    uint32 distance;
    sint16 friction, can_stop;
} DEBRIS_PLANE;

typedef struct DEBRIS_PART
{
    DEBRIS_STATE motion;
    DEBRIS_POSE previous, older;
    DEBRIS_PLANE ground, wall;
    GAME_VECTOR extent;
    uint32 ground_contacts;
    MODEL_MESH model;
    sint16 radius, inertia[3], inverse_inertia[3];
    uint16 section;
    uint8 lane, has_wall, state, shape, serial, player, side;
} DEBRIS_PART;

extern DEBRIS_PART debris_parts[DEBRIS_CAPACITY];
extern uint32 debris_serial;

void debris_init(void);
void debris_update(void);
void debris_update_part(DEBRIS_PART *part);
void debris_update_ground(DEBRIS_PART *part, const sint32 *position, uint32 force);
void debris_draw(uint32 port);

typedef struct SCENE_OBJECT
{
    STREAM_BUFFER model;
    TRACK_LOCATION track;
    GAME_VECTOR position, velocity;
    GAME_VECTOR angles, angular_velocity;
    GAME_SHORT_VECTOR rotation;
    MATRIX transform;
    uint32 radius;
    SVECTOR corners[8];
    GAME_VECTOR world_corners[8];
    uint16 distance, update_range;
    sint16 mass;
    uint8 kind, active_flags, behavior, moving, identity, release_ticks;
} SCENE_OBJECT;

typedef struct SCENE_STATE
{
    uint32 active_count;
    uint8 spawn_mask;
    uint8 hit[SCENE_ID_COUNT];
} SCENE_STATE;

extern SCENE_STATE scene;
extern SCENE_OBJECT scene_objects[SCENE_OBJECT_CAPACITY];

void scene_init_objects(void);
void object_impact_effects(SCENE_OBJECT *entry, sint32 impulse, uint32 flags);

typedef struct COLLISION_ENTRY
{
    sint32 min_x, min_z, max_x, max_z;
    uint8 next, is_object;
} COLLISION_ENTRY;

typedef struct COLLISION_GRID
{
    COLLISION_ENTRY entries[COLLISION_ENTRIES];
    uint8 heads[COLLISION_BUCKETS];
    uint32 object_base, count, visits;
} COLLISION_GRID;

extern COLLISION_GRID collision_grid;

void collision_grid_init(void);
void collision_set_bounds(uint32 index, const sint32 position[3], sint32 radius);
sint32 collision_bounds_overlap(uint32 first, uint32 second);
void collision_update_track(void);
void collision_update_arena(void);
void collision_vehicle_pair(uint32 first, uint32 second);
void collision_track_object(uint32 player, uint32 entry);

typedef struct AI_LEVEL
{
    uint16 pursuit_divisor, speed_scale, throttle, impact_delay, wander_divisor;
    uint16 catch_up, slowdown, penalty_duration;
    uint16 arena_player_divisor, arena_throttle, arena_wander_divisor;
} AI_LEVEL;

enum
{
    AI_ROUTE_CAPACITY = 600
};

typedef struct AI_ROUTE_POINT
{
    uint8 lateral, heading, speed;
} AI_ROUTE_POINT;

typedef struct AI_ROUTE
{
    uint32 count;
    AI_ROUTE_POINT points[AI_ROUTE_CAPACITY];
} AI_ROUTE;

extern AI_ROUTE ai_left_route, ai_right_route;
const AI_ROUTE_POINT *ai_route_point(const AI_ROUTE *route, uint32 section);

typedef struct AI_DRIVER
{
    const AI_ROUTE *route;
    uint32 wander_x, wander_z;
    sint16 throttle, speed_scale, forward_speed, steering_angle;
    sint16 min_projection, max_projection, projection_center, projection[4];
    sint16 offset, left_offset, right_offset;
    sint16 left_min, left_max, right_min, right_max, route_min, route_max;
    sint16 target_section, target_sample;
    sint16 action_timer, stuck_ticks, pursuit_divisor, wander_divisor;
    sint16 impact_delay, impact_timer, penalty_duration, penalty_timer;
    uint8 order, player_divisor, catch_up, slowdown;
    uint8 target, action, right, car, reverse, obstacle, passing_side;
} AI_DRIVER;

typedef struct AI_SECTION_ORDER
{
    sint16 car, section;
} AI_SECTION_ORDER;

extern const AI_LEVEL ai_levels[10];
extern AI_DRIVER ai_drivers[16];
extern AI_SECTION_ORDER ai_section_order[16];

typedef struct DRIVER_PROFILE
{
    char name[10];
    uint8 colors[2][4];
    uint32 logo;
    uint8 ai[8];
    uint8 health_scale;
} DRIVER_PROFILE;

extern const DRIVER_PROFILE driver_profiles[160];
extern DRIVER_PROFILE race_roster[16];

typedef struct VEHICLE_PALETTE_ORIGIN
{
    uint32 x, y;
} VEHICLE_PALETTE_ORIGIN;

extern VEHICLE_PALETTE_ORIGIN vehicle_palette_origin;
void vehicle_init_surface_palette(void);
void vehicle_update_surface_pixels(void);

typedef struct VEHICLE_APPEARANCE
{
    uint16 tpage, u, v;
    uint8 detailed;
    uint8 detail_slot;
    uint8 effects_active;
    uint8 visible;
} VEHICLE_APPEARANCE;

typedef struct VEHICLE_MODELS
{
    MODEL_MESH current, base, panel[2];
} VEHICLE_MODELS;

extern VEHICLE_MODELS vehicle_models[16];

typedef struct VEHICLE_DETAIL_POOL
{
    uint32 count;
    sint32 full_detail_distance_squared;
    sint32 simple_wheel_distance_squared;
    MODEL_MESH detailed[5], panels[2][7];
    uint32 order[16];
    uint8 occupant[5];
    /* the search also indexes count when it exhausts the pool */
    const VEHICLE_APPEARANCE *previous[6];
} VEHICLE_DETAIL_POOL;

extern VEHICLE_APPEARANCE vehicle_appearance[16];
extern VEHICLE_DETAIL_POOL vehicle_detail_pool;

typedef struct VEHICLE_ORIENTATION
{
    MATRIX transform;
    uint32 rotation_q30[9];
    uint32 delta_q30[9];
    GAME_QUATERNION quaternion;
    GAME_SHORT_VECTOR euler;
} VEHICLE_ORIENTATION;

typedef struct VEHICLE_PANEL
{
    sint16 angle;
    sint16 limit;
    sint16 velocity;
} VEHICLE_PANEL;

typedef struct VEHICLE_DAMAGE
{
    VEHICLE_PANEL panels[2];
    sint32 previous_vertical_speed;
    uint32 shield_until;
    sint16 total;
    sint16 limit;
    sint16 displayed;
    sint16 region[13];
    uint8 stage[13];
    uint16 effect_ticks;
    uint8 light_mask;
    uint8 wheel_alpha[4];
    uint8 flags;
} VEHICLE_DAMAGE;

typedef struct DRIVE_SPEC
{
    sint16 torque[16];
    sint32 inertia, balance;
    sint16 front_arm, rear_arm, traction;
    sint16 ratio[8], upshift[8], downshift[8];
    sint16 stiffness, damping, force_coupling, travel_limit, clearance_gain;
    sint16 torque_scale, drive_drag, coast_drag, front_brake, rear_brake;
    sint16 max_rpm, speed_limit, driven_axles, yaw_damping, handbrake_grip;
    sint16 slip_scale, steering_response, turn_limit;
} DRIVE_SPEC;

extern DRIVE_SPEC local_drive_spec, opponent_drive_spec;

typedef struct VEHICLE_DRIVE
{
    const DRIVE_SPEC *spec;
    sint32 steering_q8;
    sint16 rpm;
    uint16 steering_decay;
    sint16 throttle;
    uint8 gear;
    uint8 braking;
    uint8 handbrake;
    uint8 brake_latch;
    uint8 wheelspin_mask;
    uint8 boost_flags;
} VEHICLE_DRIVE;

typedef struct VEHICLE_IMPACT
{
    uint32 classification;
    uint32 spin_category;
    GAME_VECTOR position;
    uint32 tick;
    sint32 yaw;
    uint16 recorded;
    uint16 wins;
    uint16 spins;
    uint8 tracking_spin;
    uint8 opponent;
    uint8 won;
    uint8 wall_scored;
} VEHICLE_IMPACT;

typedef struct VEHICLE_MOTION
{
    VEHICLE_IMPACT impact;
    uint32 random_seed;
    sint32 rear_speed;
    sint32 front_speed;
    sint32 rear_grip_loss;
    sint32 front_grip_loss;
    uint16 front_rotation;
    uint16 rear_rotation;
    sint16 speed;
    uint16 recovery_ticks;
    sint16 slip;
    uint8 recovery_mode;
    uint8 wall_hit;
    sint8 collision_partner;
    uint8 impact_strength;
    uint8 owner;
    uint8 mass;
    uint16 player_distance;
    uint8 distant;
} VEHICLE_MOTION;

typedef struct VEHICLE_GROUND
{
    SVECTOR wheel_mount[4];
    GAME_SHORT_VECTOR rotated_mount[4];
    sint16 wheel_normal[4][4];
    GAME_SHORT_VECTOR wheel_motion[4];
    GAME_SHORT_VECTOR normal;
    uint8 airborne_mask;
    uint8 previous_airborne_mask;
    uint8 surface_type;
    uint8 surface_emitter[4];
    sint32 surface_height;
    GAME_VECTOR body_point[8];
    GAME_VECTOR wheel_point[4];
    GAME_VECTOR wheel_center[4];
    sint32 axle_travel;
    sint32 axle_velocity;
    sint32 travel[4];
    sint32 travel_velocity[4];
    sint32 clearance[4];
} VEHICLE_GROUND;

enum
{
    DAMAGE_LOW_DETAIL_PAGE = 4
};

typedef struct VEHICLE_DAMAGE_MATERIALS
{
    uint16 page[5];
    uint16 chassis;
} VEHICLE_DAMAGE_MATERIALS;

typedef struct VEHICLE_DESTRUCTION
{
    uint8 count;
    sint8 sound_player;
} VEHICLE_DESTRUCTION;

extern VEHICLE_DAMAGE_MATERIALS vehicle_damage_materials;
extern VEHICLE_DESTRUCTION vehicle_destruction;
extern const sint16 damage_stage_thresholds[5];
void vehicle_reset_damage(uint32 mask);
sint32 vehicle_update_materials(uint32 player, uint32 flags);

extern VEHICLE_DAMAGE vehicle_damage[16];
extern VEHICLE_DRIVE vehicle_drive[16];
extern VEHICLE_MOTION vehicle_motion[16];
extern sint32 wheel_contact_offset;
extern VEHICLE_GROUND vehicle_ground[16];
extern VEHICLE_ORIENTATION vehicle_orientation[16];
extern GAME_VECTOR vehicle_velocity[16];

void vehicle_apply_suspension(uint32 vehicle);
void vehicle_resolve_pair_impact(uint32 first, uint32 second, const sint16 contact[4], sint32 angle, sint32 fraction, uint32 corner);
void vehicle_resolve_vertical_contact(uint32 first_car, uint32 second_car);
void vehicle_integrate_motion(uint32 vehicle);
void vehicle_check_rollover(uint32 vehicle);
void vehicle_update_free_wheels(uint32 vehicle);
void vehicle_apply_tire_forces(uint32 vehicle);
void ai_update_wheel_heights(uint32 vehicle);
void ai_apply_tire_forces(uint32 vehicle);
void ai_apply_planar_forces(uint32 vehicle);
void ai_update_suspended_vehicle(uint32 vehicle);
void ai_update_planar_vehicle(uint32 vehicle);
void ai_resolve_track_edges(uint32 vehicle);
void vehicle_update_full_physics(uint32 vehicle);
void vehicle_rev_at_start(uint32 vehicle);
void vehicle_reset_motion(uint32 vehicle);
void vehicle_sync_airborne_rotation(uint32 vehicle);
void vehicle_update_airborne(uint32 vehicle);
void vehicle_resolve_body_contacts(uint32 vehicle, uint32 contact_mask);
extern GAME_VECTOR vehicle_position[16];
extern GAME_VECTOR vehicle_angles[16];
extern GAME_VECTOR vehicle_angular_velocity[16];

typedef struct VEHICLE_ASSET
{
    MODEL_MESH models[5];
    TIM_IMAGE textures[5], hub;
    const uint8 *metadata;
    uint32 metadata_bytes;
    const uint8 *deformation[27];
} VEHICLE_ASSET;

void vehicle_read_directory(VEHICLE_ASSET *asset, uint8 *data, uint32 bytes, int race);

void vehicle_build_deformation(const VEHICLE_ASSET *asset, uint32 side, MODEL_MESH model);
void vehicle_deform_group(uint32 side, uint32 group, SVECTOR *vertices, const sint16 *weights);
void vehicle_deform_model(uint32 side, SVECTOR *vertices, const sint16 *weights);

extern const sint16 damage_region_parts[13][3];
void vehicle_update_damage_region(uint32 player, uint32 vehicle, uint32 region, sint32 damage);
void vehicle_update_lights(uint32 player);
void vehicle_emit_damage_effects(uint32 player);

sint32 damage_region_12_panel(VEHICLE_DAMAGE *state, sint32 damage);
sint32 damage_region_11_panel(VEHICLE_DAMAGE *state, sint32 damage);
void vehicle_detach_panel(uint32 player, uint32 side);
void vehicle_draw_panels(uint32 player);

sint32 vehicle_apply_damage(uint32 player, uint32 region, sint32 strength);
void vehicle_destroy(uint32 player, uint32 vehicle);

sint16 vehicle_gear_ratio(const VEHICLE_DRIVE *drive);
uint32 vehicle_free_rev(VEHICLE_DRIVE *drive);
void vehicle_update_rpm(uint32 vehicle);
sint32 vehicle_engine_torque(const VEHICLE_DRIVE *drive);
void vehicle_shift_gears(uint32 vehicle);

uint32 vehicle_random(uint32 vehicle);
void vehicle_apply_contact_roll(uint32 vehicle);
void vehicle_quaternion_from_angles(const sint16 *angles, sint16 *output);
void vehicle_expand_rotation(uint32 *output, const sint16 *input);

uint32 vehicle_align_pitch_roll(sint16 angles[3], const VEHICLE_GROUND *ground);
uint32 vehicle_align_pitch(sint16 angles[3], const VEHICLE_GROUND *ground);
uint32 vehicle_align_roll(sint16 angles[3], const VEHICLE_GROUND *ground);

uint32 pickup_apply(uint32 player, uint32 type, const sint32 position[3]);
void scene_emit_fragments(const STREAM_BUFFER *model, const sint16 angles[3], const sint32 velocity[3], uint32 flags);
void vehicle_update_spin_score(uint32 slot);
uint32 vehicle_try_crush(uint32 upper, uint32 lower, const VECTOR *delta);
void ai_select_target(AI_DRIVER *ai_record);
void vehicle_apply_surface_effect(uint32 player);
void vehicle_update_rumble(uint32 player, uint32 port);
uint32 vehicle_draw_active(void);
uint32 vehicle_deactivate_hidden_effects(void);
uint32 vehicle_assign_detail_models(void);
void vehicle_draw_body_shadow(uint32 player);
void vehicle_draw_ground_shadow(uint32 player);
void scene_update_objects(void);
void scene_draw_objects(void);
void scene_integrate_object(SCENE_OBJECT *entry);
void scene_resolve_wall(SCENE_OBJECT *entry);
void scene_resolve_ground(SCENE_OBJECT *entry);
void scene_ground_response(SCENE_OBJECT *entry, uint32 mask);
void scene_wall_impulse(SCENE_OBJECT *entry, const sint32 position[3], sint32 angle, sint32 penetration);
void vehicle_update_front_trails(uint32 vehicle, uint32 strength);
void vehicle_update_rear_trails(uint32 vehicle, uint32 strength);
void vehicle_update_suspension(uint32 vehicle, sint32 force_x, sint32 force_z);
uint32 vehicle_sample_ground(uint32 player);
void vehicle_sample_wheels(uint32 player);
void vehicle_refresh_wheel_contacts(uint32 player);
void vehicle_refresh_body_contacts(uint32 player);
void vehicle_resolve_wall_impact(uint32 player, const sint32 position[3], uint32 angle, sint32 penetration, uint32 wheel);
void ai_drive_start(uint32 car);
void ai_recover_heading(uint32 car);
void ai_drive_route(uint32 car);
void ai_pursue_car(uint32 car);
void ai_apply_steering(AI_DRIVER *cache, sint32 strength);
void ai_find_obstacle(AI_DRIVER *ai_record);
void ai_center_offset(uint32 car);
void ai_adjust_passing_offset(uint32 car);
void ai_apply_throttle(uint32 car, sint32 mode);
void vehicle_set_impact_rumble(uint32 owner, uint32 value);
uint32 ai_route_boundary(AI_DRIVER *cache);
uint32 ai_project_car(uint32 order);
void ai_update_lookahead(AI_DRIVER *cache);
uint32 vehicle_reset_visibility(void);
void vehicle_load_models(void);

#endif
