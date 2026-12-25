#include "psx.h"
#include <limits.h>
#include <stdlib.h>

#include "game_race_config.h"
#include "game_track.h"
#include "game_geometry.h"

/* full byte selector domain retains the original adjacent input */
const TRACK_EDGE_RULE track_edge_rules[256] = {
    {0, 0, 0, 0, 0, 0},
    {14, 11, 0, 0, 0, 0},
    {14, 3, 0, 0, -1, 0},
    {6, 11, -1, 0, -1, 0},
    {6, 3, -1, 0, -2, 0},
    {14, 9, 0, 0, 0, -1},
    {12, 11, 0, -1, 0, -1},
    {12, 9, 0, -1, 0, -2},
    {14, 11, 0, 0, 0, 0},
    {14, 11, 0, 0, 0, 0},
    {14, 11, 0, 0, 0, 0},
    {14, 11, 0, 0, 0, 0},
    {0, 0, 2, 0, 0, 0},
    {0, 0, 8, 0, 0, 0},
    {0, 0, 11, 0, 0, 0},
    {255, 0, 1, 0, 0, 1},
    {255, 0, 2, 0, 64, 1},
    {0, 0, 11, 0, 0, 1},
    {0, 255, 1, 0, 64, 1},
    {0, 255, 7, 0, 0, 1},
    {0, 0, 11, 0, 0, 0},
    {0, 0, 7, 0, 0, 0},
    {0, 0, 12, 0, 0, 1},
    {0, 0, -1, -1, 0, 16},
    {2, 0, 9, 0, 0, 16},
    {8, 0, -1, -1, 0, 0},
    {11, 0, -1, -1, 0, 0},
    {1, 0, 5, 0, 0, 0},
    {2, 0, 12, 0, 0, 0},
    {11, 0, -1, -1, 0, 0},
    {1, 0, 3, 0, 0, 1},
    {7, 0, 5, 0, -128, 2},
    {11, 0, 12, 0, 0, 1},
    {7, 0, 3, 0, -128, 2},
    {12, 0, 4, 0, 0, 1},
    {255, 255, 12, 0, 0, 0},
    {9, 0, 4, 0, 0, 0},
    {255, 255, 6, 0, 0, 1},
    {255, 255, 12, 0, 0, 32},
    {5, 0, 6, 0, 0, 16},
    {12, 0, -1, -1, 0, 0},
    {255, 255, -1, -1, 0, 0},
    {3, 0, 10, 0, 0, 0},
    {5, 0, -1, -1, 0, 0},
    {12, 0, -1, -1, 0, 0},
    {3, 0, 8, 0, 0, 1},
    {4, 0, 11, 0, 0, 2},
    {12, 0, -1, -1, 0, 1},
    {4, 0, 0, 0, 0, 2},
    {6, 0, -1, -1, 0, 1},
    {12, 0, -1, -1, 0, 0},
    {6, 0, 0, 0, 0, 0},
    {255, 255, -1, -1, 0, 1},
    {255, 255, -1, -1, -102, 25},
    {10, 0, -1, 0, 0, 16},
    {255, 255, 1, 2, 0, 0},
    {255, 255, 3, -1, 0, 0},
    {8, 0, -1, -1, 0, 0},
    {11, 0, -1, 0, 0, 0},
    {255, 255, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 1},
    {255, 255, 0, 1, 0, 2},
    {255, 255, 0, 2, 0, 1},
    {0, 0, 0, 3, 0, 2},
    {255, 255, 1, 4, 0, 1},
    {255, 255, 0, 0, 0, 0},
    {255, 0, 0, 0, 0, 0},
    {1, 2, 0, 0, 0, 1},
    {3, 255, -1, 0, -102, 25},
    {255, 255, -1, 0, 0, 16},
    {255, 0, -2, 0, 1, 0},
    {0, 0, 0, -1, 0, 0},
    {0, 0, 0, -1, 0, 0},
    {0, 1, 0, -2, 8, 0},
    {0, 2, 0, 0, 0, 0},
    {0, 3, 0, 0, 8, 1},
    {1, 4, 0, 0, 64, 1},
    {0, 0, 0, 0, -16, 0},
    {0, 0, 0, 0, 64, 1},
    {0, 0, 0, 0, -16, 0},
    {255, 0, 0, 0, 5, 0},
    {255, 0, 0, 1, 0, 0},
    {254, 0, 64, 1, 0, 1},
    {0, 255, 0, 1, 0, 16},
    {0, 255, 64, 1, 16, 14},
    {0, 254, 0, 1, 0, 0},
    {0, 0, 0, 0, 0, 0},
    {0, 0, 0, 0, 0, 0},
    {0, 0, 0, 1, 8, 0},
    {0, 0, 0, 16, 0, 0},
    {0, 0, 0, 16, 8, 1},
    {0, 0, 0, 0, -128, 2},
    {0, 0, 0, 0, -16, 0},
    {0, 1, 0, 0, -128, 2},
    {64, 1, 0, 0, -16, 0},
    {0, 1, 0, 0, 5, 0},
    {64, 1, 0, 1, 0, 0},
    {0, 1, -128, 2, 0, 1},
    {0, 0, 0, 1, 0, 32},
    {0, 0, -128, 2, 16, 14},
    {0, 1, 0, 1, 0, 0},
    {0, 16, 0, 0, 0, 0},
    {0, 16, 0, 0, 0, 0},
    {0, 0, 0, 1, 8, 0},
    {0, 0, 0, 32, 0, 0},
    {0, 0, 0, 16, 8, 1},
    {0, 0, 0, 0, 0, 2},
    {0, 0, 0, 0, -16, 0},
    {0, 1, 0, 0, 0, 2},
    {128, 2, 0, 0, -16, 0},
    {0, 1, 0, 0, 5, 0},
    {128, 2, 0, 1, 0, 0},
    {0, 1, 0, 2, 0, 1},
    {0, 0, 0, 1, -102, 25},
    {0, 0, 0, 2, 16, 14},
    {0, 1, 0, 1, 0, 0},
    {0, 32, 0, 0, 0, 0},
    {0, 16, 0, 0, 0, 0},
    {0, 0, 0, 1, 8, 0},
    {0, 0, -102, 25, 0, 0},
    {0, 0, 0, 16, 8, 1},
    {0, 0, 0, 0, 0, 2},
    {0, 0, 0, 0, -16, 0},
    {0, 1, 0, 0, 0, 2},
    {0, 2, 0, 0, -16, 0},
    {0, 1, 0, 0, 5, 0},
    {0, 2, 0, 1, 0, 0},
    {0, 1, 0, 2, 0, 1},
    {0, 0, 0, 1, -102, 25},
    {0, 0, 0, 2, 16, 14},
    {0, 1, 0, 1, 1, 0},
    {154, 25, 0, 0, 0, 0},
    {0, 16, 0, 0, 0, 0},
    {0, 0, 0, 1, 0, 0},
    {0, 0, -102, 25, 0, 0},
    {0, 0, 0, 16, 0, 0},
    {0, 0, 1, 0, 0, 0},
    {0, 0, 0, 0, 0, 0},
    {0, 1, 0, 0, 0, 0},
    {0, 2, 8, 0, 0, 0},
    {0, 1, 0, 0, 0, 0},
    {0, 2, 8, 1, 0, 0},
    {0, 1, 64, 1, -6, 33},
    {0, 0, -16, 0, 25, 0},
    {0, 0, 64, 1, -15, 67},
    {0, 1, -16, 0, 50, 0},
    {154, 25, 5, 0, -32, 101},
    {0, 16, 0, 0, 75, 0},
    {1, 0, 0, 1, -61, -121},
    {0, 0, 0, 16, 100, 0},
    {0, 0, 16, 14, -105, -87},
    {8, 0, 0, 0, 125, 0},
    {0, 0, 0, 0, 88, -53},
    {8, 1, 0, 0, -106, 0},
    {64, 1, 8, 0, 1, -19},
    {240, 0, 0, 0, -81, 0},
    {64, 1, 8, 1, -113, 14},
    {240, 0, -128, 2, -55, 0},
    {5, 0, -16, 0, -1, 47},
    {0, 0, -128, 2, -30, 0},
    {0, 1, -16, 0, 75, 81},
    {0, 16, 5, 0, -5, 0},
    {16, 14, 0, 0, 112, 114},
    {0, 0, 0, 1, 20, 1},
    {0, 0, 0, 32, 107, -109},
    {0, 0, 16, 14, 45, 1},
    {8, 0, 0, 0, 56, -76},
    {0, 0, 0, 0, 70, 1},
    {8, 1, 0, 0, -46, -44},
    {128, 2, 8, 0, 95, 1},
    {240, 0, 0, 0, 53, -11},
    {128, 2, 8, 1, 120, 1},
    {240, 0, 0, 2, 95, 21},
    {5, 0, -16, 0, -110, 1},
    {0, 0, 0, 2, 75, 53},
    {0, 1, -16, 0, -85, 1},
    {0, 32, 5, 0, -12, 84},
    {16, 14, 0, 0, -60, 1},
    {0, 0, 0, 1, 88, 116},
    {0, 0, -102, 25, -35, 1},
    {0, 0, 16, 14, 115, -109},
    {8, 0, 0, 0, -10, 1},
    {0, 0, 0, 0, 63, -78},
    {8, 1, 0, 0, 15, 2},
    {0, 2, 8, 0, -69, -48},
    {240, 0, 0, 0, 40, 2},
    {0, 2, 8, 1, -31, -18},
    {240, 0, 0, 2, 65, 2},
    {5, 0, -16, 0, -82, 12},
    {0, 0, 0, 2, 91, 2},
    {0, 1, -16, 0, 30, 42},
    {154, 25, 5, 0, 116, 2},
    {16, 14, 0, 0, 45, 71},
    {0, 0, 0, 1, -115, 2},
    {0, 0, -102, 25, -40, 99},
    {0, 0, 16, 14, -90, 2},
    {8, 0, 1, 0, 26, -128},
    {0, 0, 0, 0, -65, 2},
    {8, 1, 0, 0, -17, -101},
    {0, 2, 0, 0, -40, 2},
    {240, 0, 0, 0, 84, -73},
    {0, 2, 0, 0, -15, 2},
    {240, 0, 0, 0, 69, -46},
    {5, 0, 0, 0, 10, 3},
    {0, 0, 0, 0, -66, -20},
    {0, 1, 0, 0, 35, 3},
    {154, 25, 0, 0, -70, 6},
    {16, 14, 0, 0, 61, 3},
    {1, 0, -6, 33, 55, 32},
    {0, 0, 25, 0, 86, 3},
    {0, 0, -15, 67, 48, 57},
    {0, 0, 50, 0, 111, 3},
    {0, 0, -32, 101, -94, 81},
    {0, 0, 75, 0, -120, 3},
    {0, 0, -61, -121, -120, 105},
    {0, 0, 100, 0, -95, 3},
    {0, 0, -105, -87, -33, -128},
    {0, 0, 125, 0, -70, 3},
    {0, 0, 88, -53, -94, -105},
    {0, 0, -106, 0, -45, 3},
    {250, 33, 1, -19, -49, -83},
    {25, 0, -81, 0, -20, 3},
    {241, 67, -113, 14, 96, -61},
    {50, 0, -55, 0, 5, 4},
    {224, 101, -1, 47, 83, -40},
    {75, 0, -30, 0, 30, 4},
    {195, 135, 75, 81, -93, -20},
    {100, 0, -5, 0, 55, 4},
    {151, 169, 112, 114, 77, 0},
    {125, 0, 20, 1, 81, 4},
    {88, 203, 107, -109, 76, 19},
    {150, 0, 45, 1, 106, 4},
    {1, 237, 56, -76, -99, 37},
    {175, 0, 70, 1, -125, 4},
    {143, 14, -46, -44, 59, 55},
    {201, 0, 95, 1, -100, 4},
    {255, 47, 53, -11, 36, 72},
    {226, 0, 120, 1, -75, 4},
    {75, 81, 95, 21, 83, 88},
    {251, 0, -110, 1, -50, 4},
    {112, 114, 75, 53, -60, 103},
    {20, 1, -85, 1, -25, 4},
    {107, 147, -12, 84, 116, 118},
    {45, 1, -60, 1, 0, 5},
    {56, 180, 88, 116, 94, -124},
    {70, 1, -35, 1, 25, 5},
    {210, 212, 115, -109, 127, -111},
    {95, 1, -10, 1, 50, 5},
    {53, 245, 63, -78, -46, -99},
    {120, 1, 15, 2, 75, 5},
    {95, 21, -69, -48, 85, -87},
    {146, 1, 40, 2, 100, 5},
    {75, 53, -31, -18, 2, -76},
    {171, 1, 65, 2, 125, 5},
    {244, 84, -82, 12, -41, -67},
    {196, 1, 91, 2, -106, 5},
};

typedef struct RaceTrackCell
{
    const TRACK_SECTION *section;
    uint32 type, count;
    sint32 first, second, x, z;
} RaceTrackCell;

static sint32 race_sub(sint32 a, sint32 b)
{
    return (sint32)((uint32)a - (uint32)b);
}

static sint32 race_add(sint32 a, sint32 b)
{
    return (sint32)((uint32)a + (uint32)b);
}

static sint32 race_mul(sint32 a, sint32 b)
{
    return (sint32)((uint32)a * (uint32)b);
}

static sint32 race_div(sint32 a, sint32 b)
{
    if (!b || (a == INT_MIN && b == -1))
        abort();
    return a / b;
}

static RaceTrackCell race_cell_native(sint32 index, const sint32 *position)
{
    RaceTrackCell cell;
    cell.section = track_section((uint32)index);
    cell.type = cell.section->type;
    cell.count = cell.section->lanes & 15u;
    cell.first = race_add(cell.section->first_vertex, (sint8)track_edge_rules[cell.type].first_vertex_bias);
    cell.second = race_add(cell.section->second_vertex, (sint8)track_edge_rules[cell.type].second_vertex_bias);
    cell.x = race_sub(position[0] >> 8, (sint32)cell.section->origin[0]);
    cell.z = race_sub(position[2] >> 8, (sint32)cell.section->origin[2]);
    return cell;
}

static uint32 race_outside(const RaceTrackCell *cell, sint32 left, sint32 right)
{
    const TRACK_VERTEX *a = track_vertex((uint32)left), *b = track_vertex((uint32)right);
    sint32 x = a->coord[0], z = a->coord[2];
    sint32 dx = race_sub(b->coord[0], x);
    sint32 dz = race_sub(b->coord[2], z);
    return race_sub(race_mul(race_sub(cell->z, z), dx), race_mul(race_sub(cell->x, x), dz)) > 0;
}

static uint32 race_edge(const RaceTrackCell *cell, sint32 lane, uint32 bit)
{
    sint32 a = race_add(cell->first, lane), b = race_add(cell->second, lane);
    switch (bit)
    {
        case 1u:
            return race_outside(cell, b, a);
        case 2u:
            return race_outside(cell, race_add(b, 1), b);
        case 4u:
            return race_outside(cell, race_add(a, 1), race_add(b, 1));
        default:
            return race_outside(cell, a, race_add(a, 1));
    }
}

static sint32 race_neighbor(const RaceTrackCell *cell, sint32 index, sint32 *lane, sint32 direction)
{
    sint32 next = race_add(index, direction);
    const TRACK_SECTION *neighbor;
    if (cell->type == (direction > 0 ? 10u : 9u))
    {
        next = cell->section->link;
        *lane = race_add(*lane, race_sub(track_section((uint32)next)->lanes & 15u, cell->count));
    }
    else if (cell->type == (direction > 0 ? 8u : 11u))
    {
        if (*lane >= (sint32)(track_section((uint32)next)->lanes & 15u))
        {
            next = cell->section->link;
            *lane = race_add(*lane, race_sub(track_section((uint32)next)->lanes & 15u, cell->count));
        }
    }
    else
    {
        neighbor = track_section((uint32)next);
        *lane = race_sub(*lane, race_sub(neighbor->lanes >> 4, cell->section->lanes >> 4));
    }
    return next;
}

static void race_progress(TRACK_LOCATION *state, sint32 direction)
{
    sint16 count = (sint16)((uint16)state->progress + direction);
    state->progress = count;
    if (direction > 0 && state->max_progress < count)
    {
        state->max_progress = count;
    }
}

static sint32 race_angle(sint32 y, sint32 x)
{
    sint32 ratio, result;
    if (!(x | y))
        return 0;
    if (y < 0)
    {
        if (x <= 0)
        {
            if (x >= y)
            {
                ratio = race_div(race_add((sint32)((uint32)x << 10), y / 2), y);
                result = 3072;
            }
            else
                return (sint16)r_u16(0x8005CDB0u + (uint32)race_div(race_add((sint32)((uint32)y << 10), x / 2), x) * 2u) + 2048;
        }
        else if (race_sub(0, y) < x)
        {
            ratio = race_div(race_sub(x / 2, (sint32)((uint32)y << 10)), x);
            result = 4096;
        }
        else
            return (sint16)r_u16(0x8005CDB0u + (uint32)race_div(race_sub(y / 2, (sint32)((uint32)x << 10)), y) * 2u) + 3072;
    }
    else if (x > 0)
    {
        if (y < x)
            return (sint16)r_u16(0x8005CDB0u + (uint32)race_div(race_add((sint32)((uint32)y << 10), x / 2), x) * 2u);
        ratio = race_div(race_add((sint32)((uint32)x << 10), y / 2), y);
        result = 1024;
    }
    else if (x < race_sub(0, y))
    {
        ratio = race_div(race_sub(x / 2, (sint32)((uint32)y << 10)), x);
        result = 2048;
    }
    else
        return (sint16)r_u16(0x8005CDB0u + (uint32)race_div(race_sub(y / 2, (sint32)((uint32)x << 10)), y) * 2u) + 1024;
    return result - (sint16)r_u16(0x8005CDB0u + (uint32)ratio * 2u);
}

uint32 track_find(TRACK_LOCATION *state, const sint32 *position)
{
    FUNCTION_MARKER(0x8002C188u, "SLUS_009.69");
    sint32 lane = state->lane, index = state->section;
    uint32 result;
    if (race_config.track_kind)
    {
        sint32 lower = 0, upper = (sint32)track_world.arena_last_section;
        sint32 angle = race_angle(position[2] >> 8, position[0] >> 8);
        while (lower != upper)
        {
            sint32 middle = race_add(race_add(lower, upper), 1) >> 1;
            if (angle >= track_world.arena_sections[(uint32)middle].angle)
                lower = middle;
            else
                upper = race_sub(middle, 1);
        }
        state->section = (sint16)(uint16)lower;
    }
    else
    {
        RaceTrackCell cell = race_cell_native(index, position), next;
        uint32 allowed = lane ? 15u : track_edge_rules[cell.type].left_mask & 15u;
        uint32 mask = 0, bit;
        sint32 neighbor, shift;
        if (lane == (sint32)cell.count - 1)
            allowed &= track_edge_rules[cell.type].right_mask;
        for (bit = 1u; bit <= 8u; bit <<= 1)
        {
            if ((allowed & bit) && race_edge(&cell, lane, bit))
                mask |= bit;
        }
        if (mask == 1u || mask == 4u)
        {
            shift = mask == 1u ? -1 : 1;
            allowed = 15u;
            if (shift < 0 && lane - 1 <= 0)
                allowed = track_edge_rules[cell.type].left_mask;
            if (shift > 0 && lane + 1 >= (sint32)cell.count - 1)
                allowed = track_edge_rules[cell.type].right_mask;
            if ((allowed & 2u) && race_edge(&cell, lane + shift, 2u))
            {
                neighbor = race_neighbor(&cell, index, &lane, 1);
                race_progress(state, 1);
                state->section = (sint16)(uint16)neighbor;
            }
            else if ((allowed & 8u) && race_edge(&cell, lane + shift, 8u))
            {
                neighbor = race_neighbor(&cell, index, &lane, -1);
                state->section = (sint16)(uint16)neighbor;
                race_progress(state, -1);
            }
            state->lane = (uint8)(lane + shift);
        }
        else if (mask == 2u || mask == 3u || mask == 6u || mask == 8u || mask == 9u || mask == 12u)
        {
            sint32 direction = mask < 8u ? 1 : -1;
            neighbor = race_neighbor(&cell, index, &lane, direction);
            race_progress(state, direction);
            next = race_cell_native(neighbor, position);
            allowed = lane <= 0 ? track_edge_rules[next.type].left_mask : 15u;
            if (mask == 2u || mask == 8u)
            {
                if (lane >= (sint32)next.count - 1)
                    allowed &= track_edge_rules[next.type].right_mask;
                if ((allowed & 1u) && race_edge(&next, lane, 1u))
                    --lane;
                else if ((allowed & 4u) && race_edge(&next, lane, 4u))
                    ++lane;
            }
            else if (mask == 3u || mask == 9u)
            {
                if ((allowed & 1u) && race_edge(&next, lane, 1u))
                {
                    allowed = lane - 1 <= 0 ? track_edge_rules[next.type].left_mask : 15u;
                    bit = mask == 3u ? 8u : 2u;
                    if ((allowed & bit) && race_edge(&next, lane - 1, bit))
                    {
                        state->lane = (uint8)(state->lane - 1u);
                        goto complete;
                    }
                    --lane;
                }
            }
            else
            {
                allowed = lane >= (sint32)next.count - 1 ? track_edge_rules[next.type].right_mask : 15u;
                if ((allowed & 4u) && race_edge(&next, lane, 4u))
                {
                    allowed = lane + 1 >= (sint32)next.count - 1 ? track_edge_rules[next.type].right_mask : 15u;
                    bit = mask == 6u ? 8u : 2u;
                    if ((allowed & bit) && race_edge(&next, lane + 1, bit))
                    {
                        state->lane = (uint8)(state->lane + 1u);
                        goto complete;
                    }
                    ++lane;
                }
            }
            state->lane = (uint8)lane;
            state->section = (sint16)(uint16)neighbor;
        }
    }
complete:
    result = state->lane < 129u;
    if (!result)
        state->lane = 0u;
    return result;
}

static void race_triangle_normal(sint32 first, sint32 second, sint32 third, sint16 *output)
{
    const TRACK_VERTEX *a = track_vertex((uint32)(sint32)(sint16)first);
    const TRACK_VERTEX *b = track_vertex((uint32)(sint32)(sint16)second);
    const TRACK_VERTEX *c = track_vertex((uint32)(sint32)(sint16)third);
    VECTOR left = {0}, right = {0}, cross = {0};
    SVECTOR normal = {0};
    left.vx = a->coord[0] - b->coord[0];
    left.vy = a->coord[1] - b->coord[1];
    left.vz = a->coord[2] - b->coord[2];
    right.vx = a->coord[0] - c->coord[0];
    right.vy = a->coord[1] - c->coord[1];
    right.vz = a->coord[2] - c->coord[2];
    OuterProduct0(&left, &right, &cross);
    cross.vx >>= 12;
    cross.vy >>= 12;
    cross.vz >>= 12;
    if (cross.vx || cross.vz)
    {
        vector_normalize_short(&cross, &normal);
        if (!normal.vy)
            normal.vy = 1;
    }
    else
        normal.vy = -4096;
    output[0] = normal.vx;
    output[1] = normal.vy;
    output[2] = normal.vz;
}

uint32 track_normal(const TRACK_LOCATION *state, const sint32 *position, sint16 *output)
{
    FUNCTION_MARKER(0x8002EDE0u, "SLUS_009.69");
    if (!race_config.track_kind)
    {
        RaceTrackCell cell = race_cell_native(state->section, position);
        sint32 lane = state->lane;
        sint32 a = race_add(cell.first, lane), b = race_add(cell.second, lane);
        uint32 selection = 0u;
        if (!lane)
        {
            if (cell.type < 1u || cell.type > 11u)
                return 0u;
            if (cell.type == 3u || cell.type == 4u)
                selection = 2u;
            else if (cell.type == 6u || cell.type == 7u)
                selection = 1u;
            else
                selection = race_outside(&cell, a, race_add(b, 1)) ? 1u : 0u;
        }
        else if (lane == (sint32)cell.count - 1)
        {
            if (cell.type < 1u || cell.type > 11u)
                return 0u;
            if (cell.type == 2u || cell.type == 4u)
                selection = 0u;
            else if (cell.type == 5u || cell.type == 7u)
                selection = 3u;
            else
                selection = race_outside(&cell, a, race_add(b, 1)) ? 1u : 0u;
        }
        else
            selection = race_outside(&cell, a, race_add(b, 1)) ? 1u : 0u;
        if (selection == 1u)
            race_triangle_normal(a, race_add(b, 1), race_add(a, 1), output);
        else if (selection == 2u)
            race_triangle_normal(race_add(a, 1), b, race_add(b, 1), output);
        else if (selection == 3u)
            race_triangle_normal(a, b, race_add(a, 1), output);
        else
            race_triangle_normal(a, b, race_add(b, 1), output);
    }
    else
    {
        VECTOR left = {0}, right = {0}, cross = {0};
        SVECTOR normal = {0};
        track_grid_edges(position, &track_grid_workspace.normal, &left, &right);
        OuterProduct0(&left, &right, &cross);
        cross.vx >>= 7;
        cross.vy >>= 7;
        cross.vz >>= 7;
        vector_normalize_short(&cross, &normal);
        output[0] = normal.vx;
        output[1] = normal.vy;
        output[2] = normal.vz;
    }
    return 1u;
}
