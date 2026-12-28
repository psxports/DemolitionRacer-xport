#include "game.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static sint32 render_rem(uint32 value, uint32 divisor)
{
    if (!divisor)
        xport_mips_break(7);
    if (value == 0x80000000 && divisor == 0xFFFFFFFF)
        xport_mips_break(6);
    return (sint32)value % (sint32)divisor;
}

static sint32 render_distance(const SCENE_OBJECT *entry, int nearest)
{
    uint32 length = track_world.lap_period, triple = length * 3;
    uint32 bias = (sint32)(triple + (triple >> 31)) >> 1;
    sint32 half = (sint32)length / 2;
    sint32 distance = (uint32)render_rem((uint32)vehicle_track[0].next_section - (uint32)entry->track.next_section + bias, length) - (uint32)half;
    if (distance < 0)
        distance = 0u - distance;
    if (race_config.last_local_player)
    {
        sint32 other = (uint32)render_rem((uint32)vehicle_track[1].next_section - (uint32)entry->track.next_section + bias, length) - (uint32)half;
        if (other < 0)
            other = 0u - other;
        if (!nearest || other < distance)
            distance = other;
    }
    return distance;
}

void scene_update_objects(void)
{
    FUNCTION_MARKER(0x800AA78C, "GAME.BIN");
    uint32 index;
    for (index = 0; index < SCENE_OBJECT_CAPACITY; ++index)
    {
        SCENE_OBJECT *entry = &scene_objects[index];
        sint32 distance;
        if (!entry->active_flags)
            continue;
        if (entry->release_ticks)
        {
            entry->release_ticks = (uint8)(entry->release_ticks - 1);
            if (entry->release_ticks)
                return;
            resource_stream_release(&entry->model);
            entry->active_flags = 0;
            --scene.active_count;
            return;
        }
        distance = render_distance(entry, 0);
        if (distance >= 61)
        {
            if (!entry->release_ticks)
                entry->release_ticks = 4;
            return;
        }
        entry->distance = (uint16)distance;
        if (distance < (sint16)entry->update_range + 8 && entry->moving == 1)
        {
            sint32 *fields[5] = {&entry->velocity.x, &entry->velocity.z, &entry->angular_velocity.x, &entry->angular_velocity.y, &entry->angular_velocity.z};
            uint32 i;
            scene_resolve_wall(entry);
            scene_resolve_ground(entry);
            scene_integrate_object(entry);
            for (i = 0; i < 5; ++i)
            {
                uint32 value = *fields[i], damped = value * 250;
                if ((sint32)damped < 0)
                    damped += 4095;
                *fields[i] = value - ((sint32)damped >> 12);
            }
            entry->velocity.y -= 3000u;
        }
    }
}

void scene_draw_objects(void)
{
    FUNCTION_MARKER(0x800AA544, "GAME.BIN");
    uint32 index;
    light_set_ambient(128, 128, 128);
    hd_distant_props();
    for (index = 0; index < SCENE_OBJECT_CAPACITY; ++index)
    {
        SCENE_OBJECT *entry = &scene_objects[index];
        if (!entry->active_flags || entry->release_ticks)
            continue;
        sint32 distance = render_distance(entry, 1);
        entry->update_range = 20;
        MODEL_POINT position = {entry->position.x, entry->position.y, entry->position.z};
        MODEL_MESH mesh = {entry->model.data, entry->model.bytes};
        if (distance < 20)
        {
            MODEL_HEADER *header = (MODEL_HEADER *)entry->model.data;
            header->pos = position;
            entry->active_flags |= 128;
            if (model_visible(&header->pos, &header->center, header->radius))
            {
                geometry_set_object_view(&entry->transform, &header->pos);
                model_draw_mesh(mesh);
                continue;
            }
        }
        if (!xport_is_headless())
        {
            PsxGteContext saved;
            MATRIX view = geometry.object_view;
            psx_gte_save_context(&saved);
            geometry_set_object_view(&entry->transform, &position);
            hd_mesh(mesh);
            geometry.object_view = view;
            psx_gte_restore_context(&saved);
        }
    }
}

void race_quaternion_matrix(const sint16 *quaternion, MATRIX *matrix)
{
    SVECTOR q, tail;
    VECTOR scaled, squared, tail_scaled;
    sint32 w = quaternion[3], yz;
    q.vx = quaternion[0];
    q.vy = quaternion[1];
    q.vz = quaternion[2];
    q.pad = 0;
    gte_gpf12(&q, w * 2, &scaled);
    scaled.vx = xport_gte_read_data(25);
    scaled.vy = xport_gte_read_data(26);
    scaled.vz = xport_gte_read_data(27);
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
    tail_scaled.vy = xport_gte_read_data(26);
    tail_scaled.vz = xport_gte_read_data(27);
    yz = (q.vy * q.vz) >> 11;
    matrix->m[2][0] = (sint16)((uint32)tail_scaled.vz - (uint32)scaled.vy);
    matrix->m[2][1] = (sint16)((uint32)yz + (uint32)scaled.vx);
    matrix->m[0][2] = (sint16)((uint32)tail_scaled.vz + (uint32)scaled.vy);
    matrix->m[1][0] = (sint16)((uint32)tail_scaled.vy + (uint32)scaled.vz);
    matrix->m[0][0] = (sint16)(4096 - squared.vz * 2u - squared.vy * 2u);
    matrix->m[0][1] = (sint16)((uint32)tail_scaled.vy - (uint32)scaled.vz);
    matrix->m[1][1] = (sint16)(4096 - squared.vz * 2u - squared.vx * 2u);
    matrix->m[1][2] = (sint16)((uint32)yz - (uint32)scaled.vx);
    matrix->m[2][2] = (sint16)(4096 - squared.vx * 2u - squared.vy * 2u);
    memset((uint8 *)matrix + 18, 0, 2);
}

void debris_draw(uint32 port)
{
    FUNCTION_MARKER(0x8008F784, "GAME.BIN");
    uint32 index, started = 0;
    for (index = 0; index < DEBRIS_CAPACITY; ++index)
    {
        const DEBRIS_PART *part = &debris_parts[index];
        MODEL_MESH model;
        MATRIX matrix;
        if (part->state != DEBRIS_ACTIVE)
            continue;
        if (!started)
        {
            vehicle_apply_lighting(port);
            started = 1;
        }
        model = part->model;
        if (!model.data)
            continue;
        MODEL_HEADER *header = (MODEL_HEADER *)model.data;
        header->pos.x = part->motion.position.x;
        header->pos.y = part->motion.position.y;
        header->pos.z = part->motion.position.z;
        sint32 visible = model_visible(&header->pos, &header->center, header->radius);
        PsxGteContext saved;
        MATRIX view = geometry.object_view;
        if (!visible)
        {
            if (xport_is_headless())
                continue;
            psx_gte_save_context(&saved);
        }
        race_quaternion_matrix(part->motion.orientation.component, &matrix);
        geometry_set_object_view(&matrix, &header->pos);
        if (visible)
            model_draw_mesh(model);
        else
        {
            hd_mesh(model);
            geometry.object_view = view;
            psx_gte_restore_context(&saved);
        }
    }
}

void effects_update_and_draw(void)
{
    FUNCTION_MARKER(0x800A9A68, "GAME.BIN");
    RACE_EFFECT *node = race_effects.active;
    SetRotMatrix(&geometry.view_rot);
    xport_gte_write_control(5, 0);
    xport_gte_write_control(6, 0);
    xport_gte_write_control(7, 0);
    while (node)
    {
        uint32 i;
        if (node->flags == 128)
        {
            node = node->next;
            continue;
        }
        if (!node->kind)
        {
            RACE_EFFECT *removed = node;
            node = node->next;
            effect_release(removed);
            continue;
        }
        node->lifetime = (uint16)(node->lifetime - 1);
        if (!node->lifetime)
        {
            node->kind = 0;
            continue;
        }
        switch ((uint32)node->kind)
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
                for (i = 0; i < 3; ++i)
                {
                    node->color[i] = (uint8)(node->color[i] + frame->color_step[i]);
                }
                break;
            }
            case 3u:
                break;
            case 5u:
                effect_draw_line(node);
                memcpy(node->detail.line.previous_position.bits, node->position.bits, sizeof(node->position.bits));
                for (i = 0; i < 3; ++i)
                {
                    uint32 value = node->velocity.bits[i] + node->acceleration.bits[i];
                    node->velocity.bits[i] = (uint16)value;
                    node->position.bits[i] += (uint32)((sint32)(value << 16) >> 12);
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
    FUNCTION_MARKER(0x800BC0B4, "GAME.BIN");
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
            hd_forget(node, sizeof(*node));
            fragments.available = node;
            continue;
        }
        for (i = 0; i < 3; ++i)
        {
            node->rotation.component[i] = (sint16)(node->rotation.component[i] + node->spin.component[i]);
        }
        memset(&matrix, 0, sizeof(matrix));
        matrix.m[0][0] = matrix.m[1][1] = matrix.m[2][2] = 4096;
        rotation_matrix_from_angles(&matrix.m[0][0], node->rotation.component);
        kind = node->kind;
        count = (kind == 1 || kind == 3) ? 4 : 3;
        for (i = 0; i < count; ++i)
        {
            positions[i].vx = node->vertices[i][0];
            positions[i].vy = node->vertices[i][1];
            positions[i].vz = node->vertices[i][2];
            {
                uint32 registers[5], xy = (uint16)positions[i].vx | (uint32)(uint16)positions[i].vy << 16;
                sint32 output[3];
                memcpy(registers, &matrix, 20);
                gte_rotate_packed(registers, xy, (uint16)positions[i].vz, output);
                positions[i].vx = (sint16)output[0];
                positions[i].vy = (sint16)output[1];
                positions[i].vz = (sint16)output[2];
            }
            positions[i].vx = (sint16)((uint16)positions[i].vx + node->displacement.bits[0]);
            positions[i].vy = (sint16)((uint16)positions[i].vy + node->displacement.bits[1]);
            positions[i].vz = (sint16)((uint16)positions[i].vz + node->displacement.bits[2]);
        }
        SetRotMatrix(&geometry.view_rot);
        translation.vx = (uint32)((sint32)node->origin.bits[0] >> 8) - (uint32)geometry.view_rot.t[0];
        translation.vy = (uint32)((sint32)node->origin.bits[1] >> 8) - (uint32)geometry.view_rot.t[1];
        translation.vz = (uint32)((sint32)node->origin.bits[2] >> 8) - (uint32)geometry.view_rot.t[2];
        translation.pad = 0;
        ApplyMatrixLV(&geometry.view_rot, &translation, &rotated);
        xport_gte_write_control(5, rotated.vx);
        xport_gte_write_control(6, rotated.vy);
        xport_gte_write_control(7, rotated.vz);
        gte_project3_full_depth(positions, screens, depths, &flags);
        if (kind < 4)
        {
            uint32 *packet = node->packets[frame_state.buffer_index];
            packet[2] = screens[0];
            packet[kind < 2 ? 4 : 5] = screens[1];
            packet[kind < 2 ? 6 : 8] = screens[2];
            if (!(flags & 0x01C66000u))
            {
                if (kind == 1 || kind == 3)
                {
                    depth4 = gte_project_full_depth(&positions[3], &screen4, NULL);
                    packet[kind == 1 ? 8 : 11] = screen4;
                    depth = AverageZ4(depths[0], depths[1], depths[2], depth4);
                }
                else
                    depth = AverageZ3(depths[0], depths[1], depths[2]);
                if (depth > 0 && depth < (sint32)frame_state.ot_entries)
                {
                    hd_pose(node, 0, 0, 0);
                    hd_face(packet, positions, kind & 1 ? positions + 3 : NULL);
                    AddPrim(frame_state.current->ot + depth, packet);
                }
            }
        }
        age = ++node->age;
        if (positions[0].vy < node->floor_height)
        {
            if ((sint32)age >= 3)
            {
                node->age = 0;
                node->velocity.y = (sint16)(-node->velocity.y * 90 / 100);
            }
            else
                node->ticks = 2;
        }
        for (i = 0; i < 3; ++i)
        {
            node->displacement.bits[i] += node->velocity.component[i];
        }
        node->velocity.y = (sint16)(node->velocity.y - 5);
        link = &node->next;
    }
}

void effects_draw_second_view(void)
{
    RACE_EFFECT *node = race_effects.active;
    FUNCTION_MARKER(0x800A9E24, "GAME.BIN");
    SetRotMatrix(&geometry.view_rot);
    xport_gte_write_control(5, 0);
    xport_gte_write_control(6, 0);
    xport_gte_write_control(7, 0);
    while (node)
    {
        if (node->flags != 128)
        {
            if ((uint32)node->kind == 1 || (uint32)node->kind == 6)
                effect_draw_sprite(node);
            else if ((uint32)node->kind == 2)
                effect_draw_quad(node);
            else if ((uint32)node->kind == 5)
                effect_draw_line(node);
        }
        node = node->next;
    }
}
