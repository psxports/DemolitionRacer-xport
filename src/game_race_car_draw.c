#include "draft_signatures.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


VEHICLE_APPEARANCE vehicle_appearance[16];
VEHICLE_DETAIL_POOL vehicle_detail_pool;
VEHICLE_MODELS vehicle_models[16];

static void car_matrix(MATRIX *transform)
{
    SetRotMatrix(transform);
    SetTransMatrix(transform);
}

static uint32 vehicle_draw_local(uint32 player)
{
    FUNCTION_MARKER(0x80017670u, "SLUS_009.69");
    if (player >= 2u)
        abort();
    uint32 object = 0x80066D14u + player * 952u;
    MODEL_MESH model = vehicle_models[player].current;
    MODEL_HEADER *header = (MODEL_HEADER *)model.data;
    header->pos.x = vehicle_position[player][0];
    header->pos.y = vehicle_position[player][1];
    header->pos.z = vehicle_position[player][2];
    surface_effects.wheel_bank = 0u;
    if ((race_config.last_local_player && frame_state.buffer_index != player) || !race_camera[player].onboard)
    {
        vehicle_apply_lighting(player);
        if (model_visible(&header->pos, &header->center, header->radius))
        {
            vehicle_appearance[player].visible = 1u;
            geometry_set_object_view(&vehicle_orientation[player].transform, &header->pos);
            model_draw_mesh(model);
            vehicle_update_lights(player);
            vehicle_draw_wheels(player);
            vehicle_draw_panels(player);
            if (vehicle_motion[player].recovery_mode)
                game_8009F500(object);
            else
                game_8009F030(player);
            car_matrix(&vehicle_orientation[player].transform);
            vehicle_emit_damage_effects(player);
            vehicle_position_lights(player);
            if (vehicle_damage[player].flags & 1u)
                vehicle_emit_destruction(player);
        }
    }
    if (!race_config.split_active)
    {
        game_800B24B4(object);
        return 0u;
    }
    return race_config.split_active;
}

static uint32 car_trunc(uint32 value, uint32 bits)
{
    if ((sint32)value < 0)
        value += (1u << bits) - 1u;
    return (uint32)((sint32)value >> bits);
}

static uint32 vehicle_draw_ai(uint32 player)
{
    FUNCTION_MARKER(0x80017820u, "SLUS_009.69");
    uint32 object = 0x80066D14u + player * 952u, distance = 0u, index;
    MODEL_MESH model;
    VECTOR components;
    sint32 values[3];
    if (vehicle_motion[player].distant)
        return vehicle_motion[player].distant;
    for (index = 0u; index < 3u; ++index)
    {
        uint32 delta = car_trunc((uint32)vehicle_position[player][index], 8u) - (uint32)geometry.view_rot.t[index];
        uint32 component = car_trunc(delta, 4u);
        values[index] = (sint32)component;
    }
    components.vx = values[0];
    components.vy = values[1];
    components.vz = values[2];
    Square0(&components, &components);
    distance = (uint32)components.vx + (uint32)components.vy + (uint32)components.vz;
    if ((sint32)distance < vehicle_detail_pool.full_detail_distance_squared)
    {
        model = vehicle_models[player].current;
        MODEL_HEADER *header = (MODEL_HEADER *)model.data;
        header->pos.x = vehicle_position[player][0];
        header->pos.y = vehicle_position[player][1];
        header->pos.z = vehicle_position[player][2];
        if (!model_visible(&header->pos, &header->center, header->radius))
            return 0u;
        vehicle_appearance[player].visible = 1u;
        vehicle_apply_lighting(player);
        geometry_set_object_view(&vehicle_orientation[player].transform, &header->pos);
        model_draw_mesh(model);
        vehicle_draw_wheels(player);
        vehicle_draw_panels(player);
        if (vehicle_motion[player].recovery_mode)
            game_8009F500(object);
        else
            game_8009F030(player);
    }
    else
    {
        model = vehicle_models[player].base;
        MODEL_HEADER *header = (MODEL_HEADER *)model.data;
        header->pos.x = vehicle_position[player][0];
        header->pos.y = vehicle_position[player][1];
        header->pos.z = vehicle_position[player][2];
        if (!model_visible(&header->pos, &header->center, header->radius))
            return 0u;
        vehicle_appearance[player].visible = 1u;
        vehicle_apply_lighting(player);
        geometry_set_object_view(&vehicle_orientation[player].transform, &header->pos);
        model_draw_mesh(model);
        if (race_flow.replay_active == 1u || race_flow.attract_active)
        {
            vehicle_draw_wheels(player);
            if (vehicle_motion[player].recovery_mode)
                game_8009F500(object);
            else
                game_8009F030(player);
        }
        else if ((sint32)distance < vehicle_detail_pool.simple_wheel_distance_squared)
        {
            vehicle_draw_simple_wheels(player);
            if (vehicle_motion[player].recovery_mode)
                game_8009F500(object);
            else
                game_8009F030(player);
        }
    }
    car_matrix(&vehicle_orientation[player].transform);
    vehicle_emit_damage_effects(player);
    if (vehicle_damage[player].flags & 1u)
        vehicle_emit_destruction(player);
    return 0u;
}

uint32 vehicle_draw_active(void)
{
    FUNCTION_MARKER(0x80017C9Cu, "SLUS_009.69");
    uint32 count = race_config.vehicle_count, index = 0u;
    if ((sint32)count <= 0)
        return count;
    do
    {
        uint8 kind = race_flow.control_kind[index];
        if (kind < 2u)
            vehicle_draw_local(index);
        else if (kind == 2u)
            vehicle_draw_ai(index);
        count = race_config.vehicle_count;
        ++index;
    } while ((sint32)index < (sint32)count);
    return 0u;
}

uint32 vehicle_deactivate_hidden_effects(void)
{
    FUNCTION_MARKER(0x80017D80u, "SLUS_009.69");
    uint32 count = race_config.vehicle_count, index = 0u, part;
    if ((sint32)count <= 0)
        return count;
    do
    {
        if (!vehicle_appearance[index].visible && vehicle_appearance[index].effects_active)
        {
            vehicle_appearance[index].effects_active = 0u;
            for (part = 0u; part < 5u; ++part)
            {
                RACE_EFFECT *effect = race_effects.following[index][part];
                if (effect)
                    effect->kind = 0u;
            }
        }
        count = race_config.vehicle_count;
        ++index;
    } while ((sint32)index < (sint32)count);
    return 0u;
}

uint32 vehicle_assign_detail_models(void)
{
    FUNCTION_MARKER(0x80017E68u, "SLUS_009.69");
    uint32 distances[16], count = race_config.vehicle_count, index, cursor, limit, slot = 0u;
    uint32 x = (uint32)((sint32)(uint32)geometry.camera_rot.t[0] >> 8);
    uint32 y = (uint32)((sint32)(uint32)geometry.camera_rot.t[1] >> 8);
    uint32 z = (uint32)((sint32)(uint32)geometry.camera_rot.t[2] >> 8);
    if (count == 1u)
        return 1u;
    if (count > 16u)
        abort();
    for (index = 0u; (sint32)index < (sint32)count; ++index)
    {
        uint32 player = vehicle_detail_pool.order[index];
        uint32 dx = (uint32)(sint32)(sint16)((uint32)vehicle_position[player][0] >> 16) - x;
        uint32 dy = (uint32)(sint32)(sint16)((uint32)vehicle_position[player][1] >> 16) - y;
        uint32 dz = (uint32)(sint32)(sint16)((uint32)vehicle_position[player][2] >> 16) - z;
        distances[index] = race_flow.control_kind[player] == 2u ? dx * dx + dy * dy + dz * dz : 0x7FFFFFFFu;
    }
    limit = count - 1u;
    for (;;)
    {
        uint32 changed = 0u;
        for (cursor = 0u; (sint32)cursor < (sint32)limit; ++cursor)
        {
            if ((sint32)distances[cursor + 1u] < (sint32)distances[cursor])
            {
                uint32 temporary = distances[cursor];
                distances[cursor] = distances[cursor + 1u];
                distances[cursor + 1u] = temporary;
                temporary = vehicle_detail_pool.order[cursor + 1u];
                vehicle_detail_pool.order[cursor + 1u] = vehicle_detail_pool.order[cursor];
                vehicle_detail_pool.order[cursor] = temporary;
                changed = 1u;
            }
        }
        --limit;
        if (!changed)
            break;
    }
    for (index = vehicle_detail_pool.count; (sint32)index < (sint32)race_config.vehicle_count; ++index)
    {
        uint32 player = vehicle_detail_pool.order[index];
        VEHICLE_APPEARANCE *appearance = &vehicle_appearance[player];
        VEHICLE_MODELS *models = &vehicle_models[player];
        if (appearance->detailed)
        {
            vehicle_detail_pool.occupant[appearance->detail_slot] = 255u;
            memset(models->panel, 0, sizeof(models->panel));
            appearance->detailed = 0u;
            models->current = models->base;
        }
    }
    count = vehicle_detail_pool.count;
    if ((sint32)count <= 0)
        return count;
    for (index = 0u; (sint32)index < (sint32)vehicle_detail_pool.count; ++index)
    {
        uint32 player = vehicle_detail_pool.order[index];
        VEHICLE_APPEARANCE *appearance = &vehicle_appearance[player];
        VEHICLE_MODELS *models = &vehicle_models[player];
        if (!appearance->detailed)
        {
            while (slot < vehicle_detail_pool.count && vehicle_detail_pool.occupant[slot] != 255u)
            {
                ++slot;
            }
            if (slot >= vehicle_detail_pool.count)
                abort();
            models->current = vehicle_detail_pool.detailed[slot];
            models->panel[1] = vehicle_detail_pool.panels[1][slot];
            models->panel[0] = vehicle_detail_pool.panels[0][slot];
            appearance->detailed = 1u;
            appearance->detail_slot = vehicle_detail_pool.occupant[slot];
            vehicle_detail_pool.occupant[slot] = (uint8)player;
            vehicle_update_materials(player, 23u);
            appearance->detail_slot = (uint8)slot;
        }
    }
    return 0u;
}
