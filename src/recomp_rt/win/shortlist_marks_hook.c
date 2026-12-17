/* The hook of clear_bid_markers_for_player 0x84aeb0 (thiscall (club, person), ret 8): shortlist_marks.c, issue 290. */
#include "rt.h"
#include "shortlist_marks.h"

void o_0084aeb0(void);

RT_WRAP(0084aeb0, clear_bid_markers)
{
    uint32_t mgr = cpu.ecx, club = rt_arg(0), person = rt_arg(1);
    if (club && person && shortlist_marks_waiting(g_mem, mgr, club) && shortlist_marks_computer_club(g_mem, club))
        shortlist_marks_bid_ended(g_mem, mgr, club, person);
    o_0084aeb0();
}
