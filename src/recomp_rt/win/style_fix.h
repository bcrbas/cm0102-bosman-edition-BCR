/* The manager style fix (RULE_MANAGER_STYLE_FIX, issue 289, spec docs/specs/2026-12-16-manager-style-fix-spec.md,
 * slice 2). The rule itself has no game memory (style_fix_rule.c), so ctest style_fix tests it; style_fix.c gives it
 * the game.
 *
 * The rule is the fill of database_player_initialisation 0x535a80 (new game), read from the code at 0x537fe0..0x538549:
 *  1. Directness +0x13 when 0, for a person with a nation (staff +0x1a): 13 - r(14) + r(8) for the six nations of
 *     0x9cf2dc, 0x9cf2e4, 0x9cf45c, 0x9cf3e4, 0x9cf510, 0x9cf408, else 5 - r(5) + r(7).
 *  2. The values of the record as a list of 21 (0x53a8b0). When none is out of 1..20 the fill ends.
 *  3. A manager (staff +0x3d 5) of a club of reputation (+0x80) over 6250 gets, in the record, for each value out of
 *     1..20: Directness 1 + r(16) (staff nation 0x9cf360) or 7 + r(14); Attacking 12 + r(9) (reputation up to 7750),
 *     else 13 + r(4) (nation 0x9cf360) or 13 + r(8); Motivating +0x1b 8 + r(13); Pressing +0x1f 8 + r(13); +0x21 by
 *     reputation.
 *  4. 250 draws of a random staff row (r(staff count)). A row with a non-player record of ability (+4) 1..200 scores
 *     (int)(|ability - its ability| * 2.5), plus for each of the values 100 when its value is out of 1..20, or 16 times
 *     the difference when both are in 1..20 (the person's values as the record now holds them, after step 3). The
 *     lowest score wins, the first row on a tie.
 *  5. Each value of the list of step 2 that is out of 1..20 gets, with a winner: its value + (ability - its ability) / 10
 *     + r(6) - 3 (an ability out of 1..200 counts as 1 + r(100), the winner's as the person's), or with its value
 *     out of 1..20: ability / 10 + r(6) - 3; with no winner: ability / 10 + r(7) - 3. A result under 1 is 1 + r(8),
 *     over 20 is 20. The list goes back into the record (0x53a980), so step 5 overwrites the values of step 3: those
 *     only steer the draw.
 *
 * The fix: when a person becomes the manager of a computer-run club, each of Attacking +0x0e, Directness +0x13 and
 * Pressing +0x1f that the database does not give (its researched style mark, style_marks.h) counts as blank (0), and
 * the rule runs for that club's reputation of the day, with the game's own random numbers. Only these three values
 * change (Q692: Motivating stays, as do +0x21 and every other value out of 1..20), so the draws of steps 3 and 5 are
 * made for them alone, in the order of the load: step 3 Directness, Attacking, Pressing; step 5 Attacking, Directness,
 * Pressing (the order of the list).
 * Step 4 scores only the first 13 values of the list (0x0e, 0x0f, 0x12, 0x13, 0x14, 0x15, 0x16, 0x1a, 0x1c, 0x1d, 0x1f,
 * 0x20, 0x22), the group whose count 0x53a8b0 writes to its 4th argument. In a running game the other 8 are on another
 * scale: the mean over the English league managers of start.sav is -28.8 for +0x11, -34.9 for +0x1e, -0.5 for
 * Motivating +0x1b (run-logs/087-drift3/eng-managers-s1-fresh.txt). The load saw them on the database's 1..20 scale,
 * so in a running game they would only add noise to the score.
 * The original's loops over the list stop at a value of -127 (its end mark); the rule reads every value. A value of -127
 * in the first 13 of a record would make the original stop early. */
#ifndef RECOMP_STYLE_FIX_H
#define RECOMP_STYLE_FIX_H

#include <stdint.h>

#define STYLE_FIX_VALUES 21          /* the list of 0x53a8b0 */
#define STYLE_FIX_SCORED 13          /* the first 13 of the list: the count that 0x53a8b0 gives in its 4th argument */
#define STYLE_FIX_DRAWS 250
#define STYLE_FIX_BIG 6250           /* club reputation over which a manager gets the values of step 3 */
#define STYLE_FIX_BIGGER 7750

/* The offsets of the list of 0x53a8b0, in its order. */
extern const uint8_t style_fix_offsets[STYLE_FIX_VALUES];

typedef int (*StyleFixRandom)(int n);                      /* 0 to n - 1 */
/* The non-player record of staff row i (0 to rows - 1), or NULL when the row has none. */
typedef const uint8_t *(*StyleFixRecord)(void *ctx, int i);

enum { STYLE_NATION_NONE = 0, STYLE_NATION_SIX = 1, STYLE_NATION_OTHER = 2 };

typedef struct {
    uint8_t *record;        /* the person's non-player record (0x44 bytes, ability at +4) */
    uint8_t marks;          /* researched: bit 0 Attacking, 1 Directness, 3 Pressing (style_marks.h) */
    int nation;             /* STYLE_NATION_* of the person (staff +0x1a) */
    int key_nation;         /* 1 when the person's nation is that of 0x9cf360 */
    int reputation;         /* the club's (+0x80) */
    int rows;               /* the count of staff rows that step 4 draws from */
    StyleFixRecord row_record;
    void *ctx;
} StyleFixPerson;

/* Why a new manager gets no refill, or STYLE_FIX_DONE. */
enum {
    STYLE_FIX_DONE = 0,
    STYLE_FIX_NO_MARKS,     /* the game has no researched marks (style_marks_needed 0) */
    STYLE_FIX_HUMAN,        /* a human manager */
    STYLE_FIX_NATIONAL,     /* a national team */
    STYLE_FIX_SHARED,       /* a record of two staff rows (Q691) */
    STYLE_FIX_NO_RECORD,
    STYLE_FIX_RESEARCHED    /* all three values are researched */
};

/* The bits of the three values that the fix covers. */
#define STYLE_FIX_BITS 0x0bu

/* The refill of one new manager. The flags say who he is; the rule runs only when each is 0 and marks_known is 1.
 * Returns STYLE_FIX_DONE or the reason. */
int style_fix_refill(StyleFixPerson *p, int marks_known, int human, int national, int shared, StyleFixRandom random);

/* The Repair button of a running game (issue 289 slice 3, Q689): what it still has to run. The Positioning repair
 * (Long game repair) when it has not run; the style refill when the manager style fix is on, the refill has not run and
 * the game has researched marks (without them the rule refills no one). 0: no button. */
enum { STYLE_REPAIR_POSITIONING = 1, STYLE_REPAIR_STYLE = 2 };
int style_fix_repair_due(int positioning_done, int style_on, int style_done, int marks_known);
/* The question of the confirm: Turn on (turn_on 1), else Repair by what it runs (STYLE_REPAIR_* bits). */
const char *style_fix_confirm_text(int turn_on, int due);

/* The game side (style_fix.c): after a writer of club +0xcf whose manager before was old. */
void style_fix_seen(uint32_t club, uint32_t old, const char *where);
/* A game ends, starts or loads (season.c): the test count takes the managers again at the next daily update. */
void style_fix_reset(void);
/* The game's Repair: what it still has to run (style_fix_repair_due for the running game). */
int style_fix_repair_now(void);
/* The style refill of Repair: the rule for every computer club's current manager, once; sets the mark in the rules
 * part. Returns the count of managers refilled, or -1 when it may not run. */
int style_fix_repair(void);

#endif
