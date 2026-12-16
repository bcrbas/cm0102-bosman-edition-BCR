# Manager style fix (issue 289)
Status: Ready once the open decisions are answered

## Problem
In a long game, goals in the English leagues fall from about 2.9 a match to about 2.65 even with `regen_fixes` and
`regen_fresh_skills` on. Part of the first fall, about 0.2 a match from 2001 to 2013, comes from managers. The
managers of English league clubs in 2001 have an Attacking style of about 12. As they leave, the clubs hire people
with an Attacking style of about 10, and the style stays there for the rest of the game. A less attacking manager
makes a computer-run club give fewer Forward Runs, Run With Ball, Long Shots and attacking-midfield roles, so its
team scores less.

The cause: most staff in the database have no researched style. The game fills a blank style once, when it loads
the database, from the standing of the club the person works at that day. A big club's manager gets an attacking
style. The game never fills the style again when a person moves to another club, or when it reuses a retired
person's record for someone new.

## Solution
A new rule option, the manager style fix, off by default. With it on, a computer-run club that appoints a manager
gives him the style that the game gives a manager of that club on the first day, unless his style is researched.
The Repair button of a running game can do the same for every computer-run club's current manager, once.

## User stories
1. As a player of a long game, I want big clubs to keep attacking managers, so that goals stay near the level of 2001.
2. As a player, I want a manager with a researched style to keep it, so that real people keep their real style.
3. As a player, I want the option off by default, so that my game stays the original game unless I choose otherwise.
4. As a player of a game that started before this option, I want to switch it on in my running game, so that new
   appointments get a fitting style from then on.
5. As a player of a 2035 save, I want to give the current managers a fitting style once, so that I do not wait years
   for every club to change manager.
6. As the human manager, I want my own style left alone, so that my profile does not change under me.
7. As a player, I want national team managers left alone, so that national teams play as before.
8. As a player, I want a club that has risen to get the style of a big club, and one that has fallen not to.
9. As a player of a save from an older build, I want the game to know which styles are researched, so that the fix
   does not overwrite them.
10. As a player who never switches the option on, I want the same game as before, decision for decision.

## Decisions
Settled in the interview Q670 to Q689 (lead-notes record).
- Rule option `manager_style_fix`, rule id 90, off by default. Options box row "Managers keep a style that fits
  their club", a settings.txt line and a description in the same form as the other rule options. A running game can
  switch it on at any time (Q687). It acts only from then on.
- Styles covered: Attacking, Directness, Pressing and Motivating (Q673). Tactical Knowledge and ability are not
  touched.
- Researched style: a style value that the database gives for the person. A new save part keeps one mark per person
  and attribute. A new game sets the marks from the database. Reusing a retired person's record for a new person
  (player_regen_regenerate_as_non_player 0x7ab340) clears the marks of that record. A save with no part takes the
  marks from the game's database files by person. A record reused before then counts as its old person (Q681, Q682).
- The refill rule is the game's own load rule (database_player_initialisation 0x535a80), by the club's reputation on
  the day (Q679, Q680):
  - A manager at a club of reputation over 6250: Attacking 12 to 20 (13 to 20 over 7750, 13 to 16 for the one nation
    that the load treats apart), Directness by the same rule as the load, Motivating 8 to 20, Pressing 8 to 20.
  - Any other blank: the value of the most alike of 250 random staff, alike in ability and in the values he has, as
    the load does.
  - It uses the game's own random numbers (Q684).
- When it acts: when a person becomes the manager of a computer-run club (Q671). Not for the human's club (Q674),
  not for national teams (Q686). Where in the code: open decision Q688.
- Repair: open decision Q689.

## Testing
- Unit seam: a ctest of the refill rule, in the form of the `regen_rules` test. Given a club's reputation, the
  person's values and his marks, it checks the ranges, that a researched value stays, and that the human's manager
  and a national team manager are not touched.
- Same-save seam: a new run in the same-save list with `manager_style_fix` off proves the same game (Q152). A run
  with it on must load and play.
- Game seam: 4 long games from 2001 to 2050 at turbo 6 with `regen_fixes`, `regen_fresh_skills` and the new option on,
  against 4 with the regen fixes only, yearly saves kept (Q676). Measure goals a match in the four English leagues by
  decade and the mean Attacking of their managers by year. A good result keeps the managers' Attacking near 12 and
  gives back part of the 0.2 fall to 2013.
- Proof that every appointment passes the hook: a test-only count in slice 2 of every change of a club's manager,
  against the hook's count.

## Out of scope
- The fall of managers' ability (CA) with time. It raises goals, so it hides part of the dip.
- The drop in goals after 2037. Its evidence comes from the yearly saves of the Testing runs.
- National team managers.
- Changing the AI instructions code itself.

## Open decisions
- Q688. Where the fix acts. `MANAGER_MANAGER::appoint_manager_to_club` 0x69ebc0 (Q678) is the human's and the
  national team's appointment only. Recommended: `database_add_staff_to_club` 0x53bd10, which sets a club's manager
  for every staff move, with a check of the one other writer, `MANAGER_MANAGER::daily_update` 0x68f9c0.
- Q689. Repair after an earlier repair. The Repair button shows only while `long_game_repair` is off, and runs once.
  Recommended: the button shows while either repair has not run in this save. It runs the Positioning repair if
  that has not run, and the style refill if `manager_style_fix` is on and the refill has not run. A mark in the rules
  part records each.

## Slices
### 1. Researched style marks
Blocked by: none
Delivers: every save knows, per person and style attribute, whether the value is researched. A new game sets the
marks, a reused record clears them, an old save gets them from the database files. Nothing in the game changes yet.
Merge danger: one-way door for saves, as a new save part is written. Blast radius: a damaged part must not stop a
load; an old build must load a save that has it.
- [ ] ctest: marks of a new game equal the database's blanks
- [ ] ctest: a reused record has no marks
- [ ] A save with the part loads in the 0.8.7 build, and a 0.8.7 save loads with marks from the database
- [ ] Same-save check PASS

### 2. The option and the refill at appointment
Blocked by: 1
Delivers: with the option on, every new manager of a computer-run club whose style is not researched gets the load
rule's style for that club. With it off, nothing changes.
Merge danger: two-way door. Blast radius: with it on, the AI's tactics of every computer club; with it off, none
(same-save proves it). Touches rules_list.h, options.c, options_screen.c (merge danger with other option slices).
- [ ] Unit test of the rule (ranges, researched kept, human and national teams untouched)
- [ ] Test-only count: hook count equals the number of changes of a computer club's manager in a season
- [ ] Options box row, settings.txt line, description
- [ ] Same-save check PASS with the option off

### 3. Repair for running games
Blocked by: 2
Delivers: the Repair button gives every computer-run club's current manager a fitting style once, as settled in Q689.
Merge danger: two-way door. Blast radius: a running game's managers, once, only on the player's Yes.
- [ ] A 2035 save: after Repair, the English league managers' mean Attacking is near the 2001 level and researched
      styles are unchanged
- [ ] The button follows Q689 in a save that already ran the Positioning repair

### 4. Long games, note and changelog
Blocked by: 2 (3 for the repair check)
Delivers: the 4 against 4 long games, the research note `docs/research/2026-12-1x-long-game-drift3.md`, the CHANGELOG
line and the glossary entries.
Merge danger: two-way door. Blast radius: documents only.
- [ ] Goals and managers' Attacking by decade in the note
- [ ] Turbo 6 fan-out PASS
