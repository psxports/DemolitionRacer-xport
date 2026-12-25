#include <stdlib.h>

#include "draft_signatures.h"

const CHEATS cheats_defaults = {0xFFFFFFFFu, 0u, {0}};
CHEATS cheats;

static const uint16 cheat_buttons[8][8] = {
    {4096u, 16384u, 4096u, 16384u, 4096u, 16384u, 4096u, 16384u},
    {32768u, 16384u, 8192u, 16384u, 32768u, 16384u, 8192u, 16384u},
    {8192u, 8192u, 4096u, 16384u, 8192u, 8192u, 4096u, 16384u},
    {0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u},
    {0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u},
    {0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u},
    {0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u},
    {0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u}
};

static const uint32 cheat_callback[8] = {
    0x00000000u, 0x00000000u, 0x00000000u, 0xFF000000u, 0x000000FFu, 0x00000000u, 0x00000000u, 0x01010000u
};

void cheats_update(void)
{
    FUNCTION_MARKER(0x80012C3Cu, "SLUS_009.69");
    uint32 sequence = cheats.sequence;
    uint32 buttons = (uint32)(sint32)(sint16)pad_inputs[0].pressed;
    uint32 index, progress, target;
    if (sequence == ~0u)
    {
        for (index = 0u; index < 8u; ++index)
        {
            if (buttons & (uint32)(sint32)(sint16)cheat_buttons[index][0])
            {
                cheats.sequence = index;
                cheats.progress = 1u;
                return;
            }
        }
        return;
    }
    if (!buttons)
        return;
    progress = cheats.progress;
    if (sequence >= 8u || progress >= 8u)
        abort();
    if (buttons & (uint32)(sint32)(sint16)cheat_buttons[sequence][progress])
    {
        cheats.progress = progress + 1u;
        if (progress + 1u != 8u)
            return;
        target = cheat_callback[sequence];
        if (target)
        {
            /* TODO: Translate the original optional cheat callback */
            draft_agent1_missing_diagnostic("Untranslated cheat callback %08X\n", target);
            abort();
        }
        sequence = cheats.sequence;
        cheats.flags[sequence] = (uint8)(cheats.flags[sequence] ^ 1u);
    }
    cheats.sequence = ~0u;
}
