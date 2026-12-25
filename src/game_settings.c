#include "game_settings.h"

/* Preserve original signed offset words and Q12 gain defaults */
const GAME_SETTINGS settings_defaults = {0xfffffffeu, 1u, 3172u, 2048u, 1u, 3u, 1u, 0u};
GAME_SETTINGS game_settings;
