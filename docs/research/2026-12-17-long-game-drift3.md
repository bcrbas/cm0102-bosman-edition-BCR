# Goals still dip in long games: the managers' style (issue 289)

Read in `clean-3968/cm0102.exe` 3.9.68 and measured from 12 to 17 December 2026. This note follows `2026-12-11-long-game-goals.md` and `2026-12-12-long-game-skills.md`. Spec: `docs/specs/2026-12-16-manager-style-fix-spec.md`. Evidence and tools: `run-logs/087-drift3/` (dose tests and the instructions log) and `run-logs/088-style-longgames/` (the long games), both outside the repo. The test build with the instructions log is on branch `claude/087-ai-attack-log` (not for main).

## In plain words

Every manager has a style: Attacking, Directness, Pressing and Motivating, each 1 to 20. A computer-run club picks its tactics and player instructions from its manager's style. A more attacking manager tells more players to make Forward Runs, Run With Ball and try Long Shots, and puts more players in attacking midfield.

Most people in the database have no researched style. The game fills in a style for them once, when it loads the database at the start of a new game. It looks at the club the person works at on that day. A manager of a big club gets an attacking style, and a manager of a small club gets something nearer the average. The game never does this again. When a manager moves to a bigger club, he keeps the style he got on the first day. When a retired manager's place in the game goes to a new person, the new person keeps the old style too.

So in 2001 the managers of English league clubs have an Attacking of about 12, and the managers of the biggest clubs about 14. As they retire or get the sack, the clubs hire people from the general staff, whose Attacking is about 10. By about 2017 the English managers' Attacking is near 10 and stays there. Their clubs give fewer attacking instructions. In a test on a 2001 save, an Attacking 2 points lower for every manager cost 0.16 to 0.22 goals a match. This is part of the dip that remains with `regen_fixes` and `regen_fresh_skills` on.

The new rule option `manager_style_fix` makes the game fill in the style again each time a computer-run club appoints a manager, by the same rule that it uses on the first day, for the club he joins. A researched style is never changed.

We played eight long games to 2050, four with the option and four without. With the option on, the managers of the biggest English clubs keep an Attacking of about 14, against about 12 without it. Most English league clubs are smaller, and the rule gives their managers no attacking style, so the mean over all four leagues is only about 0.5 higher. Goals a match are the same in both sets of games in every decade, within about 0.04. Goals still fall after 2037 with and without the option, and the managers' style does not explain that fall.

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

In the database 27,441 of 30,865 staff have no researched Attacking. 83 of the 89 managers of English league clubs in `start.sav` had none and got their value at the load.

`database_player_initialisation` 0x535a80 fills a missing style at the load (code 0x537fe0..0x538549). For a manager of a club with a reputation over 6250 it first picks attacking values. It then finds the most alike of 250 random staff and copies his values with a small change. The big-club values only steer which person it copies, but the result still rises with the club: in `start.sav` the managers' filled Attacking is 8.3 at clubs of reputation 4000 or less, 12.7 above 4000 and 14.4 above 6250.

Nothing fills it again later:

- A club that hires picks from all staff, whose Attacking is about 10 for every job in 2001, 2017 and 2035. Its score of a candidate (0x69d1b0) favours a style near its own.
- When a retired person's record goes to a new person (`player_regen_regenerate_as_non_player` 0x7ab340), the Attacking of the record stays.

In one earlier long game (`regen_fresh_skills` on, seed 1) the English managers' mean Attacking went 12.3 (2001), 14.3 (2005), 12.8 (2009), 10.2 (2017) and 9.4 (2025), then stayed between 9.4 and 10.5 to 2049. That timing fits the first fall of goals, to 2013. It does not fit the fall after 2037.

## 4. The fix

The rule option `manager_style_fix` (Options box, Rules tab, row "Managers keep a style that fits their club"), off by default. With it on, when a computer-run club appoints a manager, the game fills his Attacking, Directness and Pressing again by the load rule of 0x535a80, for the club he joins and its reputation on that day, with the game's own random numbers. Only the values that the database does not give are filled. Motivating is left out, because the load rescales it by ability (0x53a8b0), so its value in a running game is on another scale. The human's own club and national teams are left out.

A new save part keeps a mark for each person and style value that the database gives. A new game sets the marks from the database. When a retired person's record goes to a new person (0x7ab340), the marks of that record go. A save from an older build gets the marks from the game's database files, by name and birthday.

Every way a club gets a manager in a running game passes one of three hooks: `database_add_staff_to_club` 0x53bd10, `MANAGER_MANAGER::appoint_manager_to_club` 0x69ebc0 and `MANAGER_MANAGER::daily_update` 0x68f9c0. In one season of a test, a daily check saw 38 changes of manager and the hooks saw the same 38.

A running game can switch the option on in the Rules tab (Turn on). From then on, new appointments get a fitting style.

With the option off the game is the same game: the same-save checks pass against the build before the option.

## 5. The long games

Eight games of England from 2001 to 2050 (the last full season 2049/50), `RECOMP_TURBO=6`, `RECOMP_FULL_PLAY=1`, `regen_fixes` and `regen_fresh_skills` on, played on the build of `fca480886` (branch `claude/088-style-fix-c46e63`). Seeds 1 to 4 each play twice: once with `manager_style_fix` on and once with it off, so each pair starts from the same game. All eight games passed every season check. One save each July is kept in `run-logs/088-style-longgames/runs/` (49 a game).

Goals a match in the four English leagues, by the year the season starts. The last column is the mean of the four paired differences (with the option minus without), with the spread of the four (sd) and the standard error (se):

| Seasons | s1 off | s2 off | s3 off | s4 off | s1 on | s2 on | s3 on | s4 on | Off | On | On minus off |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 2001 to 2009 | 2.905 | 2.891 | 2.927 | 2.879 | 2.832 | 2.881 | 2.973 | 2.882 | 2.900 | 2.892 | -0.008 (sd 0.049, se 0.025) |
| 2010 to 2019 | 2.696 | 2.772 | 2.730 | 2.793 | 2.834 | 2.698 | 2.754 | 2.704 | 2.748 | 2.747 | -0.000 (sd 0.105, se 0.052) |
| 2020 to 2029 | 2.832 | 2.834 | 2.820 | 2.861 | 2.833 | 2.887 | 2.862 | 2.773 | 2.837 | 2.839 | +0.002 (sd 0.064, se 0.032) |
| 2030 to 2039 | 2.760 | 2.804 | 2.813 | 2.744 | 2.787 | 2.751 | 2.770 | 2.666 | 2.780 | 2.743 | -0.037 (sd 0.045, se 0.022) |
| 2040 to 2049 | 2.626 | 2.673 | 2.704 | 2.687 | 2.714 | 2.759 | 2.616 | 2.587 | 2.672 | 2.669 | -0.003 (sd 0.105, se 0.052) |

No decade shows a difference. The option raises the managers' mean Attacking by about 0.4 to 0.6 (section 6). The dose test gives about 0.08 goals a match for 1 point of Attacking near this level, so the expected gain is about 0.03 to 0.05 a match. That is the size of the standard error of four pairs, so these games cannot show it.

Without the option, goals fall from 2.90 to 2.75 between the 2000s and the 2010s, as in the earlier games. Then they rise again to about 2.95 in 2023 to 2026 while the managers' Attacking keeps falling. So in these games the managers' style is not the only thing that moves goals from one decade to the next.

## 6. The managers' style in the long games

The mean style of the managers of the 92 English league clubs, read from each July save, mean of the four games:

| Seasons | Attacking off | Attacking on | On minus off | Directness off | Directness on | Pressing off | Pressing on |
|---|---|---|---|---|---|---|---|
| 2001 to 2009 | 11.59 | 11.72 | +0.13 (se 0.19) | 10.62 | 10.53 | 11.30 | 11.34 |
| 2010 to 2019 | 10.63 | 11.02 | +0.39 (se 0.19) | 10.18 | 10.36 | 10.18 | 10.58 |
| 2020 to 2029 | 10.28 | 10.75 | +0.47 (se 0.20) | 10.03 | 10.09 | 9.61 | 10.04 |
| 2030 to 2039 | 10.08 | 10.53 | +0.45 (se 0.30) | 9.66 | 9.78 | 9.08 | 9.32 |
| 2040 to 2049 | 10.45 | 11.06 | +0.61 (se 0.28) | 8.83 | 9.71 | 9.17 | 9.74 |

Without the option, Attacking falls from 12.0 in 2003 to about 10.6 by 2010 and to 9.9 in the late 2020s, as in the earlier games. With it, Attacking falls too, to about 10.5 to 11.

The option works as the load rule works: only a club with a reputation over 6250 gives its new manager an attacking style. Mean Attacking by the club's reputation, mean of the four games (number of clubs in brackets):

| July | Over 6250, off | Over 6250, on | 4001 to 6250, off | 4001 to 6250, on | 4000 or less, off | 4000 or less, on |
|---|---|---|---|---|---|---|
| 2002 | 14.37 (15) | 14.77 (14) | 11.93 (46) | 11.94 (43) | 10.51 (31) | 10.80 (34) |
| 2011 | 12.37 (18) | 12.71 (18) | 10.92 (33) | 11.65 (32) | 9.72 (40) | 9.79 (40) |
| 2021 | 11.89 (21) | 14.47 (20) | 10.97 (28) | 11.19 (29) | 9.98 (41) | 8.70 (41) |
| 2031 | 11.51 (24) | 14.19 (27) | 10.96 (26) | 10.36 (20) | 8.73 (43) | 8.05 (44) |
| 2041 | 12.30 (26) | 13.73 (28) | 10.63 (23) | 9.86 (20) | 9.17 (42) | 8.71 (44) |
| 2050 | 12.34 (30) | 14.23 (32) | 10.36 (22) | 11.55 (24) | 8.87 (40) | 8.95 (36) |

The biggest clubs keep a manager of Attacking about 14, as in 2001. The middle clubs start near 12 and fall to about 10.5 with or without the option, because the load rule gives no attacking style below a reputation of 6250. At the small clubs the option gives managers a slightly lower Attacking than without it, from 2021. Why: I don't know. The rule copies the style of the most alike of 250 staff, alike in ability too, and the managers of small clubs in the 2030s have a much lower ability than in 2001. That may pull the copied values down. It is not checked.

## 7. The fall after 2037

Yes, goals still fall after 2037 in both sets of games. Goals a match in 2037 to 2041 minus 2032 to 2036, per game:

| Games | s1 | s2 | s3 | s4 | Mean |
|---|---|---|---|---|---|
| Option off | -0.187 | -0.224 | -0.214 | +0.010 | -0.154 (se 0.055) |
| Option on | -0.343 | -0.144 | -0.234 | -0.191 | -0.228 (se 0.043) |

Seven of the eight games fall, by 0.14 to 0.34 a match. The managers' style does not fall at that time: without the option their mean Attacking rises from 9.9 in 2033 to 10.3 in 2038. So the managers' style is not the cause of this fall. Its cause is not known. The yearly saves of these games are the evidence for the next look at it.

## 8. What is not proved

- The goal effect of the option. The dose tests prove that a manager's Attacking changes goals. The long games cannot show the effect of a change of 0.5, because four pairs of games have a standard error of 0.02 to 0.05 a match.
- The option as built does not keep the English managers' Attacking near 12, which was the aim of the spec. It keeps it at the biggest clubs only. A rule that gives a fitting style to the middle clubs too would be a change to the load rule, so it would be a new decision.
- Why the managers of small clubs get a lower Attacking with the option on (section 6).
- The fall of goals after 2037 (section 7).
- The rise of goals in the early 2020s without the option (section 5).

## How we tested

- Dose tests: `tests/fixtures/fixtures.py play` loads `start.sav`, changes the managers, plays 100 days with a fixed seed and saves. The same input always gives the same save.
- The instructions log: a test build (branch `claude/087-ai-attack-log`) that counts the instructions and places of 0x6ddab0.
- Long games: `tests/seasons/soak_run.py`, England, 2001 to 2050, `RECOMP_TURBO=6` and `RECOMP_FULL_PLAY=1`, one save each July. Goals come from the fixtures parts of the last save (`fixtures_<year>.tmp`, home and away goals at +0x43 and +0x44). The managers' style comes from each July save (club +0xcf, staff +0x69, non-player +0x0e, +0x13, +0x1f).
- Unit tests of the rule (`ctest -R style_fix`) and the same-save checks with the option off.
