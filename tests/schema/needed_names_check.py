#!/usr/bin/env python3
"""Checks needed_names of the schema file against the code of cm0102.exe and the shipped databases (editor slice G8).

Usage:
    python3 tests/schema/needed_names_check.py <cm0102.exe 3.9.68> <data folder>... [--schema <schema.json>]

needed_names (tools/schema/make_schema.c put_needed_names) lists, for each key id that set_key_ids 0x601a40 checks
after its name chains (0x6043ac..0x60ba80; the box index.cpp 5809 at 0x60d780 for each one still -1), the hashes of
the names that set it. make_schema builds the list from src/cm3/key_ids_table.c and the names of the exe. This script
builds it again from the exe's code alone: it reads the checks and the chains with objdump through the reader of
tools/research/gen_key_ids.py and hashes the names with hashlib. The checks:
    - needed_names lists the same key ids, in address order, in the same tables, with the same set of names each;
    - Southampton is the key id 0x9d0260 of the clubs (slice 3: a database without it shows the box at load), and
      Grimsby Town, Tiverton Town and Frickley Athletic are in no entry (slice 3 deleted them with no box);
    - in each data folder, read through the schema as an editor reads it, every entry has a row with one of its
      names: else the game would show the box on that shipped database.
Exit code 0 when all pass, 1 on a difference, 77 (skip) without the exe or objdump.
"""
import hashlib
import json
import os
import shutil
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.normpath(os.path.join(HERE, "..", ".."))
SKIP = 77
sys.path.insert(0, os.path.join(REPO, "tools", "research"))

# The chains of gen_key_ids.CHAINS and the schema table whose rows each one matches (the loops of 0x601a40 at
# 0x60386c colours, 0x60420d nations, 0x604241 club and nation comps, 0x604278 continents, 0x604347 staff comps,
# 0x604378 clubs).
CHAIN_TABLE = {"g_key_colour_chain": "colour", "g_key_nation_chain": "nation", "g_key_club_comp_chain": "club_comp",
               "g_key_continent_chain": "continent", "g_key_staff_comp_chain": "staff_comp",
               "g_key_club_chain": "club"}
NEEDED = "0x9d0260"
NEEDED_NAME = b"Southampton"
FREE_NAMES = (b"Grimsby Town", b"Tiverton Town", b"Frickley Athletic")


def fold_hash(name):
    """The hash of needed_names: SHA-256 of the name with A..Z as a..z, first 16 hex digits."""
    folded = bytes(c + 0x20 if 0x41 <= c <= 0x5A else c for c in name)
    return hashlib.sha256(folded).hexdigest()[:16]


def from_exe(exe):
    """{table: {key: set of hashes}} for the key ids that 0x601a40 checks, from the code of the exe."""
    import gen_key_ids as g
    image = g.Image(exe)
    report = g.reported_globals(exe)
    out = {}
    for symbol, start, end, _ in g.CHAINS:
        table = CHAIN_TABLE[symbol]
        for name, stores, _ in g.read_chain(exe, image, start, end):
            for store in stores:
                if store in report:
                    out.setdefault(table, {}).setdefault(f"{store:#x}", set()).add(fold_hash(image.c_string(name)))
    return out, len(report)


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


def table_names(schema, data, table):
    """The names of the rows of a schema table in a data folder, read through the schema."""
    t = schema["tables"][table]["database"]
    rec = schema["records"][t["record"]]
    field = next(f for f in rec["fields"] if f["name"] == "name")
    names = set()
    for e in index_entries(schema, data):
        if e["table_id"] not in t["table_ids"] or e["count"] <= 0:
            continue
        path = next(os.path.join(data, n) for n in os.listdir(data) if n.lower() == e["file"].lower())
        with open(path, "rb") as f:
            f.seek(e["offset"])
            raw = f.read(e["count"] * rec["size"])
        for r in range(e["count"]):
            at = r * rec["size"] + field["offset"]
            names.add(raw[at:at + field["size"]].split(b"\0")[0])
    return names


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
    exe, folders = args[0], args[1:]
    schema = json.load(open(schema_path))
    nn = schema.get("needed_names")
    if not isinstance(nn, dict) or not isinstance(nn.get("tables"), dict):
        print(f"FAIL  {schema_path} has no needed_names")
        return 1
    expected, reported = from_exe(exe)
    problems = []
    listed = 0
    for table in sorted(set(expected) | set(nn["tables"])):
        want = expected.get(table, {})
        got = nn["tables"].get(table, [])
        listed += len(got)
        keys = [e["key"] for e in got]
        if keys != sorted(want, key=lambda k: int(k, 16)):
            problems.append(f"{table}: the key ids differ from the code ({len(keys)} listed, {len(want)} in the code)")
        for e in got:
            if e["key"] in want and set(e["names"]) != want[e["key"]]:
                problems.append(f"{table}: key {e['key']} has other names than the code")
    if listed != reported:
        problems.append(f"{listed} entries, the code checks {reported} key ids")
    clubs = {e["key"]: set(e["names"]) for e in nn["tables"].get("club", [])}
    if fold_hash(NEEDED_NAME) not in clubs.get(NEEDED, set()):
        problems.append(f"Southampton is not in club key {NEEDED}")
    every = set().union(*(set(e["names"]) for t in nn["tables"].values() for e in t)) if listed else set()
    for name in FREE_NAMES:
        if fold_hash(name) in every:
            problems.append(f"{name.decode()} is listed, but its delete showed no box")
    for p in problems:
        print(f"FAIL  {p}")
    if not problems:
        print(f"PASS  {listed} entries match the key ids that 0x601a40 checks in {os.path.basename(exe)}")
    for data in folders:
        if not os.path.isfile(os.path.join(data, "index.dat")):
            print(f"SKIP  {data}: no index.dat")
            continue
        missing = []
        for table, entries in nn["tables"].items():
            have = {fold_hash(n) for n in table_names(schema, data, table)}
            missing += [f"{table} {e['key']}" for e in entries if not have & set(e["names"])]
        if missing:
            problems.append(data)
            print(f"FAIL  {data}: no row has a name of {len(missing)} entries: {', '.join(missing[:10])}")
        else:
            print(f"PASS  {data}: every entry has a row")
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
