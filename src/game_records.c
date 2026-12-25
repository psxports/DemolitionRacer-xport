#include <stdint.h>
#include <string.h>

#include "draft_signatures.h"
#include "game_records.h"

HIGH_SCORES high_scores;

/* Preserve the signed MULT high word and wrapping reciprocal arithmetic */
static const char *random_name(void)
{
    uint32 random = randPSX();
    int64_t product = (int64_t)(int32_t)random * (int64_t)(int32_t)0x84210843u;
    uint32 high = (uint32)((uint64_t)product >> 32);
    uint32 quotient = (uint32)((int32_t)(high + random) >> 6);
    uint32 remainder;
    quotient -= (uint32)((int32_t)random >> 31);
    remainder = random - quotient * 124u;
    return driver_profiles[1u + remainder].name;
}

static void copy_random_name(char *destination)
{
    strcpy(destination, random_name());
}

static void init_point_records(HIGH_SCORE *records, uint32 count)
{
    uint32 idx;
    for (idx = 0u; idx < count; ++idx)
    {
        copy_random_name(records[idx].name);
        records[idx].ticks = 0u;
        records[idx].points = 2000u;
    }
}

static void init_time_records(HIGH_SCORE *records, uint32 count)
{
    uint32 idx;
    for (idx = 0u; idx < count; ++idx)
    {
        uint32 scale;
        uint32 half;
        copy_random_name(records[idx].name);
        scale = frame_state.nominal_rate;
        records[idx].points = 0u;
        half = (uint32)((int32_t)(scale + (scale >> 31)) >> 1);
        records[idx].ticks = half * 300u;
    }
}

/* Full MIPS source: PRES.BIN 8008FD38 through the return delay slot 80090178 */
void records_init_defaults(void)
{
    FUNCTION_MARKER(0x8008FD38u, "PRES.BIN");
    init_point_records(high_scores.demolition, 10u);
    init_time_records(high_scores.chase, 10u);
    init_time_records(high_scores.chicken, 10u);
    init_point_records(high_scores.last_man_standing, 3u);
    init_time_records(high_scores.suicide, 3u);

    high_scores.chicken[1].track = 1u;
    high_scores.chase[1].track = 1u;
    high_scores.demolition[1].track = 1u;
    high_scores.chicken[2].track = 2u;
    high_scores.chase[2].track = 2u;
    high_scores.demolition[2].track = 2u;
    high_scores.chicken[3].track = 3u;
    high_scores.chase[3].track = 3u;
    high_scores.demolition[3].track = 3u;
    high_scores.chicken[4].track = 7u;
    high_scores.chase[4].track = 7u;
    high_scores.demolition[4].track = 7u;
    high_scores.chicken[5].track = 9u;
    high_scores.chase[5].track = 9u;
    high_scores.demolition[5].track = 9u;
    high_scores.chicken[6].track = 10u;
    high_scores.chase[6].track = 10u;
    high_scores.demolition[6].track = 10u;
    high_scores.chicken[7].track = 11u;
    high_scores.chase[7].track = 11u;
    high_scores.demolition[7].track = 11u;
    high_scores.chicken[8].track = 12u;
    high_scores.chase[8].track = 12u;
    high_scores.demolition[8].track = 12u;
    high_scores.chicken[9].track = 13u;
    high_scores.chase[9].track = 13u;
    high_scores.demolition[9].track = 13u;
    high_scores.suicide[0].track = 6u;
    high_scores.last_man_standing[0].track = 6u;
    high_scores.chicken[0].track = 0u;
    high_scores.chase[0].track = 0u;
    high_scores.demolition[0].track = 0u;
    high_scores.suicide[1].track = 8u;
    high_scores.last_man_standing[1].track = 8u;
    high_scores.suicide[2].track = 14u;
    high_scores.last_man_standing[2].track = 14u;
}
