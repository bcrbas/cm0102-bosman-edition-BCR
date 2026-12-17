/* The rule of the manager style fix (issue 289 slice 2, src/recomp_rt/win/style_fix_rule.c). */
#include "style_fix.h"

#include <stdio.h>
#include <string.h>

static int fails;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); fails++; } } while (0)

#define ROW 0x44
#define A 0x0e
#define D 0x13
#define M 0x1b
#define P 0x1f

static unsigned seed = 1;
static int rnd(int n) { seed = seed * 1103515245u + 12345u; return n > 0 ? (int)((seed >> 16) % (unsigned)n) : 0; }
static int lowest(int n) { (void)n; return 0; }
static int highest(int n) { return n - 1; }

/* A staff pool: rows of records, some rows with none. */
static uint8_t pool[64][ROW];
static int pool_rows;
static const uint8_t *row_record(void *ctx, int i)
{
    (void)ctx;
    return i >= 0 && i < pool_rows && pool[i][4] ? pool[i] : NULL;
}

static void record(uint8_t *r, int ability, int value)
{
    memset(r, 0, ROW);
    r[4] = (uint8_t)ability;
    for (int i = 0; i < STYLE_FIX_VALUES; i++) r[style_fix_offsets[i]] = (uint8_t)value;
}

static StyleFixPerson person(uint8_t *r, uint8_t marks, int reputation)
{
    StyleFixPerson p = {r, marks, STYLE_NATION_OTHER, 0, reputation, pool_rows, row_record, NULL};
    return p;
}

/* Half the pool attacks (Attacking 18), half does not (Attacking 6); all else 10, ability 100. */
static void two_kinds(void)
{
    pool_rows = 40;
    for (int i = 0; i < pool_rows; i++) {
        record(pool[i], 100, 10);
        pool[i][A] = (uint8_t)(i % 2 ? 18 : 6);
    }
}

static void ranges(void)
{
    two_kinds();
    int big_low = 20, big_high = 0, small_low = 20, small_high = 0;
    long big_sum = 0, small_sum = 0;
    for (int k = 0; k < 2000; k++) {
        uint8_t r[ROW];
        record(r, 100, 10);
        StyleFixPerson p = person(r, 0x02 | 0x08, 8000);    /* Directness, Pressing researched */
        CHECK(style_fix_refill(&p, 1, 0, 0, 0, rnd) == STYLE_FIX_DONE);
        int a = (int8_t)r[A];
        big_sum += a;
        if (a < big_low) big_low = a;
        if (a > big_high) big_high = a;
        CHECK(r[D] == 10 && r[P] == 10);                     /* researched values stay */
        record(r, 100, 10);
        p = person(r, 0x02 | 0x08, 3000);
        CHECK(style_fix_refill(&p, 1, 0, 0, 0, rnd) == STYLE_FIX_DONE);
        a = (int8_t)r[A];
        small_sum += a;
        if (a < small_low) small_low = a;
        if (a > small_high) small_high = a;
    }
    /* Over 6250 the drawn values of step 3 (13..20) make an attacking manager the most alike: 18 - 3 .. 18 + 2. */
    CHECK(big_low >= 15 && big_high <= 20);
    /* Up to 6250 the first row drawn wins: both kinds. */
    CHECK(small_low <= 8 && small_high >= 15);
    CHECK(big_sum / 2000 > small_sum / 2000 + 3);
    printf("mean Attacking: reputation 8000 %.2f (%d..%d), 3000 %.2f (%d..%d)\n", big_sum / 2000.0, big_low, big_high,
           small_sum / 2000.0, small_low, small_high);
}

/* Highest for the first draw, lowest after it. */
static int first_draw = 1;
static int first_high(int n)
{
    if (first_draw) {
        first_draw = 0;
        return n - 1;
    }
    return 0;
}

/* The 8 values after the first 13 of the list do not count in the score (style_fix.h, step 4). */
static void scored(void)
{
    two_kinds();
    for (int i = 0; i < pool_rows; i++) pool[i][0x11] = (uint8_t)(i % 2 ? 20 : 5);
    for (int k = 0; k < 500; k++) {
        uint8_t r[ROW];
        record(r, 100, 10);
        r[0x11] = 5;
        StyleFixPerson p = person(r, 0x02 | 0x08, 8000);
        CHECK(style_fix_refill(&p, 1, 0, 0, 0, rnd) == STYLE_FIX_DONE && r[A] >= 15 && r[0x11] == 5);
    }
}

static void exact(void)
{
    /* Lowest draws: step 1 Directness 5 - 0 + 0 = 5 (in range, kept); step 3 (reputation 7000) Attacking 12,
     * Pressing 8; step 4 draws row 0 every time; step 5 its value + (100 - 120) / 10 + 0 - 3 = value - 5. */
    pool_rows = 4;
    for (int i = 0; i < pool_rows; i++) record(pool[i], 120, 14);
    uint8_t r[ROW];
    record(r, 100, 9);
    r[M] = (uint8_t)-80;
    StyleFixPerson p = person(r, 0, 7000);
    CHECK(style_fix_refill(&p, 1, 0, 0, 0, lowest) == STYLE_FIX_DONE);
    CHECK(r[A] == 9 && r[D] == 5 && r[P] == 9);
    CHECK((int8_t)r[M] == -80 && r[0x0f] == 9 && r[0x21] == 9);   /* nothing else changes (Q692) */
    /* Highest draws: Directness 5 - 4 + 6 = 7; row 3 wins; 14 - 2 + 5 - 3 = 14. */
    record(r, 100, 9);
    p = person(r, 0, 7000);
    CHECK(style_fix_refill(&p, 1, 0, 0, 0, highest) == STYLE_FIX_DONE);
    CHECK(r[A] == 14 && r[D] == 7 && r[P] == 14);
    /* One of the six nations, lowest draws: Directness 13 - 0 + 0 = 13. */
    record(r, 100, 9);
    p = person(r, 0x01 | 0x08, 3000);
    p.nation = STYLE_NATION_SIX;
    CHECK(style_fix_refill(&p, 1, 0, 0, 0, lowest) == STYLE_FIX_DONE && r[D] == 13 && r[A] == 9 && r[P] == 9);
    /* Six nations, highest of the first draw: 13 - 13 + 0 = 0, so blank; a big club of the key nation gives 1 + 0 at
     * step 3, then step 5 (row 0, value 14, abilities equal): 14 + 0 + 0 - 3 = 11. */
    for (int i = 0; i < pool_rows; i++) record(pool[i], 100, 14);
    record(r, 100, 9);
    p = person(r, 0x01 | 0x08, 9000);
    p.nation = STYLE_NATION_SIX;
    p.key_nation = 1;
    CHECK(style_fix_refill(&p, 1, 0, 0, 0, first_high) == STYLE_FIX_DONE && r[D] == 11);
    /* No row with a record: ability / 10 + r(7) - 3 = 10 + 0 - 3 = 7. */
    pool_rows = 4;
    for (int i = 0; i < pool_rows; i++) pool[i][4] = 0;
    record(r, 100, 9);
    p = person(r, 0x02 | 0x08, 3000);
    CHECK(style_fix_refill(&p, 1, 0, 0, 0, lowest) == STYLE_FIX_DONE && r[A] == 7);
    /* A result under 1 is 1 + r(8); over 20 is 20. */
    for (int i = 0; i < pool_rows; i++) record(pool[i], 200, 1);
    record(r, 10, 9);
    p = person(r, 0x02 | 0x08, 3000);
    CHECK(style_fix_refill(&p, 1, 0, 0, 0, lowest) == STYLE_FIX_DONE && r[A] == 1);   /* 1 - 19 - 3 -> 1 + 0 */
    for (int i = 0; i < pool_rows; i++) record(pool[i], 10, 20);
    record(r, 200, 9);
    p = person(r, 0x02 | 0x08, 3000);
    CHECK(style_fix_refill(&p, 1, 0, 0, 0, highest) == STYLE_FIX_DONE && r[A] == 20);  /* 20 + 19 + 2 -> 20 */
}

/* A scripted generator: a draw of the pool's row count is a row pick (the first row 0, then row 1); every other draw
 * takes the next value of the queue (0 when it is empty) and logs its n. */
static int queue[8], queued, taken, logged[8], log_n, picks;
static int scripted(int n)
{
    if (n == pool_rows) return picks++ ? 1 : 0;
    if (log_n < 8) logged[log_n++] = n;
    return taken < queued ? queue[taken++] : 0;
}

static void script(int a, int b)
{
    queue[0] = a, queue[1] = b, queued = 2, taken = 0, log_n = 0, picks = 0;
}

static int drew(int a, int b) { return log_n == (b ? 2 : 1) && logged[0] == a && (!b || logged[1] == b); }

/* One open value (Attacking) of a person of ability 100, with rows 0 and 1 of the pool as given. */
static int attack(int ability, int reputation, int key)
{
    uint8_t r[ROW];
    record(r, ability, 10);
    StyleFixPerson p = person(r, 0x02 | 0x08, reputation);
    p.nation = STYLE_NATION_NONE;
    p.key_nation = key;
    CHECK(style_fix_refill(&p, 1, 0, 0, 0, scripted) == STYLE_FIX_DONE);
    return (int8_t)r[A];
}

static void pinned(void)
{
    pool_rows = 40;
    for (int i = 0; i < pool_rows; i++) pool[i][4] = 0;     /* rows with no record */
    /* A tie keeps the first row drawn. */
    record(pool[0], 100, 10), record(pool[1], 100, 10);
    pool[0][A] = 5, pool[1][A] = 15;
    script(3, 0);
    CHECK(attack(100, 3000, 0) == 5 && drew(6, 0));
    /* The score: 7 abilities apart is (int)17.5 = 17, one value 1 apart is 16, so row 1 wins. */
    pool[0][4] = 107;
    pool[1][0x0f] = 11;
    script(3, 0);
    CHECK(attack(100, 3000, 0) == 15);
    /* (100 - 107) / 10 is 0, toward zero. */
    pool[1][4] = 0;
    script(3, 0);
    CHECK(attack(100, 3000, 0) == 5);
    /* A person of ability 0 counts as 1 + r(100): 10 + (50 - 100) / 10 + 3 - 3 = 5. */
    record(pool[0], 100, 10);
    script(49, 3);
    CHECK(attack(0, 3000, 0) == 5 && drew(100, 6));
    /* The winner's value out of 1..20: ability / 10 + r(6) - 3 = 10 + 5 - 3. */
    pool[0][A] = 0;
    script(5, 0);
    CHECK(attack(100, 3000, 0) == 12 && drew(6, 0));
    /* Step 3 by reputation and nation: the draw of Attacking, then step 5's r(6). */
    pool[0][A] = 10;
    script(0, 3);
    attack(100, 6250, 0);
    CHECK(drew(6, 0));
    script(0, 3);
    attack(100, 6251, 0);
    CHECK(drew(9, 6));
    script(0, 3);
    attack(100, 7750, 1);
    CHECK(drew(9, 6));
    script(0, 3);
    attack(100, 7751, 0);
    CHECK(drew(8, 6));
    script(0, 3);
    attack(100, 7751, 1);
    CHECK(drew(4, 6));
}

static void left_alone(void)
{
    two_kinds();
    uint8_t r[ROW], before[ROW];
    record(r, 100, 9);
    memcpy(before, r, ROW);
    StyleFixPerson p = person(r, 0, 9000);
    CHECK(style_fix_refill(&p, 0, 0, 0, 0, rnd) == STYLE_FIX_NO_MARKS && !memcmp(r, before, ROW));
    CHECK(style_fix_refill(&p, 1, 1, 0, 0, rnd) == STYLE_FIX_HUMAN && !memcmp(r, before, ROW));
    CHECK(style_fix_refill(&p, 1, 0, 1, 0, rnd) == STYLE_FIX_NATIONAL && !memcmp(r, before, ROW));
    CHECK(style_fix_refill(&p, 1, 0, 0, 1, rnd) == STYLE_FIX_SHARED && !memcmp(r, before, ROW));
    p.marks = 0x0f;
    CHECK(style_fix_refill(&p, 1, 0, 0, 0, rnd) == STYLE_FIX_RESEARCHED && !memcmp(r, before, ROW));
    p.marks = 0x0b;                                          /* Motivating's mark does not matter */
    CHECK(style_fix_refill(&p, 1, 0, 0, 0, rnd) == STYLE_FIX_RESEARCHED && !memcmp(r, before, ROW));
    p.record = NULL;
    p.marks = 0;
    CHECK(style_fix_refill(&p, 1, 0, 0, 0, rnd) == STYLE_FIX_NO_RECORD);
    /* Researched Attacking stays, even out of 1..20 in the game. */
    for (int k = 0; k < 200; k++) {
        record(r, 100, 9);
        r[A] = (uint8_t)-5;
        p = person(r, 0x01, 9000);
        CHECK(style_fix_refill(&p, 1, 0, 0, 0, rnd) == STYLE_FIX_DONE && (int8_t)r[A] == -5);
        CHECK(r[D] >= 1 && r[D] <= 20 && r[P] >= 1 && r[P] <= 20);
    }
}

/* What Repair runs (Q689): each repair that has not run, the style refill only with the option on and marks known. */
static void repair_due(void)
{
    enum { POS = STYLE_REPAIR_POSITIONING, S = STYLE_REPAIR_STYLE };
    CHECK(style_fix_repair_due(0, 0, 0, 1) == POS);
    CHECK(style_fix_repair_due(0, 1, 0, 1) == (POS | S));
    CHECK(style_fix_repair_due(1, 1, 0, 1) == S);          /* the Positioning repair ran: the refill alone */
    CHECK(style_fix_repair_due(1, 1, 1, 1) == 0);          /* both ran: no button */
    CHECK(style_fix_repair_due(1, 0, 0, 1) == 0);          /* option off: no refill */
    CHECK(style_fix_repair_due(0, 1, 1, 1) == POS);
    CHECK(style_fix_repair_due(1, 1, 0, 0) == 0);          /* no marks: the refill cannot run */
    CHECK(style_fix_repair_due(0, 1, 0, 0) == POS);
    for (int k = 0; k < 16; k++) {                         /* every case against Q689 */
        int pos = k & 1, on = k >> 1 & 1, done = k >> 2 & 1, marks = k >> 3 & 1;
        CHECK(style_fix_repair_due(pos, on, done, marks) == ((pos ? 0 : POS) | (on && !done && marks ? S : 0)));
    }
    /* The confirm names what runs. */
    CHECK(strstr(style_fix_confirm_text(1, 0), "Turn on") && strstr(style_fix_confirm_text(1, POS | S), "Turn on"));
    CHECK(strstr(style_fix_confirm_text(0, POS), "Positioning") && !strstr(style_fix_confirm_text(0, POS), "manager"));
    CHECK(strstr(style_fix_confirm_text(0, S), "manager") && !strstr(style_fix_confirm_text(0, S), "Positioning"));
    CHECK(strstr(style_fix_confirm_text(0, POS | S), "manager") && strstr(style_fix_confirm_text(0, POS | S), "Positioning"));
    CHECK(strstr(style_fix_confirm_text(0, S), "Researched styles stay") &&
          strstr(style_fix_confirm_text(0, POS | S), "Researched styles stay"));
    for (int d = 0; d < 4; d++) CHECK(strlen(style_fix_confirm_text(d == 0, d)) < 256);
}

int main(void)
{
    repair_due();
    ranges();
    scored();
    exact();
    pinned();
    left_alone();
    if (fails) printf("%d failed\n", fails);
    else printf("style_fix: all passed\n");
    return fails != 0;
}
