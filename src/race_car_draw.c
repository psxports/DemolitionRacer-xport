#include "game.h"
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
    FUNCTION_MARKER(0x80017670, "SLUS_009.69");
    XASSERT(player < 2);
    MODEL_MESH model = vehicle_models[player].current;
    MODEL_HEADER *header = (MODEL_HEADER *)model.data;
    header->pos.x = vehicle_position[player].x;
    header->pos.y = vehicle_position[player].y;
    header->pos.z = vehicle_position[player].z;
    surface_effects.wheel_bank = 0;
    if ((online_active() && online_slot() != player) || (race_config.last_local_player && frame_state.buffer_index != player) || !race_camera[player].onboard)
    {
        vehicle_apply_lighting(player);
        if (model_visible(&header->pos, &header->center, header->radius))
        {
            vehicle_appearance[player].visible = 1;
            geometry_set_object_view(&vehicle_orientation[player].transform, &header->pos);
            hd_vehicle(player, model);
            model_draw_mesh(model);
            vehicle_update_lights(player);
            vehicle_draw_wheels(player);
            vehicle_draw_panels(player);
            if (vehicle_motion[player].recovery_mode)
                vehicle_draw_ground_shadow(player);
            else
                vehicle_draw_body_shadow(player);
            car_matrix(&vehicle_orientation[player].transform);
            vehicle_emit_damage_effects(player);
            vehicle_position_lights(player);
            if (vehicle_damage[player].flags & 1)
                vehicle_emit_destruction(player);
        }
        else
            hd_vehicle_outside(player, model);
    }
    else
        hd_onboard(player, model);
    if (!race_config.split_active)
    {
        vehicle_update_tire_effects(player);
        return 0;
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
    FUNCTION_MARKER(0x80017820, "SLUS_009.69");
    uint32 distance = 0, index;
    MODEL_MESH model;
    VECTOR components;
    sint32 values[3];
    if (online_active() && player == online_slot() && race_camera[0].onboard)
        return 0;
    if (vehicle_motion[player].distant)
    {
        hd_vehicle_outside(player, vehicle_models[player].base);
        return vehicle_motion[player].distant;
    }
    for (index = 0; index < 3; ++index)
    {
        uint32 delta = car_trunc(vehicle_position[player].component[index], 8) - geometry.view_rot.t[index];
        uint32 component = car_trunc(delta, 4);
        values[index] = component;
    }
    components.vx = values[0];
    components.vy = values[1];
    components.vz = values[2];
    Square0(&components, &components);
    distance = components.vx + (uint32)components.vy + components.vz;
    if ((sint32)distance < vehicle_detail_pool.full_detail_distance_squared)
    {
        model = vehicle_models[player].current;
        MODEL_HEADER *header = (MODEL_HEADER *)model.data;
        header->pos.x = vehicle_position[player].x;
        header->pos.y = vehicle_position[player].y;
        header->pos.z = vehicle_position[player].z;
        if (!model_visible(&header->pos, &header->center, header->radius))
        {
            hd_vehicle_outside(player, model);
            return 0;
        }
        vehicle_appearance[player].visible = 1;
        vehicle_apply_lighting(player);
        geometry_set_object_view(&vehicle_orientation[player].transform, &header->pos);
        hd_vehicle(player, model);
        model_draw_mesh(model);
        vehicle_draw_wheels(player);
        vehicle_draw_panels(player);
        if (vehicle_motion[player].recovery_mode)
            vehicle_draw_ground_shadow(player);
        else
            vehicle_draw_body_shadow(player);
    }
    else
    {
        model = vehicle_models[player].base;
        MODEL_HEADER *header = (MODEL_HEADER *)model.data;
        header->pos.x = vehicle_position[player].x;
        header->pos.y = vehicle_position[player].y;
        header->pos.z = vehicle_position[player].z;
        if (!model_visible(&header->pos, &header->center, header->radius))
        {
            hd_vehicle_outside(player, model);
            return 0;
        }
        vehicle_appearance[player].visible = 1;
        vehicle_apply_lighting(player);
        geometry_set_object_view(&vehicle_orientation[player].transform, &header->pos);
        hd_vehicle(player, model);
        model_draw_mesh(model);
        if (race_flow.replay_active == 1 || race_flow.attract_active)
        {
            vehicle_draw_wheels(player);
            if (vehicle_motion[player].recovery_mode)
                vehicle_draw_ground_shadow(player);
            else
                vehicle_draw_body_shadow(player);
        }
        else if ((sint32)distance < vehicle_detail_pool.simple_wheel_distance_squared)
        {
            vehicle_draw_simple_wheels(player);
            if (vehicle_motion[player].recovery_mode)
                vehicle_draw_ground_shadow(player);
            else
                vehicle_draw_body_shadow(player);
        }
    }
    car_matrix(&vehicle_orientation[player].transform);
    vehicle_emit_damage_effects(player);
    if (vehicle_damage[player].flags & 1)
        vehicle_emit_destruction(player);
    return 0;
}

uint32 vehicle_draw_active(void)
{
    FUNCTION_MARKER(0x80017C9C, "SLUS_009.69");
    uint32 count = race_config.vehicle_count, index = 0;
    if ((sint32)count <= 0)
        return count;
    do
    {
        uint8 kind = race_flow.control_kind[index];
        if (kind < 2)
            vehicle_draw_local(index);
        else if (kind == 2)
            vehicle_draw_ai(index);
        count = race_config.vehicle_count;
        ++index;
    } while ((sint32)index < (sint32)count);
    return 0;
}

uint32 vehicle_deactivate_hidden_effects(void)
{
    FUNCTION_MARKER(0x80017D80, "SLUS_009.69");
    uint32 count = race_config.vehicle_count, index = 0, part;
    if ((sint32)count <= 0)
        return count;
    do
    {
        if (!vehicle_appearance[index].visible && vehicle_appearance[index].effects_active)
        {
            vehicle_appearance[index].effects_active = 0;
            for (part = 0; part < 5; ++part)
            {
                RACE_EFFECT *effect = race_effects.following[index][part];
                if (effect)
                    effect->kind = 0;
            }
        }
        count = race_config.vehicle_count;
        ++index;
    } while ((sint32)index < (sint32)count);
    return 0;
}

uint32 vehicle_assign_detail_models(void)
{
    FUNCTION_MARKER(0x80017E68, "SLUS_009.69");
    uint32 distances[16], count = race_config.vehicle_count, index, cursor, limit, slot = 0;
    uint32 x = geometry.camera_rot.t[0] >> 8;
    uint32 y = geometry.camera_rot.t[1] >> 8;
    uint32 z = geometry.camera_rot.t[2] >> 8;
    if (count == 1)
        return 1;
    XASSERT(count <= 16);
    for (index = 0; (sint32)index < (sint32)count; ++index)
    {
        uint32 player = vehicle_detail_pool.order[index];
        uint32 dx = ((sint16)((uint32)vehicle_position[player].x >> 16)) - x;
        uint32 dy = ((sint16)((uint32)vehicle_position[player].y >> 16)) - y;
        uint32 dz = ((sint16)((uint32)vehicle_position[player].z >> 16)) - z;
        distances[index] = race_flow.control_kind[player] == 2 ? dx * dx + dy * dy + dz * dz : 0x7FFFFFFF;
    }
    limit = count - 1;
    for (;;)
    {
        uint32 changed = 0;
        for (cursor = 0; (sint32)cursor < (sint32)limit; ++cursor)
        {
            if ((sint32)distances[cursor + 1] < (sint32)distances[cursor])
            {
                uint32 temporary = distances[cursor];
                distances[cursor] = distances[cursor + 1];
                distances[cursor + 1] = temporary;
                temporary = vehicle_detail_pool.order[cursor + 1];
                vehicle_detail_pool.order[cursor + 1] = vehicle_detail_pool.order[cursor];
                vehicle_detail_pool.order[cursor] = temporary;
                changed = 1;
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
            vehicle_detail_pool.occupant[appearance->detail_slot] = 255;
            memset(models->panel, 0, sizeof(models->panel));
            appearance->detailed = 0;
            models->current = models->base;
        }
    }
    count = vehicle_detail_pool.count;
    if ((sint32)count <= 0)
        return count;
    for (index = 0; (sint32)index < (sint32)vehicle_detail_pool.count; ++index)
    {
        uint32 player = vehicle_detail_pool.order[index];
        VEHICLE_APPEARANCE *appearance = &vehicle_appearance[player];
        VEHICLE_MODELS *models = &vehicle_models[player];
        if (!appearance->detailed)
        {
            while (slot < vehicle_detail_pool.count && vehicle_detail_pool.occupant[slot] != 255)
            {
                ++slot;
            }
            XASSERT(slot < vehicle_detail_pool.count);
            models->current = vehicle_detail_pool.detailed[slot];
            models->panel[1] = vehicle_detail_pool.panels[1][slot];
            models->panel[0] = vehicle_detail_pool.panels[0][slot];
            appearance->detailed = 1;
            appearance->detail_slot = vehicle_detail_pool.occupant[slot];
            vehicle_detail_pool.occupant[slot] = (uint8)player;
            vehicle_update_materials(player, 23);
            appearance->detail_slot = (uint8)slot;
        }
    }
    return 0;
}
