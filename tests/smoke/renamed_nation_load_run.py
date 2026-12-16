#!/usr/bin/env python3
"""The load of a save made after a nation rename, with the names in another language (issue 288, F-row of 0.8.9).

Usage:
    python3 tests/smoke/renamed_nation_load_run.py <cm0102_recomp> <game folder> [--keep <folder>]
        [--language 6] [--days 360]

A new 3.9.68 game of 2001/02 with changing rules and real new players on, England and Denmark, in Danish
(language 6), at test turbo 6. The runtime saves it 360 game days in (22 June 2002), after the season code renamed
Yugoslavia to Serbia and Montenegro (about 20 June). A second program loads that save in Danish and plays 3 days.
The load must show no box: with the names in another language set_key_ids 0x601a40 matches the key nations by the
names of eng.lng, and the rename made "Yugoslavia" a dead record there (the box "index..cpp 5809", season_intl.c
match_nation_key). Then the same steps in English: the reference. About 3 minutes.
"""
import os
import shutil
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
for d in (HERE, os.path.join(HERE, "..", "seasons"), os.path.join(HERE, "..", "fixtures")):
    sys.path.insert(0, d)
import fixtures  # noqa: E402
import lng_fit_run  # noqa: E402
import rules_report_check as rrc  # noqa: E402
import smoke_run  # noqa: E402
import soak_run as sr  # noqa: E402


def arg(argv, name, default):
    return argv[argv.index(name) + 1] if name in argv else default


def run(program, game, work, language, days):
    """Returns the problems of one language: the new game leg, then the load leg."""
    o = dict(program=program, game=game, start=2001, last=2300, seed=1, nations=["England", "Denmark"],
             database=None, rules="on", timeout=1800, extra=[])
    shutil.rmtree(work, ignore_errors=True)
    leg0, leg1 = os.path.join(work, "leg0"), os.path.join(work, "leg1")
    user = os.path.join(leg0, "user")
    os.makedirs(user)
    sr.settings(user, "on", None)
    if language and not lng_fit_run.language_cfg(program, game, user, language):
        return ["no game.cfg"]
    code, _, box = sr.new_game_leg(o, leg0, days)
    save = os.path.join(user, smoke_run.SAVE_NAME)
    if code != 0 or box or not os.path.exists(save):
        return [f"new game: code {code}, box {box}"]
    os.makedirs(os.path.join(leg1, "user"))
    if language:
        shutil.copyfile(os.path.join(user, "game.cfg"), os.path.join(leg1, "user", "game.cfg"))
    o["timeout"] = 600
    code, _, box = sr.load_leg(o, leg1, save, 3)
    return [] if code == 0 and not box else [f"load: code {code}, box {box}"]


def main(argv):
    if len(argv) < 3:
        print(__doc__)
        return 2
    program, game = os.path.abspath(argv[1]), os.path.abspath(argv[2])
    keep = os.path.abspath(arg(argv, "--keep", tempfile.mkdtemp(prefix="cm0102-rename-load-")))
    language, days = int(arg(argv, "--language", "6")), int(arg(argv, "--days", "360"))
    sr.LEG_ENV["RECOMP_TURBO"] = "6"
    sr.LEG_SETTINGS.append(("real_new_players", "on"))
    steps, load_steps = rrc.league_steps, list(fixtures.LOAD_STEPS)
    failed = 0
    for name, lang in (("translated", language), ("english", 0)):
        # A game.cfg from language_cfg skips the settings screen of a first start, so its clicks go.
        skip = lng_fit_run.SETTINGS + [smoke_run.SETTINGS_WAIT] if lang else []
        rrc.league_steps = lambda n, e: [x for x in steps(n, e) if x not in skip]
        fixtures.LOAD_STEPS = [x for x in load_steps if x not in skip]
        problems = run(program, game, os.path.join(keep, name), lang, days)
        print(f"{name}: {'PASS' if not problems else 'FAIL ' + '; '.join(problems)}", flush=True)
        failed += bool(problems)
    print(f"runs in {keep}")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
