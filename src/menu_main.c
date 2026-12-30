#include "game.h"
#include "psx_gpu.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static void menu_run(void);

/* driver presets from PRES.BIN at 0x800A9BB0 */
const DRIVER_PROFILE driver_profiles[160] = {
    {"PLAYER 1",  {{24, 0, 0, 0}, {27, 17, 25, 0}},   0,  {0, 9, 0, 5, 0, 0, 0, 0}, 128},
    {"RAYMOND",   {{0, 7, 31, 0}, {0, 7, 31, 0}},     41, {9, 4, 5, 5, 9, 7, 6, 9}, 100},
    {"TOMMY T",   {{31, 14, 1, 0}, {31, 14, 1, 0}},   31, {9, 4, 7, 5, 9, 7, 6, 3}, 100},
    {"TED",       {{22, 16, 6, 0}, {18, 31, 4, 0}},   2,  {7, 3, 7, 5, 7, 7, 7, 5}, 128},
    {"JACK",      {{22, 6, 12, 0}, {9, 4, 31, 0}},    3,  {7, 3, 5, 3, 5, 8, 8, 5}, 128},
    {"LIL TONY",  {{18, 0, 7, 0}, {31, 4, 4, 0}},     4,  {7, 6, 8, 5, 3, 8, 8, 3}, 128},
    {"DAZ T",     {{0, 0, 0, 0}, {31, 31, 1, 0}},     29, {6, 6, 8, 5, 9, 8, 9, 7}, 128},
    {"DAZ K",     {{31, 0, 0, 0}, {0, 12, 17, 0}},    38, {8, 7, 9, 5, 9, 9, 9, 8}, 128},
    {"M PALMER",  {{0, 12, 17, 0}, {31, 10, 18, 0}},  40, {8, 7, 9, 3, 9, 9, 9, 8}, 128},
    {"MADMATT",   {{0, 0, 0, 0}, {3, 0, 13, 0}},      25, {8, 7, 9, 3, 9, 9, 9, 7}, 128},
    {"GARETH",    {{5, 19, 15, 0}, {4, 21, 31, 0}},   5,  {7, 6, 7, 3, 7, 8, 8, 6}, 128},
    {"ERIK",      {{0, 6, 18, 0}, {18, 0, 15, 0}},    6,  {6, 6, 5, 6, 7, 8, 8, 6}, 128},
    {"DAVEY B",   {{1, 21, 15, 0}, {0, 0, 0, 0}},     8,  {5, 8, 5, 6, 3, 7, 8, 3}, 128},
    {"JOHN",      {{0, 3, 20, 0}, {31, 31, 31, 0}},   9,  {4, 8, 5, 6, 5, 9, 7, 3}, 128},
    {"SWORDSMAN", {{22, 23, 23, 0}, {22, 23, 23, 0}}, 12, {4, 8, 4, 6, 4, 9, 7, 4}, 100},
    {"STEVE",     {{0, 11, 0, 0}, {23, 31, 4, 0}},    7,  {2, 8, 2, 7, 4, 9, 7, 4}, 128},
    {"PLAYER 1",  {{24, 0, 0, 0}, {27, 17, 25, 0}},   14, {0, 9, 0, 5, 0, 0, 0, 0}, 128},
    {"RAYMOND",   {{0, 7, 31, 0}, {0, 7, 31, 0}},     41, {5, 4, 5, 5, 9, 3, 6, 9}, 100},
    {"TOMMY T",   {{31, 14, 1, 0}, {31, 14, 1, 0}},   31, {5, 4, 7, 5, 9, 3, 6, 3}, 100},
    {"TED",       {{22, 16, 6, 0}, {18, 31, 4, 0}},   2,  {7, 3, 7, 5, 7, 3, 6, 5}, 128},
    {"JACK",      {{22, 6, 12, 0}, {9, 4, 4, 0}},     4,  {7, 3, 5, 1, 5, 9, 7, 5}, 128},
    {"BUBBER",    {{18, 0, 7, 0}, {31, 4, 4, 0}},     8,  {7, 6, 5, 5, 3, 9, 8, 3}, 128},
    {"HANK",      {{15, 0, 15, 0}, {31, 0, 31, 0}},   1,  {6, 6, 6, 5, 5, 8, 9, 7}, 128},
    {"ALEX K",    {{0, 12, 17, 0}, {31, 0, 0, 0}},    11, {8, 7, 9, 5, 5, 8, 9, 8}, 128},
    {"M PALMER",  {{0, 12, 17, 0}, {31, 10, 18, 0}},  40, {8, 7, 9, 0, 9, 8, 9, 8}, 128},
    {"MADMATT",   {{0, 0, 0, 0}, {3, 0, 13, 0}},      25, {8, 7, 9, 3, 9, 8, 9, 7}, 128},
    {"STEELE",    {{5, 19, 16, 0}, {4, 21, 31, 0}},   8,  {7, 6, 7, 3, 5, 8, 8, 6}, 128},
    {"ERIK",      {{0, 6, 18, 0}, {18, 0, 15, 0}},    6,  {6, 8, 5, 5, 5, 9, 8, 6}, 128},
    {"DAVEY B",   {{1, 21, 15, 0}, {0, 0, 0, 0}},     5,  {5, 8, 5, 5, 3, 9, 8, 6}, 128},
    {"JOHNO",     {{0, 3, 20, 0}, {31, 31, 31, 0}},   9,  {4, 8, 5, 4, 5, 9, 7, 6}, 128},
    {"SWORDSMAN", {{22, 23, 23, 0}, {22, 23, 23, 0}}, 12, {4, 8, 4, 6, 3, 9, 7, 4}, 90 },
    {"KEV",       {{0, 11, 0, 0}, {23, 31, 4, 0}},    7,  {2, 7, 0, 6, 1, 9, 7, 4}, 128},
    {"PLAYER 1",  {{24, 0, 0, 0}, {27, 17, 25, 0}},   14, {0, 9, 0, 5, 0, 0, 0, 0}, 128},
    {"RAYMOND",   {{0, 7, 31, 0}, {0, 7, 31, 0}},     41, {9, 4, 5, 5, 9, 3, 6, 9}, 90 },
    {"TOMMY T",   {{31, 31, 0, 0}, {0, 0, 0, 0}},     31, {9, 4, 7, 5, 9, 3, 6, 3}, 128},
    {"KENNY",     {{18, 0, 5, 0}, {18, 0, 5, 0}},     1,  {7, 3, 7, 5, 7, 3, 6, 5}, 90 },
    {"TED",       {{22, 16, 6, 0}, {18, 31, 4, 0}},   2,  {8, 5, 5, 1, 5, 5, 7, 5}, 128},
    {"LIL TONY",  {{18, 0, 7, 0}, {31, 4, 4, 0}},     4,  {8, 5, 5, 5, 3, 5, 8, 3}, 128},
    {"DAZ T",     {{0, 0, 0, 0}, {31, 31, 1, 0}},     29, {6, 6, 6, 5, 9, 9, 9, 7}, 90 },
    {"DAZ K",     {{31, 0, 0, 0}, {31, 0, 0, 0}},     5,  {8, 7, 9, 5, 5, 9, 9, 8}, 128},
    {"M PALMER",  {{0, 12, 17, 0}, {31, 10, 18, 0}},  40, {8, 7, 9, 0, 9, 9, 9, 8}, 128},
    {"MADMATT",   {{0, 0, 0, 0}, {3, 0, 13, 0}},      25, {8, 7, 9, 3, 9, 9, 9, 7}, 128},
    {"STEELE",    {{5, 19, 16, 0}, {24, 4, 8, 0}},    6,  {8, 7, 9, 3, 5, 9, 9, 6}, 128},
    {"ERIK",      {{0, 16, 18, 0}, {18, 0, 15, 0}},   8,  {8, 7, 9, 5, 5, 9, 9, 6}, 128},
    {"DAVEY B",   {{1, 21, 15, 0}, {0, 0, 0, 0}},     9,  {5, 6, 6, 5, 3, 9, 9, 3}, 128},
    {"MIKEY P",   {{0, 3, 20, 0}, {31, 31, 31, 0}},   10, {4, 6, 5, 4, 5, 9, 7, 3}, 128},
    {"SWORDSMAN", {{23, 23, 23, 0}, {10, 10, 10, 0}}, 12, {4, 9, 4, 6, 4, 9, 7, 4}, 128},
    {"DAVID",     {{0, 11, 0, 0}, {23, 31, 4, 0}},    7,  {2, 9, 0, 7, 4, 9, 7, 4}, 128},
    {"PLAYER 1",  {{24, 0, 0, 0}, {27, 17, 25, 0}},   46, {0, 9, 0, 5, 0, 0, 0, 0}, 128},
    {"RAYMOND",   {{0, 7, 31, 0}, {0, 7, 31, 0}},     41, {9, 4, 5, 5, 9, 3, 6, 9}, 128},
    {"DINO",      {{0, 0, 0, 0}, {31, 31, 1, 0}},     41, {9, 4, 7, 5, 9, 3, 6, 3}, 128},
    {"BURTON",    {{31, 31, 1, 0}, {18, 0, 5, 0}},    41, {7, 3, 7, 5, 7, 3, 6, 5}, 128},
    {"CHRISTIAN", {{31, 0, 5, 0}, {3, 0, 5, 0}},      41, {7, 3, 5, 1, 5, 5, 7, 5}, 128},
    {"LIL TONY ", {{18, 0, 7, 0}, {31, 4, 4, 0}},     4,  {7, 6, 5, 5, 3, 5, 8, 3}, 128},
    {"SPARKY ",   {{15, 0, 15, 0}, {31, 0, 31, 0}},   29, {6, 6, 6, 5, 5, 5, 9, 7}, 128},
    {"DAZ K ",    {{31, 0, 0, 0}, {31, 0, 0, 0}},     5,  {8, 7, 9, 5, 5, 6, 9, 8}, 128},
    {"M PALMER ", {{0, 12, 17, 0}, {31, 10, 18, 0}},  40, {8, 7, 9, 0, 9, 6, 9, 8}, 128},
    {"MADMATT",   {{0, 0, 0, 0}, {3, 0, 13, 0}},      25, {8, 7, 9, 3, 9, 5, 8, 7}, 128},
    {"GARETH ",   {{5, 19, 18, 0}, {18, 0, 15, 0}},   22, {7, 6, 7, 3, 5, 5, 8, 6}, 128},
    {"ERIK ",     {{0, 16, 18, 0}, {13, 0, 2, 0}},    8,  {6, 6, 5, 5, 5, 5, 7, 6}, 128},
    {"DAVEY B ",  {{1, 21, 15, 0}, {0, 0, 0, 0}},     9,  {5, 6, 5, 5, 3, 6, 7, 3}, 128},
    {"JACK",      {{0, 3, 20, 0}, {31, 31, 31, 0}},   30, {4, 6, 5, 4, 5, 6, 7, 3}, 128},
    {"SWORDSMAN", {{23, 23, 23, 0}, {10, 10, 10, 0}}, 12, {4, 7, 4, 6, 4, 7, 7, 4}, 128},
    {"JIM ",      {{0, 11, 0, 0}, {23, 31, 4, 0}},    45, {2, 7, 0, 7, 4, 7, 7, 4}, 128},
    {"PLAYER 1",  {{24, 0, 0, 0}, {27, 17, 25, 0}},   46, {0, 9, 0, 5, 0, 0, 0, 0}, 128},
    {"RAYMOND",   {{0, 7, 31, 0}, {0, 7, 31, 0}},     41, {9, 4, 5, 5, 9, 3, 6, 9}, 100},
    {"DINO",      {{0, 0, 0, 0}, {31, 31, 1, 0}},     41, {9, 4, 7, 5, 9, 3, 6, 3}, 90 },
    {"BURTON",    {{31, 31, 1, 0}, {18, 0, 5, 0}},    41, {7, 3, 7, 5, 7, 3, 6, 5}, 100},
    {"CHRISTIAN", {{31, 0, 5, 0}, {3, 0, 5, 0}},      41, {7, 3, 5, 1, 5, 5, 7, 5}, 100},
    {"LIL TONY",  {{18, 0, 7, 0}, {31, 4, 4, 0}},     4,  {7, 6, 5, 5, 3, 5, 8, 3}, 128},
    {"SPARKY",    {{15, 0, 15, 0}, {31, 0, 31, 0}},   29, {6, 6, 6, 5, 5, 5, 9, 7}, 128},
    {"DAZ K",     {{31, 0, 0, 0}, {31, 0, 0, 0}},     5,  {8, 7, 9, 5, 5, 6, 9, 8}, 128},
    {"M PALMER",  {{0, 12, 17, 0}, {31, 10, 18, 0}},  40, {8, 7, 9, 0, 9, 6, 9, 8}, 128},
    {"MADMATT",   {{0, 0, 0, 0}, {3, 0, 13, 0}},      25, {8, 7, 9, 3, 9, 8, 8, 7}, 128},
    {"GARETH",    {{5, 19, 18, 0}, {18, 0, 15, 0}},   22, {7, 6, 7, 3, 5, 8, 8, 6}, 128},
    {"ERIK",      {{0, 16, 18, 0}, {13, 0, 2, 0}},    8,  {6, 6, 5, 2, 5, 8, 7, 6}, 128},
    {"DAVEY B",   {{1, 21, 15, 0}, {0, 0, 0, 0}},     9,  {5, 6, 5, 5, 3, 8, 8, 3}, 128},
    {"JACK",      {{0, 3, 20, 0}, {31, 31, 31, 0}},   30, {4, 6, 5, 8, 5, 8, 8, 3}, 128},
    {"SWORDSMAN", {{23, 23, 23, 0}, {10, 10, 10, 0}}, 12, {4, 7, 4, 8, 4, 8, 8, 4}, 128},
    {"CHRIS",     {{0, 11, 0, 0}, {23, 31, 4, 0}},    45, {2, 7, 0, 8, 4, 8, 9, 4}, 100},
    {"BERT ",     {{18, 0, 7, 0}, {31, 13, 18, 0}},   47, {0, 3, 3, 5, 0, 1, 9, 1}, 128},
    {"BERT ",     {{18, 0, 7, 0}, {31, 13, 18, 0}},   0,  {0, 3, 3, 5, 0, 1, 9, 1}, 128},
    {"ZACHARY ",  {{20, 12, 24, 0}, {0, 31, 31, 0}},  1,  {0, 3, 5, 5, 0, 1, 9, 2}, 128},
    {"BUDDY ",    {{12, 0, 0, 0}, {24, 0, 0, 0}},     2,  {0, 4, 5, 5, 0, 1, 9, 2}, 128},
    {"RAYMOND ",  {{0, 31, 31, 0}, {24, 4, 8, 0}},    3,  {0, 4, 4, 5, 0, 1, 9, 2}, 128},
    {"JERRY ",    {{15, 0, 31, 0}, {31, 31, 0, 0}},   4,  {0, 5, 4, 6, 0, 4, 9, 3}, 128},
    {"ROMANY ",   {{23, 0, 11, 0}, {17, 31, 18, 0}},  5,  {0, 5, 2, 6, 0, 4, 9, 3}, 128},
    {"VERITY ",   {{13, 31, 2, 0}, {31, 31, 24, 0}},  6,  {0, 6, 3, 6, 0, 8, 9, 3}, 128},
    {"HEINZ ",    {{5, 31, 22, 0}, {0, 26, 17, 0}},   7,  {0, 6, 5, 6, 5, 9, 9, 3}, 128},
    {"APHELIA ",  {{31, 31, 24, 0}, {31, 17, 2, 0}},  8,  {0, 7, 5, 3, 5, 9, 9, 2}, 128},
    {"KIRBY",     {{0, 31, 31, 0}, {0, 18, 24, 0}},   9,  {0, 7, 0, 3, 5, 9, 9, 2}, 128},
    {"JAMES",     {{8, 0, 24, 0}, {0, 31, 31, 0}},    10, {0, 7, 0, 3, 5, 9, 6, 2}, 128},
    {"TED",       {{18, 26, 31, 0}, {31, 8, 12, 0}},  11, {0, 7, 0, 2, 0, 9, 5, 3}, 128},
    {"NEWMAN",    {{31, 0, 0, 0}, {31, 0, 0, 0}},     12, {0, 7, 0, 2, 0, 9, 5, 1}, 128},
    {"SMUVV ",    {{0, 20, 20, 0}, {0, 20, 20, 0}},   13, {0, 7, 0, 2, 0, 9, 4, 1}, 128},
    {"SPIDER ",   {{0, 11, 0, 0}, {23, 31, 4, 0}},    14, {0, 7, 0, 2, 0, 9, 4, 1}, 128},
    {"KEITH ",    {{18, 0, 7, 0}, {31, 13, 18, 0}},   47, {4, 3, 3, 5, 0, 1, 9, 1}, 128},
    {"TANYA ",    {{20, 12, 24, 0}, {0, 31, 31, 0}},  0,  {3, 3, 5, 5, 0, 1, 9, 6}, 128},
    {"FUDGE",     {{12, 0, 0, 0}, {24, 0, 0, 0}},     1,  {3, 4, 5, 5, 0, 1, 9, 6}, 128},
    {"DISCO",     {{0, 31, 31, 0}, {24, 4, 8, 0}},    2,  {3, 4, 4, 5, 0, 1, 9, 6}, 128},
    {"DANNY",     {{15, 0, 31, 0}, {31, 31, 0, 0}},   3,  {3, 5, 4, 6, 0, 4, 9, 6}, 128},
    {"NIKITA",    {{23, 0, 11, 0}, {17, 31, 18, 0}},  4,  {1, 5, 2, 6, 0, 4, 9, 5}, 128},
    {"JAMES",     {{13, 31, 2, 0}, {31, 31, 24, 0}},  5,  {1, 6, 3, 6, 5, 8, 9, 5}, 128},
    {"SLADE",     {{5, 31, 22, 0}, {0, 26, 17, 0}},   6,  {1, 6, 5, 6, 5, 8, 9, 6}, 128},
    {"JULIO",     {{31, 31, 24, 0}, {31, 17, 2, 0}},  7,  {2, 3, 5, 3, 5, 8, 8, 5}, 128},
    {"NIKKI",     {{0, 31, 31, 0}, {0, 18, 24, 0}},   8,  {2, 3, 2, 3, 5, 8, 8, 5}, 128},
    {"SPARTACUS", {{8, 0, 24, 0}, {0, 31, 31, 0}},    9,  {1, 3, 2, 3, 9, 9, 9, 5}, 128},
    {"MICKEY",    {{18, 26, 31, 0}, {31, 8, 12, 0}},  10, {1, 2, 2, 3, 0, 9, 9, 9}, 128},
    {"LOMBARD",   {{31, 0, 0, 0}, {31, 0, 0, 0}},     11, {1, 2, 2, 3, 0, 9, 9, 2}, 128},
    {"TONY K",    {{0, 20, 20, 0}, {0, 20, 20, 0}},   12, {1, 2, 1, 6, 0, 9, 6, 2}, 128},
    {"CHRIS",     {{13, 31, 27, 0}, {0, 17, 6, 0}},   13, {1, 2, 1, 6, 0, 9, 6, 1}, 128},
    {"DANNY",     {{0, 0, 31, 0}, {31, 0, 0, 0}},     14, {4, 3, 1, 6, 0, 9, 5, 1}, 128},
    {"PLAYER L",  {{0, 0, 0, 0}, {0, 0, 0, 0}},       40, {0, 9, 0, 5, 0, 0, 0, 0}, 90 },
    {"SCOTT",     {{4, 10, 20, 0}, {0, 23, 31, 0}},   0,  {5, 8, 5, 5, 4, 3, 6, 9}, 50 },
    {"VIRGIL",    {{4, 10, 20, 0}, {30, 31, 4, 0}},   1,  {5, 7, 7, 5, 4, 3, 6, 3}, 50 },
    {"JOHN",      {{31, 15, 28, 0}, {4, 10, 20, 0}},  4,  {5, 6, 7, 5, 2, 3, 6, 5}, 50 },
    {"GORDON",    {{31, 13, 5, 0}, {4, 10, 20, 0}},   3,  {5, 7, 5, 1, 3, 5, 7, 5}, 50 },
    {"ALEX",      {{24, 4, 8, 0}, {24, 4, 8, 0}},     2,  {5, 7, 5, 5, 3, 5, 8, 3}, 20 },
    {"JOBBER",    {{24, 4, 8, 0}, {18, 0, 15, 0}},    5,  {5, 6, 6, 5, 5, 5, 9, 7}, 20 },
    {"JESSILYN",  {{6, 3, 10, 0}, {24, 4, 8, 0}},     6,  {7, 2, 9, 5, 5, 6, 9, 8}, 20 },
    {"NAOMI",     {{0, 6, 18, 0}, {24, 4, 8, 0}},     7,  {7, 7, 9, 0, 3, 6, 9, 8}, 20 },
    {"ALAN",      {{31, 31, 31, 0}, {18, 17, 0, 0}},  2,  {7, 2, 9, 3, 4, 5, 8, 7}, 60 },
    {"HOGAN",     {{31, 31, 31, 0}, {31, 0, 5, 0}},   8,  {7, 4, 7, 3, 4, 5, 8, 6}, 60 },
    {"SWORDSMAN", {{10, 10, 10, 0}, {31, 31, 31, 0}}, 12, {7, 4, 5, 5, 5, 5, 7, 6}, 60 },
    {"TEAL",      {{1, 21, 15, 0}, {31, 31, 31, 0}},  9,  {6, 6, 5, 5, 3, 6, 7, 3}, 60 },
    {"MADMATT",   {{0, 0, 0, 0}, {3, 0, 13, 0}},      25, {5, 6, 5, 4, 7, 6, 7, 3}, 90 },
    {"BRUNO",     {{0, 0, 0, 0}, {1, 20, 18, 0}},     10, {5, 7, 4, 6, 7, 7, 7, 4}, 90 },
    {"JIM",       {{0, 0, 0, 0}, {0, 0, 0, 0}},       27, {5, 7, 0, 7, 9, 7, 7, 4}, 90 },
    {"PLAYER L",  {{0, 0, 0, 0}, {0, 0, 0, 0}},       40, {5, 9, 5, 5, 5, 5, 5, 5}, 90 },
    {"SCOTT",     {{4, 10, 20, 0}, {0, 23, 31, 0}},   0,  {5, 8, 5, 5, 4, 3, 6, 9}, 70 },
    {"VIRGIL",    {{4, 10, 20, 0}, {30, 31, 4, 0}},   1,  {5, 7, 7, 5, 4, 3, 6, 3}, 70 },
    {"JOHN",      {{31, 15, 28, 0}, {4, 10, 20, 0}},  4,  {5, 6, 7, 5, 2, 3, 6, 5}, 70 },
    {"GORDON",    {{31, 13, 5, 0}, {4, 10, 20, 0}},   3,  {5, 7, 5, 1, 3, 5, 7, 5}, 70 },
    {"ALEX",      {{24, 4, 8, 0}, {24, 4, 8, 0}},     2,  {5, 7, 5, 5, 9, 5, 8, 3}, 90 },
    {"JOBBER",    {{24, 4, 8, 0}, {18, 0, 15, 0}},    5,  {5, 6, 6, 5, 5, 5, 9, 7}, 90 },
    {"JESSILYN",  {{6, 3, 10, 0}, {24, 4, 8, 0}},     6,  {7, 2, 9, 5, 5, 6, 9, 8}, 90 },
    {"NAOMI",     {{0, 6, 18, 0}, {24, 4, 8, 0}},     7,  {7, 7, 9, 0, 3, 6, 9, 8}, 90 },
    {"ALAN",      {{31, 31, 31, 0}, {18, 17, 0, 0}},  2,  {7, 2, 9, 3, 4, 5, 8, 7}, 60 },
    {"HOGAN",     {{31, 31, 31, 0}, {31, 0, 5, 0}},   8,  {7, 4, 7, 3, 4, 5, 8, 6}, 60 },
    {"SWORDSMAN", {{10, 10, 10, 0}, {31, 31, 31, 0}}, 12, {7, 4, 5, 5, 5, 5, 7, 6}, 50 },
    {"TEAL",      {{1, 21, 15, 0}, {31, 31, 31, 0}},  9,  {6, 6, 5, 5, 3, 6, 7, 3}, 50 },
    {"MADMATT",   {{0, 0, 0, 0}, {3, 0, 13, 0}},      25, {5, 6, 5, 4, 9, 6, 7, 3}, 100},
    {"BRUNO",     {{0, 0, 0, 0}, {1, 20, 18, 0}},     10, {5, 7, 4, 6, 9, 7, 7, 4}, 100},
    {"JIM",       {{0, 0, 0, 0}, {0, 0, 0, 0}},       27, {5, 7, 1, 7, 9, 7, 7, 4}, 100},
    {"PLAYER 1",  {{24, 0, 0, 0}, {27, 17, 25, 0}},   14, {0, 9, 0, 5, 0, 0, 0, 0}, 60 },
    {"RAYMOND",   {{0, 7, 31, 0}, {0, 7, 31, 0}},     41, {9, 4, 5, 5, 9, 3, 6, 9}, 90 },
    {"TOMMY T",   {{31, 31, 0, 0}, {0, 0, 0, 0}},     31, {9, 4, 7, 5, 9, 3, 6, 3}, 90 },
    {"KENNY",     {{18, 0, 5, 0}, {18, 0, 5, 0}},     1,  {7, 3, 7, 5, 7, 3, 6, 5}, 128},
    {"TED",       {{22, 16, 6, 0}, {18, 31, 4, 0}},   2,  {8, 5, 5, 1, 5, 5, 7, 5}, 128},
    {"LIL TONY",  {{18, 0, 7, 0}, {31, 4, 4, 0}},     4,  {8, 5, 5, 5, 3, 5, 8, 3}, 128},
    {"DAZ T",     {{0, 0, 0, 0}, {31, 31, 1, 0}},     29, {6, 6, 6, 5, 9, 9, 9, 7}, 128},
    {"DAZ K",     {{31, 0, 0, 0}, {31, 0, 0, 0}},     5,  {8, 7, 9, 5, 5, 9, 9, 8}, 128},
    {"M PALMER",  {{0, 12, 17, 0}, {31, 10, 18, 0}},  40, {8, 7, 9, 0, 9, 9, 9, 8}, 128},
    {"MADMATT",   {{0, 0, 0, 0}, {3, 0, 13, 0}},      25, {8, 7, 9, 3, 9, 9, 9, 7}, 128},
    {"STEELE",    {{5, 19, 16, 0}, {24, 4, 8, 0}},    6,  {8, 7, 9, 3, 5, 9, 9, 6}, 128},
    {"ERIK",      {{0, 16, 18, 0}, {18, 0, 15, 0}},   8,  {8, 7, 9, 5, 5, 9, 9, 6}, 128},
    {"DAVEY B",   {{1, 21, 15, 0}, {0, 0, 0, 0}},     9,  {5, 6, 6, 5, 3, 9, 9, 3}, 128},
    {"MIKEY P",   {{0, 3, 20, 0}, {31, 31, 31, 0}},   10, {4, 6, 5, 4, 5, 9, 7, 3}, 128},
    {"SWORDSMAN", {{23, 23, 23, 0}, {10, 10, 10, 0}}, 12, {4, 9, 4, 6, 4, 9, 7, 4}, 128},
    {"DAVID",     {{0, 11, 0, 0}, {23, 31, 4, 0}},    7,  {2, 9, 0, 7, 4, 9, 7, 4}, 128},
};

DRIVER_PROFILE race_roster[16];

static const sint32 menu_camera_pos[3] = {0, 0, 0};
static const sint16 menu_camera_angle[3] = {0, 0, 2048};

MENU_ARCHIVE menu_cars, menu_flags, menu_logos;

static struct
{
    TIM_HEADER header;
    uint16 pixels[256][512];
} menu_background_tim;

static void menu_load_screen_tim(const char *path, void *file, uint32 bytes, uint32 width, uint32 height)
{
    const TIM_HEADER *header = file;
    {
        sint32 loaded = bytes >= sizeof(*header) && data_file_read(path, file, bytes) == bytes && header->magic == 16 && header->mode == 2 && header->block.bytes == bytes - 8 && header->block.width == width && header->block.height == height;
        XASSERT(loaded);
    }
}

static MENU_ARCHIVE menu_load_archive(const char *path)
{
    MENU_ARCHIVE archive;
    uint32 capacity = data_file_aligned_size(path, 1);
    uint8 *data = malloc(capacity);
    XASSERT(data);
    archive.bytes = data_file_read(path, data, capacity);
    archive.data = data;
    return archive;
}

RNC_RECORD menu_archive_record(const MENU_ARCHIVE *archive, const uint32 *offsets, uint32 count, uint32 index)
{
    uint32 i, start, end = archive->bytes;
    XASSERT(index < count && offsets[index] < end);
    start = offsets[index];
    /* the flag directory is unsorted and can share records */
    for (i = 0; i < count; ++i)
    {
        if (offsets[i] > start && offsets[i] < end)
            end = offsets[i];
    }
    return rnc_record(archive->data + start, end - start);
}

static void menu_release_archive(MENU_ARCHIVE *archive)
{
    free(archive->data);
    archive->data = NULL;
    archive->bytes = 0;
}

void menu_upload_image(const RNC_RECORD *record, const char *texture_name)
{
    uint32 bytes = rnc_capacity(record);
    const TEXTURE_RECORD *texture;
    uint32 clut, page;
    PSX_RECT rectangle;
    uint8 *pixels = malloc(bytes);
    XASSERT(pixels);
    rnc_unpack(record, pixels, bytes < 65536 ? bytes : 65536);
    texture = texture_lookup(texture_name);
    clut = texture->clut;
    rectangle.y = (sint16)(clut >> 6);
    rectangle.w = 256;
    rectangle.h = 1;
    rectangle.x = (sint16)((clut & 63) << 4);
    {
        sint32 loaded = record->decoded_bytes >= 544 && gpu_load_image_span(&rectangle, pixels + 20, record->decoded_bytes - 20) >= 0;
        XASSERT(loaded);
    }
    DrawSync(0);
    page = texture->tpage;
    rectangle.x = (sint16)((texture->u >> 1) + (page << 6 & 0x3FF));
    rectangle.w = 128;
    rectangle.y = (sint16)(texture->v + (page << 4 & 0x100) + (page >> 2 & 0x200));
    rectangle.h = texture->h;
    {
        sint32 loaded = gpu_load_image_span(&rectangle, pixels + 544, record->decoded_bytes - 544) >= 0;
        XASSERT(loaded);
    }
    DrawSync(0);
    free(pixels);
}

/* Full reachable CFG from PRES.BIN 80092410 through 80092798 */
void menu_enter(void)
{
    FUNCTION_MARKER(0x80092410, "PRES.BIN");
    uint32 tex_bytes;
    uint8 *records;
    uint8 *vram;
    uint32 x, y;
    uint32 random, divisor;
    PSX_RECT rectangle;
    resource_heap_init(MENU_RESOURCE_BYTES);
    if (menu_session.card_events_initialized == 0)
    {
        card_events_init();
        menu_session.card_events_initialized = 1;
    }
    frame_init_ordering_tables(0x1101);
    projection_set_ot_depth_shift(2);
    vram = malloc(0x80000);
    XASSERT(vram);
    texture_upload_vram(vram, data_file_read("FRONTEND\\STATIC.VRM", vram, 0x80000));
    DrawSync(0);
    free(vram);
    records = resource_heap_alloc(0x800);
    tex_bytes = data_file_read("FRONTEND\\FRONTEND.TEX", records, 0x800);
    texture_catalog_set(records, resource_texture_code(records), tex_bytes);
    vehicle_load_logos();
    menu_reset_selections();
    menu_cars = menu_load_archive("FRONTEND\\CARS\\CARS.BIN");
    menu_flags = menu_load_archive("FRONTEND\\FLAGS\\FLAGS.BIN");
    menu_logos = menu_load_archive("FRONTEND\\LOGOS\\LOGOS.BIN");
    {
        const char *path = "FRONTEND\\SCREENS\\HSV.TIM";
        {
            sint32 valid = data_file_size(path, 1) == sizeof(paint_palette_tim);
            XASSERT(valid);
        }
        menu_load_screen_tim(path, &paint_palette_tim, sizeof(paint_palette_tim), 32, 96);
    }
    menu_labels_reset();
    menu_flow.frame = 0;
    menu_font_packets_init();
    menu_object_packets_init();
    menu_model_packets_init();
    menu_flow.scr = menu_session.unlock_notice == 0xFFFFFFFF ? 0 : 13;
    menu_flow.next_scr = 0xFFFFFFFF;
    menu_flow.step = 0;
    menu_flow.route = 0;
    menu_open(menu_flow.scr);
    online_enter();
    menu_load_screen_tim("FRONTEND\\SCREENS\\SKULL.TIM", &menu_background_tim, sizeof(menu_background_tim), 512, 256);
    loading_screen_clear();
    rectangle.x = 0;
    rectangle.y = 0;
    rectangle.w = 512;
    rectangle.h = 512;
    ClearImage(&rectangle, 0, 0, 0);
    SetDispMask(1);
    frame_set_display_mode(2);
    x = game_settings.scr_x;
    y = game_settings.scr_y;
    frame_state.buffers[0].display.screen.x = (uint16)x;
    frame_state.buffers[1].display.screen.x = (uint16)x;
    frame_state.buffers[0].display.screen.y = (uint16)y;
    frame_state.buffers[1].display.screen.y = (uint16)y;
    frame_select_next_buffer();
    frame_submit_environment();
    music_play_track(sound_menu.track);
    menu_run();
    memset(&vehicle_models[0].current, 0, sizeof(vehicle_models[0].current));
    menu_release_archive(&menu_cars);
    menu_release_archive(&menu_flags);
    menu_release_archive(&menu_logos);
    vehicle_release_logos();
    random = randPSX();
    divisor = music_track_count;
    /* Preserve the original BREAK faults rather than invoking undefined C division */
    XASSERT(divisor && (random != 0x80000000 || divisor != 0xFFFFFFFF));
    sound_menu.track = (sint32)random % (sint32)divisor;
}

static uint32 pres_signed_remainder(uint32 numerator, uint32 denominator)
{
    XASSERT(denominator && (numerator != 0x80000000 || denominator != 0xFFFFFFFF));
    return (uint32)((sint32)numerator % (sint32)denominator);
}

static void menu_run(void)
{
    FUNCTION_MARKER(0x80091CA8, "PRES.BIN");
    uint32 index = 0;
    uint32 columns, rows;
    FRAME_CLOCK clock;
    uint32 players = 1;
    uint32 selection_base = 0;
    menu_flow.race_requested = 0;
    menu_grid_init();
    columns = MENU_GRID_TYPES;
    rows = MENU_GRID_PER_TYPE;
    if ((sint32)(columns * rows) > 0)
    {
        do
        {
            uint32 column = pres_signed_remainder(index, columns);
            if (menu_grid.remaining[column] != 0)
            {
                uint32 horizontal = pres_signed_remainder(index, MENU_GRID_COLS);
                uint32 row = MENU_GRID_ROWS - 1u;
                while ((sint32)row >= 0)
                {
                    uint8 *cell = menu_grid.cell + horizontal + row * MENU_GRID_COLS;
                    if (*cell == 0u)
                    {
                        *cell = (uint8)(column + 1);
                        break;
                    }
                    --row;
                }
                {
                    uint8 *count = menu_grid.remaining + column;
                    *count = (uint8)(*count - 1u);
                }
            }
            columns = MENU_GRID_TYPES;
            rows = MENU_GRID_PER_TYPE;
            ++index;
        } while ((sint32)index < (sint32)(columns * rows));
    }
    frame_clock_init(&clock, FRAME_MENU);
    while (menu_flow.race_requested == 0)
    {
        PSX_RECT rectangle;
        if (!frame_step(&clock, menu_flow.scr))
            continue;
        pads_sample();
        frame_select_next_buffer();
        frame_begin_draw();
        camera_set_pos(menu_camera_pos);
        camera_set_angles(menu_camera_angle);
        menu_font_packets_begin();
        {
            uint32 menu = menu_flow.scr;
            menu_fonts.context.active_pad = 0;
            menu_update(menu);
        }
        menu_flow.frame += 1;
        if (menu_flow.scr < 21 && !online_selecting())
        {
            menu_record_commands();
            menu_check_unlock_sequence();
        }
        if (menu_flow.scr == 0)
        {
            if (menu_session.attract_ticks == 0)
            {
                race_flow.attract_active = 1;
                menu_flow.race_requested = 1;
                menu_session.attract_ticks = 1800;
            }
            else
                menu_session.attract_ticks -= 1;
        }
        if (pad_inputs[0].pressed != 0)
            menu_session.attract_ticks = 1800;
        music_poll();
        DrawSync(0);
        ResetRCnt(0xF2000001);
        frame_submit_environment();
        {
            rectangle.h = 256;
            rectangle.w = 512;
            rectangle.x = 0;
            rectangle.y = (sint16)(frame_state.buffer_index << 8);
            {
                sint32 loaded = gpu_load_image_span(&rectangle, menu_background_tim.pixels, sizeof(menu_background_tim.pixels)) >= 0;
                XASSERT(loaded);
            }
        }
        menu_objects_draw();
        frame_submit_ordering_table();
        frame_step_end();
    }
    frame_clock_close();
    {
        uint32 first = game_selection.track;
        uint32 selected_player = game_selection.vehicle;
        race_config.primary_vehicle = selected_player;
        race_config.selected_track = first;
        race_roster[0] = driver_profiles[0];
        memcpy(race_roster[0].colors, vehicle_paints[0][selected_player].colors, sizeof(race_roster[0].colors));
        race_roster[0].logo = vehicle_decals[0];
    }
    if (game_selection.player_count == 2)
    {
        uint32 selected_player = game_selection.vehicle;
        race_roster[1] = driver_profiles[1];
        memcpy(race_roster[1].colors, vehicle_paints[1][selected_player].colors, sizeof(race_roster[1].colors));
        players = 2;
        race_roster[1].logo = vehicle_decals[1];
    }
    switch ((game_selection.mode))
    {
        case 0u:
        case 8u:
        case 9u:
        case 10u:
        case 11u:
            switch ((game_selection.vehicle))
            {
                case 0u:
                    selection_base = 0;
                    break;
                case 1u:
                    selection_base = 16;
                    break;
                case 2u:
                    selection_base = 32;
                    break;
                case 3u:
                case 4u:
                case 5u:
                    selection_base = 48;
                    break;
                case 6u:
                case 7u:
                    selection_base = 64;
                    break;
                default:
                    break;
            }
            break;
        case 1u:
            selection_base = 80;
            break;
        case 2u:
            selection_base = 96;
            break;
        case 3u:
        case 7u:
            selection_base = 112;
            break;
        case 4u:
            selection_base = 128;
            break;
        case 5u:
        case 6u:
            selection_base = 144;
            break;
        default:
            selection_base = 0;
            break;
    }
    for (index = selection_base + players; (sint32)index < (sint32)(selection_base + 16); ++index)
    {
        race_roster[index - selection_base] = driver_profiles[index];
    }
}
