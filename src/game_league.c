#include "draft_signatures.h"
#include "game_league.h"

LEAGUE_SESSION league_session;
LEAGUE_PROGRESS league_progress;

uint32 league_transfer_snapshot(uint32 restore)
{
    FUNCTION_MARKER(0x8002BDE8u, "SLUS_009.69");
    uint32 idx, result;
    if (restore)
    {
        game_selection.vehicle = league_progress.vehicle;
        game_selection.mode = league_progress.mode;
        for (idx = 0; idx < 16; ++idx)
            league_session.entries[idx] = league_progress.entries[idx];
        result = league_progress.stage;
        league_session.stage = result;
        return result;
    }
    league_progress.vehicle = game_selection.vehicle;
    league_progress.mode = game_selection.mode;
    for (idx = 0; idx < 16; ++idx)
        league_progress.entries[idx] = league_session.entries[idx];
    result = league_session.save_stage;
    league_progress.stage = result;
    return result;
}
