/* Stale bid marks of the computer clubs' shortlists (shortlist_marks.c, issue 290). mem is the game's memory. */
#ifndef SHORTLIST_MARKS_H
#define SHORTLIST_MARKS_H

#include <stdint.h>

/* The club's shortlist is in state 2: it waits for its bids to end. */
int shortlist_marks_waiting(const uint8_t *mem, uint32_t mgr, uint32_t club);
/* In the game only (shortlist_marks_hook.c): 0x600a50 finds no human manager. */
int shortlist_marks_computer_club(uint32_t club);
void shortlist_marks_drop(uint8_t *mem, uint32_t mgr, uint32_t club);
void shortlist_marks_bid_ended(uint8_t *mem, uint32_t mgr, uint32_t club, uint32_t person);

#endif
