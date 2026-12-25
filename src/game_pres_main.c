#include "draft_signatures.h"
#include "psx_gpu.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define PRES32(address) (*(uint32 *)psx_addr((address), 4u))
#define PRES16(address) (*(uint16 *)psx_addr((address), 2u))

/* driver presets from PRES.BIN at 0x800A9BB0 */
const DRIVER_PROFILE driver_profiles[160] = {
    {"PLAYER 1", {{24, 0, 0, 0}, {27, 17, 25, 0}}, 0u, {0, 9, 0, 5, 0, 0, 0, 0}, 128},
    {"RAYMOND", {{0, 7, 31, 0}, {0, 7, 31, 0}}, 41u, {9, 4, 5, 5, 9, 7, 6, 9}, 100},
    {"TOMMY T", {{31, 14, 1, 0}, {31, 14, 1, 0}}, 31u, {9, 4, 7, 5, 9, 7, 6, 3}, 100},
    {"TED", {{22, 16, 6, 0}, {18, 31, 4, 0}}, 2u, {7, 3, 7, 5, 7, 7, 7, 5}, 128},
    {"JACK", {{22, 6, 12, 0}, {9, 4, 31, 0}}, 3u, {7, 3, 5, 3, 5, 8, 8, 5}, 128},
    {"LIL TONY", {{18, 0, 7, 0}, {31, 4, 4, 0}}, 4u, {7, 6, 8, 5, 3, 8, 8, 3}, 128},
    {"DAZ T", {{0, 0, 0, 0}, {31, 31, 1, 0}}, 29u, {6, 6, 8, 5, 9, 8, 9, 7}, 128},
    {"DAZ K", {{31, 0, 0, 0}, {0, 12, 17, 0}}, 38u, {8, 7, 9, 5, 9, 9, 9, 8}, 128},
    {"M PALMER", {{0, 12, 17, 0}, {31, 10, 18, 0}}, 40u, {8, 7, 9, 3, 9, 9, 9, 8}, 128},
    {"MADMATT", {{0, 0, 0, 0}, {3, 0, 13, 0}}, 25u, {8, 7, 9, 3, 9, 9, 9, 7}, 128},
    {"GARETH", {{5, 19, 15, 0}, {4, 21, 31, 0}}, 5u, {7, 6, 7, 3, 7, 8, 8, 6}, 128},
    {"ERIK", {{0, 6, 18, 0}, {18, 0, 15, 0}}, 6u, {6, 6, 5, 6, 7, 8, 8, 6}, 128},
    {"DAVEY B", {{1, 21, 15, 0}, {0, 0, 0, 0}}, 8u, {5, 8, 5, 6, 3, 7, 8, 3}, 128},
    {"JOHN", {{0, 3, 20, 0}, {31, 31, 31, 0}}, 9u, {4, 8, 5, 6, 5, 9, 7, 3}, 128},
    {"SWORDSMAN", {{22, 23, 23, 0}, {22, 23, 23, 0}}, 12u, {4, 8, 4, 6, 4, 9, 7, 4}, 100},
    {"STEVE", {{0, 11, 0, 0}, {23, 31, 4, 0}}, 7u, {2, 8, 2, 7, 4, 9, 7, 4}, 128},
    {"PLAYER 1", {{24, 0, 0, 0}, {27, 17, 25, 0}}, 14u, {0, 9, 0, 5, 0, 0, 0, 0}, 128},
    {"RAYMOND", {{0, 7, 31, 0}, {0, 7, 31, 0}}, 41u, {5, 4, 5, 5, 9, 3, 6, 9}, 100},
    {"TOMMY T", {{31, 14, 1, 0}, {31, 14, 1, 0}}, 31u, {5, 4, 7, 5, 9, 3, 6, 3}, 100},
    {"TED", {{22, 16, 6, 0}, {18, 31, 4, 0}}, 2u, {7, 3, 7, 5, 7, 3, 6, 5}, 128},
    {"JACK", {{22, 6, 12, 0}, {9, 4, 4, 0}}, 4u, {7, 3, 5, 1, 5, 9, 7, 5}, 128},
    {"BUBBER", {{18, 0, 7, 0}, {31, 4, 4, 0}}, 8u, {7, 6, 5, 5, 3, 9, 8, 3}, 128},
    {"HANK", {{15, 0, 15, 0}, {31, 0, 31, 0}}, 1u, {6, 6, 6, 5, 5, 8, 9, 7}, 128},
    {"ALEX K", {{0, 12, 17, 0}, {31, 0, 0, 0}}, 11u, {8, 7, 9, 5, 5, 8, 9, 8}, 128},
    {"M PALMER", {{0, 12, 17, 0}, {31, 10, 18, 0}}, 40u, {8, 7, 9, 0, 9, 8, 9, 8}, 128},
    {"MADMATT", {{0, 0, 0, 0}, {3, 0, 13, 0}}, 25u, {8, 7, 9, 3, 9, 8, 9, 7}, 128},
    {"STEELE", {{5, 19, 16, 0}, {4, 21, 31, 0}}, 8u, {7, 6, 7, 3, 5, 8, 8, 6}, 128},
    {"ERIK", {{0, 6, 18, 0}, {18, 0, 15, 0}}, 6u, {6, 8, 5, 5, 5, 9, 8, 6}, 128},
    {"DAVEY B", {{1, 21, 15, 0}, {0, 0, 0, 0}}, 5u, {5, 8, 5, 5, 3, 9, 8, 6}, 128},
    {"JOHNO", {{0, 3, 20, 0}, {31, 31, 31, 0}}, 9u, {4, 8, 5, 4, 5, 9, 7, 6}, 128},
    {"SWORDSMAN", {{22, 23, 23, 0}, {22, 23, 23, 0}}, 12u, {4, 8, 4, 6, 3, 9, 7, 4}, 90},
    {"KEV", {{0, 11, 0, 0}, {23, 31, 4, 0}}, 7u, {2, 7, 0, 6, 1, 9, 7, 4}, 128},
    {"PLAYER 1", {{24, 0, 0, 0}, {27, 17, 25, 0}}, 14u, {0, 9, 0, 5, 0, 0, 0, 0}, 128},
    {"RAYMOND", {{0, 7, 31, 0}, {0, 7, 31, 0}}, 41u, {9, 4, 5, 5, 9, 3, 6, 9}, 90},
    {"TOMMY T", {{31, 31, 0, 0}, {0, 0, 0, 0}}, 31u, {9, 4, 7, 5, 9, 3, 6, 3}, 128},
    {"KENNY", {{18, 0, 5, 0}, {18, 0, 5, 0}}, 1u, {7, 3, 7, 5, 7, 3, 6, 5}, 90},
    {"TED", {{22, 16, 6, 0}, {18, 31, 4, 0}}, 2u, {8, 5, 5, 1, 5, 5, 7, 5}, 128},
    {"LIL TONY", {{18, 0, 7, 0}, {31, 4, 4, 0}}, 4u, {8, 5, 5, 5, 3, 5, 8, 3}, 128},
    {"DAZ T", {{0, 0, 0, 0}, {31, 31, 1, 0}}, 29u, {6, 6, 6, 5, 9, 9, 9, 7}, 90},
    {"DAZ K", {{31, 0, 0, 0}, {31, 0, 0, 0}}, 5u, {8, 7, 9, 5, 5, 9, 9, 8}, 128},
    {"M PALMER", {{0, 12, 17, 0}, {31, 10, 18, 0}}, 40u, {8, 7, 9, 0, 9, 9, 9, 8}, 128},
    {"MADMATT", {{0, 0, 0, 0}, {3, 0, 13, 0}}, 25u, {8, 7, 9, 3, 9, 9, 9, 7}, 128},
    {"STEELE", {{5, 19, 16, 0}, {24, 4, 8, 0}}, 6u, {8, 7, 9, 3, 5, 9, 9, 6}, 128},
    {"ERIK", {{0, 16, 18, 0}, {18, 0, 15, 0}}, 8u, {8, 7, 9, 5, 5, 9, 9, 6}, 128},
    {"DAVEY B", {{1, 21, 15, 0}, {0, 0, 0, 0}}, 9u, {5, 6, 6, 5, 3, 9, 9, 3}, 128},
    {"MIKEY P", {{0, 3, 20, 0}, {31, 31, 31, 0}}, 10u, {4, 6, 5, 4, 5, 9, 7, 3}, 128},
    {"SWORDSMAN", {{23, 23, 23, 0}, {10, 10, 10, 0}}, 12u, {4, 9, 4, 6, 4, 9, 7, 4}, 128},
    {"DAVID", {{0, 11, 0, 0}, {23, 31, 4, 0}}, 7u, {2, 9, 0, 7, 4, 9, 7, 4}, 128},
    {"PLAYER 1", {{24, 0, 0, 0}, {27, 17, 25, 0}}, 46u, {0, 9, 0, 5, 0, 0, 0, 0}, 128},
    {"RAYMOND", {{0, 7, 31, 0}, {0, 7, 31, 0}}, 41u, {9, 4, 5, 5, 9, 3, 6, 9}, 128},
    {"DINO", {{0, 0, 0, 0}, {31, 31, 1, 0}}, 41u, {9, 4, 7, 5, 9, 3, 6, 3}, 128},
    {"BURTON", {{31, 31, 1, 0}, {18, 0, 5, 0}}, 41u, {7, 3, 7, 5, 7, 3, 6, 5}, 128},
    {"CHRISTIAN", {{31, 0, 5, 0}, {3, 0, 5, 0}}, 41u, {7, 3, 5, 1, 5, 5, 7, 5}, 128},
    {"LIL TONY ", {{18, 0, 7, 0}, {31, 4, 4, 0}}, 4u, {7, 6, 5, 5, 3, 5, 8, 3}, 128},
    {"SPARKY ", {{15, 0, 15, 0}, {31, 0, 31, 0}}, 29u, {6, 6, 6, 5, 5, 5, 9, 7}, 128},
    {"DAZ K ", {{31, 0, 0, 0}, {31, 0, 0, 0}}, 5u, {8, 7, 9, 5, 5, 6, 9, 8}, 128},
    {"M PALMER ", {{0, 12, 17, 0}, {31, 10, 18, 0}}, 40u, {8, 7, 9, 0, 9, 6, 9, 8}, 128},
    {"MADMATT", {{0, 0, 0, 0}, {3, 0, 13, 0}}, 25u, {8, 7, 9, 3, 9, 5, 8, 7}, 128},
    {"GARETH ", {{5, 19, 18, 0}, {18, 0, 15, 0}}, 22u, {7, 6, 7, 3, 5, 5, 8, 6}, 128},
    {"ERIK ", {{0, 16, 18, 0}, {13, 0, 2, 0}}, 8u, {6, 6, 5, 5, 5, 5, 7, 6}, 128},
    {"DAVEY B ", {{1, 21, 15, 0}, {0, 0, 0, 0}}, 9u, {5, 6, 5, 5, 3, 6, 7, 3}, 128},
    {"JACK", {{0, 3, 20, 0}, {31, 31, 31, 0}}, 30u, {4, 6, 5, 4, 5, 6, 7, 3}, 128},
    {"SWORDSMAN", {{23, 23, 23, 0}, {10, 10, 10, 0}}, 12u, {4, 7, 4, 6, 4, 7, 7, 4}, 128},
    {"JIM ", {{0, 11, 0, 0}, {23, 31, 4, 0}}, 45u, {2, 7, 0, 7, 4, 7, 7, 4}, 128},
    {"PLAYER 1", {{24, 0, 0, 0}, {27, 17, 25, 0}}, 46u, {0, 9, 0, 5, 0, 0, 0, 0}, 128},
    {"RAYMOND", {{0, 7, 31, 0}, {0, 7, 31, 0}}, 41u, {9, 4, 5, 5, 9, 3, 6, 9}, 100},
    {"DINO", {{0, 0, 0, 0}, {31, 31, 1, 0}}, 41u, {9, 4, 7, 5, 9, 3, 6, 3}, 90},
    {"BURTON", {{31, 31, 1, 0}, {18, 0, 5, 0}}, 41u, {7, 3, 7, 5, 7, 3, 6, 5}, 100},
    {"CHRISTIAN", {{31, 0, 5, 0}, {3, 0, 5, 0}}, 41u, {7, 3, 5, 1, 5, 5, 7, 5}, 100},
    {"LIL TONY", {{18, 0, 7, 0}, {31, 4, 4, 0}}, 4u, {7, 6, 5, 5, 3, 5, 8, 3}, 128},
    {"SPARKY", {{15, 0, 15, 0}, {31, 0, 31, 0}}, 29u, {6, 6, 6, 5, 5, 5, 9, 7}, 128},
    {"DAZ K", {{31, 0, 0, 0}, {31, 0, 0, 0}}, 5u, {8, 7, 9, 5, 5, 6, 9, 8}, 128},
    {"M PALMER", {{0, 12, 17, 0}, {31, 10, 18, 0}}, 40u, {8, 7, 9, 0, 9, 6, 9, 8}, 128},
    {"MADMATT", {{0, 0, 0, 0}, {3, 0, 13, 0}}, 25u, {8, 7, 9, 3, 9, 8, 8, 7}, 128},
    {"GARETH", {{5, 19, 18, 0}, {18, 0, 15, 0}}, 22u, {7, 6, 7, 3, 5, 8, 8, 6}, 128},
    {"ERIK", {{0, 16, 18, 0}, {13, 0, 2, 0}}, 8u, {6, 6, 5, 2, 5, 8, 7, 6}, 128},
    {"DAVEY B", {{1, 21, 15, 0}, {0, 0, 0, 0}}, 9u, {5, 6, 5, 5, 3, 8, 8, 3}, 128},
    {"JACK", {{0, 3, 20, 0}, {31, 31, 31, 0}}, 30u, {4, 6, 5, 8, 5, 8, 8, 3}, 128},
    {"SWORDSMAN", {{23, 23, 23, 0}, {10, 10, 10, 0}}, 12u, {4, 7, 4, 8, 4, 8, 8, 4}, 128},
    {"CHRIS", {{0, 11, 0, 0}, {23, 31, 4, 0}}, 45u, {2, 7, 0, 8, 4, 8, 9, 4}, 100},
    {"BERT ", {{18, 0, 7, 0}, {31, 13, 18, 0}}, 47u, {0, 3, 3, 5, 0, 1, 9, 1}, 128},
    {"BERT ", {{18, 0, 7, 0}, {31, 13, 18, 0}}, 0u, {0, 3, 3, 5, 0, 1, 9, 1}, 128},
    {"ZACHARY ", {{20, 12, 24, 0}, {0, 31, 31, 0}}, 1u, {0, 3, 5, 5, 0, 1, 9, 2}, 128},
    {"BUDDY ", {{12, 0, 0, 0}, {24, 0, 0, 0}}, 2u, {0, 4, 5, 5, 0, 1, 9, 2}, 128},
    {"RAYMOND ", {{0, 31, 31, 0}, {24, 4, 8, 0}}, 3u, {0, 4, 4, 5, 0, 1, 9, 2}, 128},
    {"JERRY ", {{15, 0, 31, 0}, {31, 31, 0, 0}}, 4u, {0, 5, 4, 6, 0, 4, 9, 3}, 128},
    {"ROMANY ", {{23, 0, 11, 0}, {17, 31, 18, 0}}, 5u, {0, 5, 2, 6, 0, 4, 9, 3}, 128},
    {"VERITY ", {{13, 31, 2, 0}, {31, 31, 24, 0}}, 6u, {0, 6, 3, 6, 0, 8, 9, 3}, 128},
    {"HEINZ ", {{5, 31, 22, 0}, {0, 26, 17, 0}}, 7u, {0, 6, 5, 6, 5, 9, 9, 3}, 128},
    {"APHELIA ", {{31, 31, 24, 0}, {31, 17, 2, 0}}, 8u, {0, 7, 5, 3, 5, 9, 9, 2}, 128},
    {"KIRBY", {{0, 31, 31, 0}, {0, 18, 24, 0}}, 9u, {0, 7, 0, 3, 5, 9, 9, 2}, 128},
    {"JAMES", {{8, 0, 24, 0}, {0, 31, 31, 0}}, 10u, {0, 7, 0, 3, 5, 9, 6, 2}, 128},
    {"TED", {{18, 26, 31, 0}, {31, 8, 12, 0}}, 11u, {0, 7, 0, 2, 0, 9, 5, 3}, 128},
    {"NEWMAN", {{31, 0, 0, 0}, {31, 0, 0, 0}}, 12u, {0, 7, 0, 2, 0, 9, 5, 1}, 128},
    {"SMUVV ", {{0, 20, 20, 0}, {0, 20, 20, 0}}, 13u, {0, 7, 0, 2, 0, 9, 4, 1}, 128},
    {"SPIDER ", {{0, 11, 0, 0}, {23, 31, 4, 0}}, 14u, {0, 7, 0, 2, 0, 9, 4, 1}, 128},
    {"KEITH ", {{18, 0, 7, 0}, {31, 13, 18, 0}}, 47u, {4, 3, 3, 5, 0, 1, 9, 1}, 128},
    {"TANYA ", {{20, 12, 24, 0}, {0, 31, 31, 0}}, 0u, {3, 3, 5, 5, 0, 1, 9, 6}, 128},
    {"FUDGE", {{12, 0, 0, 0}, {24, 0, 0, 0}}, 1u, {3, 4, 5, 5, 0, 1, 9, 6}, 128},
    {"DISCO", {{0, 31, 31, 0}, {24, 4, 8, 0}}, 2u, {3, 4, 4, 5, 0, 1, 9, 6}, 128},
    {"DANNY", {{15, 0, 31, 0}, {31, 31, 0, 0}}, 3u, {3, 5, 4, 6, 0, 4, 9, 6}, 128},
    {"NIKITA", {{23, 0, 11, 0}, {17, 31, 18, 0}}, 4u, {1, 5, 2, 6, 0, 4, 9, 5}, 128},
    {"JAMES", {{13, 31, 2, 0}, {31, 31, 24, 0}}, 5u, {1, 6, 3, 6, 5, 8, 9, 5}, 128},
    {"SLADE", {{5, 31, 22, 0}, {0, 26, 17, 0}}, 6u, {1, 6, 5, 6, 5, 8, 9, 6}, 128},
    {"JULIO", {{31, 31, 24, 0}, {31, 17, 2, 0}}, 7u, {2, 3, 5, 3, 5, 8, 8, 5}, 128},
    {"NIKKI", {{0, 31, 31, 0}, {0, 18, 24, 0}}, 8u, {2, 3, 2, 3, 5, 8, 8, 5}, 128},
    {"SPARTACUS", {{8, 0, 24, 0}, {0, 31, 31, 0}}, 9u, {1, 3, 2, 3, 9, 9, 9, 5}, 128},
    {"MICKEY", {{18, 26, 31, 0}, {31, 8, 12, 0}}, 10u, {1, 2, 2, 3, 0, 9, 9, 9}, 128},
    {"LOMBARD", {{31, 0, 0, 0}, {31, 0, 0, 0}}, 11u, {1, 2, 2, 3, 0, 9, 9, 2}, 128},
    {"TONY K", {{0, 20, 20, 0}, {0, 20, 20, 0}}, 12u, {1, 2, 1, 6, 0, 9, 6, 2}, 128},
    {"CHRIS", {{13, 31, 27, 0}, {0, 17, 6, 0}}, 13u, {1, 2, 1, 6, 0, 9, 6, 1}, 128},
    {"DANNY", {{0, 0, 31, 0}, {31, 0, 0, 0}}, 14u, {4, 3, 1, 6, 0, 9, 5, 1}, 128},
    {"PLAYER L", {{0, 0, 0, 0}, {0, 0, 0, 0}}, 40u, {0, 9, 0, 5, 0, 0, 0, 0}, 90},
    {"SCOTT", {{4, 10, 20, 0}, {0, 23, 31, 0}}, 0u, {5, 8, 5, 5, 4, 3, 6, 9}, 50},
    {"VIRGIL", {{4, 10, 20, 0}, {30, 31, 4, 0}}, 1u, {5, 7, 7, 5, 4, 3, 6, 3}, 50},
    {"JOHN", {{31, 15, 28, 0}, {4, 10, 20, 0}}, 4u, {5, 6, 7, 5, 2, 3, 6, 5}, 50},
    {"GORDON", {{31, 13, 5, 0}, {4, 10, 20, 0}}, 3u, {5, 7, 5, 1, 3, 5, 7, 5}, 50},
    {"ALEX", {{24, 4, 8, 0}, {24, 4, 8, 0}}, 2u, {5, 7, 5, 5, 3, 5, 8, 3}, 20},
    {"JOBBER", {{24, 4, 8, 0}, {18, 0, 15, 0}}, 5u, {5, 6, 6, 5, 5, 5, 9, 7}, 20},
    {"JESSILYN", {{6, 3, 10, 0}, {24, 4, 8, 0}}, 6u, {7, 2, 9, 5, 5, 6, 9, 8}, 20},
    {"NAOMI", {{0, 6, 18, 0}, {24, 4, 8, 0}}, 7u, {7, 7, 9, 0, 3, 6, 9, 8}, 20},
    {"ALAN", {{31, 31, 31, 0}, {18, 17, 0, 0}}, 2u, {7, 2, 9, 3, 4, 5, 8, 7}, 60},
    {"HOGAN", {{31, 31, 31, 0}, {31, 0, 5, 0}}, 8u, {7, 4, 7, 3, 4, 5, 8, 6}, 60},
    {"SWORDSMAN", {{10, 10, 10, 0}, {31, 31, 31, 0}}, 12u, {7, 4, 5, 5, 5, 5, 7, 6}, 60},
    {"TEAL", {{1, 21, 15, 0}, {31, 31, 31, 0}}, 9u, {6, 6, 5, 5, 3, 6, 7, 3}, 60},
    {"MADMATT", {{0, 0, 0, 0}, {3, 0, 13, 0}}, 25u, {5, 6, 5, 4, 7, 6, 7, 3}, 90},
    {"BRUNO", {{0, 0, 0, 0}, {1, 20, 18, 0}}, 10u, {5, 7, 4, 6, 7, 7, 7, 4}, 90},
    {"JIM", {{0, 0, 0, 0}, {0, 0, 0, 0}}, 27u, {5, 7, 0, 7, 9, 7, 7, 4}, 90},
    {"PLAYER L", {{0, 0, 0, 0}, {0, 0, 0, 0}}, 40u, {5, 9, 5, 5, 5, 5, 5, 5}, 90},
    {"SCOTT", {{4, 10, 20, 0}, {0, 23, 31, 0}}, 0u, {5, 8, 5, 5, 4, 3, 6, 9}, 70},
    {"VIRGIL", {{4, 10, 20, 0}, {30, 31, 4, 0}}, 1u, {5, 7, 7, 5, 4, 3, 6, 3}, 70},
    {"JOHN", {{31, 15, 28, 0}, {4, 10, 20, 0}}, 4u, {5, 6, 7, 5, 2, 3, 6, 5}, 70},
    {"GORDON", {{31, 13, 5, 0}, {4, 10, 20, 0}}, 3u, {5, 7, 5, 1, 3, 5, 7, 5}, 70},
    {"ALEX", {{24, 4, 8, 0}, {24, 4, 8, 0}}, 2u, {5, 7, 5, 5, 9, 5, 8, 3}, 90},
    {"JOBBER", {{24, 4, 8, 0}, {18, 0, 15, 0}}, 5u, {5, 6, 6, 5, 5, 5, 9, 7}, 90},
    {"JESSILYN", {{6, 3, 10, 0}, {24, 4, 8, 0}}, 6u, {7, 2, 9, 5, 5, 6, 9, 8}, 90},
    {"NAOMI", {{0, 6, 18, 0}, {24, 4, 8, 0}}, 7u, {7, 7, 9, 0, 3, 6, 9, 8}, 90},
    {"ALAN", {{31, 31, 31, 0}, {18, 17, 0, 0}}, 2u, {7, 2, 9, 3, 4, 5, 8, 7}, 60},
    {"HOGAN", {{31, 31, 31, 0}, {31, 0, 5, 0}}, 8u, {7, 4, 7, 3, 4, 5, 8, 6}, 60},
    {"SWORDSMAN", {{10, 10, 10, 0}, {31, 31, 31, 0}}, 12u, {7, 4, 5, 5, 5, 5, 7, 6}, 50},
    {"TEAL", {{1, 21, 15, 0}, {31, 31, 31, 0}}, 9u, {6, 6, 5, 5, 3, 6, 7, 3}, 50},
    {"MADMATT", {{0, 0, 0, 0}, {3, 0, 13, 0}}, 25u, {5, 6, 5, 4, 9, 6, 7, 3}, 100},
    {"BRUNO", {{0, 0, 0, 0}, {1, 20, 18, 0}}, 10u, {5, 7, 4, 6, 9, 7, 7, 4}, 100},
    {"JIM", {{0, 0, 0, 0}, {0, 0, 0, 0}}, 27u, {5, 7, 1, 7, 9, 7, 7, 4}, 100},
    {"PLAYER 1", {{24, 0, 0, 0}, {27, 17, 25, 0}}, 14u, {0, 9, 0, 5, 0, 0, 0, 0}, 60},
    {"RAYMOND", {{0, 7, 31, 0}, {0, 7, 31, 0}}, 41u, {9, 4, 5, 5, 9, 3, 6, 9}, 90},
    {"TOMMY T", {{31, 31, 0, 0}, {0, 0, 0, 0}}, 31u, {9, 4, 7, 5, 9, 3, 6, 3}, 90},
    {"KENNY", {{18, 0, 5, 0}, {18, 0, 5, 0}}, 1u, {7, 3, 7, 5, 7, 3, 6, 5}, 128},
    {"TED", {{22, 16, 6, 0}, {18, 31, 4, 0}}, 2u, {8, 5, 5, 1, 5, 5, 7, 5}, 128},
    {"LIL TONY", {{18, 0, 7, 0}, {31, 4, 4, 0}}, 4u, {8, 5, 5, 5, 3, 5, 8, 3}, 128},
    {"DAZ T", {{0, 0, 0, 0}, {31, 31, 1, 0}}, 29u, {6, 6, 6, 5, 9, 9, 9, 7}, 128},
    {"DAZ K", {{31, 0, 0, 0}, {31, 0, 0, 0}}, 5u, {8, 7, 9, 5, 5, 9, 9, 8}, 128},
    {"M PALMER", {{0, 12, 17, 0}, {31, 10, 18, 0}}, 40u, {8, 7, 9, 0, 9, 9, 9, 8}, 128},
    {"MADMATT", {{0, 0, 0, 0}, {3, 0, 13, 0}}, 25u, {8, 7, 9, 3, 9, 9, 9, 7}, 128},
    {"STEELE", {{5, 19, 16, 0}, {24, 4, 8, 0}}, 6u, {8, 7, 9, 3, 5, 9, 9, 6}, 128},
    {"ERIK", {{0, 16, 18, 0}, {18, 0, 15, 0}}, 8u, {8, 7, 9, 5, 5, 9, 9, 6}, 128},
    {"DAVEY B", {{1, 21, 15, 0}, {0, 0, 0, 0}}, 9u, {5, 6, 6, 5, 3, 9, 9, 3}, 128},
    {"MIKEY P", {{0, 3, 20, 0}, {31, 31, 31, 0}}, 10u, {4, 6, 5, 4, 5, 9, 7, 3}, 128},
    {"SWORDSMAN", {{23, 23, 23, 0}, {10, 10, 10, 0}}, 12u, {4, 9, 4, 6, 4, 9, 7, 4}, 128},
    {"DAVID", {{0, 11, 0, 0}, {23, 31, 4, 0}}, 7u, {2, 9, 0, 7, 4, 9, 7, 4}, 128},
};

DRIVER_PROFILE race_roster[16];

static const sint32 menu_camera_pos[3] = {0, 0, 0};
static const sint16 menu_camera_angle[3] = {0, 0, 2048};

extern void sub_8002B2FC(void);
extern void menu_font_packets_init(void);
extern uint32 draft_agent3_missing_8003D9AC(uint32 mode);
extern uint32 draft_agent3_missing_8003D914(uint32 mode);
extern sint32 draft_agent1_missing_clear_image(const sint16 *rectangle, uint32 red, uint32 green, uint32 blue);

MENU_ARCHIVE menu_cars, menu_flags, menu_logos;
static uint32 menu_background_tim[5 + 512 * 256 / 2];

static void menu_load_screen_tim(const char *path, uint32 *file, uint32 bytes, uint32 width, uint32 height)
{
    const uint8 *data = (const uint8 *)file;
    draft_agent1_missing_diagnostic("LOADING %s\n", path);
    if (data_file_read(path, file, bytes) != bytes || xport_load_le32(data) != 16u ||
        xport_load_le32(data + 4u) != 2u || xport_load_le32(data + 8u) != bytes - 8u ||
        xport_load_le16(data + 16u) != width || xport_load_le16(data + 18u) != height)
        abort();
}

static MENU_ARCHIVE menu_load_archive(const char *path)
{
    MENU_ARCHIVE archive;
    uint32 capacity = data_file_aligned_size(path, 1u);
    uint8 *data = psx_addr(resource_heap_alloc_guest(capacity), capacity);
    draft_agent1_missing_diagnostic("LOADING %s\n", path);
    archive.bytes = data_file_read(path, data, capacity);
    archive.data = data;
    return archive;
}

RNC_RECORD menu_archive_record(const MENU_ARCHIVE *archive, const uint32 *offsets, uint32 count, uint32 index)
{
    uint32 i, start, end = archive->bytes;
    if (index >= count || offsets[index] >= end)
        abort();
    start = offsets[index];
    /* the flag directory is unsorted and can share records */
    for (i = 0u; i < count; ++i)
    {
        if (offsets[i] > start && offsets[i] < end)
            end = offsets[i];
    }
    return rnc_record(archive->data + start, end - start);
}

/* Full reachable CFG from PRES.BIN 80092410 through 80092798 */
void menu_enter(void)
{
    FUNCTION_MARKER(0x80092410u, "PRES.BIN");
    uint32 allocation, img_bytes, tex_bytes;
    uint32 x, y;
    uint32 random, divisor;
    sint16 rectangle[4];

    resource_heap_init_guest(0x800AFA60u);
    if (PRES32(0x80064C24u) == 0u)
    {
        sub_800237D8();
        PRES32(0x80064C24u) = 1u;
    }
    frame_init_ordering_tables(0x1101u);
    projection_set_ot_depth_shift(2u);
    allocation = resource_heap_alloc_guest(0x80000u);
    img_bytes = sub_8004225C("FRONTEND\\STATIC.VRM", allocation, 0x80000u);
    texture_upload_vram(psx_addr(allocation, img_bytes), img_bytes);
    draft_agent3_missing_8003D9AC(0u);
    resource_heap_release_guest(allocation);

    PRES32(0x800ABAC0u) = resource_heap_alloc_guest(0x800u);
    tex_bytes = sub_8004225C("FRONTEND\\FRONTEND.TEX", PRES32(0x800ABAC0u), 0x800u);
    texture_catalog_set(psx_addr(PRES32(0x800ABAC0u), tex_bytes), PRES32(0x800ABAC0u), tex_bytes);
    vehicle_load_logos();
    menu_commands.next = 0u;
    sub_8002B2FC();

    menu_cars = menu_load_archive("FRONTEND\\CARS\\CARS.BIN");
    menu_flags = menu_load_archive("FRONTEND\\FLAGS\\FLAGS.BIN");
    menu_logos = menu_load_archive("FRONTEND\\LOGOS\\LOGOS.BIN");
    {
        const char *path = "FRONTEND\\SCREENS\\HSV.TIM";
        if (data_file_size(path, 1u) != sizeof(paint_palette_tim))
            abort();
        menu_load_screen_tim(path, paint_palette_tim, sizeof(paint_palette_tim), 32u, 96u);
    }
    menu_flow.frame = 0u;
    menu_font_packets_init();
    menu_object_packets_init();
    menu_model_packets_init();
    menu_flow.scr = PRES32(0x80064BE0u) == 0xFFFFFFFFu ? 0u : 13u;
    allocation = menu_flow.scr;
    menu_flow.next_scr = 0xFFFFFFFFu;
    PRES32(0x800ABBA8u) = 0xFFFFFFFFu;
    menu_flow.step = 0u;
    menu_flow.route = 0u;
    menu_open(allocation);

    menu_load_screen_tim("FRONTEND\\SCREENS\\SKULL.TIM", menu_background_tim, sizeof(menu_background_tim), 512u, 256u);
    sub_8002B840();
    rectangle[2] = 512;
    rectangle[3] = 512;
    rectangle[0] = 0;
    rectangle[1] = 0;
    draft_agent1_missing_clear_image(rectangle, 0u, 0u, 0u);
    draft_agent3_missing_8003D914(1u);
    frame_set_display_mode(2u);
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
    memset(&menu_cars, 0, sizeof(menu_cars));
    memset(&menu_flags, 0, sizeof(menu_flags));
    memset(&menu_logos, 0, sizeof(menu_logos));
    vehicle_release_logos();
    random = randPSX();
    divisor = music_track_count;
    /* Preserve the original BREAK faults rather than invoking undefined C division */
    if (divisor == 0u || (random == 0x80000000u && divisor == 0xFFFFFFFFu))
        abort();
    sound_menu.track = (uint32)((int32_t)random % (int32_t)divisor);
}

extern void pres_80012D48(void);

extern void menu_font_packets_begin(void);

static uint32 pres_signed_remainder(uint32 numerator, uint32 denominator)
{
    if (denominator == 0u || (numerator == 0x80000000u && denominator == 0xFFFFFFFFu))
        abort();
    return (uint32)((int32_t)numerator % (int32_t)denominator);
}

void menu_run(void)
{
    FUNCTION_MARKER(0x80091CA8u, "PRES.BIN");
    uint32 index = 0u;
    uint32 columns, rows;
    uint32 previous_tick;
    uint32 players = 1u;
    uint32 selection_base = 0u;
    uint32 selected, mode;
    pres_80012D48();
    menu_flow.race_requested = 0u;
    PRES32(0x80064A28u) = 0u;
    previous_tick = (uint32)VSync(-1);
    menu_grid_init();
    columns = MENU_GRID_TYPES;
    rows = MENU_GRID_PER_TYPE;
    if ((int32_t)(columns * rows) > 0)
    {
        do
        {
            uint32 column = pres_signed_remainder(index, columns);
            if (menu_grid.remaining[column] != 0u)
            {
                uint32 horizontal = pres_signed_remainder(index, MENU_GRID_COLS);
                uint32 row = MENU_GRID_ROWS - 1u;
                while ((int32_t)row >= 0)
                {
                    uint8 *cell = menu_grid.cell + horizontal + row * MENU_GRID_COLS;
                    if (*cell == 0u)
                    {
                        *cell = (uint8)(column + 1u);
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
        } while ((int32_t)index < (int32_t)(columns * rows));
    }
    while (menu_flow.race_requested == 0u)
    {
        PSX_RECT rectangle;
        uint32 now;
        pads_sample();
        frame_select_next_buffer();
        frame_begin_draw();
        camera_set_pos(menu_camera_pos);
        camera_set_angles(menu_camera_angle);
        menu_font_packets_begin();
        {
            uint32 menu = menu_flow.scr;
            menu_fonts.context.active_pad = 0u;
            menu_update(menu);
        }
        menu_flow.frame += 1u;
        menu_record_commands();
        menu_check_unlock_sequence();
        if (menu_flow.scr == 0u)
        {
            uint32 countdown = PRES32(0x80064B60u);
            if (countdown == 0u)
            {
                race_flow.attract_active = 1u;
                menu_flow.race_requested = 1u;
                PRES32(0x80064B60u) = 1800u;
            }
            else
                PRES32(0x80064B60u) = countdown - 1u;
        }
        if (pad_inputs[0].pressed != 0u)
            PRES32(0x80064B60u) = 1800u;
        music_poll();
        draft_agent3_missing_8003D9AC(0u);
        do
        {
            now = (uint32)VSync(-1);
        } while ((int32_t)(now - previous_tick) <= 0);
        previous_tick = (uint32)VSync(-1);
        sub_80042E98(1u);
        frame_submit_environment();
        {
            rectangle.h = 256;
            rectangle.w = 512;
            rectangle.x = 0;
            rectangle.y = (sint16)(frame_state.buffer_index << 8);
            if (gpu_load_image_span(&rectangle, menu_background_tim + 5, sizeof(menu_background_tim) - 20u) < 0)
                abort();
        }
        menu_objects_draw();
        frame_submit_ordering_table();
    }
    {
        uint32 first = game_selection.track;
        uint32 selected_player = game_selection.vehicle;
        race_config.selection_ready = 1u;
        race_config.primary_vehicle = selected_player;
        race_config.selected_track = first;
        race_roster[0] = driver_profiles[0];
        memcpy(race_roster[0].colors, vehicle_paints[0][selected_player].colors, sizeof(race_roster[0].colors));
        race_roster[0].logo = vehicle_decals[0];
    }
    if (game_selection.player_count == 2u)
    {
        uint32 selected_player = game_selection.vehicle;
        race_roster[1] = driver_profiles[1];
        memcpy(race_roster[1].colors, vehicle_paints[1][selected_player].colors, sizeof(race_roster[1].colors));
        players = 2u;
        race_roster[1].logo = vehicle_decals[1];
    }
    mode = game_selection.mode;
    selected = game_selection.vehicle;
    switch (mode)
    {
        case 0u:
        case 8u:
        case 9u:
        case 10u:
        case 11u:
            switch (selected)
            {
                case 0u:
                    selection_base = 0u;
                    break;
                case 1u:
                    selection_base = 16u;
                    break;
                case 2u:
                    selection_base = 32u;
                    break;
                case 3u:
                case 4u:
                case 5u:
                    selection_base = 48u;
                    break;
                case 6u:
                case 7u:
                    selection_base = 64u;
                    break;
                default:
                    break;
            }
            break;
        case 1u:
            selection_base = 80u;
            break;
        case 2u:
            selection_base = 96u;
            break;
        case 3u:
        case 7u:
            selection_base = 112u;
            break;
        case 4u:
            selection_base = 128u;
            break;
        case 5u:
        case 6u:
            selection_base = 144u;
            break;
        default:
            selection_base = 0u;
            break;
    }
    for (index = selection_base + players; (int32_t)index < (int32_t)(selection_base + 16u); ++index)
    {
        race_roster[index - selection_base] = driver_profiles[index];
    }
}
