# The format file

A database folder can hold a format file, `formats.tsv`. It gives competition formats that replace the rules table rows of their competitions. Bosman Editor writes the file (Q672). The game reads it in a new game on that database. This page is the contract between the two. The reader is `src/recomp_rt/win/season_rules.c` (`season_rules_formats_apply`) and `season_formats.c`. The test is ctest `season_rules` (`tests/seasons/test_season_rules.c`, `format_checks`).

## Versions

Line 1 gives the format version. This page is version 1. Every later version of the game reads every earlier version of the file, and plays it as this page says. A change in what a file means, or in what an earlier game can read, gets a new version number. An earlier game refuses a file of a later version. The checks of a later game (G4) can still refuse at a new game a file that this game accepts. They never stop the load of a save.

## Where the game looks

The game reads `formats.tsv` from the folder of the data that a new game loads:

- a folder of `Databases` in the save folder (the Database choice on Setup Game, `database = folder:<name>`): the folder that holds the 20 `.dat` files
- the folders `Data-3.9.60` and `Data-3.9.65` of the game folder for those databases
- the game's own `Data` folder for the 3.9.68 data
- the folder of the test switch `RECOMP_DATA_DIR`

Write the name in lower case: on Linux the game finds no other spelling. With no file the game plays the same game as before, decision for decision (the same-save check).

## The text

UTF-8 text with tabs, one row a line, with no byte order mark. A line may end in `\r\n`. The last line must end in a line break.

- Line 1: exactly `#bosman-formats`, a tab, `1`, a tab, the number of rows in digits, and nothing more.
- Line 2: the 30 column names of the rules table, in its order: `id season nation comp_file comp tier name clubs up down subs_used bench playoffs split format clubs_text up_text down_text subs_used_text bench_text playoffs_text split_text format_text real_season foreign work_permit registration windows notes sources`.
- Then the rows. Each row has exactly 30 fields. A field holds no tab and no line break.

Each field has the meaning and the limits of the same column of the rules table (`tools/seasons/make_rules.py` gives them in its docstring):

- `id`: not empty, and no two rows of the file have one id. It need not match an id of the rules table.
- `season`: the start year of the season, 2001 to 2099 (2003 for 2003/04).
- `tier`: a number, or `cup`, `super_cup`, `state_1`, `international`, `national_teams`, `world`, `nation`, `na`.
- `clubs`, `up`, `down`, `subs_used`, `bench`: a number from 0 to 100000, or `na`, `unknown`, `not_held`, `see_each`, `as_cl`, `text`.
- The other columns are text. Write in them what a rules table row of that competition holds.

The file is at most 4,194,304 bytes.

## Which competition a row replaces

A row names its competition in `comp_file`:

- one file of the original's class without `.cpp`, such as `eng_prm`, or two or more with `;`, such as `wc_oceania_league;wc_europe_league`
- for a competition with no class in the original (`new` in the rules table), its one key: `new_` and its comp in lower case with `_` for a space (`new_conference_league`), or the key of `new_cup_keys` in `season_rules.c` for the new cups (`new_bra_nordeste`, `new_tur_super`). The game then takes `nation` and `comp` from the rules table, whatever the file holds there. The key of a new cup in `new_cup_keys` never changes. The other keys come from the `comp` text of the rules table, so a release that renames such a competition must first give it a fixed key in `new_cup_keys` (slice 21).

`comp_file` `na` (the rules of a nation, such as the transfer windows) and `new` are not allowed. Every file that a row names must be a competition of the rules table. The file cannot create a competition.

The rows of one competition are the rows with the same files, in any order (`a;b` and `b;a` are one competition).

## What the game does with it (Q673)

Let Y be the start year of the game: the season of the database, or the later season that the Custom tile starts. For each competition that the file names:

1. The rules table rows of that competition with a season of Y or later make way for the rows of the file. The rows of earlier seasons stay.
2. A row of the file with a season of Y or later counts from its season.
3. A row of the file with a season before Y counts from Y, when it is the latest row of its competition at or before Y. Any earlier row is left out. So one file fits a database of any year.
4. After the last row, the after-table rule holds: the last row stays.

Two rows of one competition and one season are both kept, in the order of the file, as the rules table keeps the rows of a stage.

Bosman Editor writes a row of the database's year for each competition, so a row counts from Y. A competition whose first row of the file is after Y keeps no row from Y until that row: the game then uses the rules table row of the season before Y.

The file counts only in a game that reads the rules table: a start year after 2001/02, or changing rules on. A 2001/02 game with changing rules off plays the original's formats, and the log says that the file is not used. The changes reach a game as the rules table does: with changing rules on, at each season change. With changing rules off the game keeps the rules of its start season, which the file can change.

## What version 1 changes and what it does not

The game reads from a row of the file every value that it reads from a rules table row: the counts (`clubs`, `up`, `down`, `subs_used`, `bench`), the names, and the texts that the season code reads at run time.

The structure of a league comes from a table that the build makes from the texts of the rules table (`season_league_table.c`: meetings, halves, zones, play-off places, split, calendar). For a league of the file, the game keeps the structure of the rules table row in force at Y for every season from Y on. A league's class holds a largest count of clubs (`season_size_caps` in `season_size_wraps.c`, from `tools/recomp/league_sizes.py`; the Premier League holds 20). A row with more clubs than that plays the largest count, and the log says so (`recomp: format file: row <id> gives <file> <n> clubs, more than its class holds`). G4 refuses such a row.

So version 1 changes a league's clubs and its promotion and relegation counts, and the league keeps the shape it had at Y, in this game and in every later one. A later version of the file that takes the shape from its texts gets a new version number. Cups and continental competitions keep the forms of their build-time tables.

## When the game refuses the file

At a new game, the game refuses the whole file and plays the rules table alone, with a line in its log (`recomp: format file <path> refused, line <n>: <reason>`), when:

- line 1 or line 2 is wrong, a row does not have 30 fields, the number of rows is not that of line 1, or a value breaks a limit above
- an id is in two rows
- a row has `comp_file` `na` or `new`, names no competition, names a file that the rules table lacks, or names a new competition together with another file
- a rules table row of Y or later holds a competition of the file and also one that the file does not name (`wc_oceania_league;wc_europe_league` when the file names only `wc_oceania_league`). A row of the file must name every file of the rows it replaces.
- the file holds a NUL byte or is larger than 4,194,304 bytes

Whether a file is refused depends on Y and on the rules table of the game, so a check of a file names the start year. G4 adds a message for the player at the new game and the shape checks of `tools/seasons/make_format_table.py` in C. Until then a file that the game accepts can still hold a format that the game cannot play.

## The save

A game made with a format file keeps the file's text and Y in the save part `bosman_formats.dat` (format in `season_formats.c`). A loaded game takes its formats from that part, never from the folder, so a change to the file does not change a game that runs. A save that holds no such part loads with the rules table alone.

A load checks less than a new game, so that a later version of the game still loads the save. It refuses only a damaged part, a part of a later version, or a text with the faults of the first two points above and the forms of `comp_file`. It leaves out a row of a competition that its rules table lacks, and it does not check the rows of two files. The shape checks of G4 never stop a load. A refused part stops the load with a message box.
