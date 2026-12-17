#!/usr/bin/env python3
"""How many signings after Brexit reach the game's permit decision, by nation of the buying club and by where the
player plays now (0.8.10, work-permits slice). The EU rule of 1 January 2021 sends a signing of a player of the EU to
the permit decision of the original (0x8c7950, season_kind_nation.c). RECOMP_PERMIT_STATS=1 logs one line for each
decision: year, buying nation, nationality, whether his own club is in the UK, answer.

Usage:
    python3 tests/seasons/permit_brexit_run.py <cm0102_recomp> <game folder> [--year 2026] [--keep <folder>]
        [--no-rule] [--reuse]

Plays October 2026 (changing_rules on) to the end of 2026/27 in England and Scotland at RECOMP_TURBO=6, then counts
the lines. With --no-rule the run sets no_work_permits off and the date of the rule at 2099 (a control).
Exit 0 when the run finished and the log holds decisions. The counts print as a table and go to <keep>/counts.txt.
"""
import collections
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, "..", "smoke"))
import rules_report_check as rrc  # noqa: E402

LINE = re.compile(r"permit stats: year (\d+) buyer (.+?) (EU|non-EU) nationality (.+?) own club (.+?) answer (\d+)$")


def count(lines):
    rows = collections.Counter()
    for x in lines:
        m = LINE.search(x.strip())
        if m:
            year, buyer, eu, nat, own, ans = m.groups()
            rows[(buyer, eu, "plays in UK" if own != "not UK" else "not in UK", "granted" if ans != "0" else "refused")] += 1
    return rows


def main(argv):
    if len(argv) < 3:
        print(__doc__)
        return 2
    program, game = argv[1], argv[2]
    keep = os.path.abspath(rrc.arg(argv, "--keep", "/tmp/permit-brexit"))
    year = int(rrc.arg(argv, "--year", "2026"))
    env = {"RECOMP_PERMIT_STATS": "1", "RECOMP_SEASON_NATION_LOG": "1", "RECOMP_TURBO": "6"}
    if "--no-rule" in argv:
        env["RECOMP_SEASON_BREXIT_YEAR"] = "2099"
    report = os.path.join(keep, "report.tsv")
    if "--reuse" not in argv or not os.path.exists(report):
        code, _ = rrc.run(program, game, year, year, rrc.season_database(year, "/Users/max/Projects/cm0102/test-fixtures/databases"), ["England", "Scotland"], [], keep, 7200,
                          {"changing_rules": "on"}, env)
        if code != 0:
            print(f"permit_brexit_run: the run ended with code {code} ({keep})")
            return 1
    log = open(os.path.join(keep, "stderr.txt"), encoding="latin-1").read().split("\n")
    rows = count(log)
    out = ["buyer\tgroup\tplayer\tanswer\tcount"] + [f"{b}\t{e}\t{p}\t{a}\t{n}" for (b, e, p, a), n in sorted(rows.items())]
    open(os.path.join(keep, "counts.txt"), "w").write("\n".join(out) + "\n")
    print("\n".join(out))
    if not rows:
        print("permit_brexit_run: no permit decision in the log")
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
