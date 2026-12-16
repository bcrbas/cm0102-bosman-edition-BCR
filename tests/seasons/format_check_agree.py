#!/usr/bin/env python3
"""The game's C format checker against the build-time tool (Bosman Editor slice G4, spec acceptance: "the C checker and
the build-time tool agree on 50 planted bad rows").

Usage:
    python3 -I tests/seasons/format_check_agree.py <season_format_check_test> <rules.tsv> [--out <folder>]

The C side is the report of season_format_check_test --file (the code of the game's command line); the build-time side
is tools/seasons/make_format_table.py check_file. Both read a one-row format file at the year of the row.

- 50 planted bad rows, made from league rows of the rules table with a fixed seed, 5 of each kind:
    cap       more clubs than the league's class holds
    size      0 or 1 clubs
    tier      another tier, or the tier "cup"
    places    up and down more than the clubs
    ladder    fewer clubs than the last promotion play-off place
    unread    a play-off text that neither checker reads
    season    the shape texts (play-offs, split, real season, up and down texts) of another row of the same league,
              where the build-time tool gives them another shape key in the row's season
    not_held  a held league row given clubs not_held
    zones     a league of zones with other clubs
    split     a league with a split, with more clubs than its sections
  Each must be refused by both, each with the fault code of its kind (ladder: places, unread: text, season and
  not_held: shape). Other codes may differ: the tool reads a play-off text's places with the row's clubs (a league
  of 1 club also gets "shape" there). rows.tsv notes each such row.
- 20 edits that the game plays (a league of 2 to 4 clubs fewer, within its places), each passed by both.
- The control: each row that a plant was made from passes both.

Exit 0 when they agree on every row, 1 when not, 2 on a usage fault. --out writes rows.tsv (each file, the expected
result, the codes of each side) and the files.
"""
import os
import random
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", ".."))
sys.path.insert(0, os.path.join(ROOT, "tools", "seasons"))
import make_format_table as mft  # noqa: E402
import make_rules  # noqa: E402

SEED = 4
KIND_CODE = {"cap": "cap", "size": "size", "tier": "tier", "places": "places", "ladder": "places", "unread": "text",
             "season": "shape", "not_held": "shape", "zones": "zones", "split": "split"}
PER_KIND = 5
GOOD = 20


def arg(argv, name):
    if name in argv:
        k = argv.index(name)
        v = argv[k + 1]
        del argv[k:k + 2]
        return v
    return None


def raw_rows(path):
    """{id: the fields of its line} of the rules table file."""
    with open(path, encoding="utf-8", newline="") as f:
        lines = f.read().split("\n")
    cols = lines[1].rstrip("\r").split("\t")
    out = {}
    for ln in lines[2:]:
        if ln:
            cells = ln.rstrip("\r").split("\t")
            out[cells[0]] = dict(zip(cols, cells))
    return cols, out


def file_text(cols, cells):
    return f"#bosman-formats\t1\t1\n" + "\t".join(cols) + "\n" + "\t".join(cells[c] for c in cols) + "\n"


def c_codes(tool, rules, path, year):
    p = subprocess.run([tool, rules, "--file", path, "--year", str(year)], capture_output=True, text=True)
    lines = p.stdout.splitlines()
    if not lines or lines[0] != "#bosman-format-check\t1" or not lines[-1].startswith("result\t"):
        return None, p.stdout + p.stderr
    codes = sorted({ln.split("\t")[3] for ln in lines if ln.startswith("fault\t")})
    return codes, "; ".join(ln.split("\t", 4)[-1] for ln in lines if ln.startswith("fault\t"))


def py_codes(text, year, table):
    faults = mft.check_file(text, year, table)
    return sorted({f[2] for f in faults}), "; ".join(f[3] for f in faults)


def plants(rows, table, raw, rnd):
    """[(kind, base id, {column: value}, expected)]: expected "bad" or "good"."""
    facts = table.facts
    caps = mft.CAPS_OF()
    by_id = {r["id"]: r for r in rows}
    seasons = {}
    for r in rows:
        seasons.setdefault((r["comp_file"], r["season"]), []).append(r["id"])
    # League rows alone in their season, held, with a count: a one-row file of them is the whole season.
    alone = sorted(i for i, f in facts.items()
                   if len(seasons[(f["comp_file"], f["season"])]) == 1 and isinstance(by_id[i]["clubs"], int)
                   and by_id[i]["clubs"] >= 4 and isinstance(by_id[i]["tier"], int))
    out = []

    def pick(cond, n=PER_KIND):
        cand = [i for i in alone if cond(i)]
        rnd.shuffle(cand)
        return cand[:n]

    for i in pick(lambda i: caps.get(facts[i]["comp_file"], 0) > 0):
        out.append(("cap", i, {"clubs": str(caps[facts[i]["comp_file"]] + rnd.randint(1, 6))}, "bad"))
    for i in pick(lambda i: True):
        out.append(("size", i, {"clubs": str(rnd.randint(0, 1))}, "bad"))
    for k, i in enumerate(pick(lambda i: True)):
        t = by_id[i]["tier"]
        out.append(("tier", i, {"tier": "cup" if k % 2 else str(t + 1)}, "bad"))
    for i in pick(lambda i: not facts[i]["zones"]):
        c = by_id[i]["clubs"]
        out.append(("places", i, {"up": str(c // 2 + 1), "down": str(c // 2 + 1)}, "bad"))
    for i in pick(lambda i: facts[i]["up_last"] >= 3 and not facts[i]["zones"]
                  and (not caps.get(facts[i]["comp_file"]) or True)):
        out.append(("ladder", i, {"clubs": str(facts[i]["up_last"] - 1), "up": "0", "down": "0"}, "bad"))
    for i in pick(lambda i: True):
        out.append(("unread", i, {"playoffs": "text", "playoffs_text": f"the winner of a draw among the {rnd.choice(['odd', 'even'])} places plays the {rnd.randint(2, 9)}th of the tier above"}, "bad"))
    # Another season's shape texts, where the build-time tool gives them another shape in the row's season.
    texts = ("playoffs", "playoffs_text", "split", "split_text", "real_season", "up_text", "down_text")
    other = {}
    for j, f in facts.items():
        other.setdefault(f["comp_file"], []).append(j)

    def unlike(i):
        """The rows of the league whose shape texts give row i another shape key in its season."""
        f, y = facts[i]["comp_file"], facts[i]["season"]
        out = []
        for j in sorted(other[f]):
            moved = dict(by_id[i], **{c: by_id[j][c] for c in texts})
            k = table.row_key(moved, f, y)
            if k is not None and not mft.same(k, facts[i]["key"]):
                out.append(j)
        return out

    for i in pick(lambda i: bool(unlike(i))):
        j = rnd.choice(unlike(i))
        out.append(("season", i, {c: raw[j][c] for c in texts}, "bad"))
    for i in pick(lambda i: by_id[i]["clubs"] != "not_held" and by_id[i]["format"] != "not_held"):
        out.append(("not_held", i, {"clubs": "not_held"}, "bad"))
    for i in pick(lambda i: facts[i]["zones"] > 0):
        out.append(("zones", i, {"clubs": str(facts[i]["zones"] - 2)}, "bad"))
    for i in pick(lambda i: facts[i]["split"] > 0):
        out.append(("split", i, {"clubs": str(facts[i]["split"] + 2)}, "bad"))
    # Edits that play: 2 to 4 clubs fewer, as long as the places fit.
    for i in pick(lambda i: not facts[i]["zones"], len(alone)):
        if sum(1 for x in out if x[3] == "good") >= GOOD:
            break
        r = by_id[i]
        c = r["clubs"] - rnd.randint(2, 4)
        direct = sum(v for v in (r["up"], r["down"]) if isinstance(v, int))
        f = facts[i]
        if c >= 2 and direct <= c and f["up_last"] <= c and (not f["exact"] or direct + f["up_n"] + f["down_n"] <= c):
            out.append(("good", i, {"clubs": str(c)}, "good"))
    return out


def main(argv):
    out_dir = arg(argv, "--out")
    if len(argv) != 3:
        print(__doc__)
        return 2
    tool, rules = os.path.abspath(argv[1]), os.path.abspath(argv[2])
    rows = make_rules.read_rows()
    table = mft.Table(rows)
    facts = table.facts
    cols, raw = raw_rows(rules)
    rnd = random.Random(SEED)
    cases = plants(rows, table, raw, rnd)
    work = out_dir or os.path.join(os.path.dirname(rules), "format-agree")
    os.makedirs(work, exist_ok=True)
    by_id = {r["id"]: r for r in rows}
    report, bad = [], 0
    controls = sorted({c[1] for c in cases})
    for n, (kind, base, change, want) in enumerate([("control", i, {}, "good") for i in controls] + cases):
        cells = dict(raw[base])
        cells.update(change)            # the id stays the base row's: the tool reads some tables by id
        text = file_text(cols, cells)
        path = os.path.join(work, f"case-{n:03d}-{kind}.tsv")
        with open(path, "w", encoding="utf-8", newline="") as f:
            f.write(text)
        year = by_id[base]["season"]
        cc, ct = c_codes(tool, rules, path, year)
        pc, pt = py_codes(text, year, table)
        # They agree when both refuse a planted row, each with the fault code of its kind, and both pass a good one.
        # Other codes may differ: the tool reads the play-off places of a text with the row's clubs, the C checker
        # takes the shape of the table's row with the same texts (format_check_agree notes it).
        need = KIND_CODE.get(kind)
        if want == "bad":
            ok = cc is not None and need in cc and need in pc
        else:
            ok = cc == [] and pc == []
        bad += not ok
        note = "" if cc == pc else "codes differ"
        report.append((n, kind, base, year, ";".join(f"{k}={v[:40]}" for k, v in change.items()), want,
                       ",".join(cc) if cc else ("pass" if cc == [] else "?"), ",".join(pc) or "pass",
                       ("ok" if ok else "DIFFER") + (f" ({note})" if note else ""), ct[:200], pt[:200]))
        if not ok:
            print(f"DIFFER case {n} {kind} {base} {change}: C {cc} ({ct[:160]}) tool {pc} ({pt[:160]})")
    kinds = {}
    for r in report:
        kinds.setdefault(r[1], [0, 0])
        kinds[r[1]][0] += 1
        kinds[r[1]][1] += r[8].startswith("ok")
    with open(os.path.join(work, "rows.tsv"), "w", encoding="utf-8") as f:
        f.write("case\tkind\tbase\tyear\tchange\twant\tc\ttool\tagree\tc_text\ttool_text\n")
        for r in report:
            f.write("\t".join(str(x).replace("\t", " ") for x in r) + "\n")
    planted = sum(1 for c in cases if c[3] == "bad")
    print("format_check_agree: " + ", ".join(f"{k} {v[1]}/{v[0]}" for k, v in kinds.items()))
    print(f"format_check_agree: {planted} planted bad rows, {len(cases) - planted} good edits, {len(controls)} controls:"
          f" {'all agree' if not bad else f'{bad} differ'}")
    if planted != 50:
        print(f"format_check_agree: {planted} planted rows, want 50")
        return 1
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[:]))
