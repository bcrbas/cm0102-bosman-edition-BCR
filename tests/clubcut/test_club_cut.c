/* season_cut.h: the weakest clubs leave a full division, the later club of two equal ones first. */
#include "season_cut.h"

#include <stdio.h>

/* Table order is by name: the strongest clubs come last. -1 marks a club that a list keeps, or one that left. */
static int rep[6] = {2000, 1500, 2500, 1500, 6000, 7000};

static int rep_of(int i, const void *ctx)
{
    (void)ctx;
    return rep[i] < 0 ? SEASON_CUT_STAYS : rep[i];
}

int main(void)
{
    static const int want[5] = {3, 1, 0, 2, 4};
    for (int k = 0; k < 5; k++) {
        int pick = season_cut_pick(6, rep_of, NULL);
        if (pick != want[k]) {
            printf("FAIL: cut %d takes club %d, not %d\n", k, pick, want[k]);
            return 1;
        }
        rep[pick] = -1;
    }
    rep[5] = -1;
    /* A strong reserve side leaves before a weak first team. */
    if (!(season_cut_rank(7000, 1) < season_cut_rank(-5, 0))) {
        puts("FAIL: a reserve side does not leave first");
        return 1;
    }
    if (season_cut_pick(6, rep_of, NULL) != -1) {
        puts("FAIL: a club that stays was taken");
        return 1;
    }
    puts("pass");
    return 0;
}
