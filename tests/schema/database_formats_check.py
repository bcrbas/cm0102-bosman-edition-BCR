#!/usr/bin/env python3
"""Reads database folders through the schema file and compares them with the original's load (editor slice G7).

Usage:
    <python with unicorn> tests/schema/database_formats_check.py <cm0102.exe 3.9.68> <data folder>...
        [--schema <schema.json>]

tests/schema/database_check.py compares the schema with the hand port's loader, which does not read the Update Team
forms: staff (table id 6) in format 2 and table id 22. This script runs the original's load FUN_00528540 in the
emulator of the differential test (tests/diff/original.py, tests/diff/cases_database.py) and checks, for each data
folder:
    - each index.dat entry with records has a record in the schema: the database_formats entry of its table id and
      format, else the database.table_ids entry when it lists the format;
    - the entry's records read through that record are byte for byte the rows of the original's table after the
      reads (before the id pass, so a link holds the value of the file), at the rows of the schema's table (the
      records of its table ids in order). The club reader gives reputation 0 the value 1 (0x54dc35), which is
      allowed. A format 1 staff entry is read through staff_file and the original converts it (0x52caa1): its rows
      are compared after the conversion, field by field with the staff record, where the names match;
    - the rows of a format 2 staff entry and of a table id 22 entry after the id pass: every byte outside the
      record's links equals the file (so no link is typed as a number), and each link value v with
      0 <= v < rows of the target is the address of row v of the target table.
Exit code 0 when all pass, 1 on a difference, 77 (skip) without unicorn, the exe or a data folder.
"""
import json
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.normpath(os.path.join(HERE, "..", ".."))
SKIP = 77
sys.path.insert(0, os.path.join(REPO, "tests", "diff"))

# The table global of each schema table in cases_database.TABLES, by its first table id.
FIRST_ID = {"club": 0, "colour": 2, "continent": 3, "nation": 4, "stadium": 5, "staff": 6, "official": 7,
            "non_player": 9, "player": 10, "staff_comp": 11, "club_comp": 12, "first_name": 13, "second_name": 14,
            "common_name": 15, "staff_history": 17, "staff_comp_history": 18, "comp_history": 19, "city": 21,
            "preferences": 22}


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
        out.append({"file": name, "table_id": s32("table_id"), "count": s32("count"), "offset": s32("offset"),
                    "format": s32("format")})
    return out


def record_of(schema, tid, fmt):
    """The schema's record for a table id and format, or None."""
    for e in schema.get("database_formats", []):
        if e["table_id"] == tid and e["format"] == fmt:
            return e["record"], e["table"]
    for e in schema["database"]["table_ids"]:
        if e["table_id"] == tid and fmt in e["formats"]:
            return e["record"], e["table"]
    return None


def read_file(data, name, offset, size):
    path = next(os.path.join(data, n) for n in os.listdir(data) if n.lower() == name.lower())
    with open(path, "rb") as f:
        f.seek(offset)
        return f.read(size)


def check_folder(schema, exe, data, cases_database, Original):
    problems = []
    records = schema["records"]
    entries = index_entries(schema, data)
    original = Original(exe, os.path.join(os.path.dirname(os.path.abspath(exe)), "Data"))
    load = cases_database.OriginalLoad(original, data)
    if load.result != 1 or load.errors:
        return [f"the original's load gave {load.result}, error lines {load.errors[:3]}"]
    read, resolved = load.snapshots["read"], load.snapshots["resolved"]
    start = {}                       # rows of a schema table already taken by its earlier table ids
    checked = 0
    for e in entries:
        tid, fmt, count = e["table_id"], e["format"], e["count"]
        if count <= 0:
            continue
        found = record_of(schema, tid, fmt)
        if not found:
            problems.append(f"{e['file']}: table id {tid} format {fmt} has no record in the schema")
            continue
        rname, table = found
        rec = records[rname]
        size = rec["size"]
        raw = read_file(data, e["file"], e["offset"], count * size)
        if len(raw) != count * size:
            problems.append(f"{e['file']}: {len(raw)} bytes from offset {e['offset']}, {count} records of {size}")
            continue
        first = start.get(table, 0)
        start[table] = first + count
        base, rows, native = read.bases[FIRST_ID[table]]
        mem = read.tables[FIRST_ID[table]]
        if rows < first + count:
            problems.append(f"{e['file']}: the original's table {table} has {rows} rows, the schema needs "
                            f"{first + count}")
            continue
        if rname == "staff_file":
            # The original converts the 157-byte form (0x52caa1, before the id pass): compare the fields of the
            # same name and size that are not links.
            mem_fields = {f["name"]: f for f in records["staff"]["fields"] if f["type"] != "link"}
            wrong = {}
            cmem = mem
            for r in range(count):
                for f in rec["fields"]:
                    m = mem_fields.get(f["name"])
                    if not m or m["size"] != f["size"]:
                        continue
                    a = raw[r * size + f["offset"]:r * size + f["offset"] + f["size"]]
                    b = cmem[(first + r) * native + m["offset"]:(first + r) * native + m["offset"] + m["size"]]
                    if a != b:
                        wrong[f["name"]] = wrong.get(f["name"], 0) + 1
            for name, n in wrong.items():
                problems.append(f"{e['file']} staff_file field {name}: {n} of {count} rows differ")
            checked += count
            continue
        if native != size:
            problems.append(f"{e['file']}: record {rname} has {size} bytes, the original's rows {native}")
            continue
        got = mem[first * size:(first + count) * size]
        if got != raw:
            rep = next((f for f in rec["fields"] if f["name"] == "reputation"), None) if rname == "club" else None
            bad = 0
            for r in range(count):
                a, b = raw[r * size:(r + 1) * size], got[r * size:(r + 1) * size]
                if a == b:
                    continue
                if rep:
                    o = rep["offset"]
                    if a[:o] == b[:o] and a[o + 2:] == b[o + 2:] and a[o:o + 2] == b"\0\0" and b[o:o + 2] == b"\1\0":
                        continue
                bad += 1
                if bad == 1:
                    first_bad = (r, a.hex(), b.hex())
            if bad:
                problems.append(f"{e['file']} table id {tid} ({rname}): {bad} of {count} rows differ, first row "
                                f"{first_bad[0]}: file {first_bad[1][:80]}, original {first_bad[2][:80]}")
        checked += count
        if table in ("staff", "preferences"):
            problems += resolved_rows(rec, raw, count, first, resolved, table, e["file"])
    print(f"{'FAIL' if problems else 'ok  '}  {data}: {checked} records compared")
    for p in problems:
        print(f"      {p}")
    return problems


def resolved_rows(rec, raw, count, first, resolved, table, name):
    """The rows of a staff or preferences entry after the id pass (before the staff pass): every byte outside the
    record's link fields equals the file, and each link value v with 0 <= v < rows of its target is the address of
    row v of the target table. A link that the schema typed as a number would differ from the file here."""
    problems = []
    base, rows, size = resolved.bases[FIRST_ID[table]]
    mem = resolved.tables[FIRST_ID[table]][first * size:(first + count) * size]
    links = [f for f in rec["fields"] if f["type"] == "link"]
    plain = bytearray(raw)
    other = bytearray(mem)
    for f in links:
        for r in range(count):
            at = r * size + f["offset"]
            plain[at:at + f["size"]] = other[at:at + f["size"]] = b"\0" * f["size"]
    if plain != other:
        bad = sum(1 for r in range(count) if plain[r * size:(r + 1) * size] != other[r * size:(r + 1) * size])
        problems.append(f"{name} {rec_name(rec, table)}: {bad} of {count} rows differ outside the links after the id "
                        f"pass")
    for f in links:
        tb, trows, tsize = resolved.bases[FIRST_ID[f["target"]]]
        tested = wrong = 0
        for r in range(count):
            for k in range(f["count"]):
                o = r * size + f["offset"] + 4 * k
                v = struct.unpack("<i", raw[o:o + 4])[0]
                if not 0 <= v < trows:
                    continue
                tested += 1
                if struct.unpack("<I", mem[o:o + 4])[0] != tb + v * tsize:
                    wrong += 1
        if not tested:
            print(f"      {table}.{f['name']} -> {f['target']}: no link to test in {count} rows")
        elif wrong:
            problems.append(f"{name} {table} link {f['name']} -> {f['target']}: {wrong} of {tested} values are not "
                            f"the row they name")
        else:
            print(f"      {table}.{f['name']} -> {f['target']}: {tested} links are the rows they name")
    return problems


def rec_name(rec, table):
    return f"table {table} ({rec['size']}-byte rows)"


def main(argv):
    argv = list(argv)
    schema_path = os.path.join(REPO, "packaging", "schema.json")
    if "--schema" in argv:
        k = argv.index("--schema")
        schema_path = argv[k + 1]
        del argv[k:k + 2]
    if len(argv) < 3:
        print(__doc__)
        return 2
    try:
        import cases_database
        from original import Original
    except ImportError as e:
        print(f"skip: {e} (run with the python of RECOMP_PYTHON, which has unicorn)")
        return SKIP
    exe = argv[1]
    folders = [d for d in argv[2:] if os.path.exists(os.path.join(d, "index.dat"))]
    if not os.path.exists(exe) or not folders:
        print("skip: no exe or no data folder with index.dat")
        return SKIP
    schema = json.load(open(schema_path))
    bad = sum(1 for d in folders if check_folder(schema, exe, d, cases_database, Original))
    print("PASS" if not bad else f"FAIL: {bad} data folders differ")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
