#include "draft_signatures.h"
#include <stdlib.h>

static sint32 de_add(sint32 a, sint32 b)
{
    return (sint32)((uint32)a + (uint32)b);
}

static sint32 de_sub(sint32 a, sint32 b)
{
    return (sint32)((uint32)a - (uint32)b);
}

static sint32 de_mul(sint32 a, sint32 b)
{
    return (sint32)((uint32)a * (uint32)b);
}

static sint32 de_shift(sint32 value, uint32 shift)
{
    return de_add(value, value < 0 ? (sint32)((1u << shift) - 1u) : 0) >> shift;
}

sint16 vehicle_gear_ratio(const VEHICLE_DRIVE *drive)
{
    XASSERT(drive->gear <= 8u);
    /* gear eight reads the next table's first halfword */
    return drive->gear == 8u ? drive->spec->upshift[0] : drive->spec->ratio[drive->gear];
}

void vehicle_update_rpm(uint32 vehicle)
{
    FUNCTION_MARKER(0x80016404u, "SLUS_009.69");
    VEHICLE_DRIVE *drive = &vehicle_drive[vehicle];
    uint32 gear = drive->gear;
    sint32 target, rpm, step, value, maximum, throttle;
    if (gear == 1u)
    {
        maximum = drive->spec->max_rpm;
        target = 400;
        if (!drive->braking)
        {
            throttle = drive->throttle;
            if (throttle >= 0)
            {
                value = de_shift(de_mul(de_sub(maximum, 400), throttle), 8u);
                target = de_add(value < maximum ? value : maximum, 400);
            }
        }
        rpm = drive->rpm;
        step = de_shift(de_sub(target, rpm), 4u);
        if (rpm < target)
        {
            if (step >= 401)
                step = 400;
        }
        else if (step >= 201)
            step = 200;
        rpm = de_add(rpm, step);
    }
    else
    {
        value = vehicle_motion[vehicle].rear_speed >> 8;
        if (value < 0)
            value = (sint32)(0u - (uint32)value);
        value = de_mul(value, vehicle_gear_ratio(drive));
        /* Original shift chain multiplies the low word by 45 */
        value = de_mul(value, 45);
        target = de_add(de_shift(value, 12u), 400);
        rpm = drive->rpm;
        value = de_sub(rpm, target);
        if (value >= 801)
            rpm = de_sub(rpm, 200);
        else if (value < -800)
            rpm = de_add(rpm, 200);
        else
            rpm = de_add(rpm, de_shift(de_sub(target, rpm), 2u));
        maximum = drive->spec->max_rpm;
        if (maximum < rpm)
            rpm = maximum;
    }
    drive->rpm = (sint16)rpm;
}

/* Full SLUS 1675C torque curve interpolation */
sint32 vehicle_engine_torque(const VEHICLE_DRIVE *drive)
{
    FUNCTION_MARKER(0x8001675Cu, "SLUS_009.69");
    sint32 throttle = drive->throttle;
    uint32 gear = drive->gear;
    sint32 rpm = drive->rpm, index, scale, lower, upper, fraction, torque;
    if (drive->boost_flags & 1u)
        throttle = (sint32)((uint32)throttle << 1);
    if (gear == 1u)
        return 0;
    index = de_shift(rpm, 9u);
    if ((uint32)index >= 15u)
    {
        if (rpm > drive->spec->max_rpm - 50)
            return 0;
        abort();
    }
    scale = drive->spec->torque_scale;
    lower = de_shift(de_mul(drive->spec->torque[index], scale), 8u);
    upper = de_shift(de_mul(drive->spec->torque[index + 1], scale), 8u);
    fraction = de_sub(rpm, (sint32)((uint32)index << 9));
    torque = de_add(lower, de_shift(de_mul(de_sub(upper, lower), fraction), 9u));
    torque = de_shift(de_mul(throttle, torque), 8u);
    torque = de_shift(de_mul(torque, vehicle_gear_ratio(drive)), 8u);
    if (de_sub(drive->spec->max_rpm, 50) < rpm)
        torque = 0;
    return torque;
}
