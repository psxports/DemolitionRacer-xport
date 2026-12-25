#include "draft_signatures.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
extern uint32 draft_agent3_missing_8003D9AC(uint32 mode);

static sint32 render_rem(uint32 value, uint32 divisor)
{
    if (!divisor)
        xport_mips_break(7u);
    if (value == 0x80000000u && divisor == 0xFFFFFFFFu)
        xport_mips_break(6u);
    return (sint32)value % (sint32)divisor;
}

static sint32 render_distance(const SCENE_OBJECT *entry, int nearest)
{
    uint32 length = track_world.lap_period, triple = length * 3u;
    uint32 bias = (uint32)((sint32)(triple + (triple >> 31)) >> 1);
    sint32 half = (sint32)length / 2;
    sint32 distance = (sint32)((uint32)render_rem((uint32)(sint32)(sint16)(uint16)vehicle_track[0u].next_section - (uint32)(sint32)entry->track.next_section + bias, length) - (uint32)half);
    if (distance < 0)
        distance = (sint32)(0u - (uint32)distance);
    if (race_config.last_local_player)
    {
        sint32 other = (sint32)((uint32)render_rem((uint32)(sint32)(sint16)(uint16)vehicle_track[1u].next_section - (uint32)(sint32)entry->track.next_section + bias, length) - (uint32)half);
        if (other < 0)
            other = (sint32)(0u - (uint32)other);
        if (!nearest || other < distance)
            distance = other;
    }
    return distance;
}

void scene_update_objects(void)
{
    FUNCTION_MARKER(0x800AA78Cu, "GAME.BIN");
    uint32 index;
    for (index = 0u; index < SCENE_OBJECT_CAPACITY; ++index)
    {
        SCENE_OBJECT *entry = &scene_objects[index];
        sint32 distance;
        if (!entry->active_flags)
            continue;
        if (entry->release_ticks)
        {
            entry->release_ticks = (uint8)(entry->release_ticks - 1u);
            if (entry->release_ticks)
                return;
            resource_stream_release(&entry->model);
            entry->active_flags = 0u;
            --scene.active_count;
            return;
        }
        distance = render_distance(entry, 0);
        if (distance >= 61)
        {
            if (!entry->release_ticks)
                entry->release_ticks = 4u;
            return;
        }
        entry->distance = (uint16)distance;
        if (distance < (sint16)entry->update_range + 8 && entry->moving == 1u)
        {
            sint32 *fields[5] = {&entry->velocity[0], &entry->velocity[2], &entry->angular_velocity[0], &entry->angular_velocity[1], &entry->angular_velocity[2]};
            uint32 i;
            scene_resolve_wall(entry);
            scene_resolve_ground(entry);
            scene_integrate_object(entry);
            for (i = 0; i < 5u; ++i)
            {
                uint32 value = (uint32)*fields[i], damped = value * 250u;
                if ((sint32)damped < 0)
                    damped += 4095u;
                *fields[i] = (sint32)(value - (uint32)((sint32)damped >> 12));
            }
            entry->velocity[1] = (sint32)((uint32)entry->velocity[1] - 3000u);
        }
    }
}

void scene_draw_objects(void)
{
    FUNCTION_MARKER(0x800AA544u, "GAME.BIN");
    uint32 index;
    sub_8003C0B4(128u, 128u, 128u);
    for (index = 0u; index < SCENE_OBJECT_CAPACITY; ++index)
    {
        SCENE_OBJECT *entry = &scene_objects[index];
        MODEL_HEADER *header;
        if (!entry->active_flags || entry->release_ticks)
            continue;
        {
            sint32 distance = render_distance(entry, 1);
            entry->update_range = 20u;
            if (distance >= 20)
                continue;
        }
        header = (MODEL_HEADER *)entry->model.data;
        header->pos.x = entry->position[0];
        header->pos.y = entry->position[1];
        header->pos.z = entry->position[2];
        entry->active_flags |= 128u;
        if (model_visible(&header->pos, &header->center, header->radius))
        {
            MODEL_MESH mesh = {entry->model.data, entry->model.bytes};
            geometry_set_object_view(&entry->transform, &header->pos);
            model_draw_mesh(mesh);
        }
    }
}

void dr_race_quaternion_matrix(const sint16 *quaternion, MATRIX *matrix)
{
    SVECTOR q, tail;
    VECTOR scaled, squared, tail_scaled;
    sint32 w = quaternion[3], yz;
    q.vx = quaternion[0];
    q.vy = quaternion[1];
    q.vz = quaternion[2];
    q.pad = 0;
    gte_gpf12(&q, w * 2, &scaled);
    scaled.vx = (sint32)xport_gte_read_data(25u);
    scaled.vy = (sint32)xport_gte_read_data(26u);
    scaled.vz = (sint32)xport_gte_read_data(27u);
    squared.vx = q.vx;
    squared.vy = q.vy;
    squared.vz = q.vz;
    squared.pad = 0;
    Square12(&squared, &squared);
    squared.vx >>= 12;
    squared.vy >>= 12;
    squared.vz >>= 12;
    tail.vx = 0;
    tail.vy = q.vy;
    tail.vz = q.vz;
    tail.pad = 0;
    gte_gpf12(&tail, q.vx * 2, &tail_scaled);
    tail_scaled.vy = (sint32)xport_gte_read_data(26u);
    tail_scaled.vz = (sint32)xport_gte_read_data(27u);
    yz = (sint32)((uint32)((sint32)q.vy * q.vz)) >> 11;
    matrix->m[2][0] = (sint16)((uint32)tail_scaled.vz - (uint32)scaled.vy);
    matrix->m[2][1] = (sint16)((uint32)yz + (uint32)scaled.vx);
    matrix->m[0][2] = (sint16)((uint32)tail_scaled.vz + (uint32)scaled.vy);
    matrix->m[1][0] = (sint16)((uint32)tail_scaled.vy + (uint32)scaled.vz);
    matrix->m[0][0] = (sint16)(4096u - (uint32)squared.vz * 2u - (uint32)squared.vy * 2u);
    matrix->m[0][1] = (sint16)((uint32)tail_scaled.vy - (uint32)scaled.vz);
    matrix->m[1][1] = (sint16)(4096u - (uint32)squared.vz * 2u - (uint32)squared.vx * 2u);
    matrix->m[1][2] = (sint16)((uint32)yz - (uint32)scaled.vx);
    matrix->m[2][2] = (sint16)(4096u - (uint32)squared.vx * 2u - (uint32)squared.vy * 2u);
    memset((uint8 *)matrix + 18u, 0, 2u);
}

void debris_draw(uint32 port)
{
    FUNCTION_MARKER(0x8008F784u, "GAME.BIN");
    uint32 index, started = 0u;
    for (index = 0u; index < DEBRIS_CAPACITY; ++index)
    {
        const DEBRIS_PART *part = &debris_parts[index];
        MODEL_MESH model;
        MATRIX matrix;
        if (part->state != DEBRIS_ACTIVE)
            continue;
        if (!started)
        {
            vehicle_apply_lighting(port);
            started = 1u;
        }
        model = part->model;
        if (!model.data)
            continue;
        MODEL_HEADER *header = (MODEL_HEADER *)model.data;
        header->pos.x = part->motion.position[0];
        header->pos.y = part->motion.position[1];
        header->pos.z = part->motion.position[2];
        if (!model_visible(&header->pos, &header->center, header->radius))
            continue;
        dr_race_quaternion_matrix(part->motion.orientation, &matrix);
        geometry_set_object_view(&matrix, &header->pos);
        model_draw_mesh(model);
    }
}

void game_800BB558(void)
{
    /* Native C uses the host stack; the original function has no other effect */
}



void effects_update_and_draw(void)
{
    FUNCTION_MARKER(0x800A9A68u, "GAME.BIN");
    RACE_EFFECT *node = race_effects.active;
    SetRotMatrix(&geometry.view_rot);
    xport_gte_write_control(5u, 0u);
    xport_gte_write_control(6u, 0u);
    xport_gte_write_control(7u, 0u);
    while (node)
    {
        uint32 kind, i;
        if (node->flags == 128u)
        {
            node = node->next;
            continue;
        }
        kind = node->kind;
        if (!kind)
        {
            RACE_EFFECT *removed = node;
            node = node->next;
            effect_release(removed);
            continue;
        }
        node->lifetime = (uint16)(node->lifetime - 1u);
        if (!node->lifetime)
        {
            node->kind = 0u;
            continue;
        }
        switch (kind)
        {
            case 1u:
            case 6u:
                effect_draw_sprite(node);
                effect_update_sprite(node);
                break;
            case 2u:
            {
                QUAD_FRAME *frame = node->detail.quad.frame;
                effect_draw_quad(node);
                if (!--node->ticks)
                {
                    frame = frame->next;
                    node->detail.quad.frame = frame;
                    node->ticks = frame->ticks;
                    memcpy(node->color, frame->color, sizeof(node->color));
                    effect_prepare_quad(node);
                }
                for (i = 0; i < 3u; ++i)
                {
                    node->color[i] = (uint8)(node->color[i] + frame->color_step[i]);
                }
                break;
            }
            case 3u:
                break;
            case 4u:
            {
                TIMED_EFFECT *timer = &node->detail.timer;
                --timer->remaining;
                if ((sint16)timer->remaining <= 0)
                {
                    timer->callback(timer);
                    timer->remaining = timer->interval;
                }
                for (i = 0; i < 3u; ++i)
                {
                    uint32 value = timer->velocity[i] + timer->acceleration[i];
                    timer->velocity[i] = (uint16)value;
                    timer->position[i] += (uint32)((sint32)(value << 16) >> 12);
                }
                break;
            }
            case 5u:
                effect_draw_line(node);
                memcpy(node->detail.line.previous_position, node->position, sizeof(node->position));
                for (i = 0; i < 3u; ++i)
                {
                    uint32 value = node->velocity[i] + node->acceleration[i];
                    node->velocity[i] = (uint16)value;
                    node->position[i] += (uint32)((sint32)(value << 16) >> 12);
                }
                break;
            default:
                break;
        }
        node = node->next;
    }
}

void fragments_update_and_draw(void)
{
    FUNCTION_MARKER(0x800BC0B4u, "GAME.BIN");
    SCENE_FRAGMENT **link = &fragments.active;
    while (*link)
    {
        SCENE_FRAGMENT *node = *link;
        uint32 kind, count, i, age;
        MATRIX matrix;
        SVECTOR positions[4];
        VECTOR translation, rotated;
        sint32 screens[3], depths[3], screen4, depth4, flags, depth;
        if (!--node->ticks)
        {
            *link = node->next;
            node->next = fragments.available;
            fragments.available = node;
            continue;
        }
        for (i = 0; i < 3u; ++i)
        {
            node->rotation[i] = (sint16)(node->rotation[i] + node->spin[i]);
        }
        memset(&matrix, 0, sizeof(matrix));
        matrix.m[0][0] = matrix.m[1][1] = matrix.m[2][2] = 4096;
        sub_8003C960(&matrix.m[0][0], node->rotation);
        kind = node->kind;
        count = (kind == 1u || kind == 3u) ? 4u : 3u;
        for (i = 0; i < count; ++i)
        {
            positions[i].vx = node->vertices[i][0];
            positions[i].vy = node->vertices[i][1];
            positions[i].vz = node->vertices[i][2];
            {
                uint32 registers[5], xy = (uint16)positions[i].vx | ((uint32)(uint16)positions[i].vy << 16);
                sint32 output[3];
                memcpy(registers, &matrix, 20u);
                gte_rotate_packed(registers, xy, (uint16)positions[i].vz, output);
                positions[i].vx = (sint16)output[0];
                positions[i].vy = (sint16)output[1];
                positions[i].vz = (sint16)output[2];
            }
            positions[i].vx = (sint16)((uint16)positions[i].vx + node->displacement[0]);
            positions[i].vy = (sint16)((uint16)positions[i].vy + node->displacement[1]);
            positions[i].vz = (sint16)((uint16)positions[i].vz + node->displacement[2]);
        }
        SetRotMatrix(&geometry.view_rot);
        translation.vx = (sint32)((uint32)((sint32)node->origin[0] >> 8) - (uint32)geometry.view_rot.t[0]);
        translation.vy = (sint32)((uint32)((sint32)node->origin[1] >> 8) - (uint32)geometry.view_rot.t[1]);
        translation.vz = (sint32)((uint32)((sint32)node->origin[2] >> 8) - (uint32)geometry.view_rot.t[2]);
        translation.pad = 0;
        ApplyMatrixLV(&geometry.view_rot, &translation, &rotated);
        xport_gte_write_control(5u, (uint32)rotated.vx);
        xport_gte_write_control(6u, (uint32)rotated.vy);
        xport_gte_write_control(7u, (uint32)rotated.vz);
        gte_project3_full_depth(positions, screens, depths, &flags);
        if (kind < 4u)
        {
            uint32 *packet = node->packets[frame_state.buffer_index];
            packet[2] = (uint32)screens[0];
            packet[kind < 2u ? 4 : 5] = (uint32)screens[1];
            packet[kind < 2u ? 6 : 8] = (uint32)screens[2];
            if (!((uint32)flags & 0x01C66000u))
            {
                if (kind == 1u || kind == 3u)
                {
                    depth4 = gte_project_full_depth(&positions[3], &screen4, NULL);
                    packet[kind == 1u ? 8 : 11] = (uint32)screen4;
                    depth = AverageZ4(depths[0], depths[1], depths[2], depth4);
                }
                else
                    depth = AverageZ3(depths[0], depths[1], depths[2]);
                if (depth > 0 && depth < (sint32)frame_state.ot_entries)
                {
                    AddPrim(frame_state.current->ot + depth, packet);
                }
            }
        }
        age = ++node->age;
        if (positions[0].vy < node->floor_height)
        {
            if ((sint32)age >= 3)
            {
                sint32 velocity = node->velocity[1];
                node->age = 0u;
                node->velocity[1] = (sint16)(-velocity * 90 / 100);
            }
            else
                node->ticks = 2u;
        }
        for (i = 0; i < 3u; ++i)
        {
            node->displacement[i] += (uint32)(sint32)node->velocity[i];
        }
        node->velocity[1] = (sint16)(node->velocity[1] - 5);
        link = &node->next;
    }
}

void effects_draw_second_view(void)
{
    RACE_EFFECT *node = race_effects.active;
    FUNCTION_MARKER(0x800A9E24u, "GAME.BIN");
    SetRotMatrix(&geometry.view_rot);
    xport_gte_write_control(5u, 0u);
    xport_gte_write_control(6u, 0u);
    xport_gte_write_control(7u, 0u);
    while (node)
    {
        if (node->flags != 128u)
        {
            uint32 kind = node->kind;
            if (kind == 1u || kind == 6u)
                effect_draw_sprite(node);
            else if (kind == 2u)
                effect_draw_quad(node);
            else if (kind == 5u)
                effect_draw_line(node);
        }
        node = node->next;
    }
}
