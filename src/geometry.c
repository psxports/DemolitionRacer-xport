#include <stdlib.h>
#include <string.h>

#include "game.h"
#include "race_scene_packets.h"

static void geometry_apply_long(const MATRIX *matrix, const VECTOR *input, VECTOR *output);
static uint32 fixed_round12(uint32 value);

GEOMETRY_STATE geometry;

uint32 integer_square_root(uint32 remainder)
{
    FUNCTION_MARKER(0x8003B674, "SLUS_009.69");
    uint32 root = 0;
    uint32 trial;
    if ((sint32)remainder > 0xFFFF)
    {
        if ((sint32)remainder > 0xFFFFFF)
        {
            trial = root + 0x40000000;
            if (remainder >= trial)
            {
                remainder -= trial;
                root = (trial + 0x40000000) >> 1;
            }
            else
                root >>= 1;
            trial = root + 0x10000000;
            if (remainder >= trial)
            {
                remainder -= trial;
                root = (trial + 0x10000000) >> 1;
            }
            else
                root >>= 1;
            trial = root + 0x4000000;
            if (remainder >= trial)
            {
                remainder -= trial;
                root = (trial + 0x4000000) >> 1;
            }
            else
                root >>= 1;
            trial = root + 0x1000000;
            if (remainder >= trial)
            {
                remainder -= trial;
                root = (trial + 0x1000000) >> 1;
            }
            else
                root >>= 1;
        }
        trial = root + 0x400000;
        if (remainder >= trial)
        {
            remainder -= trial;
            root = (trial + 0x400000) >> 1;
        }
        else
            root >>= 1;
        trial = root + 0x100000;
        if (remainder >= trial)
        {
            remainder -= trial;
            root = (trial + 0x100000) >> 1;
        }
        else
            root >>= 1;
        trial = root + 0x40000;
        if (remainder >= trial)
        {
            remainder -= trial;
            root = (trial + 0x40000) >> 1;
        }
        else
            root >>= 1;
        trial = root + 0x10000;
        if (remainder >= trial)
        {
            remainder -= trial;
            root = (trial + 0x10000) >> 1;
        }
        else
            root >>= 1;
    }
    trial = root + 0x4000;
    if (remainder >= trial)
    {
        remainder -= trial;
        root = (trial + 0x4000) >> 1;
    }
    else
        root >>= 1;
    trial = root + 0x1000;
    if (remainder >= trial)
    {
        remainder -= trial;
        root = (trial + 0x1000) >> 1;
    }
    else
        root >>= 1;
    trial = root + 0x400;
    if (remainder >= trial)
    {
        remainder -= trial;
        root = (trial + 0x400) >> 1;
    }
    else
        root >>= 1;
    trial = root + 0x100;
    if (remainder >= trial)
    {
        remainder -= trial;
        root = (trial + 0x100) >> 1;
    }
    else
        root >>= 1;
    trial = root + 0x40;
    if (remainder >= trial)
    {
        remainder -= trial;
        root = (trial + 0x40) >> 1;
    }
    else
        root >>= 1;
    trial = root + 0x10;
    if (remainder >= trial)
    {
        remainder -= trial;
        root = (trial + 0x10) >> 1;
    }
    else
        root >>= 1;
    trial = root + 0x4;
    if (remainder >= trial)
    {
        remainder -= trial;
        root = (trial + 0x4) >> 1;
    }
    else
        root >>= 1;
    trial = root + 1;
    if (remainder >= trial)
        root = trial + 1;
    return root >> 1;
}

void rotation_matrix_from_angles(sint16 *matrix, const sint16 *angles)
{
    FUNCTION_MARKER(0x8003C960, "SLUS_009.69");
    sint32 cx = rcos(angles[0]);
    sint32 sx = rsin(angles[0]);
    sint32 cy = rcos(angles[1]);
    sint32 sy = rsin(angles[1]);
    sint32 cz = rcos(angles[2]);
    sint32 sz = rsin(angles[2]);
    sint32 sx_sy = fixed_round12(sx * (uint32)sy);
    sint32 sx_cy = fixed_round12(sx * (uint32)cy), result;
    matrix[5] = (sint16)(0u - sx);
    matrix[2] = (sint16)fixed_round12(cx * (uint32)sy);
    matrix[3] = (sint16)fixed_round12(cx * (uint32)sz);
    matrix[4] = (sint16)fixed_round12(cx * (uint32)cz);
    matrix[8] = (sint16)fixed_round12(cx * (uint32)cy);
    matrix[0] = (sint16)fixed_round12(cy * (uint32)cz + sx_sy * (uint32)sz);
    matrix[1] = (sint16)fixed_round12(0 - cy * (uint32)sz + sx_sy * (uint32)cz);
    matrix[6] = (sint16)fixed_round12(0 - sy * (uint32)cz + sx_cy * (uint32)sz);
    result = fixed_round12(sy * (uint32)sz + sx_cy * (uint32)cz);
    matrix[7] = (sint16)result;
}

static uint32 quaternion_subtract(uint32 first, uint32 second)
{
    sint64 result = (sint64)(sint32)first - (sint64)(sint32)second;
    XASSERT(result >= -2147483647LL - 1LL && result <= 2147483647LL);
    return (uint32)result;
}

void quaternion_multiply(const sint16 *first, const sint16 *second, sint16 *output)
{
    FUNCTION_MARKER(0x80035458, "SLUS_009.69");
    sint16 aw = first[3], bw = second[3];
    sint16 bx = second[0], by = second[1], bz = second[2];
    sint16 ax = first[0], ay = first[1], az = first[2];
    uint32 scalar = aw * bw;
    uint32 vector[3];
    SVECTOR gpl_input = {0};
    VECTOR gpl_output;
    xport_gte_write_data(9, ax);
    xport_gte_write_data(10, ay);
    xport_gte_write_data(11, az);
    xport_gte_write_control(0, bx);
    xport_gte_write_control(2, by);
    xport_gte_write_control(4, bz);
    xport_gte_execute(0x178000C);
    xport_gte_write_data(8, bw);
    xport_gte_write_data(9, ax);
    xport_gte_write_data(10, ay);
    xport_gte_write_data(11, az);
    scalar = quaternion_subtract(scalar, ax * bx);
    gpl_input.vx = ax;
    gpl_input.vy = ay;
    gpl_input.vz = az;
    gte_gpl12(&gpl_input, bw, &gpl_output);
    xport_gte_write_data(8, aw);
    xport_gte_write_data(9, bx);
    xport_gte_write_data(10, by);
    xport_gte_write_data(11, bz);
    scalar = quaternion_subtract(scalar, ay * by);
    gpl_input.vx = bx;
    gpl_input.vy = by;
    gpl_input.vz = bz;
    gte_gpl12(&gpl_input, aw, &gpl_output);
    vector[0] = xport_gte_read_data(25);
    vector[1] = xport_gte_read_data(26);
    vector[2] = xport_gte_read_data(27);
    scalar = quaternion_subtract(scalar, az * bz);
    output[0] = (sint16)vector[0];
    output[1] = (sint16)vector[1];
    output[2] = (sint16)vector[2];
    output[3] = (sint16)((sint32)scalar >> 12);
}

typedef void (*MODEL_RENDERER)(MODEL_MESH model);

static const MODEL_RENDERER model_renderers[14] = {scene_draw_distant,
                                                   model_draw_mesh,
                                                   scene_draw_distant,
                                                   model_draw_mesh,
                                                   scene_draw_detail,
                                                   scene_draw_detail,
                                                   scene_draw_detail,
                                                   scene_draw_detail,
                                                   scene_draw_translated_mesh,
                                                   model_draw_mesh,
                                                   scene_draw_transformed,
                                                   scene_draw_transformed,
                                                   NULL, /* selector 12 returns without drawing */
                                                   scene_draw_transformed};

uint32 model_visible(const MODEL_POINT *pos, const MODEL_POINT *center, sint16 model_radius)
{
    FUNCTION_MARKER(0x8003D188, "SLUS_009.69");
    VECTOR position, transformed;
    uint32 radius = model_radius >> (projection_state.coordinate_shift & 31);
    uint32 coefficient, product;
    position.vx = (uint32)(pos->x >> 8) + (uint32)center->x - (uint32)geometry.view_rot.t[0];
    position.vy = (uint32)(pos->y >> 8) + (uint32)center->y - (uint32)geometry.view_rot.t[1];
    position.vz = (uint32)(pos->z >> 8) + (uint32)center->z - (uint32)geometry.view_rot.t[2];
    geometry_apply_long(&geometry.view_rot, &position, &transformed);
    if ((sint32)(transformed.vz + radius) <= 0 || (sint32)(transformed.vz - radius) >= (sint32)projection_state.far_clip >> (projection_state.coordinate_shift & 31u))
        return 0;
    coefficient = (sint32)projection_state.clip_normal[0][0];
    product = (uint32)transformed.vz * (uint32)projection_state.clip_normal[0][2];
    if ((sint32)(transformed.vx * coefficient + product) >> 12 >= (sint32)radius || (sint32)((0u - transformed.vx) * coefficient + product) >> 12 >= (sint32)radius)
        return 0;
    coefficient = (sint32)projection_state.clip_normal[1][1];
    product = (uint32)transformed.vz * (uint32)projection_state.clip_normal[1][2];
    if ((sint32)(transformed.vy * coefficient + product) >> 12 >= (sint32)radius || (sint32)((0u - transformed.vy) * coefficient + product) >> 12 >= (sint32)radius)
        return 0;
    projection_state.visible_depth = transformed.vz;
    return 1;
}

void model_draw(MODEL_MESH model)
{
    FUNCTION_MARKER(0x800416E0, "SLUS_009.69");
    const MODEL_HEADER *header = (const MODEL_HEADER *)model.data;
    MODEL_RENDERER renderer;
    XASSERT(model.bytes >= sizeof(*header) && (uint32)header->renderer < 14);
    renderer = model_renderers[header->renderer];
    /* one packed circuit object selects a mesh renderer without packet banks */
    if (renderer == model_draw_mesh && !header->packet_offset[0] && !header->packet_offset[1])
        return;
    if (renderer)
        renderer(model);
}

uint32 camera_set_pos(const sint32 *vector)
{
    FUNCTION_MARKER(0x8003C034, "SLUS_009.69");
    uint32 result;
    geometry.camera_rot.t[0] = ((uint32)(vector[0] >> 8));
    geometry.camera_rot.t[1] = ((uint32)(vector[1] >> 8));
    geometry.camera_rot.t[2] = ((uint32)(vector[2] >> 8));
    geometry.view_rot.t[0] = ((uint32)(vector[0] >> 8));
    geometry.view_rot.t[1] = ((uint32)(vector[1] >> 8));
    result = vector[2] >> 8;
    geometry.view_rot.t[2] = result;
    return result;
}

uint32 camera_scale_matrices(void)
{
    FUNCTION_MARKER(0x8003B898, "SLUS_009.69");
    uint32 factor_y = projection_state.horizontal_factor;
    uint32 scale = projection_state.scale;
    uint32 factor_x, shift, horizontal, vertical, value;
    const MATRIX *src;
    MATRIX *dst;
    uint32 row, column, result = 0;
    horizontal = fixed_div4096(fixed_mul(factor_y, scale));
    factor_x = projection_state.vertical_factor;
    shift = projection_state.coordinate_shift & 31;
    horizontal = (sint32)horizontal >> shift;
    projection_state.horizontal_scale = horizontal;
    vertical = fixed_div4096(fixed_mul(factor_x, scale)) >> shift;
    projection_state.vertical_scale = vertical;
    for (row = 0; row < 3; ++row)
    {
        src = row == 0 ? &geometry.camera_rot : row == 1 ? geometry.camera_aux + 1 : geometry.camera_aux;
        dst = row == 0 ? &geometry.view_rot : row == 1 ? geometry.view_aux + 1 : geometry.view_aux;
        for (column = 0; column < 3; ++column)
        {
            value = (sint32)src->m[column / 3][column % 3];
            value = fixed_div4096(fixed_mul(value, horizontal));
            dst->m[column / 3][column % 3] = (sint16)value;
        }
    }
    vertical = projection_state.vertical_scale;
    for (row = 0; row < 3; ++row)
    {
        src = row == 0 ? &geometry.camera_rot : row == 1 ? geometry.camera_aux + 1 : geometry.camera_aux;
        dst = row == 0 ? &geometry.view_rot : row == 1 ? geometry.view_aux + 1 : geometry.view_aux;
        for (column = 3; column < 6; ++column)
        {
            value = (sint32)src->m[column / 3][column % 3];
            result = fixed_div4096(fixed_mul(value, vertical));
            dst->m[column / 3][column % 3] = (sint16)result;
        }
    }
    shift = projection_state.coordinate_shift & 31;
    for (row = 0; row < 3; ++row)
    {
        src = row == 0 ? &geometry.camera_rot : row == 1 ? geometry.camera_aux + 1 : geometry.camera_aux;
        dst = row == 0 ? &geometry.view_rot : row == 1 ? geometry.view_aux + 1 : geometry.view_aux;
        for (column = 6; column < 9; ++column)
        {
            value = (sint32)src->m[column / 3][column % 3];
            dst->m[column / 3][column % 3] = (sint16)((sint32)value >> shift);
        }
    }
    return result;
}

uint32 camera_set_angles(const sint16 *angles)
{
    FUNCTION_MARKER(0x8003C1F8, "SLUS_009.69");
    uint32 cos_x = rcos(angles[0]);
    uint32 sin_x = rsin(angles[0]);
    uint32 cos_y = rcos(angles[1]);
    uint32 sin_y = rsin(angles[1]);
    uint32 cos_z = rcos(angles[2]);
    uint32 sin_z = rsin(angles[2]);
    uint32 xy = fixed_round12(fixed_mul(sin_x, sin_y));
    uint32 xs = fixed_round12(fixed_mul(sin_x, cos_y));
    geometry.camera_rot.m[2][1] = (sint16)sin_x;
    geometry.camera_aux[1].m[0][0] = (sint16)cos_z;
    geometry.camera_aux[1].m[1][0] = (sint16)sin_z;
    geometry.camera_aux[1].m[2][0] = ((uint16)0);
    geometry.camera_aux[1].m[2][1] = (sint16)sin_x;
    geometry.camera_aux[1].m[2][2] = (sint16)cos_x;
    geometry.camera_aux[0].m[0][0] = (sint16)cos_z;
    geometry.camera_aux[0].m[0][2] = ((uint16)0);
    geometry.camera_aux[0].m[1][0] = (sint16)sin_z;
    geometry.camera_aux[0].m[1][1] = (sint16)cos_z;
    geometry.camera_aux[0].m[1][2] = ((uint16)0);
    geometry.camera_aux[0].m[2][0] = ((uint16)0);
    geometry.camera_aux[0].m[2][1] = ((uint16)0);
    geometry.camera_aux[0].m[0][1] = (sint16)(0 - sin_z);
    geometry.camera_aux[0].m[2][2] = ((uint16)4096);
    geometry.camera_rot.m[0][1] = (sint16)fixed_round12(fixed_mul(0 - cos_x, sin_z));
    geometry.camera_rot.m[1][1] = (sint16)fixed_round12(fixed_mul(cos_x, cos_z));
    geometry.camera_aux[1].m[0][1] = geometry.camera_rot.m[0][1];
    geometry.camera_aux[1].m[1][1] = geometry.camera_rot.m[1][1];
    geometry.camera_rot.m[2][0] = (sint16)fixed_round12(fixed_mul(0 - cos_x, sin_y));
    geometry.camera_rot.m[2][2] = (sint16)fixed_round12(fixed_mul(cos_x, cos_y));
    geometry.camera_aux[1].m[0][2] = (sint16)fixed_round12(fixed_mul(sin_x, cos_z));
    geometry.camera_aux[1].m[1][2] = (sint16)fixed_round12(fixed_mul(0 - sin_x, cos_z));
    geometry.camera_rot.m[0][0] = (sint16)fixed_round12(fixed_mul(cos_y, cos_z) - fixed_mul(xy, sin_z));
    geometry.camera_rot.m[0][2] = (sint16)fixed_round12(fixed_mul(sin_y, cos_z) + fixed_mul(xs, sin_z));
    geometry.camera_rot.m[1][0] = (sint16)fixed_round12(fixed_mul(cos_y, sin_z) + fixed_mul(xy, cos_z));
    geometry.camera_rot.m[1][2] = (sint16)fixed_round12(fixed_mul(sin_y, sin_z) - fixed_mul(xs, cos_z));
    return camera_scale_matrices();
}

uint32 camera_look_at(const sint32 *target, uint32 angle)
{
    FUNCTION_MARKER(0x8003C4B0, "SLUS_009.69");
    uint32 x = (target[0] >> 8) - (uint32)geometry.camera_rot.t[0];
    uint32 y = (target[1] >> 8) - (uint32)geometry.camera_rot.t[1];
    uint32 z = (target[2] >> 8) - (uint32)geometry.camera_rot.t[2];
    sint32 length, nx, ny, nz, horizontal, c, s;
    MATRIX rotation = {0}, reflection = {0};
    uint32 result;
    while ((sint32)((sint32)x < 0 ? 0 - x : x) >= 16385 || (sint32)((sint32)y < 0 ? 0 - y : y) >= 16385 || (sint32)((sint32)z < 0 ? 0 - z : z) >= 16385)
    {
        x = (sint32)x / 2;
        y = (sint32)y / 2;
        z = (sint32)z / 2;
    }
    length = integer_square_root(x * x + y * y + z * z);
    result = x << 12;
    if (length <= 0)
        return result;
    nx = (sint32)(result + length / 2) / length;
    nz = (sint32)((z << 12) + length / 2) / length;
    ny = (sint32)((y << 12) + length / 2) / length;
    horizontal = integer_square_root(nx * (uint32)nx + nz * (uint32)nz);
    if (horizontal <= 0)
    {
        geometry.camera_rot.m[0][0] = 4096;
        geometry.camera_rot.m[0][1] = 0;
        geometry.camera_rot.m[0][2] = 0;
        geometry.camera_rot.m[1][0] = 0;
        geometry.camera_rot.m[1][1] = 0;
        geometry.camera_rot.m[1][2] = (uint16)(0u - ny);
        geometry.camera_rot.m[2][0] = 0;
        geometry.camera_rot.m[2][1] = (uint16)ny;
        geometry.camera_rot.m[2][2] = 0;
    }
    else
    {
        geometry.camera_rot.m[0][1] = 0;
        geometry.camera_rot.m[1][1] = (uint16)horizontal;
        geometry.camera_rot.m[2][0] = (uint16)nx;
        geometry.camera_rot.m[2][1] = (uint16)ny;
        geometry.camera_rot.m[2][2] = (uint16)nz;
        geometry.camera_aux[1].m[0][1] = 0;
        geometry.camera_aux[1].m[0][2] = 0;
        geometry.camera_aux[1].m[1][0] = 0;
        geometry.camera_aux[1].m[1][1] = (uint16)horizontal;
        geometry.camera_aux[1].m[2][0] = 0;
        geometry.camera_aux[1].m[2][1] = (uint16)ny;
        geometry.camera_aux[1].m[2][2] = (uint16)horizontal;
        geometry.camera_aux[1].m[0][0] = 4096;
        geometry.camera_aux[1].m[1][2] = (uint16)(0u - ny);
        geometry.camera_rot.m[0][0] = (uint16)((sint32)(((uint32)nz << 12) + (uint32)(horizontal / 2)) / horizontal);
        geometry.camera_rot.m[0][2] = (uint16)((sint32)(0 - (((uint32)nx << 12) + (uint32)(horizontal / 2))) / horizontal);
        geometry.camera_rot.m[1][0] = (uint16)((sint32)(0 - ((uint32)nx * (uint32)ny + (uint32)(horizontal / 2))) / horizontal);
        geometry.camera_rot.m[1][2] = (uint16)((sint32)(0 - ((uint32)ny * (uint32)nz + (uint32)(horizontal / 2))) / horizontal);
    }
    c = rcos((sint32)angle);
    s = rsin((sint32)angle);
    rotation.m[0][0] = (sint16)c;
    rotation.m[1][1] = (sint16)c;
    rotation.m[0][1] = (sint16)(0u - s);
    rotation.m[0][2] = 0;
    rotation.m[1][0] = (sint16)s;
    rotation.m[1][2] = 0;
    rotation.m[2][0] = 0;
    rotation.m[2][1] = 0;
    rotation.m[2][2] = 4096;
    MulMatrix0(&rotation, &geometry.camera_rot, &geometry.camera_rot);
    reflection.m[0][0] = -4096;
    reflection.m[0][1] = 0;
    reflection.m[0][2] = 0;
    reflection.m[1][0] = 0;
    reflection.m[1][1] = 4096;
    reflection.m[1][2] = 0;
    reflection.m[2][0] = 0;
    reflection.m[2][1] = 0;
    reflection.m[2][2] = -4096;
    MulMatrix0(&rotation, &geometry.camera_aux[1], &geometry.camera_aux[1]);
    MulMatrix0(&geometry.camera_aux[1], &reflection, &geometry.camera_aux[1]);
    MulMatrix0(&rotation, &reflection, &geometry.camera_aux[0]);
    return camera_scale_matrices();
}

void light_set_ambient(uint32 red, uint32 green, uint32 blue)
{
    FUNCTION_MARKER(0x8003C0B4, "SLUS_009.69");
    SetBackColor((sint32)(red << 1), (sint32)(green << 1), (sint32)(blue << 1));
}

void light_set_vector(uint32 row, const sint16 *vector, uint32 x_scale, uint32 y_scale, uint32 z_scale)
{
    FUNCTION_MARKER(0x8003C0DC, "SLUS_009.69");
    geometry.light_dir.m[row][0] = (uint16)vector[0];
    geometry.light_dir.m[row][1] = (uint16)vector[1];
    geometry.light_dir.m[row][2] = (uint16)vector[2];
    geometry.light_color.m[0][row] = (uint16)(x_scale << 5);
    geometry.light_color.m[1][row] = (uint16)(y_scale << 5);
    geometry.light_color.m[2][row] = (uint16)(z_scale << 5);
}

void light_apply_object(const MATRIX *matrix)
{
    FUNCTION_MARKER(0x8003C164, "SLUS_009.69");
    MATRIX product;
    MulMatrix0(&geometry.light_dir, (MATRIX *)matrix, &product);
    SetLightMatrix(&product);
    SetColorMatrix(&geometry.light_color);
}

const uint16 *geometry_set_object_view(const MATRIX *matrix, const MODEL_POINT *pos)
{
    FUNCTION_MARKER(0x8003CED8, "SLUS_009.69");
    VECTOR translation, t;
    uint32 column, row;
    translation.vx = (uint32)(pos->x >> 8) - (uint32)geometry.view_rot.t[0];
    translation.vy = (uint32)(pos->y >> 8) - (uint32)geometry.view_rot.t[1];
    translation.vz = (uint32)(pos->z >> 8) - (uint32)geometry.view_rot.t[2];
    geometry_apply_long(&geometry.view_rot, &translation, &t);
    geometry.object_view.t[0] = t.vx;
    geometry.object_view.t[1] = t.vy;
    geometry.object_view.t[2] = t.vz;
    for (column = 0; column < 3; ++column)
    {
        for (row = 0; row < 3; ++row)
        {
            xport_gte_write_data(9 + row, (uint16)matrix->m[row][column]);
        }
        xport_gte_mvmva(0x49E012);
        for (row = 0; row < 3; ++row)
        {
            geometry.object_view.m[row][column] = (sint16)xport_gte_read_data(9 + row);
        }
    }
    SetRotMatrix(&geometry.object_view);
    SetTransMatrix(&geometry.object_view);
    return (const uint16 *)matrix->m + 1;
}

static void geometry_apply_long(const MATRIX *matrix, const VECTOR *input, VECTOR *output)
{
    uint32 components[3] = {(uint32)input->vx, (uint32)input->vy, (uint32)input->vz};
    uint32 low[3], high[3], scaled[3], index;
    for (index = 0; index < 5; ++index)
    {
        uint32 word;
        memcpy(&word, (const uint8 *)matrix + index * 4, 4);
        xport_gte_write_control(index, word);
    }
    for (index = 0; index < 3; ++index)
    {
        uint32 value = components[index];
        if ((sint32)value < 0)
        {
            value = 0 - value;
            high[index] = 0u - ((sint32)value >> 15);
            low[index] = 0 - (value & 32767);
        }
        else
        {
            high[index] = (sint32)value >> 15;
            low[index] = value & 32767;
        }
        xport_gte_write_data(index + 9, high[index]);
    }
    xport_gte_execute(0x41E012);
    for (index = 0; index < 3; ++index)
    {
        scaled[index] = xport_gte_read_data(index + 25) << 3;
    }
    for (index = 0; index < 3; ++index)
    {
        xport_gte_write_data(index + 9, low[index]);
    }
    xport_gte_mvmva(0x49E012);
    output->vx = xport_gte_read_data(25) + scaled[0];
    output->vy = xport_gte_read_data(26) + scaled[1];
    output->vz = xport_gte_read_data(27) + scaled[2];
}

uint32 fixed_mul(uint32 left, uint32 right)
{
    return left * right;
}

sint32 fixed_div4096(uint32 value)
{
    return (sint32)value / 4096;
}

static uint32 fixed_round12(uint32 value)
{
    return (uint32)((sint32)(value + 2048) >> 12);
}

sint32 vector_normalize_short(VECTOR *input, SVECTOR *output)
{
    SVECTOR normal;
    sint32 sum = VectorNormalS(input, &normal);
    /* This image's zero-vector lookup leaves IR0 at one */
    if (!sum)
        xport_gte_write_data(8, 1);
    output->vx = normal.vx;
    output->vy = normal.vy;
    output->vz = normal.vz;
    return sum;
}

void vector_normalize(VECTOR *input, VECTOR *output)
{
    SVECTOR normal;
    vector_normalize_short(input, &normal);
    output->vx = normal.vx;
    output->vy = normal.vy;
    output->vz = normal.vz;
}
