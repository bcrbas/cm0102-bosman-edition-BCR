#!/usr/bin/env python3
"""A league that missed its season change is put right at the next one (F542, season_kind_league_late.c).

Usage:
    python3 tests/seasons/league_late_run.py <cm0102_recomp> <game folder> [--only held,off,healthy] [--jobs n]
        [--keep <folder>] [--last <year>]

Each run is a season jump of tests/seasons/rules_report_check.py with France alone on the November 2020 database
(changing rules on), from the 2020 start to the end of the season that starts in --last (default 2022). The runs:
    healthy  no switch: no league is late, the kind writes nothing
    held     RECOMP_TEST_LEAGUE_LATE=fra_first:2021 keeps the French leagues from starting 2021/22, as a league that is
             not complete on its update day. At the change of 2022 they are one year late: the kind gives each of
             Ligue 1, Ligue 2 and Ligue 3 the year of 2021 (log line "was late"), so the original builds 2022/23 with
             dates in the future
    off      the same with RECOMP_LEAGUE_LATE=off: no line, the original's late season (proves that the test sees it)
All runs end with code 0 and show no message box of the game.
"""
import concurrent.futures
import os
import re
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import rules_report_check as rrc  # noqa: E402
import uefa_formats_run as ufr  # noqa: E402

DB = "/Users/max/Projects/cm0102/test-fixtures/databases"
LAST = 2022
HOLD = {"RECOMP_TEST_LEAGUE_LATE": "fra_first:2021"}


def jump(name, program, game, work, env):
    code, _ = rrc.run(program, game, LAST, 2020, os.path.join(DB, "November 2020"), ["France"], [], work, 7200, {"changing_rules": "on"}, env)
    fails = [] if code == 0 else [f"{name}: the jump ended with code {code}"]
    found, log = ufr.boxes(work)
    fails += [f"{name}: message box {b}" for b in found]
    late = re.findall(r"recomp: league_late: (\w+) was late, edition year (\d+), starts (\d+)", log)
    held = re.findall(r"recomp: league_late: test: (\w+) does not start (\d+)", log)
    print(f"{name}: {len(late)} late leagues fixed, {len(held)} holds")
    return fails, late, held


def run_healthy(program, game, work):
    fails, late, held = jump("healthy", program, game, work, {})
    if late or held:
        fails.append(f"healthy: a league was late: {late}")
    return fails


def run_held(program, game, work):
    fails, late, held = jump("held", program, game, work, dict(HOLD))
    if not held:
        fails.append("held: the hold did not act (no season change seen)")
    got = sorted(f for f, _, _ in late)
    if got != ["fra_first", "fra_second", "fra_third"]:
        fails.append(f"held: late leagues fixed {got}, want the three French divisions")
    if any((y, s) != ("2020", "2022") for _, y, s in late):
        fails.append(f"held: wrong years in {late}")
    return fails


def run_off(program, game, work):
    fails, late, held = jump("off", program, game, work, dict(HOLD, RECOMP_LEAGUE_LATE="off"))
    if late:
        fails.append(f"off: {late} fixed with the switch off")
    if not held:
        fails.append("off: the hold did not act")
    return fails


RUNS = {"healthy": run_healthy, "held": run_held, "off": run_off}


def main(argv):
    global LAST
    if len(argv) < 3:
        print(__doc__)
        return 2
    program, game = argv[1], argv[2]
    only = rrc.arg(argv, "--only", ",".join(RUNS)).split(",")
    jobs = int(rrc.arg(argv, "--jobs", "1"))
    LAST = int(rrc.arg(argv, "--last", str(LAST)))
    keep = rrc.arg(argv, "--keep", None) or tempfile.mkdtemp(prefix="league-late-")
    with concurrent.futures.ThreadPoolExecutor(max_workers=jobs) as ex:
        futures = {n: ex.submit(RUNS[n], program, game, os.path.join(keep, n)) for n in only}
        fails = []
        for n in only:
            got = futures[n].result()
            print(f"{n}: {'PASS' if not got else 'FAIL'}")
            fails += got
    for f in fails:
        print("  " + f)
    print("PASS" if not fails else "FAIL")
    return 0 if not fails else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
