/* Which club leaves a division that holds more clubs than its class takes (0.8.8). The original ranks clubs by
 * reputation (club +0x80) when it cuts the club table: 0x5267c0 puts a club in a full list only when its reputation
 * is higher than that of the weakest club in it (0x526b3c..0x526b4b), so of two equal clubs the earlier one stays. */
#ifndef SEASON_CUT_H
#define SEASON_CUT_H

/* The scan runs in table order. 1 when the club with reputation rep leaves before the pick so far (pick < 0: no
 * pick yet) with reputation low. On a tie the later club of the table leaves. */
static inline int season_cut_leaves_first(int rep, int pick, int low)
{
    return pick < 0 || rep <= low;
}

#endif
