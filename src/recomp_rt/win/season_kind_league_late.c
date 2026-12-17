/* Rule kind "league_late" of the season change (season_change.h; 0.8.10, F542): a league that missed its update day
 * makes the fixtures of its next season in the past, so they are squeezed into the days after the change.
 *
 * The pass game_season_update_pass 0x5d5ae0 starts a league only on its entry's update day and only when the league is
 * complete (League::check_complete 0x689ad0, vtable +0xc at 0x5d5ccb). A league that is not complete waits for the
 * update day of the next year (fixture_season_end.c). Its edition year (+0x40) stays one year behind from then on.
 * League::start_new_season adds 1 to +0x40 and builds the rules, the table and the fixtures of that year
 * (FraFirst::start_new_season 0x5bc4d0 and the other leagues, create_schedule of the class with +0x40, create_fixtures
 * 0x6835c0). So a league that is one year late builds a season of the year before, from August to May, and every
 * date of it lies before today. FIXTURE_MANAGER::add_fixture 0x5aa680 moves a fixture dated before today to the days
 * after today (0x5aa729) and moves a clash further on, so the whole season lands in the 19 days that the game has
 * free: in the reported Ligue 1 save (game date 18 June 2028, Euros year) 306 matches on 18 days between 23 June and 11
 * July 2028 (225 of them on 11 July), and the same for Ligue 2, Ligue 3 and the French cups. The next season change
 * does it again, as the league stays one year late.
 *
 * How a league gets late. F535: a league table with a blank row never completes, so on the update day of 2027 the
 * three French divisions did not start 2027/28 and played nothing for a year. The repair at the load of 0.8.9
 * (league_blank_row.c) completes the table, so on the update day of 2028 the leagues started, at edition 2026 + 1 =
 * 2027. Any other cause that keeps a league from completing on its update day does the same (O288, the Danish
 * Superliga; fixture_season_end.c keeps the call-up moves from it). A healthy game never starts a league late.
 *
 * The fix, the cause at the source of the dates: in the before hook of start_new_season of the season S, a league
 * whose edition year +0x40 is more than S - 1 behind gets +0x40 = S - 1. Then the original adds 1 and builds the
 * season S with dates in the future, as season_kind_cup_breaks.c does for a cup that comes back after a gap. The
 * seasons that the league did not play stay unplayed (no history row for them): the league goes on from its last
 * finished table, which the same start_new_season takes for promotion and relegation. A league that is on time
 * (year S - 1) is not touched, so a healthy game plays as before (same-save check).
 *
 * What it does not do. A save that has already made its late season keeps it: the fixtures exist and the league
 * plays them in the days after the change. The league is then complete and still one year behind, so this kind sets
 * it right at the next update day; the year in between has no French league matches. To get a whole season, load a
 * save from before the update day. Season games with changing rules on only, as every kind (a later season runs no hook with changing rules off, and a 2001 game with changing rules off keeps the original, Q152).
 *
 * Test switches. RECOMP_LEAGUE_LATE=off turns the fix off. RECOMP_TEST_LEAGUE_LATE=<class file>:<season> (tests only,
 * for example fra_first:2021) keeps that league from starting the season, as a league that is not complete: the
 * original's start_new_season does not run, and the league is one year late at the next update day. RECOMP_LEAGUE_LATE_LOG=1
 * is not needed: each fix and each held league is logged ("recomp: league_late:"). */
#include "win.h"
#include "season.h"
#include "season_change.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define COMP_KIND 0x43u              /* byte: 2 for a league */
#define COMP_YEAR 0x40u              /* s16: the edition year */

static int fix_on(void)
{
    static int on = -1;
    if (on < 0) {
        const char *e = getenv("RECOMP_LEAGUE_LATE");
        on = !(e && !strcmp(e, "off"));
    }
    return on;
}

/* RECOMP_TEST_LEAGUE_LATE=<file>:<season>: 1 when the league of this class file does not start that season. */
static int test_hold(const char *file, int season)
{
    const char *e = getenv("RECOMP_TEST_LEAGUE_LATE");
    if (!e || !*e) return 0;
    const char *colon = strchr(e, ':');
    if (!colon || (size_t)(colon - e) != strlen(file) || strncmp(e, file, (size_t)(colon - e))) return 0;
    return atoi(colon + 1) == season;
}

static void league_late_before(const SeasonChange *c)
{
    if (!season_code_on() || !c->comp || c->start) return;
    if (rd8(g_mem, c->comp + COMP_KIND) != 2) return;
    if (!c->nation) return;                                 /* a continental or world league can play every other year */
    if (test_hold(c->file, c->season)) {
        season_change_skip();
        fprintf(stderr, "recomp: league_late: test: %s does not start %d\n", c->file, c->season);
        return;
    }
    if (!fix_on()) return;
    int year = (int16_t)rd16(g_mem, c->comp + COMP_YEAR);
    if (year + 1 >= c->season) return;                      /* on time, or ahead: the original */
    wr16(g_mem, c->comp + COMP_YEAR, (uint16_t)(c->season - 1));
    fprintf(stderr, "recomp: league_late: %s was late, edition year %d, starts %d (year %d to %d)\n", c->file, year,
            c->season, year, c->season - 1);
}

const SeasonRuleKind season_kind_league_late = {"league_late", NULL, NULL, NULL, NULL, league_late_before, NULL};
