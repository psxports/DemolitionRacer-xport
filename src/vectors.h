#ifndef GAME_VECTORS_H
#define GAME_VECTORS_H

#include "xport.h"

/* unsigned views preserve wrapping arithmetic on the same components */
typedef union GAME_VECTOR
{
    sint32 component[3];
    uint32 bits[3];

    struct
    {
        sint32 x, y, z;
    };
} GAME_VECTOR;

typedef union GAME_SHORT_VECTOR
{
    sint16 component[3];
    uint16 bits[3];

    struct
    {
        sint16 x, y, z;
    };
} GAME_SHORT_VECTOR;

typedef union GAME_QUATERNION
{
    sint16 component[4];

    struct
    {
        sint16 x, y, z, w;
    };
} GAME_QUATERNION;

#endif
