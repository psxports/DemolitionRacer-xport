#ifndef DR_DRAFT_SIGNATURES_H
#define DR_DRAFT_SIGNATURES_H

#include "psx.h"
#include "xport.h"
#include "game_data.h"
#include "game_textures.h"
#include "game_settings.h"
#include "game_music.h"
#include "game_audio.h"
#include "game_vehicle.h"
#include "game_race_config.h"
#include "game_race_flow.h"
#include "game_cheats.h"
#include "game_pause.h"
#include "game_hud.h"
#include "game_replay.h"
#include "game_frame.h"
#include "game_packets.h"
#include "game_finish_skull.h"
#include "game_race_fade.h"
#include "game_flare.h"
#include "game_font_packets.h"
#include "game_font_metrics.h"
#include "game_menu_wave.h"
#include "game_menu.h"
#include "game_menu_grid.h"
#include "game_geometry.h"
#include "game_level.h"
#include "game_camera.h"
#include "game_selection.h"
#include "game_selection_packets.h"
#include "game_vehicle_paint.h"
#include "game_player_names.h"
#include "game_save.h"
#include "game_controller.h"
#include "game_input.h"
#include "game_race_input.h"
#include "game_records.h"
#include "game_league.h"
#include "game_unlocks.h"

sint32 draft_agent1_missing_diagnostic(const char *format, ...);
CdlFILE *dr_data_stream(CdlFILE *result, const char *path);
void dr_data_stream_position(uint8 *position);

/* Unverified draft interfaces frozen before translation */
uint32 sub_800218CC(void);
uint32 sub_80021B24(uint32 font, uint32 initial_selection);
uint32 sub_80021DB8(void);
uint32 sub_80023B58(uint32 slot);
uint32 sub_80023BD4(uint32 slot);
/* TODO: Integrate modules and reconcile legacy forward declarations separately */

void sub_80015E38(void);
void vehicle_init_materials(uint32 flags);
uint32 vehicle_upload_paint(uint32 clut_offset, const uint8 *first_color, const uint8 *second_color);
uint32 vehicle_upload_lights(uint32 clut_offset, uint32 color_bits);

uint32 sub_8001D01C(uint32 sound_index);
void sub_8001E320(uint32 value);
uint32 sub_8001E858(uint32 sound_index, uint32 voice, uint32 pitch, uint32 mode, uint32 volume);
uint32 sub_8001F8FC(uint32 voice, sint32 frequency, sint32 pan, sint32 volume);
sint32 sub_8001FE94(void);
sint32 sub_8001FEF4(void);
uint32 sub_8001BAC0(uint32 buffer);
uint32 sub_8001BBB4(uint32 buffer);
void frame_submit_buffer(uint32 buffer);
uint32 race_input_balance_throttle(void);
void game_800A730C(uint32 player, uint32 port);
uint32 sub_8001F354(void);
uint32 sub_8001CD48(void);
void sub_8001E51C(uint32 voice);
uint32 sub_8001FF6C(void);
uint32 sub_800237D8(void);
sint32 sub_80023968(void);
uint32 sub_80023C2C(uint32 card_slot);
uint32 sub_80023F78(uint32 index);
sint32 sub_80023FDC(uint32 index);
uint32 sub_80024A30(uint32 port);
uint32 sub_80024D60(uint32 font, uint32 initial_selection);
uint32 sub_80028390(void);
uint32 sub_800286BC(void);
uint32 sub_800272F0(void);
uint32 sub_800294BC(void);
uint32 sub_800254DC(void);
uint32 sub_8002ABE4(void);
uint32 sub_8002AD28(void);
uint32 sub_8002B4B0(void);
uint32 sub_8002B6AC(void);
uint32 sub_8002B6CC(void);
sint32 sub_8002B840(void);
void sub_8002B88C(uint32 buffer, uint32 path);
uint32 sub_8002BC5C(uint32 movie_path);
uint32 frame_init_ordering_tables(uint32 ordering_table_entries);
void projection_set_ot_depth_shift(uint32 value);
uint32 frame_set_display_mode(uint32 mode);
uint32 frame_begin_draw(void);
uint32 frame_submit_environment(void);
uint32 frame_select_next_buffer(void);
uint32 frame_submit_ordering_table(void);

uint32 pads_init(void);
uint32 pads_sample(void);
void sub_8003AAFC(uint32 value);
uint32 sub_8003B674(uint32 remainder);
uint32 camera_scale_matrices(void);
void sub_8003BC14(void);
uint32 projection_update_frustum(void);
uint32 projection_set_center(uint32 x, uint32 y, uint32 incoming_v0);
uint32 projection_set_distance(uint32 projection);
uint32 projection_set_far_clip(uint32 value);
uint32 camera_set_pos(const sint32 *vector);
void sub_8003C0B4(uint32 red, uint32 green, uint32 blue);
uint32 light_set_vector(uint32 row, const sint16 *vector, uint32 x_scale, uint32 y_scale, uint32 z_scale);
void light_apply_object(const MATRIX *matrix);
uint32 camera_look_at(const sint32 *target, uint32 angle);
uint32 sub_8003C960(sint16 *matrix, const sint16 *angles);
uint8 *sub_80041A5C(uint32 sector, uint8 *position);
uint32 sub_80041C3C(uint32 path, uint32 destination, uint32 capacity);
uint32 sub_8004225C(const char *path, uint32 buffer, uint32 capacity);
uint32 sub_80042E98(uint32 selector);
void sub_800437BC(void);
void sub_80047254(void);
uint32 sub_8004A914(uint32 source, uint32 bytes);
uint32 sub_8004B294(void);
uint32 sub_8004B89C(const uint8 *volume);
sint32 sub_8004B8BC(uint32 destination, uint32 words);
sint32 sub_8004BA44(uint32 position);
void sub_8004DB74(uint32 mode);
void sub_8004DBE0(void);
void sub_8004E1A4(void);
uint32 sub_8004F3B0(void);
void sub_8004FABC(uint32 projection);
void sub_8004FACC(uint32 x, uint32 y);
uint32 sub_800511F0(void);
sint32 sub_800535C8(void);
uint32 sub_80056C54(void);
sint32 sub_800582C8(sint32 mode);
sint32 sub_800584A8(void);
uint32 sub_80058548(uint32 pattern, uint32 directory_entry);
uint32 sub_80058C38(uint32 owner);


uint32 sub_80019F30(void);
sint32 replay_init(void);
uint32 race_font_packets_init(void);

uint32 race_font_set_color(uint32 index);
uint32 race_font_packets_begin(void);


void game_800AE17C(void);

uint32 race_text_draw(uint32 font, sint32 x, sint32 y, const char *text);

uint32 race_sqrt(uint32 value);
uint32 dr_pair_squared_distance(const VECTOR *vector);
uint32 sub_80015780(uint32 player, uint32 type, const sint32 position[3]);
uint32 sub_80015968(const sint32 position[3]);
void scene_emit_fragments(const STREAM_BUFFER *model, const sint16 angles[3], const sint32 velocity[3], uint32 flags);
uint32 race_sqrt_q12(uint32 value);
uint32 sub_8001CF18(uint32 owner, sint32 strength, const VECTOR *position);
uint32 sub_8001EA08(uint32 sound, sint32 voice, sint32 volume, sint32 frequency, const VECTOR *position);
void game_80095054(uint32 first_car, uint32 second_car);
void vehicle_update_spin_score(uint32 slot);
uint32 game_80094DF0(uint32 upper_object, uint32 lower_object, const VECTOR *delta);
void ai_select_target(AI_DRIVER *ai_record);
void game_8009C58C(uint32 object);
void game_8009141C(uint32 car_index);
void flare_build(void);
void race_update_track_drivers(void);
void race_input_encode(uint32 port);
uint32 scene_packets_begin(void);
void race_input_apply(uint32 player, uint32 port);
void game_800A7098(uint32 player);
uint32 game_800B5904(uint32 player);


uint32 sub_8001CDBC(uint32 player, uint32 object, uint32 view);

uint32 camera_set_angles(const sint16 *angles);
uint32 scene_packets_track_usage(void);

void game_80090C50(uint32 object, uint32 view);


void game_80090858(uint32 player, uint32 port);

uint32 vehicle_draw_active(void);
uint32 vehicle_deactivate_hidden_effects(void);
uint32 vehicle_assign_detail_models(void);

void game_800B3638(uint32 object);

void game_8009F030(uint32 player);
void game_8009F500(uint32 object);
void scene_update_objects(void);
void scene_draw_objects(void);
void game_800BB558(void);
void flare_sample(void);
uint32 sub_8001372C(void);
void scene_integrate_object(SCENE_OBJECT *entry);
void game_800B24B4(uint32 object);
void scene_resolve_wall(SCENE_OBJECT *entry);
void scene_resolve_ground(SCENE_OBJECT *entry);
uint32 sub_8001B9A4(uint32 mode);
void geometry_apply_long(const MATRIX *matrix, const VECTOR *input, VECTOR *output);
uint32 sub_8001D070(uint32 classification, uint32 strength, uint32 player);
void scene_ground_response(SCENE_OBJECT *entry, uint32 mask);
void scene_wall_impulse(SCENE_OBJECT *entry, const sint32 position[3], sint32 angle, sint32 penetration);
void vehicle_update_front_trails(uint32 vehicle, uint32 strength);
void vehicle_update_rear_trails(uint32 vehicle, uint32 strength);
void game_80099F74(uint32 object);
void game_80097AA0(uint32 object);
void game_80097EC4(uint32 object);
void game_80096CA0(uint32 object);
void game_80096E10(uint32 object);
void vehicle_update_suspension(uint32 vehicle, sint32 force_x, sint32 force_z);
uint32 vehicle_sample_ground(uint32 object);
void game_8009A8E8(uint32 object);
void game_80096D84(uint32 object);
void dr_race_quaternion_matrix(const sint16 *quaternion, MATRIX *matrix);
void dr_driving_quaternion(const SVECTOR *angles, SVECTOR *quaternion);
void dr_driving_rotation(const SVECTOR *quaternion, MATRIX *matrix);
void game_800964B0(uint32 object, uint32 contact_mask);
void vehicle_resolve_wall_impact(uint32 object, const sint32 position[3], uint32 angle, sint32 penetration, uint32 wheel);
void ai_drive_start(uint32 car);
void ai_recover_heading(uint32 car);
void ai_drive_route(uint32 car);
void ai_pursue_car(uint32 car);
void game_8009C35C(uint32 car);
void game_8009CE54(uint32 car);
void ai_apply_steering(AI_DRIVER *cache, sint32 strength);
void ai_find_obstacle(AI_DRIVER *ai_record);
void ai_center_offset(uint32 car);
void ai_adjust_passing_offset(uint32 car);
void game_800B5F90(sint32 segment, uint32 lane, VECTOR *output, sint32 offset);
void ai_apply_throttle(uint32 car, sint32 mode);
void game_8009BA10(uint32 object);
void game_8009B348(uint32 object);
void game_80092450(uint32 first, uint32 second, const sint16 contact[4], sint32 angle, sint32 fraction, uint32 corner);
void game_8009082C(uint32 owner, uint32 value);
sint32 dr_movie_entry(void);
uint32 mov_800C0C74(void);
uint32 mov_800C0E10(const char *path);
uint32 *mov_800C0AE8(uint32 *logical_buffers);
void mov_800C08BC(void);
uint32 mov_800C1524(void);
void mov_800C14F4(uint32 *ring, uint32 sectors);
void mov_800CC724(void);
void mov_800CC840(void);
void mov_800CA584(void);
void mov_800C4DE4(void);
uint32 mov_800C8DF4(void);
#endif
