#include <stdint.h>
#include <string.h>

#include "game.h"
#include "records.h"

HIGH_SCORES high_scores;

static void copy_random_name(char *destination)
{
    const char *name = driver_profiles[1 + randPSX() % 124].name;
    memcpy(destination, name, strlen(name) + 1);
}

static void init_point_records(HIGH_SCORE *records, uint32 count)
{
    uint32 idx;
    for (idx = 0; idx < count; ++idx)
    {
        copy_random_name(records[idx].name);
        records[idx].ticks = 0;
        records[idx].points = 2000;
    }
}

static void init_time_records(HIGH_SCORE *records, uint32 count)
{
    uint32 idx;
    for (idx = 0; idx < count; ++idx)
    {
        uint32 scale;
        uint32 half;
        copy_random_name(records[idx].name);
        scale = frame_state.nominal_rate;
        records[idx].points = 0;
        half = (sint32)(scale + (scale >> 31)) >> 1;
        records[idx].ticks = half * 300;
    }
}

/* Full MIPS source: PRES.BIN 8008FD38 through the return delay slot 80090178 */
void records_init_defaults(void)
{
    FUNCTION_MARKER(0x8008FD38, "PRES.BIN");
    init_point_records(high_scores.demolition, 10);
    init_time_records(high_scores.chase, 10);
    init_time_records(high_scores.chicken, 10);
    init_point_records(high_scores.last_man_standing, 3);
    init_time_records(high_scores.suicide, 3);
    high_scores.chicken[1].track = 1;
    high_scores.chase[1].track = 1;
    high_scores.demolition[1].track = 1;
    high_scores.chicken[2].track = 2;
    high_scores.chase[2].track = 2;
    high_scores.demolition[2].track = 2;
    high_scores.chicken[3].track = 3;
    high_scores.chase[3].track = 3;
    high_scores.demolition[3].track = 3;
    high_scores.chicken[4].track = 7;
    high_scores.chase[4].track = 7;
    high_scores.demolition[4].track = 7;
    high_scores.chicken[5].track = 9;
    high_scores.chase[5].track = 9;
    high_scores.demolition[5].track = 9;
    high_scores.chicken[6].track = 10;
    high_scores.chase[6].track = 10;
    high_scores.demolition[6].track = 10;
    high_scores.chicken[7].track = 11;
    high_scores.chase[7].track = 11;
    high_scores.demolition[7].track = 11;
    high_scores.chicken[8].track = 12;
    high_scores.chase[8].track = 12;
    high_scores.demolition[8].track = 12;
    high_scores.chicken[9].track = 13;
    high_scores.chase[9].track = 13;
    high_scores.demolition[9].track = 13;
    high_scores.suicide[0].track = 6;
    high_scores.last_man_standing[0].track = 6;
    high_scores.chicken[0].track = 0;
    high_scores.chase[0].track = 0;
    high_scores.demolition[0].track = 0;
    high_scores.suicide[1].track = 8;
    high_scores.last_man_standing[1].track = 8;
    high_scores.suicide[2].track = 14;
    high_scores.last_man_standing[2].track = 14;
}
