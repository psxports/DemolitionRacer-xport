#include <stdio.h>
#include <stdlib.h>

#include "draft_signatures.h"

SURFACE_EFFECTS surface_effects;

static uint32 surface_allocate(uint32 wheel, uint32 owner, uint32 width)
{
    FUNCTION_MARKER(0x800B0F50u, "GAME.BIN");
    const uint8 intensity = 26u;
    uint32 combined = wheel + surface_effects.wheel_bank * 4u;
    SURFACE_EMITTER *record;
    TRAIL_SEGMENT *segment;
    const uint8 *color;
    uint32 index, i;
    if (combined >= 8u)
        abort();
    index = surface_find_segment();
    if (index >= TRAIL_CAPACITY)
        return 255u;
    record = &surface_effects.emitter[combined];
    record->attachment = (uint8)wheel;
    record->owner = (uint8)owner;
    record->active = 1u;
    record->segment = (uint8)index;
    record->width = (uint8)width;
    record->alpha = intensity;
    record->target_alpha = intensity;
    segment = &surface_effects.segments[index];
    for (i = 0; i < 3u; ++i)
    {
        segment->position[i] = (uint32)vehicle_ground[owner].wheel_point[wheel][i];
    }
    segment->flags = 1u;
    segment->age = 0;
    segment->alpha = intensity;
    color = track_surfaces[vehicle_ground[owner].surface_type].color;
    for (i = 0; i < 2u; ++i)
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
    return kind == 2u || kind == 5u || kind == 6u || kind == 4u || kind == 9u;
}

static void surface_release(uint32 vehicle, uint32 wheel)
{
    uint32 id = vehicle_ground[vehicle].surface_emitter[wheel], emitter;
    TRAIL_SEGMENT *segment;
    SURFACE_EMITTER *record;
    if (id == 255u)
        return;
    emitter = (id + surface_effects.wheel_bank * 4u) & 255u;
    if (emitter >= 8u)
        abort();
    record = surface_effects.emitter + emitter;
    segment = &surface_effects.segments[record->segment];
    record->active = 0u;
    segment->flags = 0u;
    if (segment->previous >= 0)
        surface_effects.segments[segment->previous].next = -1;
    vehicle_ground[vehicle].surface_emitter[wheel] = 255u;
}

static void surface_strength(uint32 vehicle, uint32 strength, uint32 rear)
{
    uint32 wheel, begin = rear ? 2u : 0u, end = rear ? 4u : 2u, threshold = rear ? 10000u : 15000u;
    uint32 mask = rear ? 1u : 2u;
    for (wheel = begin; wheel < end; ++wheel)
    {
        uint32 blocked, emitter;
        if ((sint32)strength > (sint32)threshold)
        {
            if (vehicle_motion[vehicle].recovery_mode != 0u)
                goto release;
            if ((vehicle_drive[vehicle].wheelspin_mask & mask) != 0u)
                goto inactive;
            if ((vehicle_ground[vehicle].airborne_mask >> wheel) & 1u)
                goto inactive;
            if (rear && track_surfaces[vehicle_ground[vehicle].surface_type].trail_mode == 2u)
                goto inactive;
            strength -= threshold;
            if (vehicle_ground[vehicle].surface_emitter[wheel] == 255u)
                vehicle_ground[vehicle].surface_emitter[wheel] = (uint8)surface_allocate(wheel, vehicle_motion[vehicle].owner, rear ? 55u : 40u);
            emitter = vehicle_ground[vehicle].surface_emitter[wheel];
            if (emitter == 255u)
                continue;
            if (emitter >= 8u)
                abort();
            surface_effects.emitter[emitter].target_alpha = (uint8)((sint32)strength / 2048);
            if (surface_half(vehicle_ground[vehicle].surface_type))
            {
                emitter = vehicle_ground[vehicle].surface_emitter[wheel];
                if (emitter >= 8u)
                    abort();
                surface_effects.emitter[emitter].target_alpha = (uint8)(surface_effects.emitter[emitter].target_alpha >> 1);
            }
            continue;
        }
    inactive:
        if (vehicle_motion[vehicle].recovery_mode != 0u)
            goto release;
        if ((vehicle_drive[vehicle].wheelspin_mask & mask) == 0u)
            goto release;
        blocked = (vehicle_ground[vehicle].airborne_mask >> wheel) & 1u;
        if (blocked)
            goto release;
        if (!rear)
            continue;
        if (track_surfaces[vehicle_ground[vehicle].surface_type].trail_mode != 2u)
            continue;
    release:
        surface_release(vehicle, wheel);
    }
}

void vehicle_update_front_trails(uint32 vehicle, uint32 strength)
{
    FUNCTION_MARKER(0x800B1804u, "GAME.BIN");
    surface_strength(vehicle, strength, 0u);
}

void vehicle_update_rear_trails(uint32 vehicle, uint32 strength)
{
    FUNCTION_MARKER(0x800B1A70u, "GAME.BIN");
    surface_strength(vehicle, strength, 1u);
}

static void surface_flag(uint32 object, uint32 flags, uint32 rear)
{
    uint32 start = rear ? 2u : 0u, wheel, kind;
    sint32 random;
    if ((flags & (rear ? 1u : 2u)) == 0u)
        return;
    for (wheel = start; wheel < start + 2u; ++wheel)
    {
        if (vehicle_ground[(object - 0x80066D14u) / 952u].surface_emitter[wheel] == 255u)
            vehicle_ground[(object - 0x80066D14u) / 952u].surface_emitter[wheel] = (uint8)surface_allocate(wheel, vehicle_motion[(object - 0x80066D14u) / 952u].owner, 55u);
    }
    random = (sint32)randPSX();
    if (random % 50 < (sint32)vehicle_motion[(object - 0x80066D14u) / 952u].slip / 2)
    {
        uint32 selected = (randPSX() & 1u) + start;
        const sint32 *position = vehicle_ground[(object - 0x80066D14u) / 952u].wheel_point[selected];
        /* Original computes a local position that is not passed to the effect callee */
        uint32 y = (uint32)position[1] + 30720u, x = (uint32)position[0], z = (uint32)position[2];
        kind = vehicle_ground[(object - 0x80066D14u) / 952u].surface_type;
        if ((kind == 1u || kind == 7u || kind == 18u || kind == 22u || kind == 23u || kind == 20u) && vehicle_motion[(object - 0x80066D14u) / 952u].owner == 0u)
            vehicle_emit_surface_sprites(object, 2u, 3u);
    }
    for (wheel = start; wheel < start + 2u; ++wheel)
    {
        uint32 emitter = vehicle_ground[(object - 0x80066D14u) / 952u].surface_emitter[wheel];
        if (emitter == 255u)
            continue;
        if (emitter >= 8u)
            abort();
        surface_effects.emitter[emitter].target_alpha = (uint8)((sint32)vehicle_motion[(object - 0x80066D14u) / 952u].slip / 4);
    }
    if (surface_half(vehicle_ground[(object - 0x80066D14u) / 952u].surface_type))
    {
        for (wheel = start; wheel < start + 2u; ++wheel)
        {
            uint32 emitter = vehicle_ground[(object - 0x80066D14u) / 952u].surface_emitter[wheel];
            if (emitter == 255u)
                continue;
            if (emitter >= 8u)
                abort();
            surface_effects.emitter[emitter].target_alpha >>= 1;
        }
    }
}

void vehicle_front_wheelspin(uint32 object, uint32 flags)
{
    FUNCTION_MARKER(0x800B1F98u, "GAME.BIN");
    surface_flag(object, flags, 0u);
}

void vehicle_rear_wheelspin(uint32 object, uint32 flags)
{
    FUNCTION_MARKER(0x800B1D30u, "GAME.BIN");
    surface_flag(object, flags, 1u);
}
