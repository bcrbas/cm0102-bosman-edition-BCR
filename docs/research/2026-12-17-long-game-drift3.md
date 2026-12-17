# Goals still dip in long games: the managers' style (issue 289)

Read in `clean-3968/cm0102.exe` 3.9.68 and measured from 12 to 18 December 2026. This note follows `2026-12-11-long-game-goals.md` and `2026-12-12-long-game-skills.md`. Spec: `docs/specs/2026-12-16-manager-style-fix-spec.md`. Evidence and tools, all outside the repo: `run-logs/087-drift3/` (dose tests and the instructions log), `run-logs/088-style-longgames/` (the first eight long games) and `run-logs/088-style-longgames2/` (four long games of the first-day rule). The test build with the instructions log is on branch `claude/087-ai-attack-log` (not for main).

## In plain words

Every manager has a style: Attacking, Directness, Pressing and Motivating, each 1 to 20. A computer-run club picks its tactics and player instructions from its manager's style. A more attacking manager tells more players to make Forward Runs, Run With Ball and try Long Shots, and puts more players in attacking midfield.

In 2001 most managers of English league clubs are real people with a researched style, and their mean Attacking is about 12. Most other staff in the database have no researched style, so the game fills one in when it starts a new game. Those filled styles have a mean Attacking of about 10. As the real managers retire or get the sack, clubs hire from the other staff, so by about 2017 the English league managers have an Attacking near 10, and their clubs give fewer attacking instructions. In a test on a 2001 save, an Attacking 2 points lower for every manager cost 0.16 to 0.22 goals a match. This is part of the dip that remains with `regen_fixes` and `regen_fresh_skills` on.

The first version of the rule option `manager_style_fix` gave each new manager the style that the game fills in on the first day, for the club he joins. That style is close to the staff average, so only the biggest clubs kept an attacking manager. In eight long games to 2050 the managers' mean Attacking was only about 0.5 higher, and goals did not change.

The option now works another way. When a computer-run club appoints a manager, he takes the Attacking, Directness and Pressing of one manager who ran a club of the same standing on the first day of the game. A researched style is never changed. In four long games to 2050 this kept the English league managers' Attacking between 11.7 and 12.2 in every decade, against about 10.1 to 10.6 without the option.

Goals came back in part. From 2010 to 2049 the four games with the option had 0.074 more goals a match than the four without it, and all four pairs were higher. Without the option goals fell by 0.15 a match from the 2000s to the 2010s. With it they fell by 0.09. Goals still fall after 2037, by about 0.12 a match with the option, so that fall has another cause.

## 1. The dip that was left

With `regen_fixes` and `regen_fresh_skills` on, four games of England from 2001 to 2050 at turbo 6 (December 2026, issue 115) went from about 2.9 goals a match in the four English leagues to about 2.75 by 2013, stayed level to 2036, then fell again to about 2.6 between 2037 and 2039. The first fall is the subject of this note. The second fall is in section 7.

## 2. Where Attacking reaches the match

These functions of the original read a manager's Attacking (non-player record +0x0e):

- `MATCH_MAN::set_computer_instructions` 0x6ddab0 sets the tactics and player instructions of a club that the computer runs. It works out a bar from the manager's Attacking, the manager's ability and the importance of the match. A lower Attacking raises the bar, with a floor. A player gets an attacking-midfield place (`set_slot_position` 0x5b2ba0) or the instructions Forward Runs, Run With Ball, Long Shots and Free Role (`set_player_instruction` 0x5b5290) only when his attributes beat the bar. The same function reads Directness +0x13 for the team's passing and Pressing +0x1f for its closing down.
- `calc_match_attributes` 0x6ec010 uses Attacking in two small terms of a player's match rating (0x6ed363, 0x6ed848), each weighted by the manager's Tactical Knowledge.
- `score_staff_for_job` 0x69d1b0 (0x69d768..0x69d7b2) scores a candidate for a job lower when his Attacking is far from the Attacking of the person who hires.
- The opposition report 0x7be670 and the staff profile 0x87a510 only show it as text.

## 3. The proof

### Dose tests

Each test loads `start.sav` (July 2001), changes every club manager in the game (315), plays 100 days and counts goals in the four English leagues, about 590 matches. Each test has six copies with a small random change to half the players, so that the copies play different matches. The tables give the mean difference of the six pairs, with its standard error.

| Change to every manager | Goals a match against the same save unchanged |
|---|---|
| Attacking 2 lower (12.3 to about 10, the English level from 2017) | -0.161 ± 0.036 |
| Ability 48 lower (the English level of 2035) | +0.124 ± 0.043 |
| Ability 48 higher | -0.087 ± 0.054 |
| Tactical Knowledge 24 lower (ability unchanged) | +0.104 ± 0.029 |

A lower manager ability gives more goals, through the Tactical Knowledge term of 0x6ec010. The managers' ability falls in long games, so that fall hides part of the dip. It does not cause it.

To see if Attacking works through the match rating or through the instructions, a second set fixed every manager's Tactical Knowledge so that the two match-rating terms are zero:

| Change, with the match-rating terms switched off | Goals a match against that base |
|---|---|
| Tactical Knowledge fixed, nothing else | -0.042 ± 0.058 (the base itself) |
| Attacking 2 lower | -0.222 ± 0.050 |
| Attacking 2 higher | +0.048 ± 0.055 |

The effect stays when the match-rating terms are off, so it comes from the instructions of 0x6ddab0. It is larger downwards than upwards, as the floor of the bar predicts.

### The instructions log

A test build counted every call of 0x6ddab0 and every attacking place and instruction that it gave (hooks at 0x6ddabd, 0x5b2ba0 and 0x5b5296, counted only when called from 0x6ddab0). Six copies of `start.sav` played 100 days with the managers unchanged and with every manager's Attacking 2 lower. Goals equal the dose tests to three decimals, so the log changes nothing. Per 1,000 times that the computer set a team's instructions:

| Instruction | Unchanged | Attacking 2 lower | Change |
|---|---|---|---|
| Forward Runs: Yes | 1,448 | 1,099 | -24% |
| Run With Ball: Yes | 2,363 | 2,059 | -13% |
| Long Shots: Yes | 2,714 | 2,391 | -12% |
| Free Role: Yes | 4.7 | 2.3 | -52% |
| Moves to attacking midfield | | | -11% to -19% |

Hold Up Ball and the other instructions do not change. The differences are far outside the spread of the six copies.

### Why the English managers lose Attacking

In the database files 27,441 of 30,865 non-player records, from all nations, have no researched Attacking. `database_player_initialisation` 0x535a80 fills a missing style when a new game starts (code 0x537fe0..0x538549). For a manager of a club with a reputation over 6250 it first picks attacking values. It then finds the most alike of 250 random staff, alike in ability and in style, and copies his values with a small change and a term for the gap in ability between the two people (Ghidra 535a80.c lines 1850 to 1950). The big-club values only steer which person it copies. So a filled style is close to the average of all staff.

The English league managers of 2001 are mostly real people with a researched style. In the July 2002 save of one game without the option, 367 non-player records have a researched Attacking, with a mean of 12.18 and a mean ability of 114. The 2,047 records without one have a mean of 9.80 and a mean ability of 82. Only 33 of the 92 English league managers have no researched Attacking. So the 2001 level of about 12 is the level of the real managers.

The researched people leave the game with time: 272 records still have a researched Attacking in 2012, and 12 in 2032. Nothing gives their successors a style like theirs:

- A club that hires picks from all staff, whose Attacking is about 10 for every job in 2001, 2017 and 2035. Its score of a candidate (0x69d1b0) favours a style near its own.
- When a retired person's record goes to a new person (`player_regen_regenerate_as_non_player` 0x7ab340), the style of the record stays.

In one earlier long game (`regen_fresh_skills` on, seed 1) the English managers' mean Attacking went 12.3 (2001), 14.3 (2005), 12.8 (2009), 10.2 (2017) and 9.4 (2025), then stayed between 9.4 and 10.5 to 2049. That timing fits the first fall of goals, to 2013. It does not fit the fall after 2037.

## 4. The fix

The rule option `manager_style_fix` (Options box, Rules tab, row "Managers keep a style that fits their club"), off by default.

### The first rule, and why it failed

The first version filled the style of each new manager again by the rule of 0x535a80, for the club he joins and its reputation on that day. That rule copies the style of the most alike of 250 staff, so it gives about the staff average of 10. Only a club with a reputation over 6250 steers the copy towards an attacking person. The term for the gap in ability made it worse at small clubs: their managers' ability fell from 83 in 2002 to 31 in 2032, so a copy lost about 4 points of Attacking. In the long games (sections 5 and 6) it kept the biggest clubs' managers at about 14, lowered the small clubs' managers a little, and moved the mean of all 92 by only about 0.5. Goals did not change.

### The first-day rule

The option now uses the first-day list. When a new game starts, after the database is loaded, the game records each club's reputation band and the Attacking, Directness and Pressing of its manager, researched or filled, for every nation. A band is 1,000 of club reputation (+0x80), with 9,000 and over in one band. National teams and the human's manager are not on the list. The list is kept in the style marks part of the save.

When a computer-run club appoints a manager, each of his Attacking, Directness and Pressing that the database does not give takes the value of one person on the list. The game draws that person at random, with its own random numbers, from the band of the club's reputation on that day. All three values come from the same person, with no change for ability. A band with nobody in it takes the nearest band that has managers.

A save from an older build has no list. It then builds one from the database files: each manager of a club whose three values are researched, in the band of his club's reputation in the files.

A new save part keeps a mark for each person and style value that the database gives, so the rule never overwrites a researched value. A new game sets the marks from the database. When a retired person's record goes to a new person (0x7ab340), the marks of that record go. A save from an older build gets the marks from the database files, by name and birthday. Motivating is left out, because the game rescales it by ability when it loads the database (0x53a8b0), so its value in a running game is on another scale. The human's own club and national teams are left out, and so is a manager who also manages a national team.

Every way a club gets a manager in a running game passes one of three hooks: `database_add_staff_to_club` 0x53bd10, `MANAGER_MANAGER::appoint_manager_to_club` 0x69ebc0 and `MANAGER_MANAGER::daily_update` 0x68f9c0. In one season of a test, a daily check saw 38 changes of manager and the hooks saw the same 38.

A running game can switch the option on in the Rules tab (Turn on). From then on, new appointments get a style by this rule. The Repair button then also gives every computer-run club's current manager such a style, once. On a 2035 save with no list (so the list came from the database files), Repair gave a new style to 87 managers and left 10 who also manage a national team. The English league managers' mean Attacking went from 9.68 to 12.22 (12.16 in 2001), Directness from 9.30 to 11.26 and Pressing from 8.69 to 11.59. Researched styles did not change.

With the option off the game is the same game: the same-save checks pass against the build before the option. The only difference is the first-day list, which a new game records and saves with the option off too.

## 5. The long games

Twelve games of England from 2001 to 2050 (the last full season 2049/50), `RECOMP_TURBO=6`, `RECOMP_FULL_PLAY=1`, `regen_fixes` and `regen_fresh_skills` on. Seeds 1 to 4 each play three times, so each set of three starts from the same game:

- Off: `manager_style_fix` off, build `fca480886`.
- First rule: the first version of the option, build `fca480886`.
- First-day rule: the option as it is now, build `2702210b2`.

All twelve games passed every season check. One save each July is kept in `run-logs/088-style-longgames/runs/` and `run-logs/088-style-longgames2/runs/` (49 a game).

Goals a match in the four English leagues, by the year the season starts, mean of the four games. The differences are the mean of the four pairs of the same seed, with the standard error (se) of that mean:

| Seasons | Off | First rule | First-day rule | First rule minus off | First-day rule minus off |
|---|---|---|---|---|---|
| 2001 to 2009 | 2.900 | 2.892 | 2.933 | -0.008 (se 0.025) | +0.033 (se 0.017) |
| 2010 to 2019 | 2.748 | 2.747 | 2.841 | -0.000 (se 0.052) | +0.094 (se 0.036) |
| 2020 to 2029 | 2.837 | 2.839 | 2.865 | +0.002 (se 0.032) | +0.028 (se 0.020) |
| 2030 to 2039 | 2.780 | 2.743 | 2.825 | -0.037 (se 0.022) | +0.045 (se 0.009) |
| 2040 to 2049 | 2.672 | 2.669 | 2.800 | -0.003 (se 0.052) | +0.128 (se 0.048) |

Over 2010 to 2049 the first-day rule gave +0.116, +0.060, +0.076 and +0.043 goals a match in the four pairs, a mean of +0.074 (se 0.016). The first rule gave -0.010 (se 0.031).

The fall from the 2000s, per game, mean of the four:

| Games | 2010s minus 2000s | 2040s minus 2000s |
|---|---|---|
| Off | -0.152 (se 0.030) | -0.228 (se 0.018) |
| First rule | -0.145 (se 0.050) | -0.223 (se 0.061) |
| First-day rule | -0.092 (se 0.031) | -0.133 (se 0.038) |

So the first-day rule gives back about 0.06 of the fall of 0.15 to the 2010s, about 40%. The dose tests give about 0.08 goals a match for each point of Attacking near this level. The rule raises Attacking by 1.3 to 1.7 from 2010 (section 6), which predicts 0.10 to 0.14. The measured gain is close to that in the 2010s and the 2040s and smaller in the 2020s and the 2030s.

Without the option, goals rise again from about 2.68 in 2020 to about 2.95 in 2023 to 2026 while the managers' Attacking keeps falling. With the first-day rule they rise less at that time, from about 2.79 to about 2.9. So the managers' style is not the only thing that moves goals from one decade to the next.

## 6. The managers' style in the long games

The mean style of the managers of the 92 English league clubs, read from each July save, mean of the four games:

| Seasons | Attacking: off, first rule, first-day rule | Directness: off, first rule, first-day rule | Pressing: off, first rule, first-day rule |
|---|---|---|---|
| 2001 to 2009 | 11.59, 11.72, 12.24 | 10.62, 10.53, 10.61 | 11.30, 11.34, 11.46 |
| 2010 to 2019 | 10.63, 11.02, 11.97 | 10.18, 10.36, 10.58 | 10.18, 10.58, 11.30 |
| 2020 to 2029 | 10.28, 10.75, 11.85 | 10.03, 10.09, 10.56 | 9.61, 10.04, 11.21 |
| 2030 to 2039 | 10.08, 10.53, 11.78 | 9.66, 9.78, 10.08 | 9.08, 9.32, 11.15 |
| 2040 to 2049 | 10.45, 11.06, 11.74 | 8.83, 9.71, 10.35 | 9.17, 9.74, 11.24 |

The first-day rule minus off, Attacking, paired by seed: +0.65 (se 0.08), +1.34 (se 0.16), +1.57 (se 0.10), +1.70 (se 0.49) and +1.29 (se 0.57). The first-day rule keeps Attacking near 12 for the whole game. It also keeps Pressing near the level of 2001, while without the option Pressing falls by about 2 points.

Mean Attacking by the club's reputation, mean of the July saves of each decade and of the four games (mean number of clubs in each save in brackets, first-day rule):

| Seasons | Over 6250: off, first rule, first-day rule | 4001 to 6250: off, first rule, first-day rule | 4000 or less: off, first rule, first-day rule |
|---|---|---|---|
| 2001 to 2009 | 13.52, 13.41, 13.83 (17) | 11.88, 12.17, 12.58 (39) | 10.37, 10.51, 11.09 (36) |
| 2010 to 2019 | 12.13, 13.81, 13.50 (20) | 10.88, 11.40, 12.31 (31) | 9.74, 9.32, 10.91 (40) |
| 2020 to 2029 | 11.50, 14.08, 13.48 (22) | 10.68, 10.96, 12.72 (26) | 9.37, 8.77, 10.49 (44) |
| 2030 to 2039 | 11.96, 13.61, 13.96 (25) | 10.58, 10.49, 12.51 (25) | 8.74, 8.54, 10.02 (42) |
| 2040 to 2049 | 12.38, 14.22, 13.80 (28) | 10.31, 10.68, 12.36 (24) | 9.20, 8.89, 9.89 (40) |

The first rule only helped the biggest clubs, and at the small clubs it gave a lower Attacking than no option (section 4). The first-day rule keeps every group near its level of the 2000s. The small clubs still slip by about 1 point by the 2040s. The English leagues hold more big clubs as time goes on (17 to 28), so the clubs of a reputation of 4000 or less in 2040 are not the same clubs as in 2001.

## 7. The fall after 2037

Yes, goals still fall after 2037 in every set of games. Goals a match in 2037 to 2041 minus 2032 to 2036, per game:

| Games | s1 | s2 | s3 | s4 | Mean |
|---|---|---|---|---|---|
| Off | -0.187 | -0.224 | -0.214 | +0.010 | -0.154 (se 0.055) |
| First rule | -0.343 | -0.144 | -0.234 | -0.191 | -0.228 (se 0.043) |
| First-day rule | -0.151 | -0.068 | -0.179 | -0.075 | -0.118 (se 0.028) |

Eleven of the twelve games fall, by 0.07 to 0.34 a match. The managers' style does not fall at that time: with the first-day rule their mean Attacking stays between 11.5 and 12.1 from 2032 to 2041, and without the option it rises from 9.9 in 2033 to 10.3 in 2038. So the managers' style is not the cause of this fall. Its cause is not known. The yearly saves of these games are the evidence for the next look at it.

## 8. What is not proved

- The size of the gain. Four pairs of games give +0.074 goals a match over 2010 to 2049, with a standard error of 0.016. The gain by decade moves from +0.03 to +0.13, and the decade values have standard errors up to 0.05.
- Why the gain in the 2020s and the 2030s is smaller than the dose tests predict for a rise of 1.3 to 1.7 in Attacking.
- The fall of goals after 2037 (section 7).
- The rise of goals in the early 2020s without the option (section 5).
- The first-day rule in games of other nations. The long games load England only.

## How we tested

- Dose tests: `tests/fixtures/fixtures.py play` loads `start.sav`, changes the managers, plays 100 days with a fixed seed and saves. The same input always gives the same save.
- The instructions log: a test build (branch `claude/087-ai-attack-log`) that counts the instructions and places of 0x6ddab0.
- Long games: `tests/seasons/soak_run.py`, England, 2001 to 2050, `RECOMP_TURBO=6` and `RECOMP_FULL_PLAY=1`, one save each July. Goals come from the fixtures parts of the last save (`fixtures_<year>.tmp`, home and away goals at +0x43 and +0x44). The managers' style comes from each July save (club +0xcf, staff +0x69, non-player +0x0e, +0x13, +0x1f), by club reputation from club +0x80.
- Unit tests of the rule and of the save part (`ctest -R style_fix`, `ctest -R style_marks`), the Repair test on a 2035 save, and the same-save checks with the option off.
- The turbo 6 sweep with chains of `docs/TESTING.md` on the build of `2702210b2`: 26 seasons from 2001 to 2026, all passed, with no message box and no failed check.
