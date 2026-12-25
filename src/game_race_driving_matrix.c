#include "draft_signatures.h"
extern void dr_race_quaternion_matrix(const sint16 *quaternion, MATRIX *matrix);

void dr_driving_quaternion(const SVECTOR *angles, SVECTOR *quaternion)
{
    vehicle_quaternion_from_angles((const sint16 *)angles, (sint16 *)quaternion);
}

void dr_driving_rotation(const SVECTOR *quaternion, MATRIX *matrix)
{
    dr_race_quaternion_matrix((const sint16 *)quaternion, matrix);
}
