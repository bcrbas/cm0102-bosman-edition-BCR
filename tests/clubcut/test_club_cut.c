/* season_cut.h: the weakest clubs leave a full division, the later club of two equal ones first. */
#include "season_cut.h"

#include <stdio.h>

static int leaves(const int *rep, const int *gone, int n)
{
    int pick = -1, low = 0;
    for (int i = 0; i < n; i++)
        if (!gone[i] && season_cut_leaves_first(rep[i], pick, low)) pick = i, low = rep[i];
    return pick;
}

int main(void)
{
    /* Table order is by name: the strongest clubs come last. */
    static const int rep[6] = {2000, 1500, 2500, 1500, 6000, 7000}, want[3] = {3, 1, 0};
    int gone[6] = {0};
    for (int k = 0; k < 3; k++) {
        int pick = leaves(rep, gone, 6);
        if (pick != want[k]) {
            printf("FAIL: cut %d takes club %d, not %d\n", k, pick, want[k]);
            return 1;
        }
        gone[pick] = 1;
    }
    puts("pass");
    return 0;
}
