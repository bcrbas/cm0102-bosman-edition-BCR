/* shortlist_marks.c (issue 290): a club in state 2 loses the mark of a bid that ended or names no offer. */
#include "shortlist_marks.h"

#include <stdio.h>
#include <string.h>

enum { CLUB = 0x100, MGR = 0x200, ENTRIES = 0x400, SLOTS = 0x800, OFFERS = 0x1800, LIST = 0x1900, OFFER = 0x1a00 };

static uint8_t mem[0xde2000];

static void put(uint32_t at, uint32_t v) { memcpy(mem + at, &v, 4); }

static int32_t get(uint32_t at)
{
    int32_t v;
    memcpy(&v, mem + at, 4);
    return v;
}

static void slot(int i, uint8_t type, int32_t player, int32_t mark)
{
    uint32_t s = SLOTS + 0x25u * (uint32_t)i;
    mem[s] = type;
    put(s + 0xf, (uint32_t)player);
    put(s + 0x17, (uint32_t)mark);
}

static void set_up(uint8_t state)
{
    memset(mem, 0, sizeof mem);
    put(CLUB, 3);                        /* the club id */
    put(MGR + 0xdc, ENTRIES);
    put(ENTRIES + 9 * 3, SLOTS);
    mem[ENTRIES + 9 * 3 + 4] = state;
    put(0xde1f54, OFFERS);
    put(OFFERS, LIST);
    put(OFFERS + 4, 2);                  /* offers 0 and 1; 1 is empty */
    put(LIST, OFFER);
    put(OFFER + 0xc, 700);               /* offer 0 is for player 700 */
    put(OFFER + 8, 3);                   /* made by this club */
    slot(0, 0xb, 700, 0);                /* a live bid */
    slot(1, 0xb, 701, 0);                /* the number names another player's offer */
    slot(2, 0xb, 702, 1);                /* the number is free */
    slot(3, 0xb, 703, 9);                /* the number is past the list */
    slot(4, 7, 704, 1);                  /* a staff slot with a free number */
}

static int kept(int i) { return get(SLOTS + 0x25u * (uint32_t)i + 0x17) != -1 && get(SLOTS + 0x25u * (uint32_t)i + 0xf) != -1; }

int main(void)
{
    int bad = 0;
    set_up(2);
    shortlist_marks_drop(mem, MGR, CLUB);
    bad += !kept(0) + kept(1) + kept(2) + kept(3) + kept(4);
    set_up(2);
    put(OFFER + 8, 4);                   /* the number went to another club's bid for the same player */
    shortlist_marks_drop(mem, MGR, CLUB);
    bad += kept(0);
    bad += !shortlist_marks_waiting(mem, MGR, CLUB);
    enum { MANAGER = 0x380, TOP = 0xae2364 };
    set_up(2);
    put(TOP, 1016);                      /* human ids start at 1000 */
    bad += !shortlist_marks_computer_club(mem, CLUB); /* no manager */
    put(CLUB + 0xcf, MANAGER);
    put(MANAGER, 999);
    bad += !shortlist_marks_computer_club(mem, CLUB);
    put(MANAGER, 1000);
    bad += shortlist_marks_computer_club(mem, CLUB);
    enum { PERSON = 0x300 };
    set_up(2);
    put(PERSON, 700);
    shortlist_marks_bid_ended(mem, MGR, CLUB, PERSON);
    bad += get(SLOTS + 0x17) != -1;
    bad += get(SLOTS + 0x25 + 0x17) != 0; /* another person's slot */
    set_up(1);                           /* state 1: the original does it */
    put(PERSON, 700);
    shortlist_marks_bid_ended(mem, MGR, CLUB, PERSON);
    bad += get(SLOTS + 0x17) != 0;
    set_up(1);
    shortlist_marks_drop(mem, MGR, CLUB);
    for (int i = 0; i < 5; i++) bad += !kept(i);
    printf(bad ? "FAILED: %d\n" : "PASS\n", bad);
    return bad != 0;
}
