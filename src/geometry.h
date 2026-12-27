#ifndef GAME_GEOMETRY_H
#define GAME_GEOMETRY_H

#include "psx.h"
#include "model.h"

typedef struct GEOMETRY_STATE
{
    MATRIX light_dir;
    MATRIX camera_rot;
    MATRIX view_rot;
    MATRIX view_aux[2];
    MATRIX camera_aux[2];
    MATRIX light_color;
    MATRIX object_view;
    MATRIX listener[2];
} GEOMETRY_STATE;

extern GEOMETRY_STATE geometry;

uint32 race_atan2(uint32 x, uint32 z);

uint32 camera_set_pos(const sint32 *vector);
uint32 camera_scale_matrices(void);
uint32 camera_set_angles(const sint16 *angles);
uint32 camera_look_at(const sint32 *target, uint32 angle);
void light_set_ambient(uint32 red, uint32 green, uint32 blue);
void light_set_vector(uint32 row, const sint16 *vector, uint32 x_scale, uint32 y_scale, uint32 z_scale);
void light_apply_object(const MATRIX *matrix);
const uint16 *geometry_set_object_view(const MATRIX *matrix, const MODEL_POINT *pos);
uint32 model_visible(const MODEL_POINT *pos, const MODEL_POINT *center, sint16 model_radius);
void model_draw_mesh(MODEL_MESH model);
void model_draw(MODEL_MESH model);
uint32 integer_square_root(uint32 remainder);
void rotation_matrix_from_angles(sint16 *matrix, const sint16 *angles);
void quaternion_multiply(const sint16 *first, const sint16 *second, sint16 *output);
uint32 fixed_mul(uint32 left, uint32 right);
sint32 fixed_div4096(uint32 value);

sint32 vector_normalize_short(VECTOR *input, SVECTOR *output);
void vector_normalize(VECTOR *input, VECTOR *output);

uint32 race_sqrt(uint32 value);
uint32 pair_squared_distance(const VECTOR *vector);
uint32 race_sqrt_q12(uint32 value);
void race_quaternion_matrix(const sint16 *quaternion, MATRIX *matrix);
void driving_quaternion(const SVECTOR *angles, SVECTOR *quaternion);
void driving_rotation(const SVECTOR *quaternion, MATRIX *matrix);

#endif
