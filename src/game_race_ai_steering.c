#include "draft_signatures.h"
extern sint32 draft_agent3_missing_8004388C(uint32 angle);

void ai_apply_steering(AI_DRIVER *cache, sint32 strength)
{
    FUNCTION_MARKER(0x800B59F0u, "GAME.BIN");
    uint32 object = 0x80066D14u + cache->car * 952u;
    uint32 speed = (uint32)vehicle_motion[(object - 0x80066D14u) / 952u].front_grip_loss, amount = (uint32)strength, value;
    sint32 angle = (sint16)(uint16)cache->steering_angle;
    if ((sint32)speed > 0)
    {
        uint32 scaled = (uint32)((sint32)speed >> 4);
        if ((sint32)scaled >= 751)
            scaled = 750u;
        value = scaled * race_clock.step;
        if ((sint32)value < 0)
            value += 255u;
        scaled = (uint32)((sint32)value >> 8);
        if (angle < -8)
        {
            value = (uint32)vehicle_angular_velocity[(object - 0x80066D14u) / 952u][1];
            if ((sint32)value > 0)
                vehicle_angular_velocity[(object - 0x80066D14u) / 952u][1] = (sint32)(value - scaled);
        }
        else if (angle >= 9)
        {
            value = (uint32)vehicle_angular_velocity[(object - 0x80066D14u) / 952u][1];
            if ((sint32)value < 0)
                vehicle_angular_velocity[(object - 0x80066D14u) / 952u][1] = (sint32)(value + scaled);
        }
    }
    if (angle < 0)
    {
        angle = -angle;
        amount = 0u - amount;
    }
    if (angle < 256)
    {
        value = amount * (uint32)draft_agent3_missing_8004388C((uint32)angle);
        if ((sint32)value < 0)
            value += 4095u;
        vehicle_drive[(object - 0x80066D14u) / 952u].steering_q8 = (sint32)((uint32)vehicle_drive[(object - 0x80066D14u) / 952u].steering_q8 + (uint32)((sint32)value >> 12));
    }
    else
        vehicle_drive[(object - 0x80066D14u) / 952u].steering_q8 = (sint32)((uint32)vehicle_drive[(object - 0x80066D14u) / 952u].steering_q8 + amount);
    value = (uint32)vehicle_drive[(object - 0x80066D14u) / 952u].steering_q8;
    if ((sint32)value > 98304)
        vehicle_drive[(object - 0x80066D14u) / 952u].steering_q8 = 98304u;
    else if ((sint32)value < -98304)
        vehicle_drive[(object - 0x80066D14u) / 952u].steering_q8 = -98304;
}
