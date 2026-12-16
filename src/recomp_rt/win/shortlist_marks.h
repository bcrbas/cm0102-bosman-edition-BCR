/* Stale bid marks of the computer clubs' shortlists (shortlist_marks.c, issue 290). mem is the game's memory. */
#ifndef SHORTLIST_MARKS_H
#define SHORTLIST_MARKS_H

#include <stdint.h>

/* The club's shortlist is in state 2: it waits for its bids to end. */
int shortlist_marks_waiting(const uint8_t *mem, uint32_t mgr, uint32_t club);
/* The club's manager is not a human one. */
int shortlist_marks_computer_club(const uint8_t *mem, uint32_t club);
void shortlist_marks_drop(uint8_t *mem, uint32_t mgr, uint32_t club);
void shortlist_marks_bid_ended(uint8_t *mem, uint32_t mgr, uint32_t club, uint32_t person);

#endif
