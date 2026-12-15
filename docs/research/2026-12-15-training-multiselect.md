# Training screen: move several players at once (issue 210)

Date: 2026-12-15. Source: `clean-3968/cm0102.exe`, read with capstone. Code: `src/recomp_rt/win/training_multi.c`. Test: `tests/smoke/training_multi_run.py`.

## How the original moves a player

- The screen is built by 0x8b5a10 (`training_screens_draw`) and its input is 0x8b83f0 (`training_screens_handle_event`, cdecl, s16 widget).
- A name is a widget with id 12 and flags 0x46. Its data (+0x48) is the staff record. A row is the schedule cell, an optional status icon cell and the name with seven cells after it.
- A schedule tab is a widget with id 1. Its data is the schedule number.
- A player moves by a drag: press on a name, release on a tab. The input gets the widget of the press. The widget under the release is the s16 at +0x7e of the press widget. A click has the same widget in both. The code is at 0x8b8f4d (same widget: open the profile) and 0x8b8f7a to 0x8b8fb5 (a tab: `0x8b0dc0(session, player, group)`).
- 0x8b0dc0 looks for the player in the 50 entries of five bytes of the edit session (player dword, group byte) and sets the group and the changed flag at +0x802. 0x8b0b40 (Ok) copies every entry to the training manager with 0x8b2250.
- Each build of the screen takes two numbers from `utils_random` 0x90cfc0 (the pool pointer 0xde1f60 moves by 8). So a move by one drag per player takes 2 numbers per player.

## What the runtime adds

- Shift click: the range from the last chosen name. Cmd or ctrl click: add or remove a name. Select all: a button of its own between the View and Coaches buttons (classic 375 to 500, 125 to 145, the area create scales it), the id 0x5a.
- A drag that starts on a selected name and ends on a tab calls 0x8b0dc0 for every other selected player and takes the random numbers of the builds that the single drags would have made (2 for each), then the original moves the dragged player.
- A click that only changes the selection builds the screen again and gives back the random pool words (0xde1f60, 0xde1f5c, 0xad6c30). Without it a selection would change the game.
- Result: the save after the multi drag equals the save after single drags, except `transfer.dat` (heap addresses, the build count differs; Q152 LAYOUT_PARTS).

## Same game as one by one (checked byte for byte, transfer.dat included)

- A selection click must not build the screen again. A build moves the game's heap blocks, and `transfer.dat` holds pointers to them. The runtime paints the rows yellow in place (the colours of the build are kept) and returns 0, so the screen loop only redraws (0x7fd4fe).
- A drag of a selection moves one player at each call of the input (0x8b0dc0, the call of 0x8b8fb5), and each call returns -0xb, so every move has its own build of the screen, as a drag of each player has.
- The test (tests/smoke/training_multi_run.py) allows no difference in any part.
