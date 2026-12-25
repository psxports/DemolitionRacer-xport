#include "draft_signatures.h"
#include <stdio.h>
#include <stdlib.h>

void sub_8001E500(uint32 channel)
{
    sound_voices[channel].locked = 1u;
}

void audio_lock_race_voices(void)
{
    FUNCTION_MARKER(0x8001CBACu, "SLUS_009.69");
    uint32 i;
    for (i = 0; i < 13u; ++i)
    {
        sub_8001E500(i);
    }
}
