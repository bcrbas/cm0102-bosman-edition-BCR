# Names the game needs at load (editor slice G8)

Spec: `2026-12-15-bosman-editor-full-spec.md`, Q687. Bosman Editor slice 3 deleted Southampton from a database, and the next new game showed the box index.cpp 5809. Grimsby Town, Tiverton Town and Frickley Athletic gave no box. This note says which names the game needs, and why the schema lists them as hashes.

## Where the box comes from

`set_key_ids` 0x601a40 (index.cpp, ported in `src/cm3/key_index.c`) runs at every load of a database and of a saved game.

1. It sets 1,282 key ids to -1 (0x601a4a..0x603864).
2. It matches the name at +4 of each row of six tables against fixed chains of names. The compare is `_stricmp` 0x951c50 in the C locale, so only A to Z fold. The loops:
   - colours at 0x60386c
   - nations at 0x60420d (chain FUN_0060d810)
   - club comps and nation comps, without the 127 reserve rows, at 0x604241 (chain FUN_0060efd0)
   - continents at 0x604278
   - staff comps at 0x604347 (chain FUN_006115e0)
   - clubs, national teams included, at 0x604378 (chain FUN_006146b0)
3. Each row stores its number in the key id of the first equal name of each chain. A key id can have more than one name, for example "China" and "China PR".
4. It checks 1,263 key ids (0x6043ac..0x60ba80, `cmp [id], edi` with edi -1). For each one still at -1 it calls 0x60d780 with a label. 0x60d780 pushes 0x16b1 (5809) at 0x60d7c3 and shows the box.

Southampton is the key id 0x9d0260. 0x60aa1b checks it and calls 0x60d780 with the label "SOUTHAMPTON". After the box the load goes on with the key id at -1, and later code that reads it finds no club.

`src/recomp_rt/win/season_load_check.c` reads the same chain of competition names. It refuses a saved season game that has no season part and lacks one of them.

## The other lookups by name

The season code of the Bosman Edition also finds records by name. These include:
- club moves (`season_clubs.c`)
- history rows (`season_history.c`)
- Nations League and international tables (`season_nl.c`, `season_intl.c`, `season_gold_cup.c`, `season_wcq26.c`)
- club records (`season_records.c`)
- B and reserve teams (`season_*_second.c`)
- academy sides (`season_cups_more.c`)
- cup holders (`season_club_cups.c`)

Every one of them skips a name that it does not find, and some write a log line. For example, `season_history.c` has `if (!c) continue;` and `season_clubs.c` counts the club as unmatched. None of them shows a box or stops the game, so a deleted record changes only that rule. The rules table (`rules.tsv`) finds its rows by file, not by name. So the schema lists only the 1,263 names that the load check needs.

## Why hashes

The chains hold the names as addresses into cm0102.exe (`src/cm3/key_ids_table.c`). The port reads the text from the player's own exe (`include/exe_image.h`), because the repo holds no data of the exe. `schema.json` is in the repo and in every download, so it holds no names either. Each name is the first 16 hex digits of SHA-256 of its windows-1252 bytes after A to Z become a to z. An app folds and hashes a row's name the same way and compares.

`make_schema --exe <cm0102.exe>` builds the list from `key_ids_table.c` and the exe, which are the same sources that the game uses. Without the exe, the build writes no `schema.json` and the ctest `schema_file` skips.

## Tests

The ctest `schema_needed` runs `tests/schema/needed_names_check.py`. It:
- reads the checks and the chains from the exe's code with objdump, hashes the names with hashlib, and compares the result with `needed_names`
- checks that Southampton is listed and that the three clubs that slice 3 deleted with no box are not
- reads each shipped data set through the schema and finds a row for every entry

It passes on 3.9.68, 3.9.60, 3.9.65, October 2026 and September 2012. A schema without `needed_names` fails. So do a changed hash, a missing entry and a data set with Southampton renamed.
