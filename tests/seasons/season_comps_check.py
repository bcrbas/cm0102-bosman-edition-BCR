#!/usr/bin/env python3
"""New competitions module (0.6.0, season_comps.h): a new competition record and a new object across a save and a
load. It uses the test def of season_comps.c (RECOMP_SEASON_COMPS_TEST=1): a record "Test New Cup" that the data
lacks, with an object of the Inter-American Cup class in entry 2, made in the seasons of the Intercontinental Cup.

Usage:
    python3 tests/seasons/season_comps_check.py <cm0102_recomp> <game folder> [--only <name>,...] [--keep <folder>]

The runs (the 3.9.68 data from 2001/02, England, changing_rules on):
    jump   to 2002/03. The data load of the new game adds the test record first after the 19 nation comps (index
           452 in the 3.9.68 data; the records of the real defs follow), the season change of 2002 makes the object, and the rules report of 2002 holds it with that
           record and the table's name of the season (the module renames it, season_comps.h)
    load   the game saves 400 days after the start (August 2002, after the object is made); a new program loads that
           save and plays 10 days: the module makes the object again from its saved file, and the record is in the
           loaded data, so no new record is added at the load
    off    the jump to 2002/03 without the test variable: no test object, and one record less than the jump (the
           records of the real defs that a later season holds stay)
    rjump  the jump with RECOMP_SEASON_COMPS_TEST=runtime. The module then leaves the compiled test def out and takes
           the same def from its runtime list, after every compiled def: its record is the last new record, the object
           is made in 2002, and its report lines (season, phase, file, class, kind, year, clubs, rounds, name) equal
           those of the jump. It needs the jump in the same call
    rload  the load run with the runtime test def: the def is in the runtime list at the load too, and the object is
           made again from its saved file with the record of the first run
A run takes about 5 to 8 minutes.
"""
import os
import re
import shutil
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, "..", "smoke"))
import rules_report_check as rrc  # noqa: E402
import club_world_check as cwc  # noqa: E402

TEST = {"RECOMP_SEASON_COMPS_TEST": "1"}
RUNTIME = {"RECOMP_SEASON_COMPS_TEST": "runtime"}   # the same def from the module's runtime list
COUNTS = {}                             # new records of each run, for the off run's compare
LINES = {}                              # the report lines of the test object in each jump, for the rjump compare
MADE = re.compile(r"new competition test_new_cup made for 2002 \(entry 2, record (\d+)\)")
NAME = "Test New Cup"
COMP = "intercontinental_cup"


def jump(program, game, work, env):
    code, report = rrc.run(program, game, 2002, 2001, None, ["England"], [], work, 7200,
                           options_more={"changing_rules": "on"}, env_more=env)
    log = open(os.path.join(work, "stderr.txt"), encoding="latin-1").read()
    return code, report, log


def check_jump(program, game, work, runtime=False):
    label = "rjump" if runtime else "jump"
    code, report, log = jump(program, game, work, RUNTIME if runtime else TEST)
    fails = [] if code == 0 else [f"{label}: code {code} ({work})"]
    # The compiled test record comes first (the test def is first in the compiled list). The runtime defs come after
    # every compiled def, so the runtime test record is the last new record. A 2001 game with changing rules on
    # also adds the records of the real defs that a later season holds (slice 26c: Suruga Bank, FIFA
    # Intercontinental Cup, ACL Two), so the count is checked against the off run.
    m = re.search(r"new competitions: (\d+) new records from index (\d+)", log)
    if not m:
        fails.append(f"{label}: no new record at the data load ({work}/stderr.txt)")
    else:
        COUNTS[label] = int(m.group(1))
    index = (int(m.group(2)) + (int(m.group(1)) - 1 if runtime else 0)) if m else -1
    made = MADE.search(log)
    if not made:
        fails.append(f"{label}: the object was not made in the season change of 2002")
    elif int(made.group(1)) != index:
        fails.append(f"{label}: the object has record {made.group(1)}, the test record is {index}")
    if runtime and "new competitions: runtime def test_new_cup" not in log:
        fails.append(f"{label}: the test def is not in the runtime list ({work}/stderr.txt)")
    if not runtime and "new competitions: runtime def" in log:
        fails.append(f"{label}: a runtime def without the runtime switch ({work}/stderr.txt)")
    found = []
    if os.path.exists(report):
        _, comps = rrc.read_report(report)
        found = sorted({(c["season"], c["record"], c["name"]) for c in comps if c["record"] == index})
        LINES[label] = sorted({(c["season"], c["phase"], c["file"], c["class"], c["kind"], c["year"], c["clubs"],
                                c["rounds"], c["name"]) for c in comps if c["record"] == index})
    print(f"  {label}: record index {index}, report lines {found}")
    # The module names the competition with the table's name of the season (the rows of the Intercontinental Cup).
    want = next(r["name"] for r in rrc.make_rules.read_rows() if r["season"] == 2002 and r["comp"] == COMP)
    if (2002, index, want) not in found:
        fails.append(f"{label}: the rules report of 2002 does not hold record {index} named {want!r}")
    # The rules report and season_change_file know the object by its def (file test_new_cup), not by its class.
    if any(line[2] != "test_new_cup" for line in LINES.get(label, [])):
        fails.append(f"{label}: a report line of record {index} with another file: {LINES[label]}")
    if runtime and ("jump" not in LINES or "jump" not in COUNTS):
        fails.append("rjump: no jump to compare with (run jump in the same call)")
    if runtime and "jump" in LINES and LINES.get(label) != LINES["jump"]:
        fails.append(f"rjump: the report lines differ from the jump's: {LINES[label]} against {LINES['jump']}")
    if runtime and "jump" in COUNTS and COUNTS.get(label) != COUNTS["jump"]:
        fails.append(f"rjump: {COUNTS.get(label)} new records, the jump {COUNTS['jump']}")
    if "message box" in log:
        fails.append(f"{label}: a message box ({work}/stderr.txt)")
    return fails


def check_load(program, game, work, runtime=False):
    label, env = ("rload", RUNTIME) if runtime else ("load", TEST)
    code, _ = rrc.run(program, game, 2002, 2001, None, ["England"], [], work, 7200,
                      options_more={"changing_rules": "on"}, env_more=dict(env, RECOMP_SAVE_AFTER_DAYS="400"))
    first = os.path.join(work, "user", "samesave.sav")
    log = open(os.path.join(work, "stderr.txt"), encoding="latin-1").read()
    if code != 0 or not os.path.exists(first):
        return [f"{label}: the first run made no save (code {code}, {work})"]
    first_made = MADE.search(log)
    if not first_made:
        return [f"{label}: the object was not made before the save ({work}/stderr.txt)"]
    again = os.path.join(work, "again")
    os.makedirs(again, exist_ok=True)
    shutil.copyfile(first, os.path.join(again, "comps.sav"))
    os.environ.update(env)                                  # fixtures.run takes the environment of this process
    try:
        r, saved = cwc.load_and_play(program, game, os.path.join(again, "comps.sav"), again, 10)
    finally:
        for k in env:                                       # the off run after this one must not have it
            os.environ.pop(k, None)
    fails = []
    made = re.findall(r"new competition test_new_cup made for (\d+) \(entry 2, record (\d+)\) from the save", r.stderr)
    print(f"  {label}: made again {made}")
    if r.returncode != 0 or not saved:
        fails.append(f"{label}: the save did not load and play on (code {r.returncode}, {again})")
    if not made:
        fails.append(f"{label}: the object was not made again from the save ({again}/stderr.txt)")
    elif any(rec != first_made.group(1) for _, rec in made):
        fails.append(f"{label}: made again with record {made}, the first run made record {first_made.group(1)}")
    if runtime and "new competitions: runtime def test_new_cup" not in r.stderr:
        fails.append(f"{label}: the test def is not in the runtime list at the load ({again}/stderr.txt)")
    if "new records from index" in r.stderr:
        fails.append(f"{label}: the load added a record (the save holds it)")
    if "message box" in r.stderr:
        fails.append(f"{label}: a message box ({again}/stderr.txt)")
    return fails


def check_off(program, game, work):
    code, report, log = jump(program, game, work, {})
    fails = [] if code == 0 else [f"off: code {code} ({work})"]
    m = re.search(r"new competitions: (\d+) new records from index (\d+)", log)
    off = int(m.group(1)) if m else 0
    if "new competition test_new_cup" in log:
        fails.append(f"off: the test object without the test variable ({work}/stderr.txt)")
    if "jump" in COUNTS and off != COUNTS["jump"] - 1:
        fails.append(f"off: {off} new records, the jump {COUNTS['jump']}: the test record without its variable")
    if "new competition new_conference_league made" in log:          # slice 24: played from 2021/22
        fails.append(f"off: the Conference League made before 2021/22 ({work}/stderr.txt)")
    print(f"  off: {off} new records (the real defs), jump {COUNTS.get('jump')}")
    return fails


RUNS = {"jump": check_jump, "load": check_load, "off": check_off,
        "rjump": lambda p, g, w: check_jump(p, g, w, runtime=True),
        "rload": lambda p, g, w: check_load(p, g, w, runtime=True)}


def main(argv):
    if len(argv) < 3:
        print(__doc__)
        return 2
    program, game = os.path.abspath(argv[1]), os.path.abspath(argv[2])
    only = rrc.arg(argv, "--only")
    keep = os.path.abspath(rrc.arg(argv, "--keep")) if "--keep" in argv else tempfile.mkdtemp(prefix="cm0102-comps-")
    failed = []
    for name in (only.split(",") if only else list(RUNS)):
        failed += RUNS[name](program, game, os.path.join(keep, name))
    for text in failed:
        print("FAIL  " + text)
    print("PASS" if not failed else f"FAILED: {len(failed)}")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
