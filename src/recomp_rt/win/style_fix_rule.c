/* The rule of the manager style fix, without game memory (style_fix.h). */
#include "style_fix.h"

#include <stdlib.h>

const uint8_t style_fix_offsets[STYLE_FIX_VALUES] = {0x0e, 0x0f, 0x12, 0x13, 0x14, 0x15, 0x16, 0x1a, 0x1c, 0x1d, 0x1f,
                                                     0x20, 0x22, 0x11, 0x10, 0x17, 0x18, 0x19, 0x1b, 0x1e, 0x21};

#define ATTACKING 0x0eu
#define DIRECTNESS 0x13u
#define PRESSING 0x1fu

/* The covered values: the bit of its mark and its place in the list. */
static const struct { uint8_t bit, offset, place; } covered[3] = {
    {0x01, ATTACKING, 0}, {0x02, DIRECTNESS, 3}, {0x08, PRESSING, 10}};

static int in_range(int v) { return v >= 1 && v <= 20; }
static int ability(const uint8_t *r) { return (int16_t)(r[4] | r[5] << 8); }

/* 0x53a8b0: the list of a record. */
static void list_of(const uint8_t *r, int8_t *out)
{
    for (int i = 0; i < STYLE_FIX_VALUES; i++) out[i] = (int8_t)r[style_fix_offsets[i]];
}

/* The end of step 5: under 1 is 1 + r(8), over 20 is 20. */
static int8_t clamp(int8_t v, StyleFixRandom random)
{
    if (v < 1) return (int8_t)(random(8) + 1);
    return v > 20 ? 20 : v;
}

/* Step 4: the staff row whose record is most alike, or NULL. */
static const uint8_t *most_alike(const StyleFixPerson *p, StyleFixRandom random)
{
    const uint8_t *best = NULL;
    int best_score = 0;
    int8_t mine[STYLE_FIX_VALUES], theirs[STYLE_FIX_VALUES];
    for (int k = 0; k < STYLE_FIX_DRAWS; k++) {
        int i = random(p->rows);
        const uint8_t *c = p->row_record(p->ctx, i);
        if (!c || ability(c) < 1 || ability(c) > 200) continue;
        list_of(p->record, mine);
        list_of(c, theirs);
        int score = (int)(abs(ability(p->record) - ability(c)) * 2.5);
        for (int v = 0; v < STYLE_FIX_SCORED; v++) {
            if (!in_range(theirs[v])) score += 100;
            else if (in_range(mine[v])) score += abs(mine[v] - theirs[v]) * 16;
        }
        if (score < best_score || !best) {
            best = c;
            best_score = score;
        }
    }
    return best;
}

int style_fix_refill(StyleFixPerson *p, int marks_known, int human, int national, int shared, StyleFixRandom random)
{
    if (!marks_known) return STYLE_FIX_NO_MARKS;
    if (human) return STYLE_FIX_HUMAN;
    if (national) return STYLE_FIX_NATIONAL;
    if (!p->record) return STYLE_FIX_NO_RECORD;
    if (shared) return STYLE_FIX_SHARED;
    if ((p->marks & STYLE_FIX_BITS) == STYLE_FIX_BITS) return STYLE_FIX_RESEARCHED;
    uint8_t *r = p->record;
    uint8_t open = (uint8_t)(~p->marks & STYLE_FIX_BITS);      /* the values that the rule fills; the others stay */
    for (int i = 0; i < 3; i++)
        if (open & covered[i].bit) r[covered[i].offset] = 0;
    /* Step 1. */
    if (p->nation != STYLE_NATION_NONE && (open & 0x02)) {
        int six = p->nation == STYLE_NATION_SIX;
        int8_t a = (int8_t)((six ? 13 : 5) - random(six ? 14 : 5));
        r[DIRECTNESS] = (uint8_t)(int8_t)(a + random(six ? 8 : 7));
    }
    /* Step 2: the list before step 3, and whether a covered value is blank. */
    int8_t list[STYLE_FIX_VALUES];
    list_of(r, list);
    int blank = 0;
    for (int i = 0; i < 3; i++) blank |= (open & covered[i].bit) && !in_range(list[covered[i].place]);
    if (!blank) return STYLE_FIX_DONE;
    /* Step 3. */
    if (p->reputation > STYLE_FIX_BIG) {
        if ((open & 0x02) && !in_range((int8_t)r[DIRECTNESS]))
            r[DIRECTNESS] = (uint8_t)(p->key_nation ? random(16) + 1 : random(14) + 7);
        if ((open & 0x01) && !in_range((int8_t)r[ATTACKING]))
            r[ATTACKING] = (uint8_t)(p->reputation <= STYLE_FIX_BIGGER ? random(9) + 12
                                     : p->key_nation ? random(4) + 13 : random(8) + 13);
        if ((open & 0x08) && !in_range((int8_t)r[PRESSING])) r[PRESSING] = (uint8_t)(random(13) + 8);
    }
    /* Steps 4 and 5. */
    const uint8_t *c = most_alike(p, random);
    int8_t theirs[STYLE_FIX_VALUES];
    int mine = ability(r), other = 0;
    if (c) {
        list_of(c, theirs);
        if (!(mine >= 1 && mine <= 200)) mine = random(100) + 1;
        other = ability(c);
        if (!(other >= 1 && other <= 200)) other = mine;
    }
    for (int i = 0; i < 3; i++) {
        int place = covered[i].place;
        if (!(open & covered[i].bit) || in_range(list[place])) continue;
        int8_t v;
        if (c && in_range(theirs[place])) {
            int8_t base = (int8_t)((int8_t)(((int)(int16_t)mine - (int16_t)other) / 10) + theirs[place]);
            v = (int8_t)(base + (int8_t)(random(6) - 3));
        } else {
            int8_t d = (int8_t)(random(c ? 6 : 7));
            v = (int8_t)(d + (int8_t)(ability(r) / 10) - 3);
        }
        list[place] = clamp(v, random);
        r[covered[i].offset] = (uint8_t)list[place];
    }
    return STYLE_FIX_DONE;
}

int style_fix_repair_due(int positioning_done, int style_on, int style_done, int marks_known)
{
    return (positioning_done ? 0 : STYLE_REPAIR_POSITIONING) |
           (style_on && !style_done && marks_known ? STYLE_REPAIR_STYLE : 0);
}

const char *style_fix_confirm_text(int turn_on, int due)
{
    static const char *const texts[4] = {
        "Turn on for this game? From now on a new manager of a computer club gets a style that fits the club. "
        "Repair then does the same for the current managers. Save the game to keep it.",
        "Repair this game? Every player's Positioning goes back to the range of a new 2001 game. The best stay the best. "
        "Save the game to keep it.",
        "Repair this game? The manager of each computer club gets a style that fits the club. Researched styles stay. "
        "Save the game to keep it.",
        "Repair this game? Every player's Positioning goes back to the range of a new 2001 game. The manager of each "
        "computer club gets a style that fits the club. Researched styles stay. Save the game to keep it."};
    return texts[turn_on ? 0 : due & 3];
}
