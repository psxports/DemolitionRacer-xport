#include "game_race_input.h"

const RACE_INPUT_STATE race_input_defaults = {
    {
        {16384u, 32768u, 256u, 128u, 32u, 512u, 4096u, 8192u, 128u, 80u, 32u, 32u, 192u, 32u, 192u, 256u},
        {16384u, 32768u, 256u, 128u, 32u, 512u, 4096u, 8192u, 128u, 80u, 32u, 32u, 192u, 32u, 192u, 256u},
    },
    {0u, 0u},
    64u,
    0u,
    0u,
    {0u, 0u},
    {0u, 0u},
    {0u, 0u},
};

RACE_INPUT_STATE race_input;
