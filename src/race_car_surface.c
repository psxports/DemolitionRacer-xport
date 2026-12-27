#include <stdio.h>
#include <stdlib.h>

#include "game.h"

SURFACE_EFFECTS surface_effects;

static uint32 surface_allocate(uint32 wheel, uint32 owner, uint32 width)
{
    FUNCTION_MARKER(0x800B0F50, "GAME.BIN");
    const uint8 intensity = 26;
    uint32 combined = wheel + surface_effects.wheel_bank * 4;
    SURFACE_EMITTER *record;
    TRAIL_SEGMENT *segment;
    const uint8 *color;
    sint32 index;
    uint32 i;
    XASSERT(combined < 8);
    index = surface_find_segment();
    if (index < 0 || index >= TRAIL_CAPACITY)
        return 255;
    record = &surface_effects.emitter[combined];
    record->attachment = (uint8)wheel;
    record->owner = (uint8)owner;
    record->active = 1;
    record->segment = (uint8)index;
    record->width = (uint8)width;
    record->alpha = intensity;
    record->target_alpha = intensity;
    segment = &surface_effects.segments[index];
    for (i = 0; i < 3; ++i)
    {
        segment->position.bits[i] = vehicle_ground[owner].wheel_point[wheel].component[i];
    }
    segment->flags = 1;
    segment->age = 0;
    segment->alpha = intensity;
    color = track_surfaces[vehicle_ground[owner].surface_type].color;
    for (i = 0; i < 2; ++i)
    {
        POLY_FT4 *packet = &surface_effects.packets[index][i];
        setRGB0(packet, color[0], color[1], color[2]);
    }
    segment->previous = -2;
    segment->next = -2;
    return wheel;
}

static int surface_half(uint32 kind)
{
    return kind == 2 || kind == 5 || kind == 6 || kind == 4 || kind == 9;
}

static void surface_release(uint32 vehicle, uint32 wheel)
{
    uint32 id = vehicle_ground[vehicle].surface_emitter[wheel], emitter;
    TRAIL_SEGMENT *segment;
    SURFACE_EMITTER *record;
    if (id == 255)
        return;
    emitter = id + surface_effects.wheel_bank * 4 & 255;
    XASSERT(emitter < 8);
    record = surface_effects.emitter + emitter;
    segment = &surface_effects.segments[record->segment];
    record->active = 0;
    segment->flags = 0;
    if (segment->previous >= 0)
        surface_effects.segments[segment->previous].next = -1;
    vehicle_ground[vehicle].surface_emitter[wheel] = 255;
}

static void surface_strength(uint32 vehicle, uint32 strength, uint32 rear)
{
    uint32 wheel, begin = rear ? 2 : 0, end = rear ? 4 : 2, threshold = rear ? 10000 : 15000;
    uint32 mask = rear ? 1 : 2;
    for (wheel = begin; wheel < end; ++wheel)
    {
        uint32 emitter;
        if ((sint32)strength > (sint32)threshold)
        {
            if (vehicle_motion[vehicle].recovery_mode != 0)
                goto release;
            if ((vehicle_drive[vehicle].wheelspin_mask & mask) != 0)
                goto inactive;
            if (vehicle_ground[vehicle].airborne_mask >> wheel & 1u)
                goto inactive;
            if (rear && track_surfaces[vehicle_ground[vehicle].surface_type].trail_mode == 2)
                goto inactive;
            strength -= threshold;
            if (vehicle_ground[vehicle].surface_emitter[wheel] == 255)
                vehicle_ground[vehicle].surface_emitter[wheel] = (uint8)surface_allocate(wheel, vehicle_motion[vehicle].owner, rear ? 55 : 40);
            emitter = vehicle_ground[vehicle].surface_emitter[wheel];
            if (emitter == 255)
                continue;
            XASSERT(emitter < 8);
            surface_effects.emitter[emitter].target_alpha = (uint8)((sint32)strength / 2048);
            if (surface_half(vehicle_ground[vehicle].surface_type))
            {
                emitter = vehicle_ground[vehicle].surface_emitter[wheel];
                XASSERT(emitter < 8);
                surface_effects.emitter[emitter].target_alpha = (uint8)(surface_effects.emitter[emitter].target_alpha >> 1);
            }
            continue;
        }
    inactive:
        if (vehicle_motion[vehicle].recovery_mode != 0)
            goto release;
        if ((vehicle_drive[vehicle].wheelspin_mask & mask) == 0)
            goto release;
        if (vehicle_ground[vehicle].airborne_mask >> wheel & 1u)
            goto release;
        if (!rear)
            continue;
        if (track_surfaces[vehicle_ground[vehicle].surface_type].trail_mode != 2)
            continue;
    release:
        surface_release(vehicle, wheel);
    }
}

void vehicle_update_front_trails(uint32 vehicle, uint32 strength)
{
    FUNCTION_MARKER(0x800B1804, "GAME.BIN");
    surface_strength(vehicle, strength, 0);
}

void vehicle_update_rear_trails(uint32 vehicle, uint32 strength)
{
    FUNCTION_MARKER(0x800B1A70, "GAME.BIN");
    surface_strength(vehicle, strength, 1);
}

static void surface_flag(uint32 vehicle, uint32 flags, uint32 rear)
{
    uint32 start = rear ? 2 : 0, wheel, kind;
    sint32 random;
    if ((flags & (rear ? 1 : 2)) == 0)
        return;
    for (wheel = start; wheel < start + 2; ++wheel)
    {
        if (vehicle_ground[vehicle].surface_emitter[wheel] == 255)
            vehicle_ground[vehicle].surface_emitter[wheel] = (uint8)surface_allocate(wheel, vehicle_motion[vehicle].owner, 55);
    }
    random = randPSX();
    if (random % 50 < vehicle_motion[vehicle].slip / 2)
    {
        uint32 selected = (randPSX() & 1) + start;
        const sint32 *position = vehicle_ground[vehicle].wheel_point[selected].component;
        /* Original computes a local position that is not passed to the effect callee */
        uint32 y = position[1] + 30720u, x = position[0], z = position[2];
        kind = vehicle_ground[vehicle].surface_type;
        if ((kind == 1 || kind == 7 || kind == 18 || kind == 22 || kind == 23 || kind == 20) && vehicle_motion[vehicle].owner == 0)
            vehicle_emit_surface_sprites(vehicle, 2, 3);
    }
    for (wheel = start; wheel < start + 2; ++wheel)
    {
        uint32 emitter = vehicle_ground[vehicle].surface_emitter[wheel];
        if (emitter == 255)
            continue;
        XASSERT(emitter < 8);
        surface_effects.emitter[emitter].target_alpha = (uint8)(vehicle_motion[vehicle].slip / 4);
    }
    if (surface_half(vehicle_ground[vehicle].surface_type))
    {
        for (wheel = start; wheel < start + 2; ++wheel)
        {
            uint32 emitter = vehicle_ground[vehicle].surface_emitter[wheel];
            if (emitter == 255)
                continue;
            XASSERT(emitter < 8);
            surface_effects.emitter[emitter].target_alpha >>= 1;
        }
    }
}

void vehicle_front_wheelspin(uint32 vehicle, uint32 flags)
{
    FUNCTION_MARKER(0x800B1F98, "GAME.BIN");
    surface_flag(vehicle, flags, 0);
}

void vehicle_rear_wheelspin(uint32 vehicle, uint32 flags)
{
    FUNCTION_MARKER(0x800B1D30, "GAME.BIN");
    surface_flag(vehicle, flags, 1);
}
