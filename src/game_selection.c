#include "game_selection.h"

const GAME_SELECTION selection_defaults = {0u, 1u, 0u, 0u, 0u};
GAME_SELECTION game_selection;

/* Mode rows and track groups share this original byte window */
const uint8 track_routes[192] = {
    6u, 0u, 0u, 0u, 4u, 0u, 0u, 0u, 3u, 0u, 0u, 0u, 1u, 0u, 0u, 0u,
    0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u,
    0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u,
    0u, 0u, 0u, 0u, 3u, 0u, 0u, 0u, 4u, 0u, 0u, 0u, 0u, 0u, 0u, 0u,
    0u, 1u, 2u, 3u, 4u, 6u, 7u, 8u, 9u, 10u, 11u, 12u, 13u, 14u, 255u, 0u,
    0u, 1u, 2u, 3u, 7u, 9u, 10u, 11u, 12u, 13u, 255u, 0u, 0u, 0u, 0u, 0u,
    6u, 8u, 14u, 255u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u,
    8u, 6u, 14u, 255u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u,
    0u, 3u, 2u, 10u, 255u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u,
    7u, 2u, 12u, 0u, 9u, 3u, 255u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u,
    13u, 0u, 11u, 7u, 9u, 3u, 10u, 1u, 255u, 0u, 0u, 0u, 0u, 0u, 0u, 0u,
    0u, 1u, 2u, 3u, 7u, 9u, 10u, 11u, 12u, 13u, 255u, 0u, 0u, 0u, 0u, 0u
};

const uint8 track_attract_levels[10] = {1u, 2u, 3u, 4u, 8u, 10u, 11u, 12u, 13u, 14u};
