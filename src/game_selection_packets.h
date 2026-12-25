#ifndef GAME_SELECTION_PACKETS_H
#define GAME_SELECTION_PACKETS_H

#include "psx.h"

typedef struct SELECTION_PACKETS
{
    POLY_FT4 logo[2];
    POLY_F4 panel[2];
    POLY_G4 bar[4][2];
} SELECTION_PACKETS;

extern SELECTION_PACKETS selection_packets;

#endif
