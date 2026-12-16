#!/usr/bin/env python3
"""Checks needed_names of the schema file against cm0102.exe, the original's load and the shipped data (slice G8).

Usage:
    <python with unicorn> tests/schema/needed_names_check.py <cm0102.exe 3.9.68> <data folder>...
        [--schema <schema.json>]

needed_names (tools/schema/make_schema.c put_needed_names) lists, by table, each key id of set_key_ids 0x601a40 that
a name sets, with the hashes of its names. Its reason is "load" for the 1,263 key ids that 0x601a40 checks after its
chains (0x6043ac..0x60ba80; the box index.cpp 5809 at 0x60d780 for each one still -1), else "code". make_schema
builds the list from src/cm3/key_ids_table.c and the names of the exe. The checks:
    1. The code: the checks and chains of 0x601a40, read from the exe with objdump through the reader of
       tools/research/gen_key_ids.py (the reader that wrote key_ids_table.c, so this part is not independent of it),
       give the same key ids in address order, tables, reasons and sets of name hashes (hashed with hashlib).
    2. The original's load (FUN_00528540 in the emulator of tests/diff, which runs the exe's own code; independent of
       the reader) on the data folder next to the exe:
       - the load shows no box, every "load" key id holds a row, and the name of the row in each key id that holds
         one has a hash of its entry;
       - with every row of the six tables renamed, the load shows one box index.cpp 5809 for each check of a "load"
         entry (0x9d0354 is checked twice);
       - with only the rows of the listed names renamed, it shows the same number of boxes, so no checked key id has
         a name that the list lacks, and every listed key id is -1;
       - with only Southampton renamed, it shows one box and the key id 0x9d0260 is -1 (slice 3 of the spec).
    3. Grimsby Town, Tiverton Town and Frickley Athletic, which slice 3 deleted with no box, are in no entry.
    4. In each data folder, read through the schema as an editor reads it, every "load" entry has a row with one of
       its names: else the game would show the box on that shipped database.
Exit code 0 when all pass, 1 on a difference, 77 (skip) without the exe, objdump, unicorn or a data folder.
"""
import hashlib
import json
import os
import shutil
import struct
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.normpath(os.path.join(HERE, "..", ".."))
SKIP = 77
sys.path.insert(0, os.path.join(REPO, "tools", "research"))
sys.path.insert(0, os.path.join(REPO, "tests", "diff"))

# The chains of gen_key_ids.CHAINS and the schema table whose rows each one matches (the loops of 0x601a40 at
# 0x60386c colours, 0x60420d nations, 0x604241 club and nation comps, 0x604278 continents, 0x604347 staff comps,
# 0x604378 clubs).
CHAIN_TABLE = {"g_key_colour_chain": "colour", "g_key_nation_chain": "nation", "g_key_club_comp_chain": "club_comp",
               "g_key_continent_chain": "continent", "g_key_staff_comp_chain": "staff_comp",
               "g_key_club_chain": "club"}
# The first table id of each table: its array in cases_database.TABLES.
FIRST_ID = {"club": 0, "colour": 2, "continent": 3, "nation": 4, "staff_comp": 11, "club_comp": 12}
NEEDED = "0x9d0260"
NEEDED_NAME = b"Southampton"
FREE_NAMES = (b"Grimsby Town", b"Tiverton Town", b"Frickley Athletic")
BOX_LINE = 5809


def fold_hash(name):
    """The hash of needed_names: SHA-256 of the name with A..Z as a..z, first 16 hex digits."""
    folded = bytes(c + 0x20 if 0x41 <= c <= 0x5A else c for c in name)
    return hashlib.sha256(folded).hexdigest()[:16]


def from_exe(exe):
    """{table: {key: (set of hashes, reason)}} for every key id that a name of 0x601a40 sets."""
    import gen_key_ids as g
    image = g.Image(exe)
    report = g.reported_globals(exe)
    # The check sites: a key id can be checked twice (0x9d0354), and then it shows two boxes.
    sites = sum(1 for _, text in g.disassemble(exe, *g.REPORT)
                if text.startswith("cmp dword ptr [") and text.endswith("], edi"))
    out = {}
    for symbol, start, end, _ in g.CHAINS:
        table = CHAIN_TABLE[symbol]
        for name, stores, _ in g.read_chain(exe, image, start, end):
            for store in stores:
                names, _ = out.setdefault(table, {}).setdefault(f"{store:#x}", (set(), None))
                names.add(fold_hash(image.c_string(name)))
                out[table][f"{store:#x}"] = (names, "load" if store in report else "code")
    return out, len(report), sites


def index_entries(schema, data):
    db = schema["database"]
    raw = open(os.path.join(data, "index.dat"), "rb").read()
    fields = {f["name"]: f for f in db["index_entry"]["fields"]}
    out = []
    for k in range(db["index_entries"]):
        at = db["index_header"]["size"] + k * db["index_entry"]["size"]

        def s32(name):
            f = fields[name]
            return struct.unpack("<i", raw[at + f["offset"]:at + f["offset"] + 4])[0]
        f = fields["file"]
        name = raw[at + f["offset"]:at + f["offset"] + f["size"]].split(b"\0")[0].decode("cp1252")
        out.append({"file": name, "table_id": s32("table_id"), "count": s32("count"), "offset": s32("offset")})
    return out


def name_spots(schema, data, table):
    """(path, offset of the name field, name) of each row of a schema table, read through the schema."""
    t = schema["tables"][table]["database"]
    rec = schema["records"][t["record"]]
    field = next(f for f in rec["fields"] if f["name"] == "name")
    out = []
    for e in index_entries(schema, data):
        if e["table_id"] not in t["table_ids"] or e["count"] <= 0:
            continue
        path = next(os.path.join(data, n) for n in os.listdir(data) if n.lower() == e["file"].lower())
        with open(path, "rb") as f:
            f.seek(e["offset"])
            raw = f.read(e["count"] * rec["size"])
        for r in range(e["count"]):
            at = r * rec["size"] + field["offset"]
            out.append((path, e["offset"] + at, raw[at:at + field["size"]].split(b"\0")[0]))
    return out


def renamed_copy(schema, data, tmp, wanted):
    """A copy of the data folder in which each row of the six tables for which wanted(table, name) is true gets the
    first byte of its name changed to "~", which starts no name of a chain."""
    copy = os.path.join(tmp, f"data-{len(os.listdir(tmp))}")
    shutil.copytree(data, copy)
    for table in FIRST_ID:
        for path, at, name in name_spots(schema, copy, table):
            if name and wanted(table, name):
                with open(path, "r+b") as f:
                    f.seek(at)
                    f.write(b"~")
    return copy


def original_load(exe, data):
    import cases_database
    from original import Original
    original = Original(exe, os.path.join(os.path.dirname(os.path.abspath(exe)), "Data"))
    return cases_database.OriginalLoad(original, data)


def boxes(load):
    return sum(1 for line in load.errors if line == BOX_LINE)


def check_original(schema, exe, nn, sites):
    """Part 2: the original's load on the data folder next to the exe. sites: the number of checks of the key ids
    that shows a box each."""
    problems = []
    data = os.path.join(os.path.dirname(os.path.abspath(exe)), "Data")
    entries = [(t, e) for t, es in nn["tables"].items() for e in es]
    loads = sum(1 for _, e in entries if "load" in e["why"])
    listed = {t: set().union(*(set(e["names"]) for e in es)) for t, es in nn["tables"].items()}

    load = original_load(exe, data)
    rows = load.snapshots["staff"]            # the tables at the call of 0x601a40
    if load.result != 1 or load.errors:
        problems.append(f"the original's load of {data} gave {load.result}, error lines {load.errors[:5]}")
    for table, e in entries:
        k = load.keys[int(e["key"], 16)]
        if k < 0:
            if "load" in e["why"]:
                problems.append(f"{table} {e['key']}: no row after the original's load")
            continue
        base, count, size = rows.bases[FIRST_ID[table]]
        name = rows.tables[FIRST_ID[table]][k * size + 4:(k + 1) * size].split(b"\0")[0]
        if fold_hash(name) not in e["names"]:
            problems.append(f"{table} {e['key']}: the original stores row {k}, whose name is not in the entry")
    with tempfile.TemporaryDirectory() as tmp:
        everything = original_load(exe, renamed_copy(schema, data, tmp, lambda t, n: True))
        only_listed = original_load(exe, renamed_copy(schema, data, tmp, lambda t, n: fold_hash(n) in listed[t]))
        soton = original_load(exe, renamed_copy(schema, data, tmp, lambda t, n: t == "club" and n == NEEDED_NAME))
    if boxes(everything) != sites:
        problems.append(f"with every name gone the original shows {boxes(everything)} boxes, the code has {sites} "
                        f"checks of the {loads} load entries")
    if boxes(only_listed) != boxes(everything):
        problems.append(f"with the listed names gone the original shows {boxes(only_listed)} boxes, with every "
                        f"name gone {boxes(everything)}: a checked key id has a name that the list lacks")
    still = [e["key"] for _, e in entries if only_listed.keys[int(e["key"], 16)] >= 0]
    if still:
        problems.append(f"with the listed names gone {len(still)} key ids still hold a row: {still[:5]}")
    if boxes(soton) != 1 or soton.keys[int(NEEDED, 16)] != -1:
        problems.append(f"with Southampton gone the original shows {boxes(soton)} boxes and key {NEEDED} is "
                        f"{soton.keys[int(NEEDED, 16)]}")
    if not problems:
        print(f"PASS  the original's load: {sites} boxes ({loads} key ids) with the listed names gone, 1 without "
              f"Southampton, every key id holds a row of its names")
    return problems


def main(argv):
    args = argv[1:]
    schema_path = os.path.join(REPO, "packaging", "schema.json")
    if "--schema" in args:
        i = args.index("--schema")
        schema_path = args[i + 1]
        del args[i:i + 2]
    if not args or not os.path.isfile(args[0]) or not shutil.which("objdump"):
        print("SKIP  needs cm0102.exe and objdump")
        return SKIP
    try:
        import unicorn  # noqa: F401  (the emulator of tests/diff)
    except ImportError:
        print("SKIP  needs unicorn: run with the python of RECOMP_PYTHON")
        return SKIP
    exe, folders = args[0], args[1:]
    schema = json.load(open(schema_path))
    nn = schema.get("needed_names")
    if not isinstance(nn, dict) or not isinstance(nn.get("tables"), dict):
        print(f"FAIL  {schema_path} has no needed_names")
        return 1

    # 1. The code.
    expected, reported, sites = from_exe(exe)
    problems = []
    for table in sorted(set(expected) | set(nn["tables"])):
        want = expected.get(table, {})
        got = nn["tables"].get(table, [])
        if [e["key"] for e in got] != sorted(want, key=lambda k: int(k, 16)):
            problems.append(f"{table}: the key ids differ from the code ({len(got)} listed, {len(want)} in the code)")
        for e in got:
            names, reason = want.get(e["key"], (set(), None))
            if e["key"] in want and set(e["names"]) != names:
                problems.append(f"{table}: key {e['key']} has other names than the code")
            if e["key"] in want and e["why"][0] != reason:
                problems.append(f"{table}: key {e['key']} has the reasons {e['why']}, the code says {reason}")
    loads = sum(1 for es in nn["tables"].values() for e in es if "load" in e["why"])
    if loads != reported:
        problems.append(f"{loads} load entries, the code checks {reported} key ids")
    # 3. The clubs of slice 3.
    clubs = {e["key"]: set(e["names"]) for e in nn["tables"].get("club", [])}
    if fold_hash(NEEDED_NAME) not in clubs.get(NEEDED, set()):
        problems.append(f"Southampton is not in club key {NEEDED}")
    every = set().union(*(set(e["names"]) for es in nn["tables"].values() for e in es))
    for name in FREE_NAMES:
        if fold_hash(name) in every:
            problems.append(f"{name.decode()} is listed, but its delete showed no box")
    if not problems:
        print(f"PASS  {sum(len(es) for es in nn['tables'].values())} entries match the code of 0x601a40 in "
              f"{os.path.basename(exe)}, {loads} of them checked at load")
    # 2. The original's load.
    problems += check_original(schema, exe, nn, sites)

    # 4. The shipped data.
    checked = 0
    for data in folders:
        if not os.path.isfile(os.path.join(data, "index.dat")):
            print(f"SKIP  {data}: no index.dat")
            continue
        checked += 1
        missing = []
        for table, entries in nn["tables"].items():
            have = {fold_hash(name) for _, _, name in name_spots(schema, data, table)}
            missing += [f"{table} {e['key']}" for e in entries if "load" in e["why"] and not have & set(e["names"])]
        if missing:
            problems.append(data)
            print(f"FAIL  {data}: no row has a name of {len(missing)} entries: {', '.join(missing[:10])}")
        else:
            print(f"PASS  {data}: every load entry has a row")
    for p in problems:
        if not p.startswith("/"):
            print(f"FAIL  {p}")
    if problems:
        return 1
    if not checked:
        print("SKIP  no data folder with index.dat")
        return SKIP
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
