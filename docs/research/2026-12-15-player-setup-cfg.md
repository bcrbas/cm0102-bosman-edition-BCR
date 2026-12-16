# Where a database keeps injuries, international retirement, loans and future transfers

Bosman Editor slice G2. Addresses of cm0102.exe 3.9.68, read in the disassembly.

## Result

No `.dat` table holds injuries at the start, loans or agreed future transfers. The database keeps them, with international retirement, in the text file `player_setup.cfg`, which the game reads at a new game. International retirement has a second place: it only sets a disliked club, and `staff.dat` holds the same slots (`staff_file.preferences_clubs` 3 to 5). `schema.json` describes the file under the top-level key `text_files`, `player_setup.cfg` (growth within schema version 1, `tools/schema/make_schema.c`; `tests/schema/version_check.py` lets that object, its line types and its injury lists grow).

| Value | Line type | What the game does at a new game |
|---|---|---|
| Injury at the start | `INJURY` | Injury::add_injury 0x62d250 for the player; length from the injury type's base days plus a random part |
| International retirement | `INT_RETIREMENT` | 0x7a4a30 calls 0x547e70, which makes the player's national side a disliked club of his preferences row (slots +0x10, +0x14, +0x18, a random one when all are full). Nothing happens with no preferences row or when he is a favourite staff of the side; a side among his favourite clubs is only cleared there. No nation: error box 0x53b3d0 |
| Loan | `LOAN` | TRANSFER_MANAGER::add_config_loan 0x8bf400 signs a loan contract when start <= game date <= end |
| Agreed future transfer | `FUTURE_TRANSFER` | 0x8bf060 makes the bid and contract, then add_future_transfer 0x8cb9a0 dates it |

## How the game reads the file

- `player_setup_cfg_load` 0x7a30c0 opens `CM3_DATA player_setup.cfg` and calls `player_setup_apply_line` 0x7a3a10 for each line to the end of the file. The line count that the file's header names is not read.
- The game calls the load several times with a mask of types (0x7a3a8e skips other types): the bans and RETIREMENT before the days before the start (0x5cc86f..0x5cc89d), INJURY, LOAN, FUTURE_TRANSFER and the flags on the start date (0x5ccc97), INT_RETIREMENT in the NationalTeams constructor (0x76a5fe), COLOURBLIND and GERMAN at the front end (0x81b9dd, 0x81b9e8). The command line switch `-verifyplcfg` runs every type in report mode with boxes (0x828344).
- The line reader 0x90cba0 skips leading space, tab and CR, and blank lines. A `#` skips to the end of the physical line without ending the line. The byte 0xff ends the file.
- The field reader 0x7a5090 takes the text between two `"` and skips one byte after the closing quote.
- Keywords: `player_setup_type_from_name` 0x7a3140 compares with strncmp of 100 bytes (exact case). INJURY 1, MANAGER_CONF 2, INT_RETIREMENT 4, FUTURE_TRANSFER 8, LOAN 0x10, ARSE 0x20, AWOL 0x40, GERMAN 0x80, DRUGS and NANDROLONE 0x100, RETIREMENT 0x200, COLOURBLIND 0x400, FALSE_PASSPORT 0x800, MISCONDUCT 0x1000, PRESET_TACTICS 0x2000, others 0.
- The person (0x7a50f0): first, common and second name, 26 bytes each, case counts, an empty field matches any name. A club name (51 bytes, `club.name` exactly as the database holds it) limits the search to that club's squad and manager. An empty club searches every staff row. The first match wins.
- Dates: day, month, year as numbers. A year of 0 to 9 is 2000 to 2009, 10 to 99 is 1910 to 1999. RETIREMENT (0x7a4838), LOAN and FUTURE_TRANSFER take 1980 to 2010 (LOAN start 0x7a4f5c..0x7a4f6a, end 0x7a4f97..0x7a4fa3; FUTURE_TRANSFER 0x7a4cac..0x7a4cb6). The rule option `far_future_transfers` lifts the last year of FUTURE_TRANSFER, and in a game that starts after 2001 `src/recomp_rt/win/player_setup.c` moves the years of a database's own file.
- A database folder may hold its own `player_setup.cfg` (`files.c` data_dir_swap). Without one the game reads its own `Data/player_setup.cfg`.

## Injury names

`player_setup_injury_from_name` 0x7a32e0 compares each name of its list with strncmp and a length shorter than most names (often 10). So the first name in the list that shares those first letters wins. 69 names give their own injury. Seven do not: DAMAGED_KNEE_CART gives 24, GASHED_LEG_2 19, BROKEN_LEG_2 21, GASHED_HEAD 54, DISLOCATED_JAW 59, BROKEN_CHEEKBONE and BROKEN_JAW 69. Other names can match the first letters of a list name too (CUT_HEAD gives 47, the length of CUT_HAND is 5). A name that matches none gives 75 (0x7a39fd), for example FRACTURED_SKULL, which the 3.9.68 file uses. `schema.json` lists the 69 names as `injuries` and the 7 as `injury_aliases`. `tools/research/player_setup_injuries.py <cm0102.exe> --check packaging/schema.json` reads the list from the code and checks the schema against it.

## No other place

The starting injuries of Injury::init_records 0x62cf70 are random: about one player in a hundred (random(100) at 0x62d09e) gets a random injury, and the routine reads only the player data link of each staff row (+0x61). No other code found sets an injury, a loan or a future transfer at a new game from a `.dat` table. For international retirement the disliked club slots of `staff.dat` give the same state (proof below).

## Proof

Six new games of 2001/02 (the smoke run's steps, Arsenal, seed 1), each with a Custom database of the 3.9.68 `.dat` files and the game's own `player_setup.cfg`. The base game adds nothing, four games add one line each, and the sixth changes one value of `staff.dat`. Each game saved one day after the first news screen. 
| Line added | Read in the save | Base game | Edited game |
|---|---|---|---|
| `"INJURY" "Thierry" "" "Henry" "Arsenal" "BROKEN_LEG_1"` | injury.dat, record of his staff id, current injury +0xe | -1 (fit) | 275 (an index in the injury list: he is injured) |
| `"INT_RETIREMENT" "Patrick" "" "Vieira" "Arsenal"` | Preferences.dat, his row, clubs 0 to 5 | all -1 | France in slot 3 |
| `"LOAN" "Jermaine" "" "Pennant" "Arsenal" "Watford" 01 07 2001 30 06 2002` | contract.dat, his contracts | Arsenal, type 2 | also Watford, type 6, 1 July 2001 to 30 June 2002 |
| `"FUTURE_TRANSFER" "Sol" "" "Campbell" "Arsenal" "Chelsea" 01 01 2002 5000000 40000 3` | transfer.dat, offers | no offer of Chelsea for him | first offer: Chelsea, Campbell, fee 5,000,000, state 19 (add_future_transfer 0x8cb9a0) |
| none; `staff.dat`: France's national side in Vieira's `preferences_clubs[3]` | Preferences.dat, his row | all -1 | France in slot 3, as with the INT_RETIREMENT line |

