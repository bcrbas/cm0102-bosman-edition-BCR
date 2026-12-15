#!/usr/bin/env python3
"""Rule option no_unprotected_contracts hides the regulations (0.8.6), from start.sav (Arsenal, 14 July 2001).

Usage:
    python3 tests/smoke/contracts_option_run.py <cm0102_recomp> <game folder> [--shots <folder>]

Four runs, each with RECOMP_RULE_LOG=1 (win/no_unprotected.c logs each news of the regulations and each test that writes
regulation text), the rule on or off (a copy of start.sav with the part bosman_rules.dat, as player_screen_run.py does):
    news-off, news-on      go on holiday for 55 game days, through 6 August (25 days before the date of the
                           regulations) and 31 August 2001, the day they start
    screen-off, screen-on  holiday to 3 September 2001, then the Contract tab of the profile of Seaman, dumped as <run>.png
Checks:
    - news-off posts the news twice (announced 0, then 1), news-on skips both and posts none
    - screen-off reaches the test at 0x87d0fb with hidden 0, screen-on with hidden 1 and never "hidden 0"
    - the Contract tab of screen-on differs from screen-off (a date in place of the text of 0xa866e8)
    - the saves of news-off and news-on differ only in the parts bosman_rules.dat and news.dat (the rule changes no
      decision of the game: the wages, windows and compensation stay)
Not covered by a run: the Rules button of the Offer Contract screen (0x4df3c7). The unit test (contracts_bids) proves the
answer of its test, and the translation holds the hook (tools/recomp/no_unprotected.py).
"""
import concurrent.futures
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
FIXTURES = os.path.join(HERE, "..", "fixtures", "fixtures.py")
sys.path.insert(0, HERE)
sys.path.insert(0, os.path.join(HERE, "..", "..", "tools", "save"))
import smoke_run  # noqa: E402
import savfile  # noqa: E402
import player_screen_run as psr  # noqa: E402

RULE_ID = 1                 # RULE_NO_UNPROTECTED, rules_list.h
DAYS = 55
# The block of the player screen is drawn only once the regulations are in force (0xae233c, 0x87d08e): the run goes on
# holiday to 3 September 2001, returns from holiday (click, Yes), and opens the Contract tab of Seaman.
SCREEN = ["1000 click 45 165", "4500 click 150 427", "7500 click 705 572", "wait day:3.9.01", "500 click 400 300",
          "2000 click 705 572", "2000 click 45 165", "2500 click 150 156", "6000 click 210 234", "9000 click 445 97",
          "11000 dump {d}/contract.bmp", "12000 quit"]
HOLIDAY = ["1000 click 45 165", "4500 click 150 427", "7500 click 705 572"]     # as player_screen_run.STEPS
NEWS = re.compile(r"recomp: regulation news announced (\d+) (posted|skipped)")
TEXT = re.compile(r"recomp: regulation text 0x([0-9a-f]+) hidden (\d)")
RUNS = {"news-off": (False, HOLIDAY, True), "news-on": (True, HOLIDAY, True),
        "screen-off": (False, SCREEN, False), "screen-on": (True, SCREEN, False)}


def rule_save(folder, work):
    out = os.path.join(work, "fixtures")
    os.makedirs(out, exist_ok=True)
    sav = savfile.Sav(os.path.join(folder, "start.sav"))
    values = bytearray(128)
    values[RULE_ID] = 1
    sav.add_member(psr.RULES_PART, struct.pack("<II", 1, 136) + bytes(values))
    sav.save(os.path.join(out, "start.sav"))
    return out


def run(program, game, name, work, folders):
    on, steps_list, days = RUNS[name]
    out = os.path.join(work, name)
    steps = os.path.join(work, name + ".steps")
    with open(steps, "w") as f:
        f.write("\n".join(steps_list) + "\n")
    cmd = [sys.executable, FIXTURES, "play", program, game, "start.sav", steps, out, "--dir", folders[on]]
    if days:
        cmd += ["--days", str(DAYS)]
    r = subprocess.run(cmd, capture_output=True, text=True, env=dict(os.environ, RECOMP_RULE_LOG="1"))
    return r, out


def main(argv):
    if len(argv) < 3:
        print(__doc__)
        return 2
    program, game = os.path.abspath(argv[1]), os.path.abspath(argv[2])
    shots = argv[argv.index("--shots") + 1] if "--shots" in argv else None
    sys.path.insert(0, os.path.join(HERE, "..", "fixtures"))
    import fixtures  # noqa: E402
    failed = 0
    with tempfile.TemporaryDirectory(prefix="cm0102-contracts-option-") as work:
        folders = {False: fixtures.DEFAULT_DIR, True: rule_save(fixtures.DEFAULT_DIR, work)}
        with concurrent.futures.ThreadPoolExecutor(4) as pool:
            jobs = {n: pool.submit(run, program, game, n, work, folders) for n in RUNS}
            res = {n: j.result() for n, j in jobs.items()}
        for n, (r, _) in res.items():
            if r.returncode != 0:
                print(r.stdout[-1500:])
                print(f"FAIL  {n}: the run failed")
                failed += 1
        if failed:
            print("FAIL")
            return 1
        logs = {n: psr.log_of(o) for n, (_, o) in res.items()}

        def check(ok, text):
            nonlocal failed
            print(("ok    " if ok else "FAIL  ") + text)
            failed += 0 if ok else 1

        got = {n: NEWS.findall(logs[n]) for n in ("news-off", "news-on")}
        check(got["news-off"] == [("0", "posted"), ("1", "posted")], f"news-off posts both stories: {got['news-off']}")
        check(got["news-on"] == [("0", "skipped"), ("1", "skipped")], f"news-on skips both stories: {got['news-on']}")
        for n, want in (("screen-off", {"0"}), ("screen-on", {"1"})):
            seen = {h for a, h in TEXT.findall(logs[n]) if a == "87d0fb"}
            check(seen == want, f"{n}: the start row test 0x87d0fb gave hidden {sorted(seen)}")
        pic = {n: open(os.path.join(res[n][1], "contract.png"), "rb").read() for n in ("screen-off", "screen-on")}
        check(pic["screen-off"] != pic["screen-on"], "the Contract tab differs with the option on")
        a, b = (smoke_run.save_parts(os.path.join(res[n][1], "samesave.sav")) for n in ("news-off", "news-on"))
        differ = sorted(k for k in set(a) | set(b) if a.get(k, (b"",))[0] != b.get(k, (b"",))[0])
        check(set(differ) <= {psr.RULES_PART, "news.dat"}, f"news-off and news-on differ only in the rules part and the news: {differ}")
        if shots:
            os.makedirs(shots, exist_ok=True)
            for n in ("screen-off", "screen-on"):
                shutil.copyfile(os.path.join(res[n][1], "contract.png"), os.path.join(shots, n + ".png"))
    print("FAIL" if failed else "PASS")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
