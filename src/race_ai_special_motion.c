#include "game.h"
#include <limits.h>

static sint32 special_add(sint32 a, sint32 b)
{
    return (sint32)((uint32)a + (uint32)b);
}

static sint32 special_sub(sint32 a, sint32 b)
{
    return (sint32)((uint32)a - (uint32)b);
}

static sint32 special_mul(sint32 a, sint32 b)
{
    return (sint32)((uint32)a * (uint32)b);
}

static sint32 special_neg(sint32 a)
{
    return (sint32)(0u - a);
}

static sint32 special_shift(sint32 a, uint32 n)
{
    return (sint32)(a + (a < 0 ? (1u << n) - 1u : 0u)) >> n;
}

static sint32 special_high(sint32 a, sint32 b)
{
    return (sint32)(((sint64)a * b) >> 32);
}

static sint32 special_magic(sint32 a, uint32 n)
{
    return special_sub(special_high(a, 0x0C907DA5) >> n, a >> 31);
}

static sint32 special_div(sint32 a, sint32 b)
{
    if (!b)
        xport_mips_break(7);
    if (a == INT_MIN && b == -1)
        xport_mips_break(6);
    return a / b;
}

static sint32 special_limit(sint32 *loss, sint32 force, sint32 limit)
{
    if (force > limit)
    {
        *loss = special_sub(force, limit);
        return limit;
    }
    if (force < special_neg(limit))
    {
        *loss = special_sub(special_neg(force), limit);
        return special_neg(limit);
    }
    *loss = 0;
    return force;
}

void ai_apply_planar_forces(uint32 vehicle)
{
    FUNCTION_MARKER(0x8009C58C, "GAME.BIN");
    const DRIVE_SPEC *spec = vehicle_drive[vehicle].spec;
    sint32 vx, vz, angular, heading, steering, limit, throttle;
    sint32 c, s, front_cosine, front_sine, steer_cosine, steer_sine;
    sint32 lateral, longitudinal, front_longitudinal, engine = 0;
    sint32 denominator, side_term, brake_term, sum, force_side, force_front;
    sint32 angular251, lateral320, term, numerator, rotation, linear_x, linear_z, timestep;
    vehicle_ground[vehicle].surface_type = (uint8)track_surface_type(&vehicle_track[vehicle]);
    vehicle_velocity[vehicle].x = ((uint32)special_sub(vehicle_velocity[vehicle].x, special_shift(special_mul(vehicle_ground[vehicle].normal.x, 1500), 12)));
    vehicle_velocity[vehicle].z = ((uint32)special_sub(vehicle_velocity[vehicle].z, special_shift(special_mul(vehicle_ground[vehicle].normal.z, 1500), 12)));
    if (!vehicle_drive[vehicle].throttle)
    {
        sint32 damping = special_shift(special_mul(((sint32)race_clock.step), 6000), 8);
        vx = vehicle_velocity[vehicle].x;
        vehicle_velocity[vehicle].x = ((uint32)special_add(vx, special_shift(special_mul(special_shift(special_neg(vx), 8), damping), 12)));
        vz = vehicle_velocity[vehicle].z;
        vehicle_velocity[vehicle].z = ((uint32)special_add(vz, special_shift(special_mul(special_shift(special_neg(vz), 8), damping), 12)));
    }
    heading = vehicle_angles[vehicle].y >> 8;
    steering = special_shift(vehicle_drive[vehicle].steering_q8, 8);
    vx = vehicle_velocity[vehicle].x;
    vz = vehicle_velocity[vehicle].z;
    angular = vehicle_angular_velocity[vehicle].y;
    throttle = vehicle_drive[vehicle].throttle;
    limit = spec->traction;
    vehicle_motion[vehicle].speed = (sint16)race_sqrt(special_add(special_mul(vx >> 8, vx >> 8), special_mul(vz >> 8, vz >> 8)));
    c = rcos(heading);
    s = rsin(heading);
    front_cosine = rcos(special_add(heading, steering));
    front_sine = rsin(special_add(heading, steering));
    steer_cosine = rcos(steering);
    steer_sine = rsin(steering);
    lateral = special_shift(special_sub(special_mul(vx, c), special_mul(vz, s)), 12);
    longitudinal = special_shift(special_add(special_mul(vx, s), special_mul(vz, c)), 12);
    front_longitudinal = special_sub(special_shift(special_add(special_mul(vx, front_sine), special_mul(vz, front_cosine)), 12), special_magic(special_mul(angular, special_mul(steer_sine, 320)), 17));
    vehicle_motion[vehicle].rear_speed = longitudinal;
    vehicle_motion[vehicle].front_speed = front_longitudinal;
    if (throttle && !((sint32)((uint32)spec->speed_limit << 8) < longitudinal))
    {
        vehicle_shift_gears(vehicle);
        vehicle_update_rpm(vehicle);
        engine = vehicle_engine_torque(&vehicle_drive[vehicle]);
    }
    denominator = special_add(special_shift(special_mul(special_shift(special_mul(steer_sine, 260), 12), steer_sine), 12), special_shift(special_mul(special_shift(special_mul(steer_cosine, 400), 12), steer_cosine), 12));
    side_term = special_shift(special_mul(special_shift(special_mul(special_sub(special_magic(special_mul(angular, 320), 5), lateral), 160), 12), steer_sine), 12);
    brake_term = special_shift(special_mul(special_shift(special_neg(special_mul(special_add(engine, longitudinal), 60)), 12), steer_cosine), 12);
    sum = special_add(side_term, brake_term);
    angular251 = special_mul(angular, 251);
    lateral320 = special_mul(lateral, 320);
    term = special_shift(special_mul(special_shift(special_mul(special_shift(special_sub(angular251, lateral320), 10), 640), 12), steer_cosine), 12);
    numerator = special_add(special_mul(sum, steer_sine), special_mul(term, steer_cosine));
    force_side = special_div(numerator, denominator);
    term = special_shift(special_mul(special_shift(special_neg(special_add(lateral320, angular251)), 10), 640), 12);
    numerator = special_add(special_mul(term, steer_cosine), special_mul(special_shift(special_mul(special_add(engine, longitudinal), 260), 12), steer_sine));
    force_front = special_div(numerator, denominator);
    force_side = special_limit(&vehicle_motion[vehicle].rear_grip_loss, force_side, limit);
    force_front = special_limit(&vehicle_motion[vehicle].front_grip_loss, force_front, limit);
    term = special_sub(special_mul(force_front, special_shift(special_mul(steer_cosine, 320), 12)), special_mul(force_side, 320));
    rotation = special_sub(special_add(special_high(term, (sint32)0x828CBFBF), term) >> 7, term >> 31);
    if (rotation >= 1401)
        rotation = 1400;
    if (rotation < -1400)
        rotation = -1400;
    linear_x = special_add(special_add(special_shift(special_mul(force_side, c), 12), special_shift(special_mul(force_front, front_cosine), 12)), special_shift(special_mul(engine, s), 12));
    linear_z = special_add(special_add(special_shift(special_mul(special_neg(force_side), s), 12), special_shift(special_mul(special_neg(force_front), front_sine), 12)), special_shift(special_mul(engine, c), 12));
    timestep = race_clock.step;
    vehicle_angular_velocity[vehicle].y = ((uint32)special_add(vehicle_angular_velocity[vehicle].y, special_shift(special_mul(rotation, timestep), 8)));
    vehicle_velocity[vehicle].x = ((uint32)special_add(vehicle_velocity[vehicle].x, special_shift(special_mul(linear_x, timestep), 8)));
    vehicle_velocity[vehicle].z = ((uint32)special_add(vehicle_velocity[vehicle].z, special_shift(special_mul(linear_z, timestep), 8)));
}
