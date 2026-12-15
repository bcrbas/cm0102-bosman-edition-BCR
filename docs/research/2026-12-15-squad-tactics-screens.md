# Squad and tactics screens: hand pick, selection store and hooks

Date: 2026-12-15. Research for two features: saved teams (67) and picking the team on the tactics screen (66). Source: `clean-3968/cm0102.exe` (3.9.68), read with capstone. All addresses are in the original. "Inference" marks a point that the code does not show directly. It builds on `2026-10-15-assistant-pick-inventory.md`, `2026-10-15-squad-dropdown-inventory.md` and `2026-10-16-tactics-inventory.md`.

The store object is `[0xde1d08]` (the Tactics object, ECX of every call below). "Club" is the club record pointer. "Team" is the team index (0 = first team).

## Summary

- A hand pick on the squad screen changes only the 20 selection slots of one record and drops the Clear Squad undo entry. It does not touch the captain, the playmakers, the set piece takers or the penalty order. It sets no flag. It calls no allocator and draws no random number.
- The tactics screen never writes the selection slots outside a match. Its list and pitch read the store live. Its drags swap formation positions in the screen's working tactic (+0xE44), not players. Its OK button writes the captain, set piece takers, playmakers and penalty order back from copies that it took when it opened.
- The selection record is 0x91 bytes and is in the save (`tactics.dat`). The undo entries are not in the save.
- A load equals a hand pick when it writes the same 20 slots with the same calls, drops the undo entry, leaves the other record fields alone and returns -0xb.

## 1. Hand pick on the squad screen

### Widgets (builder 0x456900)

The selection column exists only when `0x600c90(club, 0, 1)` is true (the current human controls the club, 0x45aea6) and view bit 0x800 (Penalty Takers) is off (0x45aeba). Each player row gets one cell, made with `Display::add_item` 0x55f990:

| Case | Call | Flags | Id | Data | Text |
|---|---|---|---|---|---|
| Player is in a slot (`0x8972c0` find_selection_slot, 0x45af13) | 0x45afbd | 0x46 | 0xa | slot 0..19 | position abbreviation of the active tactic for slots 0..10 (0x5fbd00, 0x5b2ae0, 0x5b7810), "SB n" for slots 11..19 (0x45af63) |
| Player is in no slot | 0x45afbd (via 0x45aff6) | 6 | 0xb | staff record | empty (0xad9c64) |

Inference: flag 0x40 makes the 0xa cell draggable. Name cells are id 0x7d7 or 0x7dc with the staff record as data (call 0x45ba84, earlier inventory). In the Penalty Takers view the column holds squad number cells, ids 0x23 and 0x24, which write the human manager's squad numbers (0x601200, 0x6016e0, 0x601560), not the selection.

### Handlers (input 0x4671f0, squad tab case 0x467cd3)

The source widget is the input argument (ESI). The drop target comes from `ScreenManager::get_widget_drop_target` 0x468bd0. Id and data come from 0x468b40 and 0x468b90. Every branch ends with EDI = 0xfffffff5 (-0xb) and the common exit 0x4687db.

| Action | Test | Calls, in order |
|---|---|---|
| Remove a player | id 0xa dropped on an id 0xa with the same slot (0x4682b9..0x4682e4) | `0x8968f0`(club, slot, team) get, then if a player is there `0x896e90`(club, slot, team) clear_selection_slot (0x468311) |
| Swap two slots | id 0xa dropped on another id 0xa (0x468320) | `0x8968f0` on both slots, then if either is filled `0x8973e0`(club, slot_a, slot_b, team) swap_selection_slots (0x468362) |
| Put a player in a slot | id 0xa dropped on id 0x7d7, 0x7dc or 0xb (0x46843e..0x4684f1) | `0x8968f0`(club, slot, team). If the slot holds another player: `0x896c60`(club, staff, team, 0) remove_player_from_selection (0x4684e2), then `0x896a90`(club, slot, staff, team) set_selected_player (0x4684f1) |
| Add a player | click on id 0xb (0x4685a2) | `0x5fbd00(0)` active tactic of the current human, `0x5b31b0`(order, 11) slots in position order (GK first). First empty slot in that order for 0..10, then 11..19 (0x4685e2..0x468609). Then `0x896c60`(club, staff, team, 0) and `0x896a90`(club, slot, staff, team) (0x468664, 0x468683). Nothing when all 20 are full |

Inference: a plain click on an 0xa cell reports the cell itself as drop target, so a click removes the player.

The previous occupant of a slot is overwritten, not moved. The new player's old slot becomes empty (-1) through 0x896c60.

### What each store call writes

| Call | Writes | Undo entry |
|---|---|---|
| `0x896a90` set_selected_player | record +2 + slot*4 = staff id (`[staff]`, 0x896b98) | dropped for this club and team (0x896b9c..0x896bde) |
| `0x896e90` clear_selection_slot | slot = -1 | dropped (0x896f28..0x896f57) |
| `0x8973e0` swap_selection_slots | swaps two slots (0x90ba90, 0x89749f) | dropped (0x8974a4..0x8974d6) |
| `0x896c60` remove_player_from_selection | every slot that holds the staff id = -1 (0x896d5b..0x896d82). With arg 4 = 0 (the squad screen passes 0, 0x4684dd and 0x46865f) it skips the playmakers (0x897ee0) and set piece takers (0x897bb0) | dropped (0x896e39..0x896e72) |
| `0x8968f0` get_selected_player (a read) | sets a slot to -1 when the player has no player data (+0x61 = 0, 0x8969b1) or, for a national team, plays for another nation (0x8969fe) | none |

Captain: no call in the hand pick path touches record +0x52. When the captain leaves the slots, his staff id stays. `0x897590` find_captain_slot then finds no slot. Set piece takers (+0x5e) and playmakers (+0x56) are staff ids and also stay. The penalty order (+0x86) holds slot numbers, so a new player in a slot takes that slot's place in the order.

No flag: the handlers write no "changed" or "team sheet confirmed" field. They only return -0xb.

Heap and random numbers: the store functions call only 0x8982b0, 0x600a50, 0x5409b0, 0x53b900, 0x775790 and 0x90ba90, plus the error box on a bad argument. None allocates or calls 0x90cfc0. The input frame builds two 0x625-byte stack blocks (0x46722c, constructor 0x453c30, which only runs Date::Date 0x54a110). Inference: no heap use. The rebuild after -0xb runs `TRAINING_MANAGER::update_player_training` 0x8b1750 for each row (0x45ae98). It runs on every rebuild, for a hand pick and for a load. Inference: it only catches up to the current week, so the number of rebuilds does not change its result.

### Holiday restore (an existing "load")

`menubar_handle_command` 0x7615d0, on return from holiday with holiday option 3 (0x762607): `0x5fed50` gets a saved line-up (human manager record +0x9b28, 16 entries of 8 bytes, first dword the staff id), `0x896fe0(club, 0, 0, 0)` clears without undo (0x762630), then `0x896a90` for each of 16 entries whose player is still at the club (staff +0x39 = club, 0x762656) (0x76266a). It does not set the captain. 0x6e2204 in the pick core also reads this line-up.

## 2. The tactics screen

Builder 0x899ea0. Input `tactics_screen_handle_event` 0x89f710 (cdecl, s16 widget). The Tactics_Screen object is screen param 0 (0x89f748). If param 0 is 0 the input allocates 0xc4e2 bytes and constructs it (0x89f75b, 0x8a7440). Normally `tactics_screen_open` 0x899a50 does that.

### Object fields used here

| Offset | Meaning | Evidence |
|---|---|---|
| +0 | club | 0x8a8194 |
| +4 | match pointer, 0 outside a match | 0x8ab56b, 0x8a8259 |
| +8 | team index | 0x8a817f |
| +0x10 | match record index, -1 for the live club | 0x8ab4b5 |
| +0xdec | pointer to the human manager's active tactic slot | 0x8a7a16, 0x8a80f7 |
| +0xe40 | read-only flag | 0x8a7daf, 0x89a197 |
| +0xe44 | working tactic block (0x18e3 bytes) | 0x8a80e9 |
| +0x2735 | 20 team rows of 0x1be bytes (match player records) | 0x8ab5ae |
| +0x4a20 | captain staff id | 0x8a7ba8, 0x8a8174 |
| +0x4a24 | 2 playmakers | 0x8a7c4f, 0x8a8226 |
| +0x4a2c | 5 x 2 set piece takers | 0x8a7bd9, 0x8a81a9 |
| +0x4a54 | 11 penalty order slots | 0x8a7c05, 0x8a81f3 |
| +0x4a5f | "changed" flag | 0x8a226b, 0x8a2973 |
| +0x4a63 | undo copy of +0xe44.. (0x3c1f bytes) | 0x8a2244 |

### What it shows

- List: 20 rows, one per selection slot (loop to 0x14 at 0x89e3f7). Outside a match `get_slot_player` 0x8ab480 calls `0x8968f0`(club, row, team) (0x8ab5f2), so the list reads the store live. Only selected players appear. There is no list of unselected squad players on this screen.
- Row cells: number (0x8aa200), a position cell id 0x19 with data = row, flags 0x42 (draggable) or 1 when read-only (0x89ced1..0x89cf09), the instructions button id 0x16 (0x89cf54), the name id 0x7d7 with flags 1 (0x89e3eb), status and the view column.
- `get_slot_pitch_position` 0x8aa9d0: outside a match row 0..10 is on the pitch at formation slot = row (0x8aaa77..0x8aaa86). Rows 11..19 are substitutes and get plain text, no id 0x19 (0x89ce90).
- Pitch, position view (+0x2727 = 1): a pitch area widget id 0x1c (0x89e4ec, 0x89e55a). For each formation slot a shirt id 0x1d (flags 0x246, draggable, data = slot, 0x89ea37..0x89ea87), a second shirt id 0x1e (0x89ea93) and the player name with no id (0x8aa550, 0x89ebb3). The same ids appear for the other views (0x89f198, 0x89f4ad).

### What a drag does today

- Id 0x19 on id 0x19 (list, 0x8a1c60..0x8a1d33): `Tactics_Screen::swap_slots` 0x8ab7e0(row_a, row_b, 0). Outside a match it accepts rows 0..10 only (0x8ab9a1). It copies +0xe44 to the undo +0x4a63, sets +0xc4de, calls `Formation::swap_slots` 0x5b2f30 on the working tactic and sets +0x4a5f (0x8ab9b3..0x8ab9e6). In a match it makes a substitution (0x8ac100).
- Id 0x1d dropped on id 0x1c (pitch, 0x8a1fe5..0x8a24b3): in the position view it finds the nearest position. If another slot holds it, `Formation::swap_slots` (0x8a2266), else `Formation::set_slot_position` 0x5b2ba0 (0x8a22fa). In the other views it swaps or sets zone coordinates (0x8a9d70, 0x8a9e90).
- `Formation::swap_slots` 0x5b2f30 exchanges the two slots' position masks (+0x12d), second masks (+0x14e) and grid coordinates (+0x194..).

So every drag moves positions in the working tactic. The players stay in their selection slots. There is no player swap on this screen outside a match. Inference: the visible effect is that two players change places on the pitch.

### Where it writes

- No call to 0x896a90, 0x896e90, 0x8973e0, 0x896c60 or 0x896fe0 exists in 0x89f710 or 0x8a80d0 (call scan of the whole exe).
- OK (id 0x21, 0x8a2a82) and the confirmed exit (command 0x32, 0x8a0008) call `apply_changes` 0x8a80d0: copy +0xe44 to the manager's slot (+0xdec, 0x8a8106), the view settings, `set_captain` 0x897880 from +0x4a20 (0x8a819f), `set_set_piece_taker` 0x897bb0 x10 (0x8a81d0), `set_shootout_taker_slot` 0x898150 x11 (0x8a8213), `set_playmaker` 0x897ee0 x2 (0x8a8246). In a match it also applies substitutions.
- Cancel (id 0x20, 0x8a2965) asks "Changes Made" when +0x4a5f is set and then frees without apply (command 0x31, 0x89ff70). Both return -9 (0xfffffff7).
- The constructor reads these copies once (0x8a7ba3 captain, 0x8a7bd4 set pieces, 0x8a7c1e penalty order, 0x8a7c43 playmakers).
- In a match, before apply, `auto_select_captain` 0x8a84a0 runs when the captain is not on the pitch (0x8a0074). It does nothing outside a match (0x8a84c4).
- "Penalty Takers" in the Tactics menu is id 0x22 (0x89a2d5). Its handler opens the club squad screen on top (0x453d60, 0x8a030f) and returns -4. Inference: this is the only route from the tactics screen to a hand pick today.

## 3. The selection record

`get_club_tactics_index` 0x8982b0(club, team): for team 0, or a club that no human runs, the index is the club id (club +0, 0x8983e0). A human club with team != 0 gets a private row after the club rows: `[0xae235c] + ([0xae2364] - manager id) - 1`, or +0xf for a national team (0x89835f, 0x898349). A club for which `0x5409b0` is true gives -1 (0x8982f5).

Record address: `[store + 0x601] + index * 0x91`. The count is at store +0x605.

| Offset | Size | Field | Evidence |
|---|---|---|---|
| +0x00 | 2 | tactic index of the club team | 0x896862 |
| +0x02 | 20 x 4 | slots, staff id or -1. 0..10 the eleven, 11..19 substitutes | 0x896b98 |
| +0x52 | 4 | captain staff id | 0x8977ed, 0x897750 |
| +0x56 | 2 x 4 | playmakers 1 and 2 | 0x897e44, 0x897f7d |
| +0x5e | 5 x 2 x 4 | set piece takers, role*2 + choice | 0x897a47, 0x897c6e |
| +0x86 | 11 x 1 | penalty order, slot numbers | 0x8980c2, 0x8981f1 |

The save writes all records: `write_to_save` 0x8995d0 writes the count +0x605 (0x899874) and `count * 0x91` bytes from +0x601 (0x8998c7) into `tactics.dat`.

A hand pick on the squad screen changes only +0x02..+0x51 of the record, and the undo entry (section 4). Through 0x8968f0 a read can also set a slot to -1 (section 1).

## 4. The Clear Squad undo copy

`0x896fe0`(club, team, use_undo, restore), store object:

- Entry: store +0x30 + h*0x5c, h = `[0xae2364] - [current human staff] - 1`, 0..15 (0x8970b5..0x8970cd). The current human is `[0xb74c26 + s16[0xb77c7a]*0x300]` (0x897093).
- Entry layout: +0 club (store +0x30), +4 team (+0x34), +8 in use (+0x38), +0xc the 20 slots (+0x3c, 0x50 bytes) (0x8970e3..0x897112). Count byte at store +0x5f0 (0x8970da).
- (club, team, 1, 0): copy the slots into the entry, then set all 20 slots to -1 (0x897114..0x897133). (club, team, 0, 0): only the clear. (club, team, 1, 1): copy back when club and team match, then free the entry (0x8971a8..0x8971db). (club, team, 0, 1): free every entry of this club and team (0x8971f4..0x89722d).
- Only the slots are saved. The captain and the other fields are not.
- `0x897250`(club, team) is true when the current human's entry is in use for this club and team. It decides between "Clear Squad" and "Undo Clear" (0x458a58).
- The undo entries are not in the save: `write_to_save` writes store +4/+0 (statistics), +8 (10 dwords, to +0x2f), +0x5f1/+0x5f5, +0x5f9/+0x5fd and the records (0x89969e..0x8999aa). Nothing from +0x30 to +0x5f0.

Every slot write of a hand pick (0x896a90, 0x896e90, 0x8973e0, 0x896c60) frees the entry of that club and team. A hand pick therefore always ends with no undo entry. A load that calls `0x896fe0(club, team, 1, 0)` and then 0x896a90 also ends with none, because the first 0x896a90 frees it. To match a hand pick, call `0x896fe0(club, team, 0, 1)` and `(club, team, 0, 0)`, then 0x896a90 per filled slot, as `src/recomp_rt/win/picker.c` `store()` does. Note: the inference in the squad drop-down inventory that a pick "gets Undo Clear for free" does not hold, because of the drop in 0x896a90.

## 5. Hook points

### Squad screen

- Button: `assistant.c` already wraps 0x8040a0 at the Clear Squad site (0x458ad0) and builds a popup (area 0x55fba0, items 0x55f990). A "Load team" item, or one item per saved team, fits in that popup with a new id and data = team number. The popup exists only when the human controls the club (0x458a37) and is not in the Penalty Takers view.
- Input: `assistant.c` already wraps 0x4671f0 (`squad_input`). Catch the new id there, write the store, and return `0xfffffff5`. The main loop builds the screen again (0x7fd3a9) and the column shows the new slots.
- Skipping the original input for the new id skips only stack work (section 1).

### Tactics screen

- Menu: the "Tactics" button is 0x8040a0 at 0x89a20f. Its popup area is 0x55fba0 at 0x89a244 (owner = the button). Items follow: "Team Instructions" id 1 (0x89a2a7), "Penalty Takers" id 0x22 (0x89a308), "Set To Default" with a submenu (0x89a369). Inference: wrap 0x55fba0 at site 0x89a244 to keep the popup area, then add items in the existing `tactics_build` wrap (`columns.c`, `RT_WRAP(00899ea0)`) after `o_00899ea0`. The menu exists only when +0xe40 is 0 (0x89a197).
- Input: wrap 0x89f710. Catch the new id before the original, because unknown ids fall through to `menubar_handle_command` 0x7615d0 and 0x7643d0 and then return 0 (0x8a2bd7..0x8a2c39). Return `0xfffffff5`, as the original does after a change (0x8a2926).
- Act only when the Tactics_Screen (param 0) has +4 = 0, +0x10 = -1 and +0xe40 = 0. In a match the rows come from the match records (0x8ab4b5, 0x8ab56b), not the store.
- The rebuild reads the store live, so the new XI shows with no change to the screen object.

## 6. Where a load can differ from a hand pick

1. Captain on the tactics screen. OK writes +0x4a20 back with `set_captain` (0x8a819f). If a load on the tactics screen sets the captain in the store only, OK puts the old captain back. Set the screen copy +0x4a20 as well, or leave the captain alone. On the squad screen no hand pick changes the captain, so a load that sets it does more than a hand pick. Setting the captain by hand is possible on the tactics screen (apply 0x8a819f). Inference: the captain cells are the id 0x1a buttons (0x89d265 onwards).
2. Set piece takers, playmakers and penalty order. A hand pick leaves them. A load must leave them too, or write them through the tactics screen copies (+0x4a24, +0x4a2c, +0x4a54), because OK writes the copies back.
3. Players no longer available. A hand pick can only use players the squad screen lists. A load must skip a saved player who left the club or is not in that list. Inference: the list comes from `build_filtered_sorted_squad_list` 0x4841d0 and the Include Reserves filter. The holiday restore tests staff +0x39 = club (0x762656).
4. Undo entry. Section 4: a load must end with no undo entry for that club and team.
5. Feature 66 drag. Today a drag on the tactics screen swaps formation positions (0x5b2f30 on +0xe44), sets +0x4a5f and is undone by Cancel. A player swap through `0x8973e0` writes the store at once, survives Cancel and keeps the formation unchanged. The penalty order follows slots, so the two kinds of swap give different penalty orders. Inference: player instructions are per formation slot, so they also differ. Use a separate gesture or mode for a player swap and keep the existing drag.
6. Picking on the tactics screen (66). Use the squad screen's call sequences exactly: put = `0x896c60(club, staff, team, 0)` then `0x896a90(club, slot, staff, team)`; remove = `0x896e90`; swap = `0x8973e0`. Then return -0xb. This equals the hand pick on the squad screen.

## 7. Decisions taken in the build

- A click on a player's name on the tactics screen goes to the generic profile link (0x7643d0, call at 0x764b2a). It never reaches the tactics input 0x89f710. So the Pick Player box opens from a click on the number box (id 0x19, data = row), from a click on a shirt on the pitch (id 0x1d dropped on itself or on the pitch area 0x1c with the mouse still within 3 pixels of the press), and from "Pick players..." in the Tactics menu (area made at 0x89a244). A name click still opens the profile.
- A name drag onto another row's name, number box (0x19) or instructions button (0x16, data = row) swaps the two slots with 0x8973e0, the call the squad screen uses.
- A pick from the box uses 0x896c60 then 0x896a90 (the squad screen's own calls). A pick of a player who holds another place swaps the two places with 0x8973e0. "Empty place" uses 0x896e90.
- A saved team keeps the 20 slots and the captain's slot. A load makes the same player captain again with `set_captain` 0x897880 (thiscall on the store: club, staff, team), which only writes record +0x52 (0x897971). On the tactics screen it also writes the screen's copy +0x4a20, which Ok writes back (0x8a819f). When the saved captain is skipped, the captain does not change. Set piece takers, penalty order and playmakers stay as the game has them, as after a hand pick. The record has no vice captain (section 3).
- A load empties the record with 0x896fe0 (0,1) and (0,0), then sets each slot with 0x896a90. A player who has left the club, cannot play the next match or appears twice is skipped. The assistant's own code (picker_fill) fills each empty place with the masks of the active tactic, so the result is the same as a hand pick of the same players.
- The shirt click is off while the game hosts a network game, because the press test reads the local mouse.
- A swap 0x8973e0 renumbers the penalty order (+0x86, slot numbers) in the record. The tactics screen's Ok writes the order back from its copy (+0x4a54, taken at 0x8a7c1e, written at 0x8a81f3), which would undo that. So each swap from the tactics screen makes the same renumbering in the copy. Then a pick on the tactics screen and the same pick on the squad screen give the same record, byte for byte.
- The store calls of a pick or a load run outside zone time (the game heap), as a hand pick. Only the runtime's own work (the box, picker_squad, picker_fill) takes zone memory.
- Measured 15 Dec: any screen that opens and closes changes the later game days, the original's Team Instructions screen (with both options off) included. A run with the Pick Player box or the Save Team box therefore cannot give the same later days as a run with no box. The checks (`same_save_views.py --check teams` and `--check pick`) compare the selection record after one game day across the two routes, and the whole save of each route against itself.
- Six teams a club and team, 64 in the file: the Save Team box lists all teams of the club and team, so each one can be deleted.
- The teams file is `<save>.teams`, written after a successful save through a temporary file and a rename, and read when a game loads. The save file does not change.

## Unknown

- The full layout of the tactic block fields that `Formation::swap_slots` moves beyond +0x194.
- Whether 0x4841d0 is the only filter on which players the squad screen lists.
- What writes the holiday line-up at human manager record +0x9b28.
