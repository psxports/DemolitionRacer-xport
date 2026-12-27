#include "game.h"
#include <stdio.h>
#include <stdlib.h>

static uint32 effect_abs(uint32 value)
{
    return (sint32)value < 0 ? 0 - value : value;
}

static uint32 effect_shift(uint32 value)
{
    if ((sint32)value < 0)
        value += 4095;
    return (uint32)((sint32)value >> 12);
}

void scene_ground_response(SCENE_OBJECT *entry, uint32 mask)
{
    FUNCTION_MARKER(0x800ADCE8, "GAME.BIN");
    uint32 c, s, x, y, z;
    if ((sint32)effect_abs(entry->velocity.x) < 5000 && (sint32)effect_abs(entry->velocity.y) < 5000 && (sint32)effect_abs(entry->velocity.z) < 5000)
    {
        sint16 normal[3], rotated[3];
        uint32 pitch, roll;
        entry->velocity.y = 0;
        c = rcos((sint32)entry->rotation.y);
        s = rsin((sint32)entry->rotation.y);
        sint32 has_normal = track_normal(&entry->track, entry->position.component, normal);
        XASSERT(has_normal);
        x = normal[0];
        z = normal[2];
        rotated[0] = (sint16)effect_shift(x * c - z * s);
        rotated[1] = normal[1];
        rotated[2] = (sint16)effect_shift(x * s + z * c);
        pitch = race_atan2(-rotated[2], -rotated[1]);
        y = rotated[1];
        z = rotated[2];
        roll = race_atan2(rotated[0], race_sqrt(y * y + z * z));
        pitch = (pitch - entry->rotation.x + 512 & 1023) - 512;
        roll = (roll - entry->rotation.z + 512 & 1023) - 512;
        if (effect_abs(pitch) < 64 && effect_abs(roll) < 64)
        {
            if ((entry->angular_velocity.x + 2048u & 4095) - 1921 < 255 && (entry->angular_velocity.z + 2048u & 4095) - 1921 < 255)
            {
                entry->moving = 0;
                entry->angular_velocity.x = 0;
                entry->angular_velocity.y = 0;
                entry->angular_velocity.z = 0;
                entry->velocity.x = 0;
                entry->velocity.y = 0;
                entry->velocity.z = 0;
                scene_integrate_object(entry);
            }
        }
        else
        {
            entry->angular_velocity.x += pitch << 3;
            entry->angular_velocity.z += roll << 3;
        }
    }
    else if (!(entry->behavior & 1))
    {
        c = rcos((sint32)entry->rotation.y);
        s = rsin((sint32)entry->rotation.y);
        x = entry->velocity.x;
        z = entry->velocity.z;
        entry->angular_velocity.z = effect_shift(x * c + z * s);
        entry->angular_velocity.x = effect_shift((0 - x) * s + z * c);
        entry->velocity.y = 0 - effect_shift(entry->velocity.y * 2u * entry->mass);
    }
    else
        entry->velocity.y = 0;
}
