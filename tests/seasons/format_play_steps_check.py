#!/usr/bin/env python3
"""The click scripts of the test season of the format command line (Bosman Editor G4, format_command.c) against the
smoke tools: format_play_steps_all and format_play_steps_england must be the new game steps of
tests/seasons/rules_report_check.py league_steps (all nations, England) in classic mode (smoke_run.scaled_steps), so
a change of the smoke steps (a moved button) shows here.

Usage: python3 -I tests/seasons/format_play_steps_check.py
Exit 0 when both are equal, 1 when not.
"""
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", ".."))
sys.path.insert(0, os.path.join(ROOT, "tests", "smoke"))
sys.path.insert(0, HERE)
import rules_report_check as rrc  # noqa: E402
import smoke_run  # noqa: E402


def c_constant(text, name):
    m = re.search(r"const char \*const " + name + r" =\s*((?:\"(?:[^\"\\]|\\.)*\"\s*)+);", text)
    if not m:
        raise SystemExit(f"format_play_steps_check.py: {name} not found in format_command.c")
    return "".join(re.findall(r"\"((?:[^\"\\]|\\.)*)\"", m.group(1)))


def main():
    with open(os.path.join(ROOT, "src", "recomp_rt", "win", "format_command.c"), encoding="utf-8") as f:
        text = f.read()
    bad = 0
    for name, nations in (("format_play_steps_all", ["all"]), ("format_play_steps_england", ["England"])):
        want = "; ".join(smoke_run.scaled_steps("classic", "/unused", rrc.league_steps(nations, [])))
        got = c_constant(text, name)
        if got != want:
            bad += 1
            print(f"format_play_steps_check.py: {name} differs\n  C:     {got}\n  smoke: {want}")
    print("format_play_steps_check.py: " + ("both scripts are the smoke steps" if not bad else f"{bad} differ"))
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
