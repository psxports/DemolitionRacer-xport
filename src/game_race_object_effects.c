#include "draft_signatures.h"
#include <stdio.h>
#include <stdlib.h>
extern sint32 draft_agent3_missing_800437EC(uint32 angle);
extern sint32 draft_agent3_missing_8004388C(uint32 angle);
extern uint32 sub_80043450(uint32 x, uint32 z);

static uint32 effect_abs(uint32 value)
{
    return (sint32)value < 0 ? 0u - value : value;
}

static uint32 effect_shift(uint32 value)
{
    if ((sint32)value < 0)
        value += 4095u;
    return (uint32)((sint32)value >> 12);
}

void scene_ground_response(SCENE_OBJECT *entry, uint32 mask)
{
    FUNCTION_MARKER(0x800ADCE8u, "GAME.BIN");
    uint32 sine, cosine, x, y, z;
    if ((sint32)effect_abs((uint32)entry->velocity[0]) < 5000 && (sint32)effect_abs((uint32)entry->velocity[1]) < 5000 && (sint32)effect_abs((uint32)entry->velocity[2]) < 5000)
    {
        sint16 normal[3], rotated[3];
        uint32 pitch, roll, first, second;
        entry->velocity[1] = 0;
        sine = (uint32)draft_agent3_missing_800437EC((uint32)(sint32)entry->rotation[1]);
        cosine = (uint32)draft_agent3_missing_8004388C((uint32)(sint32)entry->rotation[1]);
        if (!track_normal(&entry->track, entry->position, normal))
        {
            /* TODO Original normal output is undefined when the track helper rejects the cell */
            draft_agent1_missing_diagnostic("TODO ADCE8 unresolved track normal slot=%u\n", (uint32)(entry - scene_objects));
            abort();
        }
        x = (uint32)(sint32)normal[0];
        z = (uint32)(sint32)normal[2];
        rotated[0] = (sint16)effect_shift(x * sine - z * cosine);
        rotated[1] = normal[1];
        rotated[2] = (sint16)effect_shift(x * cosine + z * sine);
        pitch = sub_80043450(0u - (uint32)(sint32)rotated[2], 0u - (uint32)(sint32)rotated[1]);
        y = (uint32)(sint32)rotated[1];
        z = (uint32)(sint32)rotated[2];
        roll = sub_80043450((uint32)(sint32)rotated[0], race_sqrt(y * y + z * z));
        pitch = ((pitch - (uint32)(sint32)entry->rotation[0] + 512u) & 1023u) - 512u;
        roll = ((roll - (uint32)(sint32)entry->rotation[2] + 512u) & 1023u) - 512u;
        if (effect_abs(pitch) < 64u && effect_abs(roll) < 64u)
        {
            first = (((uint32)entry->angular_velocity[0] + 2048u) & 4095u) - 1921u;
            second = (((uint32)entry->angular_velocity[2] + 2048u) & 4095u) - 1921u;
            if (first < 255u && second < 255u)
            {
                entry->moving = 0u;
                entry->angular_velocity[0] = 0;
                entry->angular_velocity[1] = 0;
                entry->angular_velocity[2] = 0;
                entry->velocity[0] = 0;
                entry->velocity[1] = 0;
                entry->velocity[2] = 0;
                scene_integrate_object(entry);
            }
        }
        else
        {
            entry->angular_velocity[0] = (sint32)((uint32)entry->angular_velocity[0] + (pitch << 3));
            entry->angular_velocity[2] = (sint32)((uint32)entry->angular_velocity[2] + (roll << 3));
        }
    }
    else if (!(entry->behavior & 1u))
    {
        sine = (uint32)draft_agent3_missing_800437EC((uint32)(sint32)entry->rotation[1]);
        cosine = (uint32)draft_agent3_missing_8004388C((uint32)(sint32)entry->rotation[1]);
        x = (uint32)entry->velocity[0];
        z = (uint32)entry->velocity[2];
        entry->angular_velocity[2] = (sint32)(effect_shift(x * sine + z * cosine));
        entry->angular_velocity[0] = (sint32)(effect_shift((0u - x) * cosine + z * sine));
        y = (uint32)entry->velocity[1] * 2u;
        entry->velocity[1] = (sint32)(0u - effect_shift(y * (uint32)(sint32)entry->mass));
    }
    else
        entry->velocity[1] = 0;
}
