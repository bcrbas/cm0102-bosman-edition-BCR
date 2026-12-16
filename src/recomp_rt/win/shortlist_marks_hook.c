/* The hook of clear_bid_markers_for_player 0x84aeb0 (thiscall (club, person), ret 8): shortlist_marks.c, issue 290. */
#include "rt.h"
#include "shortlist_marks.h"

void o_0084aeb0(void);

RT_WRAP(0084aeb0, clear_bid_markers)
{
    if (rt_arg(0) && rt_arg(1)) shortlist_marks_bid_ended(g_mem, cpu.ecx, rt_arg(0), rt_arg(1));
    o_0084aeb0();
}
