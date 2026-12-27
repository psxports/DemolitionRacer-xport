#include "settings.h"
#include "settings.h"

/* Preserve original signed offset words and Q12 gain defaults */
const GAME_SETTINGS settings_defaults = {0xfffffffe, 1, 3172, 2048, 1, 3, 1, 0};
GAME_SETTINGS game_settings;

const GAME_SELECTION selection_defaults = {0, 1, 0, 0, 0};
GAME_SELECTION game_selection;

/* Mode rows and track groups share this original byte window */
const uint8 track_routes[192] = {6, 0, 0, 0, 4, 0, 0, 0, 3, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 3, 4, 6, 7, 8, 9, 10, 11, 12, 13, 14, 255, 0, 0, 1, 2, 3, 7, 9, 10, 11, 12, 13, 255, 0, 0, 0, 0, 0, 6, 8, 14, 255, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 8, 6, 14, 255, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 3, 2, 10, 255, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 7, 2, 12, 0, 9, 3, 255, 0, 0, 0, 0, 0, 0, 0, 0, 0, 13, 0, 11, 7, 9, 3, 10, 1, 255, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 3, 7, 9, 10, 11, 12, 13, 255, 0, 0, 0, 0, 0};

const uint8 track_attract_levels[10] = {1, 2, 3, 4, 8, 10, 11, 12, 13, 14};
