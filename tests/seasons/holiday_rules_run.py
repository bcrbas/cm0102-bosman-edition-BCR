#!/usr/bin/env python3
"""The holiday rule options of 0.8.7 (issues 211 and 258; src/recomp_rt/win/holiday_rules.c, holiday_next.c).

Usage:
    python3 tests/seasons/holiday_rules_run.py <cm0102_recomp> <game folder> --keep <folder> [--days 50]
        [--only date,sell,keep,national]   (default: all four)

Each run loads start.sav of the test fixtures (Arsenal, 14.7.01), opens "Go on holiday ?" and plays on holiday, as
tests/seasons/holiday_offers_run.py does. RECOMP_RULES_SET (src/recomp_rt/win/rules.c) puts a rule option on in the
loaded game. Every run is played with the option on and again with it off. The runs and what must hold:
    date      holiday_return_date (ends with a quit step, 30 s). On: the box has the date row, the click "+7" picks 21.7.01, Yes starts the holiday, and
              the log has "holiday ends on the return date" for 21.7.01 (the evening turn of the 20th). Off: no such line
              and the holiday goes on to the end of the run.
    sell      holiday_sell_listed_only with "Reject all offers below asking price" and RECOMP_TEST_LIST=odd (every odd
              squad slot of Arsenal is on the transfer list). On: bids for unlisted players are rejected, no unlisted
              player moves, listed ones are sold. Off: unlisted players are sold too.
    keep      holiday_keep_squad. RECOMP_HOLIDAY_LOG=1 logs each move to the reserves of the club on holiday. On: every
              move is held back and at least one came. Off: at least one move is allowed. The wrapper's stack skip is
              proved by the run: 50 days with moves skipped, exit code 0, no box.
    national  holiday_stop_national. A new game with a human who manages England as well (RECOMP_TEST_NATION_JOB,
              tests/seasons/nation_job_run.py), on holiday to the 75th day. On: the holiday ends for a national squad
              ("recomp: holiday ends: a national squad is due"). Off: no such line. It takes a few minutes.
No run may show a message box (RECOMP_SCREEN_LOG=1) and each ends with code 0.
"""
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
FIXTURES = os.path.join(HERE, "..", "fixtures", "fixtures.py")
sys.path.insert(0, HERE)
import holiday_offers_run as offers  # noqa: E402

OPEN = ["2500 click 45 165", "4500 click 150 427"]
YES = ["10000 click 705 572"]
DATE_END = ["13000 dump {d}/after-yes.bmp", "30000 dump {d}/later.bmp", "31000 quit"]
# The date row of the box (800x600): "+7" is the last button.
PLUS7 = ["6000 click 673 494", "7500 dump {d}/box.bmp"]
BELOW = ["6000 click 250 327"]
RUNS = {
    "date-on": (OPEN + PLUS7 + YES + DATE_END, {"RECOMP_RULES_SET": "holiday_return_date=on"}),
    "date-off": (OPEN + YES + DATE_END, {}),
    "sell-on": (OPEN + BELOW + YES, {"RECOMP_RULES_SET": "holiday_sell_listed_only=on", "RECOMP_TEST_LIST": "odd",
                                    "RECOMP_TRANSFER_LOG": "1"}),
    "sell-off": (OPEN + BELOW + YES, {"RECOMP_TEST_LIST": "odd", "RECOMP_TRANSFER_LOG": "1"}),
    "keep-on": (OPEN + YES, {"RECOMP_RULES_SET": "holiday_keep_squad=on", "RECOMP_HOLIDAY_LOG": "1"}),
    "keep-off": (OPEN + YES, {"RECOMP_HOLIDAY_LOG": "1"}),
}


def play(program, game, keep, name, days):
    steps, extra = RUNS[name]
    out = os.path.join(keep, name)
    os.makedirs(out, exist_ok=True)
    path = os.path.join(out, "steps.txt")
    with open(path, "w") as f:
        f.write("\n".join(steps) + "\n")
    env = dict(os.environ, RECOMP_SCREEN_LOG="1", **extra)
    cmd = [sys.executable, FIXTURES, "play", program, game, "start.sav", path, out, "--set", "faster_days=on"]
    if not name.startswith("date"):        # the date runs end with a quit: a holiday that ends waits for the player
        cmd += ["--days", str(days)]
    r = subprocess.run(cmd, env=env, capture_output=True, text=True)
    err = os.path.join(out, "stderr.txt")
    log = open(err, errors="replace").read() if os.path.exists(err) else ""
    return r.returncode, log


def common(name, rc, log):
    fails = []
    if rc != 0:
        fails.append(f"{name}: exit code {rc}")
    if "recomp: message box from" in log:
        fails.append(f"{name}: a message box")
    return fails


START_DAY = 560          # 14.7.01 as days from 1.1.2000 (start.sav)


def last_day(log):
    """The last game day of 2001 that a human turn reached, as days from 1.1.2000."""
    days = [int(m.group(1)) for m in re.finditer(r"recomp: game date (\d+)/2001 at a human turn", log)]
    return 366 + max(days) if days else -1


def check_date(logs):
    fails = []
    on, off = logs["date-on"], logs["date-off"]
    m = re.search(r"holiday with a return date for human \d+ \(day (\d+)\)", on)
    if not m or int(m.group(1)) != START_DAY + 7:
        fails.append(f"date-on: the box did not pick 21.7.01 ({m.group(1) if m else 'no date'}, expected "
                     f"{START_DAY + 7})")
    m = re.search(r"holiday ends on the return date \(human \d+, today (\d+), date (\d+)\)", on)
    if not m:
        fails.append("date-on: the holiday did not end on the return date")
    else:
        today, date = int(m.group(1)), int(m.group(2))
        print(f"date-on: ended at day {today}, date {date}")
        if today not in (date - 1, date):
            fails.append(f"date-on: ended on day {today}, the date is {date}")
        if last_day(on) > date:
            fails.append(f"date-on: the game went on to day {last_day(on)} after the date {date}")
    if "holiday ends on the return date" in off or "holiday with a return date" in off:
        fails.append("date-off: a return date line with the option off")
    if last_day(off) < START_DAY + 8:
        fails.append(f"date-off: the holiday did not go on past 21.7.01 (last day {last_day(off)})")
    return fails


def moves(log):
    out = []
    for m in offers.LINE.finditer(log):
        if m.group(6) == "Arsenal" and m.group(1) == "final":
            out.append({"player": int(m.group(5)), "listed": int(m.group(8), 16) & 1})
    return out


def check_sell(logs):
    fails = []
    on, off = moves(logs["sell-on"]), moves(logs["sell-off"])
    print(f"sell: on {len(on)} moves ({sum(x['listed'] for x in on)} listed), off {len(off)} moves "
          f"({sum(x['listed'] for x in off)} listed)")
    if not on or not any(x["listed"] for x in on):
        fails.append("sell-on: no listed player was sold")
    for x in on:
        if not x["listed"]:
            fails.append(f"sell-on: unlisted player {x['player']} was sold")
    if not any(not x["listed"] for x in off):
        fails.append("sell-off: no unlisted player was sold, so the run does not show the effect")
    return fails


def check_keep(logs):
    fails = []
    held = len(re.findall(r"move to the reserves held back", logs["keep-on"]))
    allowed_on = len(re.findall(r"move to the reserves allowed", logs["keep-on"]))
    allowed_off = len(re.findall(r"move to the reserves allowed", logs["keep-off"]))
    print(f"keep: on {held} held back, {allowed_on} allowed; off {allowed_off} allowed")
    if held == 0:
        fails.append("keep-on: no move was held back")
    if allowed_on:
        fails.append("keep-on: a move to the reserves was allowed")
    if allowed_off == 0:
        fails.append("keep-off: no move to the reserves came, so the run does not show the effect")
    return fails


def main(argv):
    if len(argv) < 3 or "--keep" not in argv:
        print(__doc__)
        return 2
    program, game = os.path.abspath(argv[1]), os.path.abspath(argv[2])
    keep = os.path.abspath(argv[argv.index("--keep") + 1])
    days = int(argv[argv.index("--days") + 1]) if "--days" in argv else 50
    only = argv[argv.index("--only") + 1].split(",") if "--only" in argv else ["date", "sell", "keep", "national"]
    logs, fails = {}, []
    for name in RUNS:
        if name.split("-")[0] not in only:
            continue
        rc, log = play(program, game, keep, name, days)
        logs[name] = log
        fails += common(name, rc, log)
    if "date" in only:
        fails += check_date(logs)
    if "sell" in only:
        fails += check_sell(logs)
    if "keep" in only:
        fails += check_keep(logs)
    if "national" in only:
        import holiday_national_run
        fails += holiday_national_run.run(program, game, keep)
    for f in fails:
        print("FAIL", f)
    print("PASS" if not fails else "FAIL")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
