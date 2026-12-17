/* The manager style fix (RULE_MANAGER_STYLE_FIX, issue 289, spec docs/specs/2026-12-16-manager-style-fix-spec.md).
 * The rule itself has no game memory (style_fix_rule.c), so ctest style_fix tests it; style_fix.c gives it the game.
 *
 * The rule (slice 5, Q696, Q697; it replaces the load rule of slice 2): when a person becomes the manager of a
 * computer-run club, each of Attacking +0x0e, Directness +0x13 and Pressing +0x1f that the database does not give (its
 * researched style mark, style_marks.h) gets the value of one person of the first-day list (style_marks.h), drawn
 * with the game's own random numbers from the people of the band of the club's reputation of the day. All three values
 * come from the same person, as he has them; no ability term and no other draw. A band with no people takes the
 * nearest band with people, the lower one on a tie.
 *
 * Why not the load rule of database_player_initialisation 0x535a80 (slice 2): it copies a random staff record, whose
 * mean Attacking is about 10 in 2001 and in 2035, and lowers the copy by the ability gap. The 2001 level of the English
 * league managers (about 12) comes from researched real managers (run-logs/087-drift3/FINDINGS.md part 5). */
#ifndef RECOMP_STYLE_FIX_H
#define RECOMP_STYLE_FIX_H

#include <stdint.h>

#include "style_marks.h"

typedef int (*StyleFixRandom)(int n);                      /* 0 to n - 1 */

typedef struct {
    uint8_t *record;        /* the person's non-player record (0x44 bytes) */
    uint8_t marks;          /* researched: bit 0 Attacking, 1 Directness, 3 Pressing (style_marks.h) */
    int reputation;         /* the club's (+0x80) */
    const StyleFirstDay *list;
    uint32_t list_n;
} StyleFixPerson;

/* The band that the rule draws from for a club band: the band itself when it has people, else the nearest band with
 * people, the lower one on a tie. -1 when the list is empty. */
int style_fix_draw_band(const StyleFirstDay *list, uint32_t n, int band);

/* Why a new manager gets no refill, or STYLE_FIX_DONE. */
enum {
    STYLE_FIX_DONE = 0,
    STYLE_FIX_NO_MARKS,     /* the game has no researched marks (style_marks_needed 0) */
    STYLE_FIX_HUMAN,        /* a human manager */
    STYLE_FIX_NATIONAL,     /* a national team */
    STYLE_FIX_SHARED,       /* a record of two staff rows (Q691) */
    STYLE_FIX_NO_RECORD,
    STYLE_FIX_RESEARCHED,   /* all three values are researched */
    STYLE_FIX_NO_LIST       /* the game has no first-day list, or it is empty */
};

/* The bits of the three values that the fix covers. */
#define STYLE_FIX_BITS 0x0bu

/* The refill of one new manager. The flags say who he is; the rule runs only when each is 0 and marks_known is 1.
 * national: he manages a national team too, or shares his record with its manager (Q686, Q694). Returns
 * STYLE_FIX_DONE or the reason. One draw of random, on STYLE_FIX_DONE only. */
int style_fix_refill(StyleFixPerson *p, int marks_known, int human, int national, int shared, StyleFixRandom random);

/* The Repair button of a running game (issue 289 slice 3, Q689): what it still has to run. The Positioning repair
 * (Long game repair) when it has not run; the style refill when the manager style fix is on, the refill has not run and
 * the game has researched marks and a first-day list (without them the rule refills no one). 0: no button. */
enum { STYLE_REPAIR_POSITIONING = 1, STYLE_REPAIR_STYLE = 2 };
int style_fix_repair_due(int positioning_done, int style_on, int style_done, int marks_known);
/* The question of the confirm: Turn on (turn_on 1), else Repair by what it runs (STYLE_REPAIR_* bits). */
const char *style_fix_confirm_text(int turn_on, int due);

/* The game side (style_fix.c): after a writer of club +0xcf whose manager before was old. */
/* A new game was made (season.c, create_game): the first-day list from the managers of its clubs. */
void style_fix_first_day(void);
void style_fix_seen(uint32_t club, uint32_t old, const char *where);
/* A game ends, starts or loads (season.c): the test count takes the managers again at the next daily update. */
void style_fix_reset(void);
/* The game's Repair: what it still has to run (style_fix_repair_due for the running game). */
int style_fix_repair_now(void);
/* The style refill of Repair: the rule for every computer club's current manager, once; sets the mark in the rules
 * part. Returns the count of managers refilled, or -1 when it may not run. */
int style_fix_repair(void);

#endif
