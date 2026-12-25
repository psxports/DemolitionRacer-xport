#include "draft_signatures.h"
#include <limits.h>
extern sint32 draft_agent3_missing_800437EC(uint32);
extern sint32 draft_agent3_missing_8004388C(uint32);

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
    return (sint32)(0u - (uint32)a);
}

static sint32 special_shift(sint32 a, uint32 n)
{
    return (sint32)((uint32)a + (a < 0 ? (1u << n) - 1u : 0u)) >> n;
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
        xport_mips_break(7u);
    if (a == INT_MIN && b == -1)
        xport_mips_break(6u);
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

void game_8009C58C(uint32 object)
{
    const DRIVE_SPEC *spec = vehicle_drive[(object - 0x80066D14u) / 952u].spec;
    sint32 vx, vz, angular, heading, steering, limit, throttle;
    sint32 cosine, sine, front_cosine, front_sine, steer_cosine, steer_sine;
    sint32 lateral, longitudinal, front_longitudinal, engine = 0;
    sint32 denominator, side_term, brake_term, sum, force_side, force_front;
    sint32 angular251, lateral320, term, numerator, rotation, linear_x, linear_z, timestep;
    vehicle_ground[(object - 0x80066D14u) / 952u].surface_type = (uint8)track_surface_type(&vehicle_track[(object - 0x80066D14u) / 952u]);
    vehicle_velocity[((object - 0x80066D14u) / 952u)][0] = (sint32)(uint32)((uint32)special_sub(vehicle_velocity[((object - 0x80066D14u) / 952u)][0], special_shift(special_mul(vehicle_ground[(object - 0x80066D14u) / 952u].normal[0], 1500), 12u)));
    vehicle_velocity[((object - 0x80066D14u) / 952u)][2] = (sint32)(uint32)((uint32)special_sub(vehicle_velocity[((object - 0x80066D14u) / 952u)][2], special_shift(special_mul(vehicle_ground[(object - 0x80066D14u) / 952u].normal[2], 1500), 12u)));
    if (!vehicle_drive[(object - 0x80066D14u) / 952u].throttle)
    {
        sint32 damping = special_shift(special_mul(((sint32)race_clock.step), 6000), 8u);
        vx = vehicle_velocity[((object - 0x80066D14u) / 952u)][0];
        vehicle_velocity[((object - 0x80066D14u) / 952u)][0] = (sint32)(uint32)((uint32)special_add(vx, special_shift(special_mul(special_shift(special_neg(vx), 8u), damping), 12u)));
        vz = vehicle_velocity[((object - 0x80066D14u) / 952u)][2];
        vehicle_velocity[((object - 0x80066D14u) / 952u)][2] = (sint32)(uint32)((uint32)special_add(vz, special_shift(special_mul(special_shift(special_neg(vz), 8u), damping), 12u)));
    }
    heading = vehicle_angles[(object - 0x80066D14u) / 952u][1] >> 8;
    steering = special_shift(vehicle_drive[(object - 0x80066D14u) / 952u].steering_q8, 8u);
    vx = vehicle_velocity[((object - 0x80066D14u) / 952u)][0];
    vz = vehicle_velocity[((object - 0x80066D14u) / 952u)][2];
    angular = vehicle_angular_velocity[(object - 0x80066D14u) / 952u][1];
    throttle = vehicle_drive[(object - 0x80066D14u) / 952u].throttle;
    limit = spec->traction;
    vehicle_motion[(object - 0x80066D14u) / 952u].speed = (sint16)race_sqrt((uint32)special_add(special_mul(vx >> 8, vx >> 8), special_mul(vz >> 8, vz >> 8)));
    cosine = draft_agent3_missing_800437EC((uint32)heading);
    sine = draft_agent3_missing_8004388C((uint32)heading);
    front_cosine = draft_agent3_missing_800437EC((uint32)special_add(heading, steering));
    front_sine = draft_agent3_missing_8004388C((uint32)special_add(heading, steering));
    steer_cosine = draft_agent3_missing_800437EC((uint32)steering);
    steer_sine = draft_agent3_missing_8004388C((uint32)steering);
    lateral = special_shift(special_sub(special_mul(vx, cosine), special_mul(vz, sine)), 12u);
    longitudinal = special_shift(special_add(special_mul(vx, sine), special_mul(vz, cosine)), 12u);
    front_longitudinal = special_sub(special_shift(special_add(special_mul(vx, front_sine), special_mul(vz, front_cosine)), 12u), special_magic(special_mul(angular, special_mul(steer_sine, 320)), 17u));
    vehicle_motion[(object - 0x80066D14u) / 952u].rear_speed = longitudinal;
    vehicle_motion[(object - 0x80066D14u) / 952u].front_speed = front_longitudinal;
    if (throttle && !((sint32)((uint32)spec->speed_limit << 8u) < longitudinal))
    {
        vehicle_shift_gears((object - 0x80066D14u) / 952u);
        vehicle_update_rpm((object - 0x80066D14u) / 952u);
        engine = vehicle_engine_torque(&vehicle_drive[(object - 0x80066D14u) / 952u]);
    }
    denominator = special_add(special_shift(special_mul(special_shift(special_mul(steer_sine, 260), 12u), steer_sine), 12u), special_shift(special_mul(special_shift(special_mul(steer_cosine, 400), 12u), steer_cosine), 12u));
    side_term = special_shift(special_mul(special_shift(special_mul(special_sub(special_magic(special_mul(angular, 320), 5u), lateral), 160), 12u), steer_sine), 12u);
    brake_term = special_shift(special_mul(special_shift(special_neg(special_mul(special_add(engine, longitudinal), 60)), 12u), steer_cosine), 12u);
    sum = special_add(side_term, brake_term);
    angular251 = special_mul(angular, 251);
    lateral320 = special_mul(lateral, 320);
    term = special_shift(special_mul(special_shift(special_mul(special_shift(special_sub(angular251, lateral320), 10u), 640), 12u), steer_cosine), 12u);
    numerator = special_add(special_mul(sum, steer_sine), special_mul(term, steer_cosine));
    force_side = special_div(numerator, denominator);
    term = special_shift(special_mul(special_shift(special_neg(special_add(lateral320, angular251)), 10u), 640), 12u);
    numerator = special_add(special_mul(term, steer_cosine), special_mul(special_shift(special_mul(special_add(engine, longitudinal), 260), 12u), steer_sine));
    force_front = special_div(numerator, denominator);
    force_side = special_limit(&vehicle_motion[(object - 0x80066D14u) / 952u].rear_grip_loss, force_side, limit);
    force_front = special_limit(&vehicle_motion[(object - 0x80066D14u) / 952u].front_grip_loss, force_front, limit);
    term = special_sub(special_mul(force_front, special_shift(special_mul(steer_cosine, 320), 12u)), special_mul(force_side, 320));
    rotation = special_sub(special_add(special_high(term, (sint32)0x828CBFBFu), term) >> 7, term >> 31);
    if (rotation >= 1401)
        rotation = 1400;
    if (rotation < -1400)
        rotation = -1400;
    linear_x = special_add(special_add(special_shift(special_mul(force_side, cosine), 12u), special_shift(special_mul(force_front, front_cosine), 12u)), special_shift(special_mul(engine, sine), 12u));
    linear_z = special_add(special_add(special_shift(special_mul(special_neg(force_side), sine), 12u), special_shift(special_mul(special_neg(force_front), front_sine), 12u)), special_shift(special_mul(engine, cosine), 12u));
    timestep = ((sint32)race_clock.step);
    vehicle_angular_velocity[(object - 0x80066D14u) / 952u][1] = (sint32)((uint32)special_add(vehicle_angular_velocity[(object - 0x80066D14u) / 952u][1], special_shift(special_mul(rotation, timestep), 8u)));
    vehicle_velocity[((object - 0x80066D14u) / 952u)][0] = (sint32)(uint32)((uint32)special_add(vehicle_velocity[((object - 0x80066D14u) / 952u)][0], special_shift(special_mul(linear_x, timestep), 8u)));
    vehicle_velocity[((object - 0x80066D14u) / 952u)][2] = (sint32)(uint32)((uint32)special_add(vehicle_velocity[((object - 0x80066D14u) / 952u)][2], special_shift(special_mul(linear_z, timestep), 8u)));
}
