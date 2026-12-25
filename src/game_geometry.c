#include <stdlib.h>
#include <string.h>

#include "draft_signatures.h"
#include "game_race_scene_packets.h"

void draft_agent3_missing_80049A64(const MATRIX *left, const MATRIX *right, MATRIX *out);
void draft_agent3_missing_80049B74(const MATRIX *left, MATRIX *right);
void draft_agent3_missing_8004FB0C(const MATRIX *matrix);
void draft_agent3_missing_8004FB5C(const sint16 *light_matrix);
sint32 draft_agent3_missing_800437EC(uint32 angle);
sint32 draft_agent3_missing_8004388C(uint32 angle);

GEOMETRY_STATE geometry;

void model_missing_renderer(uint32 target, MODEL_MESH model);

typedef struct MODEL_RENDERER
{
    void (*draw)(MODEL_MESH model);
    uint32 original_target;
} MODEL_RENDERER;

static const MODEL_RENDERER model_renderers[14] = {
    {scene_draw_distant, 0x8004FDDCu},
    {model_draw_mesh, 0x80050D50u},
    {scene_draw_distant, 0x8004FDDCu},
    {model_draw_mesh, 0x80050D50u},
    {scene_draw_detail, 0x800456ACu},
    {scene_draw_detail, 0x800456ACu},
    {scene_draw_detail, 0x800456ACu},
    {scene_draw_detail, 0x800456ACu},
    {scene_draw_translated_mesh, 0x80050700u},
    {model_draw_mesh, 0x80050D50u},
    {scene_draw_transformed, 0x8004FCBCu},
    {scene_draw_transformed, 0x8004FCBCu},
    {NULL, 0x800416D0u},
    {scene_draw_transformed, 0x8004FCBCu}
};

uint32 model_visible(const MODEL_POINT *pos, const MODEL_POINT *center, sint16 model_radius)
{
    FUNCTION_MARKER(0x8003D188u, "SLUS_009.69");
    VECTOR position, transformed;
    uint32 shift = projection_state.coordinate_shift & 31u;
    uint32 radius = (uint32)((sint32)model_radius >> shift);
    uint32 plane, coefficient, product;
    position.vx = (sint32)((uint32)((sint32)(uint32)pos->x >> 8) + (uint32)center->x - (uint32)geometry.view_rot.t[0]);
    position.vy = (sint32)((uint32)((sint32)(uint32)pos->y >> 8) + (uint32)center->y - (uint32)geometry.view_rot.t[1]);
    position.vz = (sint32)((uint32)((sint32)(uint32)pos->z >> 8) + (uint32)center->z - (uint32)geometry.view_rot.t[2]);
    geometry_apply_long(&geometry.view_rot, &position, &transformed);
    if ((sint32)((uint32)transformed.vz + radius) <= 0)
        return 0u;
    if ((sint32)((uint32)transformed.vz - radius) >= ((sint32)projection_state.far_clip >> (projection_state.coordinate_shift & 31u)))
        return 0u;
    coefficient = (uint32)(sint32)(sint16)(uint16)projection_state.clip_normal[0][0];
    product = (uint32)transformed.vz * (uint32)(sint32)(sint16)(uint16)projection_state.clip_normal[0][2];
    plane = (uint32)transformed.vx * coefficient + product;
    if (((sint32)plane >> 12) >= (sint32)radius)
        return 0u;
    plane = (0u - (uint32)transformed.vx) * coefficient + product;
    if (((sint32)plane >> 12) >= (sint32)radius)
        return 0u;
    coefficient = (uint32)(sint32)(sint16)(uint16)projection_state.clip_normal[1][1];
    product = (uint32)transformed.vz * (uint32)(sint32)(sint16)(uint16)projection_state.clip_normal[1][2];
    plane = (uint32)transformed.vy * coefficient + product;
    if (((sint32)plane >> 12) >= (sint32)radius)
        return 0u;
    plane = (0u - (uint32)transformed.vy) * coefficient + product;
    if (((sint32)plane >> 12) >= (sint32)radius)
        return 0u;
    projection_state.visible_depth = (uint32)transformed.vz;
    return 1u;
}

void model_draw(MODEL_MESH model)
{
    FUNCTION_MARKER(0x800416E0u, "SLUS_009.69");
    const MODEL_HEADER *header = (const MODEL_HEADER *)model.data;
    const MODEL_RENDERER *renderer;
    if (model.bytes < sizeof(*header) || (uint32)header->renderer >= 14u)
    {
        xport_message_error("Demolition Racer: model", "Invalid model renderer index");
        abort();
    }
    renderer = &model_renderers[header->renderer];
    /* one packed circuit object selects a mesh renderer without packet banks */
    if (renderer->draw == model_draw_mesh && !header->packet_offset[0] && !header->packet_offset[1])
        return;
    if (renderer->draw)
        renderer->draw(model);
    else
        model_missing_renderer(renderer->original_target, model);
}

uint32 camera_set_pos(const sint32 *vector)
{
    FUNCTION_MARKER(0x8003C034u, "SLUS_009.69");
    uint32 result;
    result = (uint32)(vector[0] >> 8);
    geometry.camera_rot.t[0] = (sint32)(result);
    result = (uint32)(vector[1] >> 8);
    geometry.camera_rot.t[1] = (sint32)(result);
    result = (uint32)(vector[2] >> 8);
    geometry.camera_rot.t[2] = (sint32)(result);
    result = (uint32)(vector[0] >> 8);
    geometry.view_rot.t[0] = (sint32)(result);
    result = (uint32)(vector[1] >> 8);
    geometry.view_rot.t[1] = (sint32)(result);
    result = (uint32)(vector[2] >> 8);
    geometry.view_rot.t[2] = (sint32)(result);
    return result;
}

uint32 camera_scale_matrices(void)
{
    FUNCTION_MARKER(0x8003B898u, "SLUS_009.69");
    uint32 factor_y = projection_state.horizontal_factor;
    uint32 scale = projection_state.scale;
    uint32 factor_x, shift, horizontal, vertical, value;
    const MATRIX *src;
    MATRIX *dst;
    uint32 row, column, result = 0u;
    horizontal = (uint32)fixed_div4096(fixed_mul(factor_y, scale));
    factor_x = projection_state.vertical_factor;
    shift = projection_state.coordinate_shift & 31u;
    horizontal = (uint32)((sint32)horizontal >> shift);
    projection_state.horizontal_scale = horizontal;
    vertical = (uint32)((sint32)fixed_div4096(fixed_mul(factor_x, scale)) >> shift);
    projection_state.vertical_scale = vertical;
    for (row = 0u; row < 3u; ++row)
    {
        src = row == 0u ? &geometry.camera_rot : row == 1u ? geometry.camera_aux + 1 : geometry.camera_aux;
        dst = row == 0u ? &geometry.view_rot : row == 1u ? geometry.view_aux + 1 : geometry.view_aux;
        for (column = 0u; column < 3u; ++column)
        {
            value = (uint32)(sint32)(sint16)(uint16)src->m[column / 3u][column % 3u];
            value = (uint32)fixed_div4096(fixed_mul(value, horizontal));
            dst->m[column / 3u][column % 3u] = (sint16)(uint16)value;
        }
    }
    vertical = projection_state.vertical_scale;
    for (row = 0u; row < 3u; ++row)
    {
        src = row == 0u ? &geometry.camera_rot : row == 1u ? geometry.camera_aux + 1 : geometry.camera_aux;
        dst = row == 0u ? &geometry.view_rot : row == 1u ? geometry.view_aux + 1 : geometry.view_aux;
        for (column = 3u; column < 6u; ++column)
        {
            value = (uint32)(sint32)(sint16)(uint16)src->m[column / 3u][column % 3u];
            result = (uint32)fixed_div4096(fixed_mul(value, vertical));
            dst->m[column / 3u][column % 3u] = (sint16)(uint16)result;
        }
    }
    shift = projection_state.coordinate_shift & 31u;
    for (row = 0u; row < 3u; ++row)
    {
        src = row == 0u ? &geometry.camera_rot : row == 1u ? geometry.camera_aux + 1 : geometry.camera_aux;
        dst = row == 0u ? &geometry.view_rot : row == 1u ? geometry.view_aux + 1 : geometry.view_aux;
        for (column = 6u; column < 9u; ++column)
        {
            value = (uint32)(sint32)(sint16)(uint16)src->m[column / 3u][column % 3u];
            dst->m[column / 3u][column % 3u] = (sint16)(uint16)((sint32)value >> shift);
        }
    }
    return result;
}

uint32 camera_set_angles(const sint16 *angles)
{
    FUNCTION_MARKER(0x8003C1F8u, "SLUS_009.69");
    uint32 sin_x = (uint32)draft_agent3_missing_800437EC(angles[0]);
    uint32 cos_x = (uint32)draft_agent3_missing_8004388C(angles[0]);
    uint32 sin_y = (uint32)draft_agent3_missing_800437EC(angles[1]);
    uint32 cos_y = (uint32)draft_agent3_missing_8004388C(angles[1]);
    uint32 sin_z = (uint32)draft_agent3_missing_800437EC(angles[2]);
    uint32 cos_z = (uint32)draft_agent3_missing_8004388C(angles[2]);
    uint32 xy = fixed_round12(fixed_mul(cos_x, cos_y));
    uint32 xs = fixed_round12(fixed_mul(cos_x, sin_y));
    geometry.camera_rot.m[2][1] = (sint16)(uint16)((uint16)cos_x);
    geometry.camera_aux[1].m[0][0] = (sint16)(uint16)((uint16)sin_z);
    geometry.camera_aux[1].m[1][0] = (sint16)(uint16)((uint16)cos_z);
    geometry.camera_aux[1].m[2][0] = (sint16)(uint16)(0u);
    geometry.camera_aux[1].m[2][1] = (sint16)(uint16)((uint16)cos_x);
    geometry.camera_aux[1].m[2][2] = (sint16)(uint16)((uint16)sin_x);
    geometry.camera_aux[0].m[0][0] = (sint16)(uint16)((uint16)sin_z);
    geometry.camera_aux[0].m[0][2] = (sint16)(uint16)(0u);
    geometry.camera_aux[0].m[1][0] = (sint16)(uint16)((uint16)cos_z);
    geometry.camera_aux[0].m[1][1] = (sint16)(uint16)((uint16)sin_z);
    geometry.camera_aux[0].m[1][2] = (sint16)(uint16)(0u);
    geometry.camera_aux[0].m[2][0] = (sint16)(uint16)(0u);
    geometry.camera_aux[0].m[2][1] = (sint16)(uint16)(0u);
    geometry.camera_aux[0].m[0][1] = (sint16)(uint16)((uint16)(0u - cos_z));
    geometry.camera_aux[0].m[2][2] = (sint16)(uint16)(4096u);
    geometry.camera_rot.m[0][1] = (sint16)(uint16)((uint16)fixed_round12(fixed_mul(0u - sin_x, cos_z)));
    geometry.camera_rot.m[1][1] = (sint16)(uint16)((uint16)fixed_round12(fixed_mul(sin_x, sin_z)));
    geometry.camera_aux[1].m[0][1] = (sint16)(uint16)((uint16)geometry.camera_rot.m[0][1]);
    geometry.camera_aux[1].m[1][1] = (sint16)(uint16)((uint16)geometry.camera_rot.m[1][1]);
    geometry.camera_rot.m[2][0] = (sint16)(uint16)((uint16)fixed_round12(fixed_mul(0u - sin_x, cos_y)));
    geometry.camera_rot.m[2][2] = (sint16)(uint16)((uint16)fixed_round12(fixed_mul(sin_x, sin_y)));
    geometry.camera_aux[1].m[0][2] = (sint16)(uint16)((uint16)fixed_round12(fixed_mul(cos_x, sin_z)));
    geometry.camera_aux[1].m[1][2] = (sint16)(uint16)((uint16)fixed_round12(fixed_mul(0u - cos_x, sin_z)));
    geometry.camera_rot.m[0][0] = (sint16)(uint16)((uint16)fixed_round12(fixed_mul(sin_y, sin_z) - fixed_mul(xy, cos_z)));
    geometry.camera_rot.m[0][2] = (sint16)(uint16)((uint16)fixed_round12(fixed_mul(cos_y, sin_z) + fixed_mul(xs, cos_z)));
    geometry.camera_rot.m[1][0] = (sint16)(uint16)((uint16)fixed_round12(fixed_mul(sin_y, cos_z) + fixed_mul(xy, sin_z)));
    geometry.camera_rot.m[1][2] = (sint16)(uint16)((uint16)fixed_round12(fixed_mul(cos_y, cos_z) - fixed_mul(xs, sin_z)));
    return camera_scale_matrices();
}

uint32 camera_look_at(const sint32 *target, uint32 angle)
{
    FUNCTION_MARKER(0x8003C4B0u, "SLUS_009.69");
    uint32 x = (uint32)(target[0] >> 8) - (uint32)geometry.camera_rot.t[0];
    uint32 y = (uint32)(target[1] >> 8) - (uint32)geometry.camera_rot.t[1];
    uint32 z = (uint32)(target[2] >> 8) - (uint32)geometry.camera_rot.t[2];
    sint32 length, nx, ny, nz, horizontal, sine, cosine;
    MATRIX rotation = {0}, reflection = {0};
    uint32 result;
    while ((sint32)((sint32)x < 0 ? 0u - x : x) >= 16385 || (sint32)((sint32)y < 0 ? 0u - y : y) >= 16385 || (sint32)((sint32)z < 0 ? 0u - z : z) >= 16385)
    {
        x = (uint32)((sint32)x / 2);
        y = (uint32)((sint32)y / 2);
        z = (uint32)((sint32)z / 2);
    }
    length = (sint32)sub_8003B674(x * x + y * y + z * z);
    result = x << 12;
    if (length <= 0)
        return result;
    nx = (sint32)(result + (uint32)(length / 2)) / length;
    nz = (sint32)((z << 12) + (uint32)(length / 2)) / length;
    ny = (sint32)((y << 12) + (uint32)(length / 2)) / length;
    horizontal = (sint32)sub_8003B674((uint32)nx * (uint32)nx + (uint32)nz * (uint32)nz);
    if (horizontal <= 0)
    {
        geometry.camera_rot.m[0][0] = 4096;
        geometry.camera_rot.m[0][1] = 0;
        geometry.camera_rot.m[0][2] = 0;
        geometry.camera_rot.m[1][0] = 0;
        geometry.camera_rot.m[1][1] = 0;
        geometry.camera_rot.m[1][2] = (uint16)(0u - (uint32)ny);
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
        geometry.camera_aux[1].m[1][2] = (uint16)(0u - (uint32)ny);
        geometry.camera_rot.m[0][0] = (uint16)((sint32)(((uint32)nz << 12) + (uint32)(horizontal / 2)) / horizontal);
        geometry.camera_rot.m[0][2] = (uint16)((sint32)(0u - (((uint32)nx << 12) + (uint32)(horizontal / 2))) / horizontal);
        geometry.camera_rot.m[1][0] = (uint16)((sint32)(0u - ((uint32)nx * (uint32)ny + (uint32)(horizontal / 2))) / horizontal);
        geometry.camera_rot.m[1][2] = (uint16)((sint32)(0u - ((uint32)ny * (uint32)nz + (uint32)(horizontal / 2))) / horizontal);
    }
    sine = draft_agent3_missing_800437EC(angle);
    cosine = draft_agent3_missing_8004388C(angle);
    rotation.m[0][0] = (sint16)sine;
    rotation.m[1][1] = (sint16)sine;
    rotation.m[0][1] = (sint16)(0u - (uint32)cosine);
    rotation.m[0][2] = 0;
    rotation.m[1][0] = (sint16)cosine;
    rotation.m[1][2] = 0;
    rotation.m[2][0] = 0;
    rotation.m[2][1] = 0;
    rotation.m[2][2] = 4096;
    draft_agent3_missing_80049B74(&rotation, &geometry.camera_rot);
    reflection.m[0][0] = -4096;
    reflection.m[0][1] = 0;
    reflection.m[0][2] = 0;
    reflection.m[1][0] = 0;
    reflection.m[1][1] = 4096;
    reflection.m[1][2] = 0;
    reflection.m[2][0] = 0;
    reflection.m[2][1] = 0;
    reflection.m[2][2] = -4096;
    draft_agent3_missing_80049B74(&rotation, &geometry.camera_aux[1]);
    draft_agent3_missing_80049A64(&geometry.camera_aux[1], &reflection, &geometry.camera_aux[1]);
    draft_agent3_missing_80049A64(&rotation, &reflection, &geometry.camera_aux[0]);
    return camera_scale_matrices();
}

uint32 light_set_vector(uint32 row, const sint16 *vector, uint32 x_scale, uint32 y_scale, uint32 z_scale)
{
    FUNCTION_MARKER(0x8003C0DCu, "SLUS_009.69");
    geometry.light_dir.m[row][0] = (uint16)vector[0];
    geometry.light_dir.m[row][1] = (uint16)vector[1];
    geometry.light_dir.m[row][2] = (uint16)vector[2];
    geometry.light_color.m[0][row + 0u] = (uint16)(x_scale << 5);
    geometry.light_color.m[1][row + 0u] = (uint16)(y_scale << 5);
    geometry.light_color.m[2][row + 0u] = (uint16)(z_scale << 5);
    return 0x80081C4Au + row * 2u;
}

void light_apply_object(const MATRIX *matrix)
{
    FUNCTION_MARKER(0x8003C164u, "SLUS_009.69");
    MATRIX product;
    draft_agent3_missing_80049A64(&geometry.light_dir, matrix, &product);
    draft_agent3_missing_8004FB0C(&product);
    draft_agent3_missing_8004FB5C((const sint16 *)geometry.light_color.m);
}

const uint16 *geometry_set_object_view(const MATRIX *matrix, const MODEL_POINT *pos)
{
    FUNCTION_MARKER(0x8003CED8u, "SLUS_009.69");
    VECTOR translation, t;
    uint32 column, row, word;
    translation.vx = (sint32)((uint32)((sint32)(uint32)pos->x >> 8) - (uint32)geometry.view_rot.t[0]);
    translation.vy = (sint32)((uint32)((sint32)(uint32)pos->y >> 8) - (uint32)geometry.view_rot.t[1]);
    translation.vz = (sint32)((uint32)((sint32)(uint32)pos->z >> 8) - (uint32)geometry.view_rot.t[2]);
    geometry_apply_long(&geometry.view_rot, &translation, &t);
    geometry.object_view.t[0] = t.vx;
    geometry.object_view.t[1] = t.vy;
    geometry.object_view.t[2] = t.vz;
    for (column = 0u; column < 3u; ++column)
    {
        for (row = 0u; row < 3u; ++row)
            xport_gte_write_data(9u + row, (uint16)matrix->m[row][column]);
        xport_gte_mvmva(0x49E012u);
        for (row = 0u; row < 3u; ++row)
            geometry.object_view.m[row][column] = (sint16)(uint16)xport_gte_read_data(9u + row);
    }
    for (row = 0u; row < 5u; ++row)
    {
        word = xport_load_le32((const uint8 *)&geometry.object_view + 0u + row * 4u);
        xport_gte_write_control(row, word);
    }
    for (row = 0u; row < 3u; ++row)
    {
        word = (uint32)geometry.object_view.t[row];
        xport_gte_write_control(5u + row, word);
    }
    return (const uint16 *)matrix->m + 1u;
}

void geometry_apply_long(const MATRIX *matrix, const VECTOR *input, VECTOR *output)
{
    uint32 components[3] = {(uint32)input->vx, (uint32)input->vy, (uint32)input->vz};
    uint32 low[3], high[3], scaled[3], index;
    for (index = 0u; index < 5u; ++index)
    {
        uint32 word;
        memcpy(&word, (const uint8 *)matrix + index * 4u, 4u);
        xport_gte_write_control(index, word);
    }
    for (index = 0u; index < 3u; ++index)
    {
        uint32 value = components[index];
        if ((sint32)value < 0)
        {
            value = 0u - value;
            high[index] = 0u - (uint32)((sint32)value >> 15);
            low[index] = 0u - (value & 32767u);
        }
        else
        {
            high[index] = (uint32)((sint32)value >> 15);
            low[index] = value & 32767u;
        }
        xport_gte_write_data(index + 9u, high[index]);
    }
    xport_gte_execute(0x41E012u);
    for (index = 0u; index < 3u; ++index)
        scaled[index] = xport_gte_read_data(index + 25u) << 3;
    for (index = 0u; index < 3u; ++index)
        xport_gte_write_data(index + 9u, low[index]);
    xport_gte_mvmva(0x49E012u);
    output->vx = (sint32)(xport_gte_read_data(25u) + scaled[0]);
    output->vy = (sint32)(xport_gte_read_data(26u) + scaled[1]);
    output->vz = (sint32)(xport_gte_read_data(27u) + scaled[2]);
}

uint32 fixed_mul(uint32 left, uint32 right)
{
    return left * right;
}

sint32 fixed_div4096(uint32 value)
{
    return (sint32)value / 4096;
}

uint32 fixed_round12(uint32 value)
{
    return (uint32)((sint32)(value + 2048u) >> 12);
}

sint32 vector_normalize_short(VECTOR *input, SVECTOR *output)
{
    SVECTOR normal;
    sint32 sum = VectorNormalS(input, &normal);
    /* This image's zero-vector lookup leaves IR0 at one */
    if (!sum)
        xport_gte_write_data(8u, 1u);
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
