#!/usr/bin/env python3
"""The injury names of player_setup.cfg, read from the code of the original (Bosman Editor slice G2).

Usage:
    python3 tools/research/player_setup_injuries.py <cm0102.exe 3.9.68> [--check packaging/schema.json]

player_setup_injury_from_name 0x7a32e0 compares the name of an INJURY line with each name of its list in turn:
push length, push name, push token, call strncmp 0x946fa0, then "mov al, id" (or "xor al, al" for 0) when they are
equal. The last name (ARTHRITIS) gives 76 when equal and 75 when not (0x7a39fd). The length is often shorter than
the name, so the first name that shares those letters wins. The tool lists each name with its length and id, then
the names that give their own injury and those that give another one. With --check it exits 1 when schema.json's
text_files player_setup.cfg injuries, injury_aliases (names, lengths, ids) and default_injury differ from the code.

Needs capstone (pip install capstone).
"""
import json
import os
import sys

import capstone

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "recomp"))
from pe import Image  # noqa: E402

START, END = 0x7a32e0, 0x7a3a06       # player_setup_injury_from_name, up to the padding after its last ret
LAST_EQUAL, LAST_OTHER = 76, 75        # 0x7a39fd: neg eax; sbb al, al; add eax, 0x4c


def text(image, addr):
    return image.read(addr, 80).split(b"\0")[0].decode("latin-1")


def table(image):
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    rows, length, name, pending = [], None, None, None
    for i in md.disasm(image.read(START, END - START), START):
        if i.mnemonic == "push" and i.op_str.startswith("0xa6"):
            name = text(image, int(i.op_str, 16))
        elif i.mnemonic == "push" and i.op_str[:1].isdigit():
            length = int(i.op_str, 0)
        elif i.mnemonic == "call":
            pending = (name, length)
        elif pending and i.mnemonic == "mov" and i.op_str.startswith("al,"):
            rows.append((*pending, int(i.op_str.split(",")[1], 0)))
            pending = None
        elif pending and i.mnemonic == "xor" and i.op_str == "al, al":
            rows.append((*pending, 0))
            pending = None
    if not pending:
        raise SystemExit("player_setup_injuries: the last compare (ARTHRITIS) was not found")
    rows.append((*pending, LAST_EQUAL))
    return rows


def game_id(rows, token):
    """The id 0x7a32e0 gives a token: strncmp(token, name, length) == 0 for the first row that matches."""
    for name, length, id_ in rows:
        if token[:length] == name[:length]:
            return id_
    return LAST_OTHER


def main(argv):
    if len(argv) < 2:
        print(__doc__)
        return 2
    rows = table(Image(argv[1]))
    own = [(n, i) for n, _, i in rows if game_id(rows, n) == i]
    other = [(n, game_id(rows, n)) for n, _, i in rows if game_id(rows, n) != i]
    for n, length, i in rows:
        print(f"{n}\t{length}\t{i}\t{game_id(rows, n)}")
    print(f"{len(own)} names give their own injury, {len(other)} give another one, a name that matches none {LAST_OTHER}")
    if "--check" in argv:
        f = json.load(open(argv[argv.index("--check") + 1], encoding="utf-8"))["text_files"]["player_setup.cfg"]
        length = {n: k for n, k, _ in rows}
        want = ([[n, length[n], i] for n, i in own], [[n, length[n], i] for n, i in other], LAST_OTHER)
        have = ([[e["name"], e["bytes_compared"], e["id"]] for e in f["injuries"]],
                [[e["name"], e["bytes_compared"], e["id"]] for e in f["injury_aliases"]], f["default_injury"])
        if have != want:
            print("FAIL  schema.json's injury names differ from the code")
            return 1
        print("PASS  schema.json's injury names equal the code")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
