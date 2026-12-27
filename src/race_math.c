#include "psx.h"
#include <limits.h>
#include <stdlib.h>

#include "race_state.h"
#include "track.h"
#include "geometry.h"

/* full byte selector domain retains the original adjacent input */
const TRACK_EDGE_RULE track_edge_rules[256] = {
    {0,   0,   0,    0,    0,    0   },
    {14,  11,  0,    0,    0,    0   },
    {14,  3,   0,    0,    -1,   0   },
    {6,   11,  -1,   0,    -1,   0   },
    {6,   3,   -1,   0,    -2,   0   },
    {14,  9,   0,    0,    0,    -1  },
    {12,  11,  0,    -1,   0,    -1  },
    {12,  9,   0,    -1,   0,    -2  },
    {14,  11,  0,    0,    0,    0   },
    {14,  11,  0,    0,    0,    0   },
    {14,  11,  0,    0,    0,    0   },
    {14,  11,  0,    0,    0,    0   },
    {0,   0,   2,    0,    0,    0   },
    {0,   0,   8,    0,    0,    0   },
    {0,   0,   11,   0,    0,    0   },
    {255, 0,   1,    0,    0,    1   },
    {255, 0,   2,    0,    64,   1   },
    {0,   0,   11,   0,    0,    1   },
    {0,   255, 1,    0,    64,   1   },
    {0,   255, 7,    0,    0,    1   },
    {0,   0,   11,   0,    0,    0   },
    {0,   0,   7,    0,    0,    0   },
    {0,   0,   12,   0,    0,    1   },
    {0,   0,   -1,   -1,   0,    16  },
    {2,   0,   9,    0,    0,    16  },
    {8,   0,   -1,   -1,   0,    0   },
    {11,  0,   -1,   -1,   0,    0   },
    {1,   0,   5,    0,    0,    0   },
    {2,   0,   12,   0,    0,    0   },
    {11,  0,   -1,   -1,   0,    0   },
    {1,   0,   3,    0,    0,    1   },
    {7,   0,   5,    0,    -128, 2   },
    {11,  0,   12,   0,    0,    1   },
    {7,   0,   3,    0,    -128, 2   },
    {12,  0,   4,    0,    0,    1   },
    {255, 255, 12,   0,    0,    0   },
    {9,   0,   4,    0,    0,    0   },
    {255, 255, 6,    0,    0,    1   },
    {255, 255, 12,   0,    0,    32  },
    {5,   0,   6,    0,    0,    16  },
    {12,  0,   -1,   -1,   0,    0   },
    {255, 255, -1,   -1,   0,    0   },
    {3,   0,   10,   0,    0,    0   },
    {5,   0,   -1,   -1,   0,    0   },
    {12,  0,   -1,   -1,   0,    0   },
    {3,   0,   8,    0,    0,    1   },
    {4,   0,   11,   0,    0,    2   },
    {12,  0,   -1,   -1,   0,    1   },
    {4,   0,   0,    0,    0,    2   },
    {6,   0,   -1,   -1,   0,    1   },
    {12,  0,   -1,   -1,   0,    0   },
    {6,   0,   0,    0,    0,    0   },
    {255, 255, -1,   -1,   0,    1   },
    {255, 255, -1,   -1,   -102, 25  },
    {10,  0,   -1,   0,    0,    16  },
    {255, 255, 1,    2,    0,    0   },
    {255, 255, 3,    -1,   0,    0   },
    {8,   0,   -1,   -1,   0,    0   },
    {11,  0,   -1,   0,    0,    0   },
    {255, 255, 0,    0,    0,    0   },
    {0,   0,   0,    0,    0,    1   },
    {255, 255, 0,    1,    0,    2   },
    {255, 255, 0,    2,    0,    1   },
    {0,   0,   0,    3,    0,    2   },
    {255, 255, 1,    4,    0,    1   },
    {255, 255, 0,    0,    0,    0   },
    {255, 0,   0,    0,    0,    0   },
    {1,   2,   0,    0,    0,    1   },
    {3,   255, -1,   0,    -102, 25  },
    {255, 255, -1,   0,    0,    16  },
    {255, 0,   -2,   0,    1,    0   },
    {0,   0,   0,    -1,   0,    0   },
    {0,   0,   0,    -1,   0,    0   },
    {0,   1,   0,    -2,   8,    0   },
    {0,   2,   0,    0,    0,    0   },
    {0,   3,   0,    0,    8,    1   },
    {1,   4,   0,    0,    64,   1   },
    {0,   0,   0,    0,    -16,  0   },
    {0,   0,   0,    0,    64,   1   },
    {0,   0,   0,    0,    -16,  0   },
    {255, 0,   0,    0,    5,    0   },
    {255, 0,   0,    1,    0,    0   },
    {254, 0,   64,   1,    0,    1   },
    {0,   255, 0,    1,    0,    16  },
    {0,   255, 64,   1,    16,   14  },
    {0,   254, 0,    1,    0,    0   },
    {0,   0,   0,    0,    0,    0   },
    {0,   0,   0,    0,    0,    0   },
    {0,   0,   0,    1,    8,    0   },
    {0,   0,   0,    16,   0,    0   },
    {0,   0,   0,    16,   8,    1   },
    {0,   0,   0,    0,    -128, 2   },
    {0,   0,   0,    0,    -16,  0   },
    {0,   1,   0,    0,    -128, 2   },
    {64,  1,   0,    0,    -16,  0   },
    {0,   1,   0,    0,    5,    0   },
    {64,  1,   0,    1,    0,    0   },
    {0,   1,   -128, 2,    0,    1   },
    {0,   0,   0,    1,    0,    32  },
    {0,   0,   -128, 2,    16,   14  },
    {0,   1,   0,    1,    0,    0   },
    {0,   16,  0,    0,    0,    0   },
    {0,   16,  0,    0,    0,    0   },
    {0,   0,   0,    1,    8,    0   },
    {0,   0,   0,    32,   0,    0   },
    {0,   0,   0,    16,   8,    1   },
    {0,   0,   0,    0,    0,    2   },
    {0,   0,   0,    0,    -16,  0   },
    {0,   1,   0,    0,    0,    2   },
    {128, 2,   0,    0,    -16,  0   },
    {0,   1,   0,    0,    5,    0   },
    {128, 2,   0,    1,    0,    0   },
    {0,   1,   0,    2,    0,    1   },
    {0,   0,   0,    1,    -102, 25  },
    {0,   0,   0,    2,    16,   14  },
    {0,   1,   0,    1,    0,    0   },
    {0,   32,  0,    0,    0,    0   },
    {0,   16,  0,    0,    0,    0   },
    {0,   0,   0,    1,    8,    0   },
    {0,   0,   -102, 25,   0,    0   },
    {0,   0,   0,    16,   8,    1   },
    {0,   0,   0,    0,    0,    2   },
    {0,   0,   0,    0,    -16,  0   },
    {0,   1,   0,    0,    0,    2   },
    {0,   2,   0,    0,    -16,  0   },
    {0,   1,   0,    0,    5,    0   },
    {0,   2,   0,    1,    0,    0   },
    {0,   1,   0,    2,    0,    1   },
    {0,   0,   0,    1,    -102, 25  },
    {0,   0,   0,    2,    16,   14  },
    {0,   1,   0,    1,    1,    0   },
    {154, 25,  0,    0,    0,    0   },
    {0,   16,  0,    0,    0,    0   },
    {0,   0,   0,    1,    0,    0   },
    {0,   0,   -102, 25,   0,    0   },
    {0,   0,   0,    16,   0,    0   },
    {0,   0,   1,    0,    0,    0   },
    {0,   0,   0,    0,    0,    0   },
    {0,   1,   0,    0,    0,    0   },
    {0,   2,   8,    0,    0,    0   },
    {0,   1,   0,    0,    0,    0   },
    {0,   2,   8,    1,    0,    0   },
    {0,   1,   64,   1,    -6,   33  },
    {0,   0,   -16,  0,    25,   0   },
    {0,   0,   64,   1,    -15,  67  },
    {0,   1,   -16,  0,    50,   0   },
    {154, 25,  5,    0,    -32,  101 },
    {0,   16,  0,    0,    75,   0   },
    {1,   0,   0,    1,    -61,  -121},
    {0,   0,   0,    16,   100,  0   },
    {0,   0,   16,   14,   -105, -87 },
    {8,   0,   0,    0,    125,  0   },
    {0,   0,   0,    0,    88,   -53 },
    {8,   1,   0,    0,    -106, 0   },
    {64,  1,   8,    0,    1,    -19 },
    {240, 0,   0,    0,    -81,  0   },
    {64,  1,   8,    1,    -113, 14  },
    {240, 0,   -128, 2,    -55,  0   },
    {5,   0,   -16,  0,    -1,   47  },
    {0,   0,   -128, 2,    -30,  0   },
    {0,   1,   -16,  0,    75,   81  },
    {0,   16,  5,    0,    -5,   0   },
    {16,  14,  0,    0,    112,  114 },
    {0,   0,   0,    1,    20,   1   },
    {0,   0,   0,    32,   107,  -109},
    {0,   0,   16,   14,   45,   1   },
    {8,   0,   0,    0,    56,   -76 },
    {0,   0,   0,    0,    70,   1   },
    {8,   1,   0,    0,    -46,  -44 },
    {128, 2,   8,    0,    95,   1   },
    {240, 0,   0,    0,    53,   -11 },
    {128, 2,   8,    1,    120,  1   },
    {240, 0,   0,    2,    95,   21  },
    {5,   0,   -16,  0,    -110, 1   },
    {0,   0,   0,    2,    75,   53  },
    {0,   1,   -16,  0,    -85,  1   },
    {0,   32,  5,    0,    -12,  84  },
    {16,  14,  0,    0,    -60,  1   },
    {0,   0,   0,    1,    88,   116 },
    {0,   0,   -102, 25,   -35,  1   },
    {0,   0,   16,   14,   115,  -109},
    {8,   0,   0,    0,    -10,  1   },
    {0,   0,   0,    0,    63,   -78 },
    {8,   1,   0,    0,    15,   2   },
    {0,   2,   8,    0,    -69,  -48 },
    {240, 0,   0,    0,    40,   2   },
    {0,   2,   8,    1,    -31,  -18 },
    {240, 0,   0,    2,    65,   2   },
    {5,   0,   -16,  0,    -82,  12  },
    {0,   0,   0,    2,    91,   2   },
    {0,   1,   -16,  0,    30,   42  },
    {154, 25,  5,    0,    116,  2   },
    {16,  14,  0,    0,    45,   71  },
    {0,   0,   0,    1,    -115, 2   },
    {0,   0,   -102, 25,   -40,  99  },
    {0,   0,   16,   14,   -90,  2   },
    {8,   0,   1,    0,    26,   -128},
    {0,   0,   0,    0,    -65,  2   },
    {8,   1,   0,    0,    -17,  -101},
    {0,   2,   0,    0,    -40,  2   },
    {240, 0,   0,    0,    84,   -73 },
    {0,   2,   0,    0,    -15,  2   },
    {240, 0,   0,    0,    69,   -46 },
    {5,   0,   0,    0,    10,   3   },
    {0,   0,   0,    0,    -66,  -20 },
    {0,   1,   0,    0,    35,   3   },
    {154, 25,  0,    0,    -70,  6   },
    {16,  14,  0,    0,    61,   3   },
    {1,   0,   -6,   33,   55,   32  },
    {0,   0,   25,   0,    86,   3   },
    {0,   0,   -15,  67,   48,   57  },
    {0,   0,   50,   0,    111,  3   },
    {0,   0,   -32,  101,  -94,  81  },
    {0,   0,   75,   0,    -120, 3   },
    {0,   0,   -61,  -121, -120, 105 },
    {0,   0,   100,  0,    -95,  3   },
    {0,   0,   -105, -87,  -33,  -128},
    {0,   0,   125,  0,    -70,  3   },
    {0,   0,   88,   -53,  -94,  -105},
    {0,   0,   -106, 0,    -45,  3   },
    {250, 33,  1,    -19,  -49,  -83 },
    {25,  0,   -81,  0,    -20,  3   },
    {241, 67,  -113, 14,   96,   -61 },
    {50,  0,   -55,  0,    5,    4   },
    {224, 101, -1,   47,   83,   -40 },
    {75,  0,   -30,  0,    30,   4   },
    {195, 135, 75,   81,   -93,  -20 },
    {100, 0,   -5,   0,    55,   4   },
    {151, 169, 112,  114,  77,   0   },
    {125, 0,   20,   1,    81,   4   },
    {88,  203, 107,  -109, 76,   19  },
    {150, 0,   45,   1,    106,  4   },
    {1,   237, 56,   -76,  -99,  37  },
    {175, 0,   70,   1,    -125, 4   },
    {143, 14,  -46,  -44,  59,   55  },
    {201, 0,   95,   1,    -100, 4   },
    {255, 47,  53,   -11,  36,   72  },
    {226, 0,   120,  1,    -75,  4   },
    {75,  81,  95,   21,   83,   88  },
    {251, 0,   -110, 1,    -50,  4   },
    {112, 114, 75,   53,   -60,  103 },
    {20,  1,   -85,  1,    -25,  4   },
    {107, 147, -12,  84,   116,  118 },
    {45,  1,   -60,  1,    0,    5   },
    {56,  180, 88,   116,  94,   -124},
    {70,  1,   -35,  1,    25,   5   },
    {210, 212, 115,  -109, 127,  -111},
    {95,  1,   -10,  1,    50,   5   },
    {53,  245, 63,   -78,  -46,  -99 },
    {120, 1,   15,   2,    75,   5   },
    {95,  21,  -69,  -48,  85,   -87 },
    {146, 1,   40,   2,    100,  5   },
    {75,  53,  -31,  -18,  2,    -76 },
    {171, 1,   65,   2,    125,  5   },
    {244, 84,  -82,  12,   -41,  -67 },
    {196, 1,   91,   2,    -106, 5   },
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
    XASSERT(b && !((a == INT_MIN && b == -1)));
    return a / b;
}

static RaceTrackCell race_cell_native(sint32 index, const sint32 *position)
{
    RaceTrackCell cell;
    cell.section = track_section(index);
    cell.type = cell.section->type;
    cell.count = cell.section->lanes & 15;
    cell.first = race_add(cell.section->first_vertex, track_edge_rules[cell.type].first_vertex_bias);
    cell.second = race_add(cell.section->second_vertex, track_edge_rules[cell.type].second_vertex_bias);
    cell.x = race_sub(position[0] >> 8, (sint32)cell.section->origin[0]);
    cell.z = race_sub(position[2] >> 8, (sint32)cell.section->origin[2]);
    return cell;
}

static uint32 race_outside(const RaceTrackCell *cell, sint32 left, sint32 right)
{
    const TRACK_VERTEX *a = track_vertex(left), *b = track_vertex(right);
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
    if (cell->type == (direction > 0 ? 10 : 9u))
    {
        next = cell->section->link;
        *lane = race_add(*lane, race_sub(track_section(next)->lanes & 15, cell->count));
    }
    else if (cell->type == (direction > 0 ? 8 : 11u))
    {
        if (*lane >= (sint32)(track_section(next)->lanes & 15u))
        {
            next = cell->section->link;
            *lane = race_add(*lane, race_sub(track_section(next)->lanes & 15, cell->count));
        }
    }
    else
    {
        neighbor = track_section(next);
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

static const sint16 race_atan_angles[1025] = {0,   1,   1,   2,   3,   3,   4,   4,   5,   6,   6,   7,   8,   8,   9,   10,  10,  11,  11,  12,  13,  13,  14,  15,  15,  16,  17,  17,  18,  18,  19,  20,  20,  21,  22,  22,  23,  24,  24,  25,  25,  26,  27,  27,  28,  29,  29,  30,  31,  31,  32,  32,  33,  34,  34,  35,  36,  36,  37,  38,  38,  39,  39,  40,  41,  41,  42,  43,  43,  44,  44,  45,  46,  46,  47,  48,  48,  49,  50,  50,  51,  51,  52,  53,  53,  54,  55,  55,  56,  57,  57,  58,  58,  59,  60,  60,  61,  62,  62,  63,  63,  64,  65,  65,  66,  67,  67,  68,  69,  69,  70,  70,  71,  72,  72,  73,  74,  74,  75,  75,  76,  77,  77,  78,  79,  79,  80,  80,  81,  82,  82,  83,  84,  84,  85,  85,  86,  87,  87,  88,  89,  89,  90,  90,  91,  92,  92,  93,  94,  94,  95,  95,  96,  97,  97,  98,  99,  99,  100, 100, 101, 102, 102, 103, 104, 104, 105, 105, 106, 107, 107,
                                              108, 108, 109, 110, 110, 111, 112, 112, 113, 113, 114, 115, 115, 116, 117, 117, 118, 118, 119, 120, 120, 121, 121, 122, 123, 123, 124, 125, 125, 126, 126, 127, 128, 128, 129, 129, 130, 131, 131, 132, 132, 133, 134, 134, 135, 136, 136, 137, 137, 138, 139, 139, 140, 140, 141, 142, 142, 143, 143, 144, 145, 145, 146, 146, 147, 148, 148, 149, 149, 150, 151, 151, 152, 152, 153, 154, 154, 155, 156, 156, 157, 157, 158, 159, 159, 160, 160, 161, 161, 162, 163, 163, 164, 164, 165, 166, 166, 167, 167, 168, 169, 169, 170, 170, 171, 172, 172, 173, 173, 174, 175, 175, 176, 176, 177, 178, 178, 179, 179, 180, 180, 181, 182, 182, 183, 183, 184, 185, 185, 186, 186, 187, 188, 188, 189, 189, 190, 190, 191, 192, 192, 193, 193, 194, 195, 195, 196, 196, 197, 197, 198, 199, 199, 200, 200, 201, 202, 202, 203, 203, 204, 204, 205, 206, 206, 207, 207, 208, 208, 209, 210,
                                              210, 211, 211, 212, 212, 213, 214, 214, 215, 215, 216, 216, 217, 218, 218, 219, 219, 220, 220, 221, 222, 222, 223, 223, 224, 224, 225, 225, 226, 227, 227, 228, 228, 229, 229, 230, 231, 231, 232, 232, 233, 233, 234, 234, 235, 236, 236, 237, 237, 238, 238, 239, 239, 240, 241, 241, 242, 242, 243, 243, 244, 244, 245, 246, 246, 247, 247, 248, 248, 249, 249, 250, 250, 251, 252, 252, 253, 253, 254, 254, 255, 255, 256, 256, 257, 258, 258, 259, 259, 260, 260, 261, 261, 262, 262, 263, 263, 264, 265, 265, 266, 266, 267, 267, 268, 268, 269, 269, 270, 270, 271, 272, 272, 273, 273, 274, 274, 275, 275, 276, 276, 277, 277, 278, 278, 279, 279, 280, 281, 281, 282, 282, 283, 283, 284, 284, 285, 285, 286, 286, 287, 287, 288, 288, 289, 289, 290, 290, 291, 291, 292, 293, 293, 294, 294, 295, 295, 296, 296, 297, 297, 298, 298, 299, 299, 300, 300, 301, 301, 302, 302,
                                              303, 303, 304, 304, 305, 305, 306, 306, 307, 307, 308, 308, 309, 309, 310, 310, 311, 311, 312, 312, 313, 313, 314, 314, 315, 315, 316, 316, 317, 317, 318, 318, 319, 319, 320, 320, 321, 321, 322, 322, 323, 323, 324, 324, 325, 325, 326, 326, 327, 327, 328, 328, 329, 329, 330, 330, 331, 331, 332, 332, 333, 333, 334, 334, 335, 335, 335, 336, 336, 337, 337, 338, 338, 339, 339, 340, 340, 341, 341, 342, 342, 343, 343, 344, 344, 345, 345, 346, 346, 346, 347, 347, 348, 348, 349, 349, 350, 350, 351, 351, 352, 352, 353, 353, 354, 354, 354, 355, 355, 356, 356, 357, 357, 358, 358, 359, 359, 360, 360, 360, 361, 361, 362, 362, 363, 363, 364, 364, 365, 365, 366, 366, 366, 367, 367, 368, 368, 369, 369, 370, 370, 371, 371, 371, 372, 372, 373, 373, 374, 374, 375, 375, 375, 376, 376, 377, 377, 378, 378, 379, 379, 379, 380, 380, 381, 381, 382, 382, 383, 383, 383,
                                              384, 384, 385, 385, 386, 386, 387, 387, 387, 388, 388, 389, 389, 390, 390, 390, 391, 391, 392, 392, 393, 393, 393, 394, 394, 395, 395, 396, 396, 397, 397, 397, 398, 398, 399, 399, 399, 400, 400, 401, 401, 402, 402, 402, 403, 403, 404, 404, 405, 405, 405, 406, 406, 407, 407, 408, 408, 408, 409, 409, 410, 410, 410, 411, 411, 412, 412, 413, 413, 413, 414, 414, 415, 415, 415, 416, 416, 417, 417, 417, 418, 418, 419, 419, 419, 420, 420, 421, 421, 422, 422, 422, 423, 423, 424, 424, 424, 425, 425, 426, 426, 426, 427, 427, 428, 428, 428, 429, 429, 430, 430, 430, 431, 431, 432, 432, 432, 433, 433, 434, 434, 434, 435, 435, 435, 436, 436, 437, 437, 437, 438, 438, 439, 439, 439, 440, 440, 441, 441, 441, 442, 442, 442, 443, 443, 444, 444, 444, 445, 445, 446, 446, 446, 447, 447, 447, 448, 448, 449, 449, 449, 450, 450, 451, 451, 451, 452, 452, 452, 453, 453,
                                              454, 454, 454, 455, 455, 455, 456, 456, 457, 457, 457, 458, 458, 458, 459, 459, 459, 460, 460, 461, 461, 461, 462, 462, 462, 463, 463, 464, 464, 464, 465, 465, 465, 466, 466, 466, 467, 467, 468, 468, 468, 469, 469, 469, 470, 470, 470, 471, 471, 471, 472, 472, 473, 473, 473, 474, 474, 474, 475, 475, 475, 476, 476, 476, 477, 477, 478, 478, 478, 479, 479, 479, 480, 480, 480, 481, 481, 481, 482, 482, 482, 483, 483, 483, 484, 484, 484, 485, 485, 486, 486, 486, 487, 487, 487, 488, 488, 488, 489, 489, 489, 490, 490, 490, 491, 491, 491, 492, 492, 492, 493, 493, 493, 494, 494, 494, 495, 495, 495, 496, 496, 496, 497, 497, 497, 498, 498, 498, 499, 499, 499, 500, 500, 500, 501, 501, 501, 502, 502, 502, 503, 503, 503, 504, 504, 504, 505, 505, 505, 506, 506, 506, 507, 507, 507, 508, 508, 508, 508, 509, 509, 509, 510, 510, 510, 511, 511, 511, 512, 512};

uint32 race_atan2(uint32 x, uint32 z)
{
    FUNCTION_MARKER(0x80043450, "SLUS_009.69");
    uint32 numerator, denominator, origin;
    int subtract;
    if (x == 0 && z == 0)
        return 0;
    if ((sint32)x >= 0)
    {
        if ((sint32)z > 0)
        {
            if ((sint32)x < (sint32)z)
            {
                numerator = (x << 10) + (sint32)z / 2;
                denominator = z;
                origin = 0;
                subtract = 0;
            }
            else
            {
                numerator = (z << 10) + (sint32)x / 2;
                denominator = x;
                origin = 1024;
                subtract = 1;
            }
        }
        else if ((sint32)z < (sint32)(0 - x))
        {
            numerator = (sint32)z / 2 - (x << 10);
            denominator = z;
            origin = 2048;
            subtract = 1;
        }
        else
        {
            numerator = (sint32)x / 2 - (z << 10);
            denominator = x;
            origin = 1024;
            subtract = 0;
        }
    }
    else if ((sint32)z > 0)
    {
        if ((sint32)(0 - x) < (sint32)z)
        {
            numerator = (sint32)z / 2 - (x << 10);
            denominator = z;
            origin = 4096;
            subtract = 1;
        }
        else
        {
            numerator = (sint32)x / 2 - (z << 10);
            denominator = x;
            origin = 3072;
            subtract = 0;
        }
    }
    else if ((sint32)z < (sint32)x)
    {
        numerator = (x << 10) + (sint32)z / 2;
        denominator = z;
        origin = 2048;
        subtract = 0;
    }
    else
    {
        numerator = (z << 10) + (sint32)x / 2;
        denominator = x;
        origin = 3072;
        subtract = 1;
    }
    {
        uint32 index = race_div((sint32)numerator, (sint32)denominator);
        uint32 value;
        if (index > 1024)
        {
            /* recover the octant ratio only after an out-of-range wrapped division */
            uint32 ax = (sint32)x < 0 ? 0 - x : x;
            uint32 az = (sint32)z < 0 ? 0 - z : z;
            uint32 smaller = ax < az ? ax : az;
            uint32 larger = ax < az ? az : ax;
            index = (uint32)((((uint64)smaller << 10) + larger / 2) / larger);
        }
        value = race_atan_angles[index];
        return subtract ? origin - value : origin + value;
    }
}

uint32 track_find(TRACK_LOCATION *state, const sint32 *position)
{
    FUNCTION_MARKER(0x8002C188, "SLUS_009.69");
    sint32 lane = state->lane, index = state->section;
    uint32 result;
    if (race_config.track_kind)
    {
        sint32 lower = 0, upper = track_world.arena_last_section;
        sint32 angle = race_atan2(position[2] >> 8, position[0] >> 8);
        while (lower != upper)
        {
            sint32 middle = race_add(race_add(lower, upper), 1) >> 1;
            if (angle >= track_world.arena_sections[(uint32)middle].angle)
                lower = middle;
            else
                upper = race_sub(middle, 1);
        }
        state->section = (sint16)lower;
    }
    else
    {
        RaceTrackCell cell = race_cell_native(index, position), next;
        uint32 allowed = lane ? 15 : track_edge_rules[cell.type].left_mask & 15;
        uint32 mask = 0, bit;
        sint32 neighbor, shift;
        if (lane == (sint32)cell.count - 1)
            allowed &= track_edge_rules[cell.type].right_mask;
        for (bit = 1; bit <= 8; bit <<= 1)
        {
            if (allowed & bit && race_edge(&cell, lane, bit))
                mask |= bit;
        }
        if (mask == 1 || mask == 4)
        {
            shift = mask == 1 ? -1 : 1;
            allowed = 15;
            if (shift < 0 && lane - 1 <= 0)
                allowed = track_edge_rules[cell.type].left_mask;
            if (shift > 0 && lane + 1 >= (sint32)cell.count - 1)
                allowed = track_edge_rules[cell.type].right_mask;
            if (allowed & 2 && race_edge(&cell, lane + shift, 2))
            {
                neighbor = race_neighbor(&cell, index, &lane, 1);
                race_progress(state, 1);
                state->section = (sint16)neighbor;
            }
            else if (allowed & 8 && race_edge(&cell, lane + shift, 8))
            {
                state->section = (sint16)race_neighbor(&cell, index, &lane, -1);
                race_progress(state, -1);
            }
            state->lane = (uint8)(lane + shift);
        }
        else if (mask == 2 || mask == 3 || mask == 6 || mask == 8 || mask == 9 || mask == 12)
        {
            sint32 direction = mask < 8 ? 1 : -1;
            neighbor = race_neighbor(&cell, index, &lane, direction);
            race_progress(state, direction);
            next = race_cell_native(neighbor, position);
            allowed = lane <= 0 ? track_edge_rules[next.type].left_mask : 15;
            if (mask == 2 || mask == 8)
            {
                if (lane >= (sint32)next.count - 1)
                    allowed &= track_edge_rules[next.type].right_mask;
                if (allowed & 1 && race_edge(&next, lane, 1))
                    --lane;
                else if (allowed & 4 && race_edge(&next, lane, 4))
                    ++lane;
            }
            else if (mask == 3 || mask == 9)
            {
                if (allowed & 1 && race_edge(&next, lane, 1))
                {
                    allowed = lane - 1 <= 0 ? track_edge_rules[next.type].left_mask : 15;
                    bit = mask == 3 ? 8 : 2;
                    if (allowed & bit && race_edge(&next, lane - 1, bit))
                    {
                        state->lane = (uint8)(state->lane - 1);
                        goto complete;
                    }
                    --lane;
                }
            }
            else
            {
                allowed = lane >= (sint32)next.count - 1 ? track_edge_rules[next.type].right_mask : 15;
                if (allowed & 4 && race_edge(&next, lane, 4))
                {
                    allowed = lane + 1 >= (sint32)next.count - 1 ? track_edge_rules[next.type].right_mask : 15;
                    bit = mask == 6 ? 8 : 2;
                    if (allowed & bit && race_edge(&next, lane + 1, bit))
                    {
                        state->lane = (uint8)(state->lane + 1);
                        goto complete;
                    }
                    ++lane;
                }
            }
            state->lane = (uint8)lane;
            state->section = (sint16)neighbor;
        }
    }
complete:
    result = state->lane < 129;
    if (!result)
        state->lane = 0;
    return result;
}

static void race_triangle_normal(sint32 first, sint32 second, sint32 third, sint16 *output)
{
    const TRACK_VERTEX *a = track_vertex((uint32)(sint16)first);
    const TRACK_VERTEX *b = track_vertex((uint32)(sint16)second);
    const TRACK_VERTEX *c = track_vertex((uint32)(sint16)third);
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
    FUNCTION_MARKER(0x8002EDE0, "SLUS_009.69");
    if (!race_config.track_kind)
    {
        RaceTrackCell cell = race_cell_native(state->section, position);
        sint32 lane = state->lane;
        sint32 a = race_add(cell.first, lane), b = race_add(cell.second, lane);
        uint32 selection = 0;
        if (!lane)
        {
            if (cell.type < 1 || cell.type > 11)
                return 0;
            if (cell.type == 3 || cell.type == 4)
                selection = 2;
            else if (cell.type == 6 || cell.type == 7)
                selection = 1;
            else
                selection = race_outside(&cell, a, race_add(b, 1)) ? 1 : 0;
        }
        else if (lane == (sint32)cell.count - 1)
        {
            if (cell.type < 1 || cell.type > 11)
                return 0;
            if (cell.type == 2 || cell.type == 4)
                selection = 0;
            else if (cell.type == 5 || cell.type == 7)
                selection = 3;
            else
                selection = race_outside(&cell, a, race_add(b, 1)) ? 1 : 0;
        }
        else
            selection = race_outside(&cell, a, race_add(b, 1)) ? 1 : 0;
        if (selection == 1)
            race_triangle_normal(a, race_add(b, 1), race_add(a, 1), output);
        else if (selection == 2)
            race_triangle_normal(race_add(a, 1), b, race_add(b, 1), output);
        else if (selection == 3)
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
    return 1;
}
