/* The computer's choice of a sweeper tactic (0.8.9): sweeper_choice.c and sweeper_choice_rule.c. */
#ifndef SWEEPER_CHOICE_H
#define SWEEPER_CHOICE_H

#include <stdint.h>

#define SWEEPER_PLACE 0x2u      /* the sweeper bit of a position mask (position_keys.h) */
#define SWEEPER_NATURAL 15      /* the sweeper rating (player data +0x10, 1 to 20) of a natural sweeper */

/* 1 when a tactic with these 11 position masks has a sweeper place and no rating of the n players is natural. */
int sweeper_choice_rejects(const uint16_t masks[11], const int8_t *ratings, int n);

#endif
