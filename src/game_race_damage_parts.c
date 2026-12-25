#include "draft_signatures.h"

static sint32 parts_add(sint32 a, sint32 b)
{
    return (sint32)((uint32)a + (uint32)b);
}

static sint32 parts_angle(sint32 damage, sint32 start)
{
    sint32 product = (sint32)(((uint32)damage - 768u) * (682u - (uint32)start));
    sint32 high = (sint32)(((sint64)product * (sint32)0x80808081u) >> 32);
    sint32 scaled = parts_add(high, product) >> 7;
    return parts_add(parts_add(scaled, -(product >> 31)), start);
}

static sint32 parts_damage(VEHICLE_DAMAGE *state, sint32 damage, uint32 side, uint32 started, uint32 completed)
{
    VEHICLE_PANEL *panel = &state->panels[side];
    const CAR_PART_SPEC *spec = &car_part_specs[side];
    sint32 result = spec->depth, start, angle;
    uint32 flags;
    if (!result)
        return result;
    flags = state->flags;
    result = (sint32)(flags & started);
    if (flags & completed)
        return result;
    if (!result)
    {
        state->flags = (uint8)(flags | started);
        panel->velocity = 0;
        panel->angle = spec->min_angle;
    }
    if (damage >= 1024)
    {
        flags = state->flags;
        panel->limit = 682;
        result = (sint32)(flags | completed);
        state->flags = (uint8)result;
        return result;
    }
    start = spec->min_angle;
    /* Preserve the wrapped signed multiply-high division sequence */
    angle = panel->limit;
    result = parts_angle(damage, start);
    if (angle < result)
        panel->limit = (sint16)result;
    return result;
}

sint32 damage_region_12_panel(VEHICLE_DAMAGE *state, sint32 damage)
{
    FUNCTION_MARKER(0x80033790u, "SLUS_009.69");
    return parts_damage(state, damage, 0u, 4u, 8u);
}

sint32 damage_region_11_panel(VEHICLE_DAMAGE *state, sint32 damage)
{
    FUNCTION_MARKER(0x80033854u, "SLUS_009.69");
    return parts_damage(state, damage, 1u, 16u, 32u);
}
