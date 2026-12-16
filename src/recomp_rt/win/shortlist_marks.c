/* Stale bid marks of the computer clubs' shortlists (issue 290, 0.8.8).
 *
 * A club's shortlist entry is 9 bytes at [mgr + 0xdc] + club id * 9: +0 the 40 slots of 0x25 bytes, +4 the state.
 * A slot with a bid holds the person at +0xf and the number of the offer at +0x17, the index in the offer list of
 * the transfer manager [0xde1f54] (+0 the pointers, +4 the size; the offer holds the person at +0xc). Player and
 * staff slots use the same list (0x84a9c2). The offer holds the id of the club that made it at +8. A club that appoints a new manager gets state 2 (0x694cd2) and takes a
 * fresh look at its squad only when no slot holds a bid (0x83cc35). In state 2 it gets no transfer budget.
 *
 * The fault. When a bid ends, the transfer manager calls clear_bid_markers_for_player 0x84aeb0, which clears the
 * number only for a club in state 1 (0x84aec6). A bid that was open when the manager changed kept its number for
 * ever, so the club stayed in state 2 and signed nobody new: its squad fell to a few players.
 *
 * shortlist_marks_bid_ended does the work of 0x84aeb0 for a club in state 2 (the source of the fault).
 * shortlist_marks_drop repairs a saved game: in a club in state 2 it clears each slot whose number names no offer
 * of this club for the slot's person (a free number can go to another club's bid), before count_slots_with_bids
 * 0x844540.
 *
 * Both work for computer clubs only. The original repairs a human club's slots itself, 20 days after the new
 * manager (0x844591), so the callers ask shortlist_marks_computer_club first. It reads what 0x600a50 reads at
 * 0x600a99: the manager at club +0xcf is human when its id is at least [0xae2364] - 16. It does not call 0x600a50,
 * because a call leaves new data on the game's stack and moved a part of the saved staff history. */
#include "shortlist_marks.h"

#include <string.h>

#define TRANSFERS 0xde1f54u
#define TOP_STAFF_ID 0xae2364u

static uint32_t get32(const uint8_t *mem, uint32_t at)
{
    uint32_t v;
    memcpy(&v, mem + at, 4);
    return v;
}

int shortlist_marks_waiting(const uint8_t *mem, uint32_t mgr, uint32_t club)
{
    return mem[get32(mem, mgr + 0xdcu) + 9u * get32(mem, club) + 4u] == 2;
}

int shortlist_marks_computer_club(const uint8_t *mem, uint32_t club)
{
    uint32_t manager = get32(mem, club + 0xcfu);
    return !manager || (int32_t)get32(mem, manager) < (int32_t)get32(mem, TOP_STAFF_ID) - 16;
}

void shortlist_marks_drop(uint8_t *mem, uint32_t mgr, uint32_t club)
{
    uint32_t entry = get32(mem, mgr + 0xdcu) + 9u * get32(mem, club);
    if (mem[entry + 4u] != 2) return;
    uint32_t slots = get32(mem, entry), offers = get32(mem, TRANSFERS);
    if (!slots || !offers) return;
    uint32_t list = get32(mem, offers), count = get32(mem, offers + 4u);
    for (uint32_t i = 0; i < 40u; i++) {
        uint32_t s = slots + 0x25u * i;
        int32_t player = (int32_t)get32(mem, s + 0xfu), mark = (int32_t)get32(mem, s + 0x17u);
        if (player < 0 || mark < 0) continue;
        uint32_t offer = (uint32_t)mark < count ? get32(mem, list + 4u * (uint32_t)mark) : 0;
        if (offer && get32(mem, offer + 0xcu) == (uint32_t)player && get32(mem, offer + 8u) == get32(mem, club))
            continue;
        memset(mem + s + 0xfu, 0xff, 4);
        memset(mem + s + 0x17u, 0xff, 4);
    }
}

void shortlist_marks_bid_ended(uint8_t *mem, uint32_t mgr, uint32_t club, uint32_t person)
{
    uint32_t entry = get32(mem, mgr + 0xdcu) + 9u * get32(mem, club);
    if (mem[entry + 4u] != 2) return;
    uint32_t slots = get32(mem, entry), id = get32(mem, person);
    for (uint32_t i = 0; slots && i < 40u; i++) {
        uint32_t s = slots + 0x25u * i;
        if (get32(mem, s + 0xfu) == id) memset(mem + s + 0x17u, 0xff, 4);
    }
}
