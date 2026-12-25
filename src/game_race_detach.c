#include "draft_signatures.h"
#include <stdio.h>
#include <string.h>


extern void sub_80035458(const sint16 *first, const sint16 *second, sint16 *output);
extern sint32 draft_agent3_missing_8004388C(uint32 angle);
extern sint32 draft_agent3_missing_800437EC(uint32 angle);

static uint32 detach_half(uint32 value)
{
    return (uint32)((sint32)(value + (value >> 31)) >> 1);
}

static uint32 detach_quotient(uint32 value)
{
    if (!value)
        xport_mips_break(7u);
    return (uint32)(0x1000000 / (sint32)value);
}

DEBRIS_PART debris_parts[DEBRIS_CAPACITY];
uint32 debris_serial;

static const uint8 debris_surface_friction[32] = {
    63, 63, 63, 63, 63, 31, 31, 31, 31, 127, 127, 31, 0, 0, 0, 0,
    63, 63, 63, 63, 127, 127, 127, 31, 31, 31, 0, 0, 0, 0, 0, 0
};

void debris_init(void)
{
    FUNCTION_MARKER(0x8008C058u, "GAME.BIN");
    memset(debris_parts, 0, sizeof(debris_parts));
}

static DEBRIS_PART *debris_acquire(void)
{
    FUNCTION_MARKER(0x8008F894u, "GAME.BIN");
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
    FUNCTION_MARKER(0x8008F924u, "GAME.BIN");
    if (part->allocation_guest)
        resource_heap_release_guest(part->allocation_guest);
    part->allocation_guest = 0u;
    memset(&part->model, 0, sizeof(part->model));
    part->state = DEBRIS_FREE;
}

void debris_update(void)
{
    FUNCTION_MARKER(0x8008F6F8u, "GAME.BIN");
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
    component[0] = (uint32)position->vx;
    component[1] = (uint32)position->vy;
    component[2] = (uint32)position->vz;
    for (index = 0; index < 3; ++index)
    {
        xport_gte_write_data(30u, component[index]);
        leading[index] = xport_gte_read_data(31u);
    }
    minimum = leading[0] < leading[1] ? leading[0] : leading[1];
    if (leading[2] < minimum)
        minimum = leading[2];
    shift = (sint32)minimum - 17;
    if (shift < 0)
        for (index = 0; index < 3; ++index)
        {
            component[index] = (uint32)((sint32)component[index] >> ((0u - (uint32)shift) & 31u));
        }
    xport_gte_write_control(0u, (uint16)normal[0] | ((uint32)(uint16)normal[1] << 16));
    xport_gte_write_control(1u, (uint16)normal[2]);
    for (index = 0; index < 3; ++index)
    {
        xport_gte_write_data(9u + index, component[index]);
    }
    xport_gte_execute(0x49E012u);
    result = xport_gte_read_data(25u);
    if (shift < 0)
        result <<= (0u - (uint32)shift) & 31u;
    return result;
}

void debris_update_ground(DEBRIS_PART *part, const sint32 *position, uint32 force)
{
    FUNCTION_MARKER(0x8008ED9Cu, "GAME.BIN");
    TRACK_LOCATION state = {0};
    uint16 previous = part->section, section_word;
    const TRACK_SECTION *section;
    const TRACK_VERTEX *first, *second;
    uint32 lane = part->lane, type, count, value;
    VECTOR edge = {0}, plane = {0};
    SVECTOR normal = {0};
    if (race_config.track_kind)
    {
        part->ground.distance = track_surface(NULL, position, part->ground.normal, 1u);
        part->ground.normal[0] = (sint16)-part->ground.normal[0];
        part->ground.normal[1] = (sint16)-part->ground.normal[1];
        part->ground.normal[2] = (sint16)-part->ground.normal[2];
        part->ground.can_stop = 1;
        part->has_wall = 0;
        part->ground.friction = (sint16)((uint32)debris_surface_friction[0] << 4);
        return;
    }
    state.section = (sint16)previous;
    state.lane = (uint8)lane;
    track_find(&state, position);
    section_word = (uint16)state.section;
    if ((section_word == previous || state.lane == lane) && !force)
        return;
    /* Original stores the previous section while computing from the local update */
    part->section = previous;
    part->lane = (uint8)lane;
    part->ground.distance = track_surface(&state, position, part->ground.normal, 1u);
    part->ground.normal[0] = (sint16)-part->ground.normal[0];
    part->ground.normal[1] = (sint16)-part->ground.normal[1];
    part->ground.normal[2] = (sint16)-part->ground.normal[2];
    value = track_surface_type(&state);
    part->ground.can_stop = 1;
    part->ground.friction = (sint16)((uint32)debris_surface_friction[value] << 4);
    section = track_section((uint32)(sint32)(sint16)section_word);
    if (!state.lane)
    {
        part->has_wall = 1;
        first = track_vertex((uint32)section->second_vertex);
        second = track_vertex((uint32)section->first_vertex);
    }
    else
    {
        count = section->lanes & 15u;
        if ((sint32)state.lane < (sint32)(count - 1u))
        {
            part->has_wall = 0;
            return;
        }
        part->has_wall = 1;
        type = section->type;
        first = track_vertex(((uint32)section->first_vertex + count + (uint32)(sint32)track_edge_rules[type].outer_first_bias));
        second = track_vertex(((uint32)section->second_vertex + count + (uint32)(sint32)track_edge_rules[type].outer_second_bias));
    }
    edge.vx = (sint32)((uint32)second->coord[2] - (uint32)first->coord[2]);
    edge.vz = (sint32)((uint32)first->coord[0] - (uint32)second->coord[0]);
    vector_normalize_short(&edge, &normal);
    memcpy(part->wall.normal, &normal, sizeof(part->wall.normal));
    plane.vx = (sint32)((uint32)first->coord[0] + section->origin[0]);
    plane.vy = (sint32)((uint32)first->coord[1] + section->origin[1]);
    plane.vz = (sint32)((uint32)first->coord[2] + section->origin[2]);
    part->wall.distance = detach_dot(part->wall.normal, &plane) << 8;
}

static void detach_cross(const SVECTOR *first, const SVECTOR *second, SVECTOR *output)
{
    uint32 left[3] = {(uint16)first->vx, (uint16)first->vy, (uint16)first->vz};
    uint32 right[3] = {(uint32)(sint32)second->vx, (uint32)(sint32)second->vy, (uint32)(sint32)second->vz};
    uint32 index;
    for (index = 0; index < 3; ++index)
    {
        xport_gte_write_control(index * 2u, left[index]);
    }
    for (index = 0; index < 3; ++index)
    {
        xport_gte_write_data(index + 9u, right[index]);
    }
    xport_gte_execute(0x178000Cu);
    output->vx = (sint16)xport_gte_read_data(25u);
    output->vy = (sint16)xport_gte_read_data(26u);
    output->vz = (sint16)xport_gte_read_data(27u);
}

static void detach_square(sint16 vector[3])
{
    uint32 input[3] = {(uint32)(sint32)vector[0], (uint32)(sint32)vector[1], (uint32)(sint32)vector[2]};
    uint32 index;
    for (index = 0; index < 3; ++index)
    {
        xport_gte_write_data(index + 9u, input[index]);
    }
    xport_gte_execute(0xA80428u);
    for (index = 0; index < 3; ++index)
    {
        vector[index] = (sint16)xport_gte_read_data(25u + index);
    }
}

void vehicle_detach_panel(uint32 player, uint32 side)
{
    FUNCTION_MARKER(0x80034C74u, "SLUS_009.69");
    uint32 part = side ? 0u : 1u;
    const VEHICLE_PANEL *panel = &vehicle_damage[player].panels[side ? 0u : 1u];
    DEBRIS_PART *detached = debris_acquire();
    uint32 bytes, buffer, index;
    MODEL_MESH previous;
    uint32 angle, radius, sine, cosine, component, half_z, half_x, sum, reciprocal_z, reciprocal_sum, reciprocal_x;
    SVECTOR arm = {0}, offset = {0}, product = {0};
    const SVECTOR *hinge;
    const CAR_PART_SPEC *specification;
    sint16 quaternion[4];
    VECTOR transformed = {0};
    if (!detached)
        return;
    bytes = vehicle_models[0].panel[part].bytes;
    buffer = resource_heap_alloc_guest(bytes);
    if (!buffer)
    {
        debris_release(detached);
        return;
    }
    detached->allocation_guest = buffer;
    detached->model.data = psx_addr(buffer, bytes);
    detached->model.bytes = bytes;
    memcpy(detached->model.data, vehicle_models[0].panel[part].data, bytes);
    previous = vehicle_models[player].panel[part];
    specification = car_part_specs + part;
    vehicle_models[player].panel[part] = detached->model;
    vehicle_update_materials(player, side ? 2u : 4u);
    vehicle_models[player].panel[part] = previous;
    angle = (uint32)((sint32)specification->rest_angle) - (uint32)(sint32)panel->angle;
    radius = (uint32)((sint32)specification->depth);
    if (side)
        radius = 0u - radius;
    radius = detach_half(radius);
    sine = (uint32)draft_agent3_missing_8004388C(angle);
    cosine = (uint32)draft_agent3_missing_800437EC(angle);
    arm.vy = (sint16)((sint32)(sine * radius) >> 12);
    arm.vz = (sint16)((sint32)(cosine * radius) >> 12);
    hinge = car_part_geometry.hinge + (side ? 0u : 1u);
    offset.vx = hinge->vx;
    offset.vy = (sint16)((uint16)hinge->vy + ((sint32)(sine * radius) >> 12));
    offset.vz = (sint16)((uint16)hinge->vz + ((sint32)(cosine * radius) >> 12));
    ApplyMatrix(&vehicle_orientation[player].transform, &offset, &transformed);
    detached->motion.position[0] = (sint32)((uint32)vehicle_position[player][0] + ((uint32)transformed.vx << 8));
    detached->motion.position[1] = (sint32)((uint32)vehicle_position[player][1] + ((uint32)transformed.vy << 8));
    detached->motion.position[2] = (sint32)((uint32)vehicle_position[player][2] + ((uint32)transformed.vz << 8));
    component = (uint32)(sint32)panel->velocity;
    if (side)
        component = 0u - component;
    detached->motion.angular.pad = 0;
    detached->motion.angular.vx = (sint16)(component << 6);
    detached->motion.angular.vy = (sint16)((uint32)randPSX() & 511u);
    detached->motion.angular.vz = (sint16)((uint32)randPSX() & 511u);
    angle = (uint32)((sint32)angle >> 1);
    quaternion[3] = (sint16)draft_agent3_missing_800437EC(angle);
    quaternion[0] = (sint16)draft_agent3_missing_8004388C(angle);
    quaternion[2] = quaternion[1] = 0;
    sub_80035458(quaternion, vehicle_orientation[player].quaternion, detached->motion.orientation);
    detach_cross(&arm, &detached->motion.angular, &product);
    for (index = 0; index < 3; ++index)
    {
        component = (uint32)(sint32)(index == 0 ? product.vx : index == 1 ? product.vy : product.vz) << 8;
        if ((sint32)component < 0)
            component += 3u;
        detached->motion.velocity[index] = (sint32)((uint32)vehicle_velocity[player][index] + (uint32)((sint32)component >> 2));
    }
    component = (uint32)detached->motion.velocity[1];
    if ((sint32)component < 0)
        detached->motion.velocity[1] = (sint32)(0u - component);
    detached->extent[0] = (uint32)((sint32)specification->half_width);
    detached->extent[1] = detach_half((uint32)((sint32)specification->height));
    detached->extent[2] = detach_half((uint32)((sint32)specification->depth));
    detached->inertia[0] = (sint16)(detached->extent[0] << 5);
    detached->inertia[1] = (sint16)(detached->extent[1] << 5);
    detached->inertia[2] = (sint16)(detached->extent[2] << 5);
    detach_square(detached->inertia);
    half_z = detach_half((uint32)(sint32)detached->inertia[2]);
    reciprocal_z = detach_quotient(half_z);
    detached->inertia[0] = (sint16)detach_half((uint32)(sint32)detached->inertia[0]);
    half_x = (uint32)(sint32)detached->inertia[0];
    sum = half_z + half_x;
    reciprocal_sum = detach_quotient(sum);
    reciprocal_x = detach_quotient(half_x);
    detached->inertia[2] = (sint16)half_z;
    detached->inertia[0] = (sint16)half_z;
    detached->inertia[2] = (sint16)half_x;
    detached->inertia[1] = (sint16)detach_half((uint32)(sint32)detached->inertia[1]);
    detached->inertia[1] = (sint16)sum;
    detached->inverse_inertia[0] = (sint16)reciprocal_z;
    detached->inverse_inertia[1] = (sint16)reciprocal_sum;
    detached->inverse_inertia[2] = (sint16)reciprocal_x;
    detached->radius = ((const MODEL_HEADER *)detached->model.data)->radius;
    detached->section = (uint16)vehicle_track[player].section;
    detached->lane = vehicle_track[player].lane;
    debris_update_ground(detached, detached->motion.position, 1u);
    detached->state = DEBRIS_ACTIVE;
    detached->shape = 0;
    detached->ground_contacts = 0;
    detached->ground.can_stop = 0;
    detached->ground.friction = 0;
    detached->serial = (uint8)++debris_serial;
    detached->player = (uint8)player;
    detached->side = (uint8)side;
}
