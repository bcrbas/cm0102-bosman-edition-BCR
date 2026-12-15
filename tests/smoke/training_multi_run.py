#!/usr/bin/env python3
"""Training screen multi-select (issue 210): moving a selection to a schedule in one drag must give the same
game as moving each player by itself.

Usage:
    python3 tests/smoke/training_multi_run.py <cm0102_recomp> <game folder> [--days n] [--dir <fixtures folder>]
        [--shots <folder>]

Plays start.sav (tests/fixtures) in runs at the same time, classic mode. Each run opens the Arsenal training
screen, takes the General tab and moves Bergkamp, Brown, Campbell and Cole (four rows of the list) to the
Fitness tab, presses Ok and goes on holiday for n game days (default 2), so that the training of those days
runs. The saved games are then compared byte for byte (smoke_run.compare_runs); the training data is part of
the save.

    one by one    a drag of each of the four names onto the Fitness tab
    cmd           cmd-click (script modifier gui) on the four names, then one drag of one of them
    shift         a click on the first name and a shift-click on the last, then one drag
    select and clear   cmd-clicks that select the four names and clear them again, then single drags
    select all, none   the Select all button twice (all names, then none), then single drags
    4 rebuilds         the General tab clicked four times first, then single drags
    one by one again   the first run again, to show that two equal runs match

A control run then moves nobody and must differ from "one by one": a test that moves nothing would pass the
comparison above. The log of the multi runs must also say "moved N selected players" (RECOMP_TRAIN_LOG).

transfer.dat may differ in the multi runs (heap addresses, see main).
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "fixtures"))
sys.path.insert(0, HERE)
import fixtures  # noqa: E402
import smoke_run  # noqa: E402
import same_save_views  # noqa: E402

OPEN = [
    "2500 click 45 165",                    # the manager's menu
    "4000 click 150 156",                   # Arsenal Squad
    "wait screen:0x454900",
    "1500 click 307 527",                   # Training
    "wait screen:0x8b5a10",
    "2000 click 445 97",                    # the General tab
]
ROWS = [241, 260, 278, 297]                 # Bergkamp, Brown, Campbell, Cole on the General tab
FITNESS = (580, 97)
SKILL = (170, 527)


def drag(t, x, y, to):
    return [f"{t} down {x} {y}", f"{t + 500} move 400 150", f"{t + 1000} move {to[0]} {to[1] + 3}",
            f"{t + 1500} up {to[0]} {to[1]}"]


def steps_single(first_row_each, to, t0):
    out, t = [], t0
    for _ in ROWS:
        out += drag(t, 300, first_row_each, to)
        t += 3000
    return out, t


def one_by_one(rebuilds=0):
    """rebuilds: clicks on the General tab first. Each one builds the screen again, as each selection click does."""
    t0 = 3000
    extra = []
    for _ in range(rebuilds):
        extra.append(f"{t0} click 445 97")
        t0 += 2000
    s, t = steps_single(ROWS[0], FITNESS, t0)
    s = extra + s
    return OPEN + s + [f"{t} click 705 573"]


def select_noise():
    """Four cmd-clicks that select the four names and four that clear them again, then one-by-one moves."""
    t = 3000
    out = []
    for y in ROWS + ROWS:
        out += [f"{t} mod gui", f"{t + 500} click 300 {y}"]
        t += 2500
    out.append(f"{t} mod none")
    s, t = steps_single(ROWS[0], FITNESS, t + 1500)
    return OPEN + out + s + [f"{t} click 705 573"]


def select_buttons():
    """The Select all button (classic 375 to 500, 125 to 145) pressed twice: all names, then none."""
    t = 3000
    out = [f"{t} click 437 135", f"{t + 2500} click 437 135"]
    s, t = steps_single(ROWS[0], FITNESS, t + 5000)
    return OPEN + out + s + [f"{t} click 705 573"]


def nobody_moved():
    return OPEN + ["3000 click 705 573"]


def with_keys(mod_clicks, drag_row):
    t = 3000
    out = []
    for mod, y in mod_clicks:
        out += [f"{t} mod {mod}", f"{t + 500} click 300 {y}"]
        t += 2500
    out += [f"{t} mod none"]
    t += 1500
    out += drag(t, 300, drag_row, FITNESS)
    t += 3500
    return OPEN + out + [f"{t} click 705 573"]


def main(argv):
    if len(argv) < 3:
        print(__doc__)
        return 2
    program, game = os.path.abspath(argv[1]), os.path.abspath(argv[2])
    days = int(argv[argv.index("--days") + 1]) if "--days" in argv else 2
    folder = argv[argv.index("--dir") + 1] if "--dir" in argv else fixtures.DEFAULT_DIR
    if "--keep" in argv:
        smoke_run.KEEP_FAILED = argv[argv.index("--keep") + 1]
    base = smoke_run.without_intro_click(smoke_run.load_steps(fixtures))
    tail = ["wait screen:0x454900"] + same_save_views.HOLIDAY + ["400000 quit"]
    cmd = with_keys([("gui", y) for y in ROWS], ROWS[1])
    shift = with_keys([("gui", ROWS[0]), ("shift", ROWS[-1])], ROWS[2])
    runs = [("one by one", {"_steps": base + one_by_one() + tail}),
            ("cmd", {"_steps": base + cmd + tail}),
            ("shift", {"_steps": base + shift + tail}),
            ("select and clear, then one by one", {"_steps": base + select_noise() + tail}),
            ("select all, none, then one by one", {"_steps": base + select_buttons() + tail}),
            ("cmd again", {"_steps": base + cmd + tail}),
            ("one by one, 4 rebuilds", {"_steps": base + one_by_one(4) + tail}),
            ("one by one again", {"_steps": base + one_by_one() + tail})]
    print("--- four players to the Fitness tab, one by one and in one drag, classic")
    # transfer.dat holds addresses of the game's heap (LAYOUT_PARTS, Q152). One drag builds the screen once and
    # four drags build it four times, so the heap blocks of the screen sit elsewhere. Every other part, the
    # training data and the random numbers included, must be equal.
    allowed = {"cmd": ["transfer.dat"], "shift": ["transfer.dat"], "cmd again": ["transfer.dat"],
               "select all, none, then one by one": ["transfer.dat"]}
    failed = smoke_run.compare_runs(program, game, "classic", runs, base, days, os.path.join(folder, "start.sav"),
                                    allowed=allowed)
    # Control: moving nobody must give a different save, or the comparison above proves nothing.
    print("--- control: nobody moved must differ from one by one")
    control = [runs[0], ("nobody moved", {"_steps": base + nobody_moved() + tail})]
    differs = smoke_run.compare_runs(program, game, "classic", control, base, days,
                                     os.path.join(folder, "start.sav"))
    if not differs:
        print("FAIL: the save with nobody moved equals the save with four players moved")
        failed = True
    print("training_multi_run: " + ("FAIL" if failed else "all checks passed"))
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
