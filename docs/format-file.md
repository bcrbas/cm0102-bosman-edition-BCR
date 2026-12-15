# The format file

A database folder can hold a format file, `formats.tsv`. It gives competition formats that replace the rules table rows of their competitions. Bosman Editor writes the file (Q672). The game reads it in a new game on that database. This page is the contract between the two. The reader is `src/recomp_rt/win/season_rules.c` (`season_rules_formats_apply`) and `season_formats.c`. The test is ctest `season_rules` (`tests/seasons/test_season_rules.c`, `format_checks`).

## Where the game looks

The game reads `formats.tsv` from the folder of the data that a new game loads:

- a folder of `Databases` in the save folder (the Database choice on Setup Game, `database = folder:<name>`): the folder that holds the 20 `.dat` files
- the folders `Data-3.9.60` and `Data-3.9.65` of the game folder for those databases
- the game's own `Data` folder for the 3.9.68 data
- the folder of the test switch `RECOMP_DATA_DIR`

Write the name in lower case: on Linux the game finds no other spelling. With no file the game plays the same game as before, decision for decision (the same-save check).

## The text

UTF-8 text with tabs, one row a line. A line may end in `\r\n`. The last line must end in a line break.

- Line 1: `#bosman-formats`, a tab, the format version `1`, a tab, the number of rows.
- Line 2: the 30 column names of the rules table, in its order: `id season nation comp_file comp tier name clubs up down subs_used bench playoffs split format clubs_text up_text down_text subs_used_text bench_text playoffs_text split_text format_text real_season foreign work_permit registration windows notes sources`.
- Then the rows. Each row has exactly 30 fields. A field holds no tab and no line break.

Each field has the meaning and the limits of the same column of the rules table (`tools/seasons/make_rules.py` gives them in its docstring):

- `id`: not empty, and no two rows of the file have one id. It need not match an id of the rules table.
- `season`: the start year of the season, 2001 to 2099 (2003 for 2003/04).
- `tier`: a number, or `cup`, `super_cup`, `state_1`, `international`, `national_teams`, `world`, `nation`, `na`.
- `clubs`, `up`, `down`, `subs_used`, `bench`: a number from 0 to 100000, or `na`, `unknown`, `not_held`, `see_each`, `as_cl`, `text`.
- The other columns are text. The readers of the rules table read some of them (`playoffs`, `split`, `format` and their `_text` columns, `real_season`), so they must hold what a rules table row of that competition holds.

The file is at most 4 MB.

## Which competition a row replaces

A row names its competition by `comp_file`, as a rules table row does:

- one file of the original's class without `.cpp`, such as `eng_prm`, or two or more with `;`, such as `wc_oceania_league;wc_europe_league`
- `new` for a competition with no class in the original: then `nation` and `comp` name it, as in the rules table (`Brazil` and `Copa do Nordeste`)

`comp_file` `na` (the rules of a nation, such as the transfer windows) is not allowed. Every file that a row names must be a competition of the rules table. The file cannot create a competition.

## What the game does with it (Q673)

Let Y be the start year of the game: the season of the database, or the later season that the Custom tile starts. For each competition that the file names:

1. The rules table rows of that competition with a season of Y or later make way for the rows of the file. The rows of earlier seasons stay.
2. A row of the file with a season of Y or later counts from its season.
3. A row of the file with a season before Y counts from Y, when it is the latest row of its competition at or before Y. Any earlier row is left out. So one file fits a database of any year.
4. After the last row, the after-table rule holds: the last row stays.

Two rows of one competition and one season are both kept, in the order of the file, as the rules table keeps the rows of a stage.

A competition with no row of the file at Y (its first row is later) keeps no row from Y until that row. The game then uses the rules table row of the season before Y. Bosman Editor always writes a row for Y.

The changes reach a game as the rules table does: with changing rules on, at each season change. With changing rules off the game keeps the rules of its start season, which the file can also change.

## When the game refuses the file

The game refuses the whole file and plays the rules table alone, with a line in its log (`recomp: format file <path> refused, line <n>: <reason>`), when:

- line 1 or line 2 is wrong, a row does not have 30 fields, the number of rows is not that of line 1, or a value breaks a limit above
- an id is in two rows
- a row has `comp_file` `na`, or names no competition, or names a file that the rules table lacks
- a rules table row of Y or later holds a competition of the file and also one that the file does not name (`wc_oceania_league;wc_europe_league` when the file names only `wc_oceania_league`). A row of the file must name every file of the rows it replaces.
- the file holds a NUL byte or is larger than 4 MB

G4 adds a message for the player at the new game and the shape checks of `tools/seasons/make_format_table.py` in C. Until then a file that the game accepts can still hold a format that the game cannot play.

## The save

A game made with a format file keeps the file's text and Y in the save part `bosman_formats.dat` (format in `season_formats.c`). A loaded game takes its formats from that part, never from the folder, so a change to the file does not change a game that runs. A save that holds no such part loads with the rules table alone. A damaged part, or a part whose file this version of the game refuses, stops the load with a message box.
