#include "game.h"
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>

typedef struct PairObjectContact
{
    sint16 x, z, offset_x, offset_z;
} PairObjectContact;

static sint32 po_add(sint32 a, sint32 b)
{
    return (sint32)((uint32)a + (uint32)b);
}

static sint32 po_sub(sint32 a, sint32 b)
{
    return (sint32)((uint32)a - (uint32)b);
}

static sint32 po_step(sint32 value, sint32 scale)
{
    sint32 product = (uint32)(value / 2) * (uint32)scale;
    return product < 0 ? po_add(product, 255) >> 8 : product >> 8;
}

static sint32 po_product(sint32 first, sint32 second)
{
    return (sint32)((uint32)first * (uint32)second);
}

static uint32 po_contact(PairObjectContact *contact, sint32 x, sint32 z, sint32 center_x, sint32 center_z, sint32 width, sint32 front, sint32 back, uint32 bit)
{
    if (x > width || x < po_sub(0, width) || z > front || z < back)
        return 0;
    contact->offset_x = (sint16)po_sub(x, center_x);
    contact->x = (sint16)x;
    contact->z = (sint16)z;
    contact->offset_z = (sint16)po_sub(z, center_z);
    return bit;
}

static uint32 po_geometry(const SCENE_OBJECT *entry, const VECTOR positions[2], const sint32 angles[2], PairObjectContact contacts[8])
{
    uint32 mask = 0, index;
    sint32 relative = (sint32)((uint32)po_sub(angles[0], angles[1]) << 8) >> 16;
    sint32 c = rcos(relative);
    sint32 s = rsin(relative);
    sint32 player_cosine = rcos((angles[0] >> 8));
    sint32 player_sine = rsin((angles[0] >> 8));
    sint32 object_cosine = rcos((angles[1] >> 8));
    sint32 object_sine = rsin((angles[1] >> 8));
    sint32 dx = po_sub(positions[1].vx, positions[0].vx) >> 8;
    sint32 dz = po_sub(positions[1].vz, positions[0].vz) >> 8;
    sint32 player_width = vehicle_collision_points[1].vx, player_front = vehicle_collision_points[0].vz, player_back = vehicle_collision_points[2].vz;
    sint32 object_width = entry->corners[1].vx, object_front = entry->corners[0].vz, object_back = entry->corners[2].vz;
    sint32 width_cosine, width_sine, front_cosine, front_sine, back_cosine, back_sine, center_x, center_z;
    sint32 x[4], z[4];
    width_cosine = po_product(c, object_width) >> 12;
    width_sine = po_product(s, object_width) >> 12;
    front_cosine = po_product(c, object_front) >> 12;
    front_sine = po_product(s, object_front) >> 12;
    back_cosine = po_product(c, po_sub(0, object_back)) >> 12;
    back_sine = po_product(s, po_sub(0, object_back)) >> 12;
    center_x = po_sub(po_product(dx, player_cosine), po_product(dz, player_sine)) >> 12;
    center_z = po_add(po_product(dx, player_sine), po_product(dz, player_cosine)) >> 12;
    x[0] = po_sub(po_sub(0, width_cosine), front_sine);
    x[1] = po_sub(width_cosine, front_sine);
    x[2] = po_sub(back_sine, width_cosine);
    x[3] = po_add(width_cosine, back_sine);
    z[0] = po_sub(front_cosine, width_sine);
    z[1] = po_add(width_sine, front_cosine);
    z[2] = po_sub(po_sub(0, width_sine), back_cosine);
    z[3] = po_sub(width_sine, back_cosine);
    for (index = 0; index < 4; ++index)
    {
        mask |= po_contact(&contacts[index], po_add(x[index], center_x), po_add(z[index], center_z), center_x, center_z, player_width, player_front, player_back, 1 << index);
    }
    if (!mask)
        mask = po_contact(&contacts[3], center_x, center_z, center_x, center_z, player_width, player_front, player_back, 8);
    width_cosine = po_product(c, player_width) >> 12;
    width_sine = po_product(po_sub(0, s), player_width) >> 12;
    front_cosine = po_product(c, player_front) >> 12;
    front_sine = po_product(po_sub(0, s), player_front) >> 12;
    back_cosine = po_product(c, po_sub(0, player_back)) >> 12;
    back_sine = po_product(po_sub(0, s), po_sub(0, player_back)) >> 12;
    center_x = po_add(po_product(po_sub(0, dx), object_cosine), po_product(dz, object_sine)) >> 12;
    center_z = po_sub(po_product(po_sub(0, dx), object_sine), po_product(dz, object_cosine)) >> 12;
    x[0] = po_sub(po_sub(0, width_cosine), front_sine);
    x[1] = po_sub(width_cosine, front_sine);
    x[2] = po_sub(back_sine, width_cosine);
    x[3] = po_add(width_cosine, back_sine);
    z[0] = po_sub(front_cosine, width_sine);
    z[1] = po_add(width_sine, front_cosine);
    z[2] = po_sub(po_sub(0, width_sine), back_cosine);
    z[3] = po_sub(width_sine, back_cosine);
    for (index = 0; index < 4; ++index)
    {
        mask |= po_contact(&contacts[index + 4], po_add(x[index], center_x), po_add(z[index], center_z), center_x, center_z, object_width, object_front, object_back, 16 << index);
    }
    if (!mask)
        mask = po_contact(&contacts[7], center_x, center_z, center_x, center_z, object_width, object_front, object_back, 128);
    return mask;
}

static sint32 po_abs(sint32 value)
{
    return value < 0 ? po_sub(0, value) : value;
}

static sint32 po_div(sint32 value, sint32 divisor)
{
    if (!divisor)
        xport_mips_break(7);
    if (value == INT_MIN && divisor == -1)
        xport_mips_break(6);
    return value / divisor;
}

static sint32 po_magic(sint32 value, sint32 constant, uint32 shift)
{
    return po_sub(((sint32)(((sint64)value * constant) >> 32)) >> shift, value >> 31);
}

static sint32 po_random(uint32 divisor)
{
    uint32 value = vehicle_random(0);
    if (!divisor)
        xport_mips_break(7);
    return (sint32)(value % divisor);
}

static void po_integrate(sint32 *position, const sint32 *velocity, sint32 scale, sint32 tick, sint32 direction)
{
    sint32 value = po_product(po_product(scale, *velocity) / 256, tick) / 256;
    *position = direction < 0 ? po_sub(*position, value) : po_add(*position, value);
}

static void po_response(uint32 object_first, uint32 player, SCENE_OBJECT *entry, const PairObjectContact *contact, sint32 angle, sint32 fraction)
{
    uint32 index, axis, component;
    sint32 *angular_address[2], *rotation_address[2];
    sint32 *position[2];
    sint32 *velocity_address[2];
    sint32 angular[2], velocity[2][2], mass[2], c, s, value, other, width, front, back;
    sint32 point[2][2], move_x, move_z, object_mass, player_mass, inertia, denominator, coefficient;
    sint32 impulse, magnitude, scale, tick, angular_delta[2], limit, offset;
    position[0] = object_first ? entry->position.component : vehicle_position[player].component;
    position[1] = object_first ? vehicle_position[player].component : entry->position.component;
    velocity_address[0] = object_first ? entry->velocity.component : vehicle_velocity[player].component;
    velocity_address[1] = object_first ? vehicle_velocity[player].component : entry->velocity.component;
    angular_address[0] = object_first ? &entry->angular_velocity.y : &vehicle_angular_velocity[player].y;
    angular_address[1] = object_first ? &vehicle_angular_velocity[player].y : &entry->angular_velocity.y;
    rotation_address[0] = object_first ? &entry->angles.y : &vehicle_angles[player].y;
    rotation_address[1] = object_first ? &vehicle_angles[player].y : &entry->angles.y;
    angular[0] = *angular_address[0];
    angular[1] = *angular_address[1];
    c = rcos(angle);
    s = rsin(angle);
    for (index = 0; index < 2; ++index)
    {
        value = velocity_address[index][0];
        other = velocity_address[index][2];
        velocity[index][0] = po_sub(po_product(value, c), po_product(other, s)) / 4096;
        velocity[index][1] = po_add(po_product(value, s), po_product(other, c)) / 4096;
    }
    point[0][0] = contact->x;
    point[0][1] = contact->z;
    point[1][0] = contact->offset_x;
    point[1][1] = contact->offset_z;
    width = (object_first ? entry->corners[1].vx : vehicle_collision_points[1].vx);
    front = (object_first ? entry->corners[0].vz : vehicle_collision_points[0].vz);
    back = (object_first ? entry->corners[2].vz : vehicle_collision_points[2].vz);
    value = po_abs(po_sub(width, po_abs(point[0][0])));
    other = point[0][1] > 0 ? po_abs(po_sub(front, point[0][1])) : po_abs(po_add(po_sub(0, back), point[0][1]));
    axis = value >= other;
    value = po_sub(point[0][axis], point[1][axis]);
    if (!axis)
    {
        move_x = (value > 0 ? c : po_sub(0, c)) / 2;
        move_z = (value > 0 ? po_sub(0, s) : s) / 2;
    }
    else
    {
        move_x = (value > 0 ? s : po_sub(0, s)) / 2;
        move_z = (value > 0 ? c : po_sub(0, c)) / 2;
    }
    object_mass = entry->mass;
    player_mass = vehicle_motion[player].mass;
    mass[0] = object_first ? object_mass : player_mass;
    mass[1] = object_first ? player_mass : object_mass;
    if (!object_first || object_mass)
    {
        position[0][0] = po_sub(position[0][0], move_x);
        position[0][2] = po_sub(position[0][2], move_z);
    }
    if (object_first || object_mass)
    {
        position[1][0] = po_add(position[1][0], move_x);
        position[1][2] = po_add(position[1][2], move_z);
    }
    inertia = PAIR_COLLISION_INERTIA;
    component = 1 - axis;
    denominator = po_add(po_product(po_add(inertia, po_product(point[1][component], point[1][component])), mass[0]), po_product(po_add(inertia, po_product(point[0][component], point[0][component])), mass[1]));
    coefficient = po_div((sint32)((uint32)po_product(inertia / 256, 17) << 8), denominator / 256);
    value = po_sub(po_add(velocity[1][axis], po_magic(po_product(angular[1], point[1][component]), 0x0C907DA5, 5)), velocity[0][axis]);
    value = po_sub(value, po_magic(po_product(angular[0], point[0][component]), 0x0C907DA5, 5));
    impulse = po_product(coefficient, value) / 4096;
    if ((impulse ^ po_sub(point[1][axis], point[0][axis])) < 0)
        return;
    denominator = po_magic(inertia, 0x0C907DA5, 5);
    for (index = 0; index < 2; ++index)
    {
        angular_delta[index] = po_div(po_product(po_product(impulse, point[index][component]), mass[index]), denominator);
    }
    angular[0] = axis ? po_sub(angular[0], angular_delta[0]) : po_add(angular[0], angular_delta[0]);
    angular[1] = axis ? po_add(angular[1], angular_delta[1]) : po_sub(angular[1], angular_delta[1]);
    velocity[0][axis] = po_add(velocity[0][axis], po_product(impulse, mass[0]));
    velocity[1][axis] = po_sub(velocity[1][axis], po_product(impulse, mass[1]));
    magnitude = po_abs(po_product(impulse, po_add(mass[0], mass[1])));
    scale = po_sub(256, fraction);
    tick = race_clock.step;
    for (index = 0; index < 2; ++index)
    {
        if ((object_first ? index == 0 : index == 1) && !object_mass)
            continue;
        po_integrate(position[index], velocity_address[index], scale, tick, -1);
        po_integrate(position[index] + 2, velocity_address[index] + 2, scale, tick, -1);
        if (object_first || index == 1)
        {
            po_integrate(rotation_address[index], angular_address[index], scale, tick, -1);
            *angular_address[index] = angular[index];
        }
    }
    if (!object_first)
    {
        po_integrate(&vehicle_angles[player].y, &vehicle_angular_velocity[player].y, scale, tick, -1);
        vehicle_angular_velocity[player].y = ((uint32)angular[0]);
    }
    for (index = 0; index < 2; ++index)
    {
        value = po_add(po_product(velocity[index][0], c), po_product(velocity[index][1], s)) / 4096;
        other = po_add(po_product(po_sub(0, velocity[index][0]), s), po_product(velocity[index][1], c)) / 4096;
        velocity_address[index][0] = value;
        velocity_address[index][2] = other;
    }
    for (index = 0; index < 2; ++index)
    {
        if ((object_first ? index == 0 : index == 1) && !object_mass)
            continue;
        po_integrate(position[index], velocity_address[index], scale, tick, 1);
        po_integrate(position[index] + 2, velocity_address[index] + 2, scale, tick, 1);
        if (object_first || index == 1)
            po_integrate(rotation_address[index], angular_address[index], scale, tick, 1);
    }
    if (!object_first)
        po_integrate(&vehicle_angles[player].y, &vehicle_angular_velocity[player].y, scale, tick, 1);
    if (object_first || vehicle_motion[player].owner < 16)
        vehicle_refresh_wheel_contacts(player);
    scene_integrate_object(entry);
    if (magnitude < 30001 || !object_mass)
        return;
    /* Original chooses a minimum random range of 32767 */
    limit = magnitude / 4;
    if (limit < 32767)
        limit = 32767;
    offset = po_sub(po_random(limit), limit / 2);
    entry->angular_velocity.y = po_add(entry->angular_velocity.y, offset);
    if (entry->behavior & 1)
        limit /= 16;
    else
        entry->velocity.y = po_magic(magnitude, 0x2AAAAAAB, 0);
    offset = po_sub(po_random(limit), limit / 2);
    entry->angular_velocity.x = po_add(entry->angular_velocity.x, offset);
    offset = po_sub(po_random((uint32)limit << 1), limit);
    entry->angular_velocity.z = po_add(entry->angular_velocity.z, offset);
    object_impact_effects(entry, magnitude / 2048, po_magic(vehicle_ground[player].surface_height, 0x10624DD3, 13));
}

void collision_track_object(uint32 player, uint32 bucket_object_index)
{
    FUNCTION_MARKER(0x800AD59C, "GAME.BIN");
    uint32 mask, type, i, iteration;
    VECTOR positions[2];
    sint32 angles[2], delta[2][3], fraction = 128, step = 128, scale;
    PairObjectContact contacts[8];
    sint32 distance, extent;
    if (!collision_bounds_overlap(player, bucket_object_index))
        return;
    positions[0].vx = (uint32)vehicle_position[player].x;
    positions[0].vy = (uint32)vehicle_position[player].y;
    positions[0].vz = (uint32)vehicle_position[player].z;
    SCENE_OBJECT *entry = &scene_objects[bucket_object_index - collision_grid.object_base];
    positions[1].vx = entry->position.x;
    positions[1].vy = entry->position.y;
    positions[1].vz = entry->position.z;
    distance = po_sub(positions[1].vy, positions[0].vy) >> 8;
    distance = race_sqrt(distance * (uint32)distance);
    extent = po_add(vehicle_bounds.radius, ((const MODEL_HEADER *)entry->model.data)->radius);
    if (po_sub(((sint32)(((sint64)extent * 0x55555556) >> 32)), extent >> 31) < distance)
        return;
    angles[0] = vehicle_angles[player].y;
    angles[1] = entry->angles.y;
    mask = po_geometry(entry, positions, angles, contacts);
    if (!mask)
        return;
    type = entry->kind >> 4;
    scene.hit[entry->identity] = 1;
    if (type >= 6)
    {
        sint32 velocity[3];
        MODEL_HEADER *model;
        velocity[0] = (uint32)vehicle_velocity[player].x;
        velocity[1] = po_add(vehicle_velocity[player].y, 10000);
        velocity[2] = (uint32)vehicle_velocity[player].z;
        pickup_apply(player, type, entry->position.component);
        model = (MODEL_HEADER *)entry->model.data;
        model->pos.x = entry->position.x;
        model->pos.y = entry->position.y;
        model->pos.z = entry->position.z;
        scene_emit_fragments(&entry->model, entry->rotation.component, velocity, (uint32)-500);
        if (!entry->release_ticks)
            entry->release_ticks = 4;
        object_impact_effects(entry, 32, 0);
        return;
    }
    entry->moving = 1;
    scale = race_clock.step;
    delta[0][0] = po_step(vehicle_velocity[player].x, scale);
    delta[0][1] = po_step(vehicle_velocity[player].z, scale);
    delta[1][0] = po_step(entry->velocity.x, scale);
    delta[1][1] = po_step(entry->velocity.z, scale);
    delta[0][2] = po_step(vehicle_angular_velocity[player].y, scale);
    delta[1][2] = po_step(entry->angular_velocity.y, scale);
    for (i = 0; i < 2; ++i)
    {
        positions[i].vx = po_sub(positions[i].vx, delta[i][0]);
        positions[i].vz = po_sub(positions[i].vz, delta[i][1]);
        angles[i] = po_sub(angles[i], delta[i][2]);
    }
    for (iteration = 0; iteration < 7; ++iteration)
    {
        uint32 current;
        step /= 2;
        for (i = 0; i < 2; ++i)
        {
            delta[i][0] /= 2;
            delta[i][1] /= 2;
            delta[i][2] /= 2;
        }
        current = po_geometry(entry, positions, angles, contacts);
        if (current)
        {
            fraction -= step;
            mask = current;
        }
        else
            fraction += step;
        for (i = 0; i < 2; ++i)
        {
            sint32 dx = delta[i][0], dz = delta[i][1], da = delta[i][2];
            positions[i].vx = current ? po_sub(positions[i].vx, dx) : po_add(positions[i].vx, dx);
            positions[i].vz = current ? po_sub(positions[i].vz, dz) : po_add(positions[i].vz, dz);
            angles[i] = current ? po_sub(angles[i], da) : po_add(angles[i], da);
        }
    }
    fraction -= 16;
    switch (mask)
    {
        case 1u:
        case 2u:
        case 4u:
        case 8u:
            for (i = 0; !(mask & 1u << i); ++i)
            {
            }
            po_response(0, player, entry, &contacts[i], angles[0] >> 8, fraction);
            return;
        case 16u:
        case 32u:
        case 64u:
        case 128u:
            for (i = 4; !(mask & 1u << i); ++i)
            {
            }
            po_response(1, player, entry, &contacts[i], angles[1] >> 8, fraction);
            return;
        default:
            break;
    }
    for (i = 0; i < 4; ++i)
    {
        if (mask & 1u << i)
            po_response(0, player, entry, &contacts[i], angles[0] >> 8, fraction);
    }
    for (i = 4; i < 8; ++i)
    {
        if (mask & 1u << i)
            po_response(1, player, entry, &contacts[i], angles[1] >> 8, fraction);
    }
}
