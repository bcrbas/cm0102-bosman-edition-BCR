/* A computer club takes a sweeper tactic only with a natural sweeper (sweeper_choice.h). */
#include "sweeper_choice.h"

#include <stdio.h>

static int fails;

static void expect(const char *what, int got, int want)
{
    if (got == want) return;
    printf("FAIL %s: %d, expected %d\n", what, got, want);
    fails++;
}

int main(void)
{
    /* sweeper_v1.pct of the official patch, and 4-4-2 */
    static const uint16_t sweeper[11] = {0x1, 0x808, 0x88, 0x202, 0x104, 0x404, 0x410, 0x210, 0x440, 0x140, 0x110};
    static const uint16_t flat[11] = {0x1, 0x804, 0x84, 0x104, 0x404, 0x110, 0x810, 0x410, 0x140, 0x440, 0x90};
    static const int8_t none[3] = {1, 0, 14}, one[3] = {1, 15, 1}, low[1] = {-128};
    expect("sweeper tactic, no natural sweeper", sweeper_choice_rejects(sweeper, none, 3), 1);
    expect("sweeper tactic, a rating of 15", sweeper_choice_rejects(sweeper, one, 3), 0);
    expect("sweeper tactic, no players", sweeper_choice_rejects(sweeper, none, 0), 1);
    expect("sweeper tactic, a bad rating", sweeper_choice_rejects(sweeper, low, 1), 1);
    expect("no sweeper place", sweeper_choice_rejects(flat, none, 3), 0);
    if (!fails) printf("sweeper_choice: all checks pass\n");
    return fails != 0;
}
