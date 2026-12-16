# Names for the unknown bytes of the world and history records (Bosman Editor full spec, slice G1)

Date 2026-12-15. Original: `clean-3968/cm0102.exe` 3.9.68, virtual addresses. Data: the 3.9.68 files of the game folder.
Code: `named_records` in `tools/schema/make_schema.c`, the check in `tests/schema/version_check.py`.

## Result

- `schema.json` names bytes that the records staff_history, staff_comp_history, comp_history, nation, stadium, city
  and official called `unknown_*`. Each name below cites the code that reads the value.
- The schema version stays 1. A name for an `unknown_*` field would change the record, which is a break. So each of
  the seven records gets a named record of the same size, `<record>_names_1`: the fields of the record, with each
  `unknown_*` field split into the named fields inside it and the bytes still unknown. Every other field stays as it
  is. The new top-level key `named_records` lists the named records of each record, and `named_records_note` says how
  an app reads them. A later release that names more bytes adds `<record>_names_2` at the end of the list.
- `version_check.py` checks each named record: the size of its record, its fields cover it once in order with unique
  names, each size is the type's size times the count, a link names a table, each field of the record that is not
  `unknown_*` is in it unchanged, and each other field lies inside an `unknown_*` field. A later named record of a
  list must keep every named field of the one before, unchanged.
- The check now keeps the promises of every released file of a version. `tests/schema/released/schema-v1-0.8.4.json`
  is the file of 0.8.4 to 0.8.7 (the same bytes), which grew version 1 after 0.8.3. The release that ships
  `named_records` adds its file as `schema-v1-<release>.json`.
- Bytes left unknown keep the name `unknown_<offset>` unless the record has a field of that name with another size:
  then the name ends in the size (`unknown_11d_4` in nation_names_1, where nation has `unknown_11d` of 5 bytes).
- The ctest `schema_named` (`tests/schema/named_check.py`) reads the 3.9.68 data through the named records and
  compares the values with the screen checks below, so a wrong offset or type of those fields fails.
- The hand port's structs (`include/database.h`) keep their member names, so the records keep their field names.
- Each name was checked against a game screen where the game shows the value (see "Screen checks"). The proof
  script reads the data through the named records of the new `schema.json`.

## staff_history (17 bytes)

| Offset | Field | Type | Evidence |
|---|---|---|---|
| 0x08 | year | s16 | The year the season starts: 2000 shows as 2000/01. 0x7bfd50 (the player histories step of a new game) reads it as s16, sorts the rows by it and builds the History lists from the rows before the game's start year. |
| 0x0e | on_loan | u8 | 0x7bfd50 sets the loan flag of the list rows when it is not 0. The data holds 0 or 255. |
| 0x0f | apps | u8 | 0x7bfd50 adds it to the club's career total (0x448cb0). |
| 0x10 | goals | u8 | 0x7bfd50 clears it when apps is 0, and its "checkgks" test reports a goalkeeper with more than 5. |

## staff_comp_history (58 bytes)

The award history: an award, a year and the first three places. The game reads the table only in the load, the save
(0x52dad0) and the removal of staff rows (0x524d70), which moves the staff ids at +0x12, +0x22 and +0x32. No screen
shows it: the awards screens read the awards of the game (`awards.dat`) and show "No awards have been made" at the
start.

| Offset | Field | Type | Evidence |
|---|---|---|---|
| 0x04 | award | link staff_comp | 2,328 of 2,609 rows hold an id of staff_comp.dat, with the award's own years. The other 281 hold large negative values (for example -314915), not ids. |
| 0x08 | year | s16 | Data: the year of the award (1920 to 2002, and 0 in some rows). |
| 0x0a, 0x1a, 0x2a | winner_first_name, runner_up_first_name, third_first_name | link first_name | Data: the first name of the person; 2,038 of the 2,039 places with a staff id hold the name ids of that staff row. |
| 0x0e, 0x1e, 0x2e | winner_second_name, ... | link second_name | As above. Of the 1,442 places with no staff id, 568 hold both names, 787 a first name only and 87 a second name only. |
| 0x12, 0x22, 0x32 | winner, runner_up, third | link staff | 0x524d70 maps them through the new staff rows; -1 for no staff row. |
| 0x16, 0x26, 0x36 | winner_points, runner_up_points, third_points | s32 | Data: the votes or goals. European Footballer of the Year 1956: Matthews 47, Di Stéfano 44, Kopa 33, the real votes; a top scorer award holds the goals. 0 when the award has none. |

## comp_history (26 bytes)

| Offset | Field | Type | Evidence |
|---|---|---|---|
| 0x08 | year | s16 | The year on the competition's History screen. For a club competition the year the season ends: 2002 is 2001/02. For a nation competition (nation_comp_history.dat) the year of the tournament, from 1896. The date shift research (2026-10-17-season-date-shifts.md) measured it. |

## nation (290 bytes)

| Offset | Field | Type | Evidence |
|---|---|---|---|
| 0x075 | sub_region | s8 | An area number, 1 to 24 (0 for old nations). Friendlies 0x5c4cb0, tour nations 0x5c4680, shortlist 0x83f3a0 and staff updates 0x5ce2d0 compare two values. 0x916250 (the CONCACAF entrants) takes the nations of 6 (Caribbean) and 7 (Central America). The area names come from the SI editor shipped with the game and match the data. |
| 0x076 | region | s8 | 0 to 14: the names of 0x616f20 (14 "UK & Ireland"); the work permit check tests 14. |
| 0x077 to 0x079 | language_1 to language_3 | s8 | 0x7c6830, 0x7c6930 and the search filter screen 0x8133a0. |
| 0x07e | state_of_development | s8 | Player value 0x4d0c60 and asking price 0x4d1600 scale by it (1 to 3); the wage bill 0x598370 divides by it. 0 in old nations. |
| 0x07f | eu_membership | s8 | 0x53d740 (the EU national test) gives EU for 2 on the first or second nation, and for Switzerland by its id whatever this byte holds. The non-EU rules, work permits (0x8c7560) and the violet names of the squad screen use it. The data holds 2 for the EU and EEA nations and for Andorra, San Marino and the Faroe Islands, 1 for the others, 0 (not set) in 13 rows. |
| 0x084 | game_importance | s8 | Tours go only to nations below 3 (0x5c4680, 0x471a90). The name is the label of the SI editor; the order, 1 for the top nations to 4 for minor ones, comes from the data. |
| 0x085 | league_standard | s8 | Player value 0x4d0c60, staff job score 0x69d1b0. |
| 0x086 | number_of_clubs | s16 | Equals the clubs of the nation in club.dat in every row; the tour list leaves out nations with none. |
| 0x088 | number_of_staff | s32 | Equals the staff of the nation in staff.dat in every row. |
| 0x08e | reputation | s16 | 0 to 10,000; the official set-up 0x79caa0 and the FIFA points update 0x5d5f20 read it. |
| 0x0a8 | fifa_ranking_points | f64 | 0x5d5f20 copies it into the past years at the first update. |
| 0x0b0 | fifa_points_past | f64 x 5 | 0x5d5f20: weighted 0.2 to 1.0, moved down one slot each year. 0 in the data. |
| 0x0d8 | fifa_points_this_year | f64 | 0x5d5f20. 0 in the data. |
| 0x0e0 | uefa_coefficients | f64 x 6 | Oldest first, the last the season just played. At the end of a season 0x903b50 moves them down one and writes the new season last; the ranking and the UEFA Coefficients screen (0x49c740) use the sum of the first five. Spain's sixth value is 16.61 at the 2001/02 start. |
| 0x121 | fifa_matches_this_year | s8 | 0x5d5f20 tops up the year's points when it is below 12. 0 in the data. |

The game reads the bytes 0x075 to 0x085 and 0x121 as signed (movsx), so the schema types them s8. The highest value
in the data is 64.

Left unknown: 0x037 and 0x052 (0xff in every row, no reader), 0x08c (0 in every row, no reader), 0x11d (4 bytes of
0xff, no reader).

## stadium (78 bytes)

| Offset | Field | Type | Evidence |
|---|---|---|---|
| 0x37 | name_gender | s8 | 0x49db00 and 0x71c270 pass it with the name to langlib_sprintf 0x66f4e0, the grammar of the name in other languages. -1 in the data. |
| 0x3c | capacity | s32 | The club's Finances & Info screen (0x4612e6). |
| 0x40 | seating_capacity | s32 | The same screen: "all seater" when it equals capacity, else the seated number. |
| 0x44 | expansion_capacity | s32 | The stadium growth at the end of a season (0x59cfa0). |
| 0x4c | retractable_roof | u8 | Finances & Info: "with retractable roof" when not 0 (0x461338). |
| 0x4d | under_soil_heating | u8 | Finances & Info: "with under-soil heating" when not 0. |

The existing field `stadium_48` is the nearby stadium: League::draw_team_order (0x687151) keeps two clubs whose
stadiums point at each other from playing at home on the same day (Villa Park points at St Andrews). The field keeps
its name within version 1; the note of `stadium_names_1` says so.

## city (56 bytes)

| Offset | Field | Type | Evidence |
|---|---|---|---|
| 0x1e | name_gender | s8 | As the stadium's. -1 in the data. |
| 0x23 | latitude | f64 | Distances 0x53fd40, 0x53fe50, 0x5dbbd0. Manchester 53.484. |
| 0x2b | longitude | f64 | As above. Manchester -2.255. |
| 0x33 | attraction | u8 | 0 to 20, the job interest of staff (0x844780, 0x846920). |
| 0x34 | weather_region | s32 | A row of the table of weather.cfg (0x923010), not a link; the Next Match weather lines come from it. |

## official (43 bytes)

| Offset | Field | Type | Evidence |
|---|---|---|---|
| 0x0c | date_of_birth | date | 0x79cee0 retires officials from 41 (1 in 3 a year) and all at 46; 0x79c5c0 gives a new official a 1960s date. |
| 0x1e | current_ability | s16 | MATCH_OFFICIAL::init 0x6e9470; range 1 to 200 in 0x79caa0. |
| 0x20 | potential_ability | s16 | Range 1 to 200 in 0x79caa0, raised to current_ability. |
| 0x22 | reputation | s16 | The leagues pick officials by refereeing x 50 plus it (0x79d480, 0x79d4e0). |
| 0x24 | allowing_flow | s8 | judge_tackle 0x6e9820: a 1 in (50 - value) chance to play on. |
| 0x25 | discipline | s8 | Card severity 0x6e9aea, 0x6eab80. The Official Stats screen (0x79b6f3) shows it as Harshness: Harsh from 19, Strict from 13, Fair from 6, else Lenient. |
| 0x28 | refereeing | s8 | A 1 in (value + 15) chance to miss a foul (0x6e9540, 0x6e9820). |
| 0x29 | running_line | s8 | A 1 in (value + 25) chance to miss an offside (0x6ea7e4). |

Left unknown: 0x14 (2 bytes, only copied by 0x79c530), 0x26 and 0x2a (only filled by 0x79caa0 and 0x79c5c0), 0x27
(0x6e9a4b makes the referee harsher when a side's fouls pass value + 5; the meaning is not clear enough for a name).

## Screen checks

From the saved test game start.sav (Arsenal, 14.7.01), classic mode, with the steps of `tests/fixtures/fixtures.py
play`. The values were read from the data through the named records.

| Screen | Shows | Data |
|---|---|---|
| Henry > History | 2000/01 Arsenal 35 apps, 17 goals | year 2000, apps 35, goals 17 |
| Upson > History | 2000/01 Crystal Palace Loan 7, Nottm Forest Loan 1 | on_loan 255, apps 7 and 1; Arsenal row on_loan 0 |
| Premier Division History | 2002 Arsenal, Liverpool | year 2002, clubs Arsenal, Liverpool |
| Arsenal > Finances & Info | Highbury, 38420 all seater with under-soil heating | capacity 38420, seating_capacity 38420, under_soil_heating 255, retractable_roof 0 |
| Premier Division > Referee Stats | Elleray, Durkin, Furnandiz Strict; Alcock, Wiley, Gallagher Fair | discipline 13, 13, 14; 12, 6, 8 |
| UEFA Coefficients 2001/2 | Spain 59.60, Italy 55.93, Germany 46.40, France 42.73, England 41.46 | sum of uefa_coefficients 0 to 4: 59.60, 55.93, 46.40, 42.73, 41.455 |
| Arsenal squad | Luzhny, Touré, Kanu violet (non-EU); Henry, Vieira not | eu_membership of their nations 1, 1, 1; France 2 |
| European Goalkeeper of the Year (awards) | No awards have been made | staff_comp_history is not shown |

No screen shows sub_region, the languages, state_of_development, game_importance, league_standard, the club and staff
counts, reputation, the FIFA points, the city fields, expansion_capacity, name_gender or the official's other values
as a number. Their names rest on the code readers above and the data.
