#include "draft_signatures.h"
#include <string.h>

static uint16 *pres_record_disabled(uint32 index)
{
    return &menu_objects.node[index].disabled;
}

void pres_80098404(void)
{
    uint32 index = menu_nav.grp[0] + 1u;
    (*pres_record_disabled(index)) = league_progress.valid == 1u ? 0u : 1u;
}

void pres_8009847C(uint32 object)
{
    uint32 buttons = pad_inputs[0].pressed;
    if (buttons & 0x1000u)
    {
        sub_8001D01C(3u);
        menu_flow.next_scr = 0u;
        menu_flow.action = 3u;
        return;
    }
    if (!(buttons & 0x4008u) || menu_flow.anim_phase)
        return;
    sub_8001D01C(0u);
    menu_flow.action = 1u;
    if (object == 0x800A65F4u)
    {
        memset(league_session.entries, 0, sizeof(league_session.entries));
        memset(league_session.standings, 0, sizeof(league_session.standings));
        menu_flow.next_scr = 12u;
        (league_session.stage = 0u);
    }
    else if (object == 0x800A667Cu && league_progress.valid == 1u)
    {
        league_transfer_snapshot(1u);
        menu_flow.anim_phase = 1u;
        menu_flow.action = 7u;
        (league_session.stage = league_progress.stage);
    }
}

void pres_800985A8(void)
{
    uint32 index;
    static const uint8 leagues[5] = {1, 2, 3, 4, 0};
    (league_progress.valid = 0u);
    for (index = 0u; index < 5u; ++index)
        if (unlocks.league_locked[leagues[index]] == 1u)
            (*pres_record_disabled(menu_nav.grp[0] + index)) = 1u;
}

void pres_800986F4(uint32 object)
{
    uint32 buttons = pad_inputs[0].pressed, selected;
    if (buttons & 0x1000u)
    {
        sub_8001D01C(3u);
        menu_flow.next_scr = 0u;
        menu_flow.action = 3u;
        return;
    }
    if (!(buttons & 0x4008u))
        return;
    selected = menu_nav.sel;
    if ((sint16)(*pres_record_disabled(menu_nav.grp[0] + selected)) == 1)
        return;
    sub_8001D01C(0u);
    menu_flow.action = 1u;
    menu_flow.next_scr = 0u;
    sub_8001D01C(1u);
    selected = menu_nav.sel;
    if (selected < 5u)
        game_selection.mode = selected == 4u ? 7u : selected + 8u;
}
