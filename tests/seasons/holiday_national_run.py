"""The national squad run of holiday_rules_run.py (holiday_stop_national): a new game whose human manager also
manages England (RECOMP_TEST_NATION_JOB, nation_job_run.py), on holiday to the 75th day, with the option on and off.
With the option on the holiday ends when the national squad is due and the game then waits for the player, so that
run has a time limit (TIMEOUT_ON, seconds) and ends by it: its exit code does not count."""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path[:0] = [HERE, os.path.join(HERE, "future"), os.path.join(HERE, "..", "smoke"),
                os.path.join(HERE, "..", "fixtures")]
import soak_run  # noqa: E402

LINE = "recomp: holiday ends: a national squad is due"
PICK = "recomp: holiday squad: national pick during a holiday, the assistant picks"
TIMEOUT_ON = 900


def play(o, work, days, option):
    soak_run.LEG_ENV["RECOMP_TEST_NATION_JOB"] = "England"
    soak_run.LEG_ENV["RECOMP_HOLIDAY_LOG"] = "1"
    soak_run.LEG_ENV.pop("RECOMP_RULES_SET", None)
    if option:
        soak_run.LEG_ENV["RECOMP_RULES_SET"] = "holiday_stop_national=on"
    try:
        return soak_run.new_game_leg(dict(o, extra=[]), work, days)
    finally:
        for k in ("RECOMP_TEST_NATION_JOB", "RECOMP_RULES_SET", "RECOMP_HOLIDAY_LOG"):
            soak_run.LEG_ENV.pop(k, None)


def run(program, game, keep, days=75):
    o = {"program": program, "game": game, "start": 2001, "last": 2002, "seed": 1, "nations": ["England"],
         "database": None, "rules": "on", "timeout": 7200}
    # soak_run.play kills a run at the limit and reports a non-zero code
    fails = []
    for name, option in (("national-off", False), ("national-on", True)):
        work = os.path.join(keep, name)
        code, took, box = play(dict(o, timeout=TIMEOUT_ON if option else o["timeout"]), work, days, option)
        log = open(os.path.join(work, "stderr.txt"), errors="replace").read()
        hits = log.count(LINE)
        print(f"{name}: {took:.0f} s, code {code}, box {box}, {hits} holiday ends for a national squad")
        if (code != 0 and not option) or box:
            fails.append(f"{name}: code {code}, box {box}")
        if option and hits == 0:
            fails.append("national-on: the holiday did not end for a national squad")
        if not option and log.count(PICK) == 0:
            fails.append("national-off: no national pick came during the holiday, so the run does not show the effect")
        if not option and hits:
            fails.append("national-off: the holiday ended for a national squad with the option off")
    return fails
