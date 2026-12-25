#include "draft_signatures.h"

void vehicle_update_spin_score(uint32 slot)
{
    VEHICLE_IMPACT *impact = &vehicle_motion[slot].impact;
    uint32 missing = ~(uint32)vehicle_ground[slot].airborne_mask;
    sint32 delta = (sint32)((uint32)vehicle_angles[slot][1] - (uint32)impact->yaw) >> 8;
    uint32 torque_x = (uint32)vehicle_motion[slot].rear_grip_loss, torque_z = (uint32)vehicle_motion[slot].front_grip_loss;
    sint32 category;
    if ((missing & 5u) != 0u && (missing & 10u) != 0u && ((torque_z + 1000u) < 2001u || (torque_x + 1000u) < 2001u))
    {
        uint32 previous = impact->spin_category;
        if (previous != 0u)
        {
            if ((sint32)previous >= 5)
                previous -= 4u;
            (void)race_score_event(impact->opponent, previous - 1u);
        }
        impact->tracking_spin = 0u;
        return;
    }
    if (delta > 1024)
    {
        if (delta < 3073)
            category = delta < 2049 ? 5 : 6;
        else
            category = delta < 4097 ? 7 : 8;
    }
    else if (delta < -1024)
    {
        if (delta < -3072)
            category = delta < -4096 ? 4 : 3;
        else
            category = delta < -2048 ? 2 : 1;
    }
    else
        category = 0;
    impact->spin_category = (uint32)category;
}
