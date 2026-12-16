/* The hook of clear_bid_markers_for_player 0x84aeb0 (thiscall (club, person), ret 8): shortlist_marks.c, issue 290. */
#include "rt.h"
#include "shortlist_marks.h"
#include "win.h"

#define HUMAN_CLUB 0x600a50u     /* cdecl (club, ignore_holiday, quick, manager, any), as at 0x8445a4 */

int shortlist_marks_computer_club(uint32_t club)
{
    uint32_t a[5] = {club, 1, 1, 0, 0};
    Cpu saved = cpu;
    uint32_t human = rt_callback(HUMAN_CLUB, 5, a);
    if (rt_unwinding) return 0;
    cpu = saved;
    return !human;
}

void o_0084aeb0(void);

RT_WRAP(0084aeb0, clear_bid_markers)
{
    uint32_t mgr = cpu.ecx, club = rt_arg(0), person = rt_arg(1);
    if (club && person && shortlist_marks_waiting(g_mem, mgr, club) && shortlist_marks_computer_club(club))
        shortlist_marks_bid_ended(g_mem, mgr, club, person);
    if (rt_unwinding) return;
    o_0084aeb0();
}
