#include <stdlib.h>

#include "game.h"

const CHEATS cheats_defaults = {0xFFFFFFFF, 0, {0}};
CHEATS cheats;

static const uint16 cheat_buttons[CHEAT_COUNT][8] = {
    {4096,  16384, 4096, 16384, 4096,  16384, 4096, 16384},
    {32768, 16384, 8192, 16384, 32768, 16384, 8192, 16384},
    {8192,  8192,  4096, 16384, 8192,  8192,  4096, 16384},
};

void cheats_update(void)
{
    FUNCTION_MARKER(0x80012C3C, "SLUS_009.69");
    uint32 sequence = cheats.sequence;
    uint32 buttons = (sint32)(sint16)pad_inputs[0].pressed;
    uint32 index, progress;
    if (sequence == ~0u)
    {
        for (index = 0; index < CHEAT_COUNT; ++index)
        {
            if (buttons & ((sint16)cheat_buttons[index][0]))
            {
                cheats.sequence = index;
                cheats.progress = 1;
                return;
            }
        }
        return;
    }
    if (!buttons)
        return;
    progress = cheats.progress;
    XASSERT(sequence < CHEAT_COUNT && progress < 8);
    if (buttons & ((sint16)cheat_buttons[sequence][progress]))
    {
        cheats.progress = progress + 1;
        if (progress + 1 != 8)
            return;
        cheats.flags[sequence] = (uint8)(cheats.flags[sequence] ^ 1);
    }
    cheats.sequence = ~0;
}
