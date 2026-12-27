#include "game.h"
#include <stdio.h>
#include <string.h>

static uint32 detach_half(uint32 value)
{
    return (uint32)((sint32)(value + (value >> 31)) >> 1);
}

static uint32 detach_quotient(uint32 value)
{
    if (!value)
        xport_mips_break(7);
    return (uint32)(0x1000000 / (sint32)value);
}

DEBRIS_PART debris_parts[DEBRIS_CAPACITY];
uint32 debris_serial;

static const uint8 debris_surface_friction[32] = {63, 63, 63, 63, 63, 31, 31, 31, 31, 127, 127, 31, 0, 0, 0, 0, 63, 63, 63, 63, 127, 127, 127, 31, 31, 31, 0, 0, 0, 0, 0, 0};

void debris_init(void)
{
    FUNCTION_MARKER(0x8008C058, "GAME.BIN");
    memset(debris_parts, 0, sizeof(debris_parts));
}

static DEBRIS_PART *debris_acquire(void)
{
    FUNCTION_MARKER(0x8008F894, "GAME.BIN");
    uint32 index;
    for (index = 0; index < DEBRIS_CAPACITY; ++index)
    {
        DEBRIS_PART *part = &debris_parts[index];
        if (part->state != DEBRIS_FREE)
            continue;
        /* clear wall friction and stop flag on reuse as in the alternate constructor */
        memset(part, 0, sizeof(*part));
        part->state = DEBRIS_RESERVED;
        return part;
    }
    return NULL;
}

static void debris_release(DEBRIS_PART *part)
{
    FUNCTION_MARKER(0x8008F924, "GAME.BIN");
    if (part->model.data)
        resource_heap_release(part->model.data);
    memset(&part->model, 0, sizeof(part->model));
    part->state = DEBRIS_FREE;
}

void debris_update(void)
{
    FUNCTION_MARKER(0x8008F6F8, "GAME.BIN");
    uint32 i;
    for (i = 0; i < DEBRIS_CAPACITY; ++i)
    {
        DEBRIS_PART *part = &debris_parts[i];
        if (part->state == DEBRIS_ACTIVE)
            debris_update_part(part);
        else if (part->state == DEBRIS_EXPIRED)
            debris_release(part);
    }
}

/* Original 3621C retains its GTE leading-zero scaling and dot-product state */
static uint32 detach_dot(const sint16 normal[3], const VECTOR *position)
{
    uint32 component[3], leading[3], minimum, result, index;
    sint32 shift;
    component[0] = position->vx;
    component[1] = position->vy;
    component[2] = position->vz;
    for (index = 0; index < 3; ++index)
    {
        xport_gte_write_data(30, component[index]);
        leading[index] = xport_gte_read_data(31);
    }
    minimum = leading[0] < leading[1] ? leading[0] : leading[1];
    if (leading[2] < minimum)
        minimum = leading[2];
    shift = (sint32)minimum - 17;
    if (shift < 0)
    {
        component[0] = (sint32)component[0] >> ((0u - shift) & 31);
        component[1] = (sint32)component[1] >> ((0u - shift) & 31);
        component[2] = (sint32)component[2] >> ((0u - shift) & 31);
    }
    xport_gte_write_control(0, (uint16)normal[0] | (uint32)(uint16)normal[1] << 16);
    xport_gte_write_control(1, (uint16)normal[2]);
    for (index = 0; index < 3; ++index)
    {
        xport_gte_write_data(9 + index, component[index]);
    }
    xport_gte_execute(0x49E012);
    result = xport_gte_read_data(25);
    if (shift < 0)
        result <<= (0u - shift) & 31;
    return result;
}

void debris_update_ground(DEBRIS_PART *part, const sint32 *position, uint32 force)
{
    FUNCTION_MARKER(0x8008ED9C, "GAME.BIN");
    TRACK_LOCATION state = {0};
    uint16 previous = part->section, section_word;
    const TRACK_SECTION *section;
    const TRACK_VERTEX *first, *second;
    uint32 lane = part->lane, type, count, value;
    VECTOR edge = {0}, plane = {0};
    SVECTOR normal = {0};
    if (race_config.track_kind)
    {
        part->ground.distance = track_surface(NULL, position, part->ground.normal.component, 1);
        part->ground.normal.x = (sint16)-part->ground.normal.x;
        part->ground.normal.y = (sint16)-part->ground.normal.y;
        part->ground.normal.z = (sint16)-part->ground.normal.z;
        part->ground.can_stop = 1;
        part->has_wall = 0;
        part->ground.friction = (sint16)((uint32)debris_surface_friction[0] << 4);
        return;
    }
    state.section = (sint16)previous;
    state.lane = (uint8)lane;
    track_find(&state, position);
    section_word = state.section;
    if ((section_word == previous || state.lane == lane) && !force)
        return;
    /* Original stores the previous section while computing from the local update */
    part->section = previous;
    part->lane = (uint8)lane;
    part->ground.distance = track_surface(&state, position, part->ground.normal.component, 1);
    part->ground.normal.x = (sint16)-part->ground.normal.x;
    part->ground.normal.y = (sint16)-part->ground.normal.y;
    part->ground.normal.z = (sint16)-part->ground.normal.z;
    value = track_surface_type(&state);
    part->ground.can_stop = 1;
    part->ground.friction = (sint16)((uint32)debris_surface_friction[value] << 4);
    section = track_section((uint32)(sint16)section_word);
    if (!state.lane)
    {
        part->has_wall = 1;
        first = track_vertex(section->second_vertex);
        second = track_vertex(section->first_vertex);
    }
    else
    {
        count = section->lanes & 15;
        if (state.lane < (sint32)(count - 1))
        {
            part->has_wall = 0;
            return;
        }
        part->has_wall = 1;
        type = section->type;
        first = track_vertex(section->first_vertex + count + track_edge_rules[type].outer_first_bias);
        second = track_vertex(section->second_vertex + count + track_edge_rules[type].outer_second_bias);
    }
    edge.vx = (uint32)second->coord[2] - (uint32)first->coord[2];
    edge.vz = (uint32)first->coord[0] - (uint32)second->coord[0];
    vector_normalize_short(&edge, &normal);
    memcpy(part->wall.normal.component, &normal, sizeof(part->wall.normal.component));
    plane.vx = (uint32)first->coord[0] + section->origin[0];
    plane.vy = (uint32)first->coord[1] + section->origin[1];
    plane.vz = (uint32)first->coord[2] + section->origin[2];
    part->wall.distance = detach_dot(part->wall.normal.component, &plane) << 8;
}

static void detach_cross(const SVECTOR *first, const SVECTOR *second, SVECTOR *output)
{
    uint32 left[3] = {(uint16)first->vx, (uint16)first->vy, (uint16)first->vz};
    uint32 right[3] = {(uint32)second->vx, (uint32)second->vy, (uint32)second->vz};
    uint32 index;
    for (index = 0; index < 3; ++index)
    {
        xport_gte_write_control(index * 2, left[index]);
    }
    for (index = 0; index < 3; ++index)
    {
        xport_gte_write_data(index + 9, right[index]);
    }
    xport_gte_execute(0x178000C);
    output->vx = (sint16)xport_gte_read_data(25);
    output->vy = (sint16)xport_gte_read_data(26);
    output->vz = (sint16)xport_gte_read_data(27);
}

static void detach_square(sint16 vector[3])
{
    uint32 input[3] = {(uint32)vector[0], (uint32)vector[1], (uint32)vector[2]};
    uint32 index;
    for (index = 0; index < 3; ++index)
    {
        xport_gte_write_data(index + 9, input[index]);
    }
    xport_gte_execute(0xA80428);
    for (index = 0; index < 3; ++index)
    {
        vector[index] = (sint16)xport_gte_read_data(25 + index);
    }
}

void vehicle_detach_panel(uint32 player, uint32 side)
{
    FUNCTION_MARKER(0x80034C74, "SLUS_009.69");
    uint32 part = side ? 0 : 1;
    const VEHICLE_PANEL *panel = &vehicle_damage[player].panels[side ? 0 : 1];
    DEBRIS_PART *detached = debris_acquire();
    uint32 bytes, index;
    uint8 *buffer;
    MODEL_MESH previous;
    uint32 angle, radius, s, c, component, half_z, half_x, sum, reciprocal_z, reciprocal_sum, reciprocal_x;
    SVECTOR arm = {0}, offset = {0}, product = {0};
    const SVECTOR *hinge;
    const CAR_PART_SPEC *specification;
    sint16 quaternion[4];
    VECTOR transformed = {0};
    if (!detached)
        return;
    bytes = vehicle_models[0].panel[part].bytes;
    buffer = resource_heap_alloc(bytes);
    if (!buffer)
    {
        debris_release(detached);
        return;
    }
    detached->model.data = buffer;
    detached->model.bytes = bytes;
    memcpy(detached->model.data, vehicle_models[0].panel[part].data, bytes);
    previous = vehicle_models[player].panel[part];
    specification = car_part_specs + part;
    vehicle_models[player].panel[part] = detached->model;
    vehicle_update_materials(player, side ? 2 : 4);
    vehicle_models[player].panel[part] = previous;
    angle = specification->rest_angle - panel->angle;
    radius = specification->depth;
    if (side)
        radius = 0 - radius;
    radius = detach_half(radius);
    s = rsin((sint32)angle);
    c = rcos((sint32)angle);
    arm.vy = (sint16)((sint32)(s * radius) >> 12);
    arm.vz = (sint16)((sint32)(c * radius) >> 12);
    hinge = car_part_geometry.hinge + (side ? 0 : 1);
    offset.vx = hinge->vx;
    offset.vy = (sint16)((uint16)hinge->vy + ((sint32)(s * radius) >> 12));
    offset.vz = (sint16)((uint16)hinge->vz + ((sint32)(c * radius) >> 12));
    ApplyMatrix(&vehicle_orientation[player].transform, &offset, &transformed);
    detached->motion.position.x = (uint32)vehicle_position[player].x + ((uint32)transformed.vx << 8);
    detached->motion.position.y = (uint32)vehicle_position[player].y + ((uint32)transformed.vy << 8);
    detached->motion.position.z = (uint32)vehicle_position[player].z + ((uint32)transformed.vz << 8);
    component = panel->velocity;
    if (side)
        component = 0 - component;
    detached->motion.angular.pad = 0;
    detached->motion.angular.vx = (sint16)(component << 6);
    detached->motion.angular.vy = (sint16)(randPSX() & 511);
    detached->motion.angular.vz = (sint16)(randPSX() & 511);
    angle = (sint32)angle >> 1;
    quaternion[3] = (sint16)rcos((sint32)angle);
    quaternion[0] = (sint16)rsin((sint32)angle);
    quaternion[2] = quaternion[1] = 0;
    quaternion_multiply(quaternion, vehicle_orientation[player].quaternion.component, detached->motion.orientation.component);
    detach_cross(&arm, &detached->motion.angular, &product);
    for (index = 0; index < 3; ++index)
    {
        component = (uint32)(index == 0 ? product.vx : index == 1 ? product.vy : product.vz) << 8;
        if ((sint32)component < 0)
            component += 3;
        detached->motion.velocity.component[index] = (uint32)vehicle_velocity[player].component[index] + (uint32)((sint32)component >> 2);
    }
    component = detached->motion.velocity.y;
    if ((sint32)component < 0)
        detached->motion.velocity.y = 0 - component;
    detached->extent.bits[0] = specification->half_width;
    detached->extent.bits[1] = detach_half(specification->height);
    detached->extent.bits[2] = detach_half(specification->depth);
    detached->inertia[0] = (sint16)(detached->extent.bits[0] << 5);
    detached->inertia[1] = (sint16)(detached->extent.bits[1] << 5);
    detached->inertia[2] = (sint16)(detached->extent.bits[2] << 5);
    detach_square(detached->inertia);
    half_z = detach_half(detached->inertia[2]);
    reciprocal_z = detach_quotient(half_z);
    detached->inertia[0] = (sint16)detach_half(detached->inertia[0]);
    half_x = detached->inertia[0];
    sum = half_z + half_x;
    reciprocal_sum = detach_quotient(sum);
    reciprocal_x = detach_quotient(half_x);
    detached->inertia[2] = (sint16)half_z;
    detached->inertia[0] = (sint16)half_z;
    detached->inertia[2] = (sint16)half_x;
    detached->inertia[1] = (sint16)detach_half(detached->inertia[1]);
    detached->inertia[1] = (sint16)sum;
    detached->inverse_inertia[0] = (sint16)reciprocal_z;
    detached->inverse_inertia[1] = (sint16)reciprocal_sum;
    detached->inverse_inertia[2] = (sint16)reciprocal_x;
    detached->radius = ((const MODEL_HEADER *)detached->model.data)->radius;
    detached->section = vehicle_track[player].section;
    detached->lane = vehicle_track[player].lane;
    debris_update_ground(detached, detached->motion.position.component, 1);
    detached->state = DEBRIS_ACTIVE;
    detached->shape = 0;
    detached->ground_contacts = 0;
    detached->ground.can_stop = 0;
    detached->ground.friction = 0;
    detached->serial = (uint8)++debris_serial;
    detached->player = (uint8)player;
    detached->side = (uint8)side;
}
