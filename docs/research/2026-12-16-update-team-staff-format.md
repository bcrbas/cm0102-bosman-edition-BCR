# Update Team staff format in the schema (editor slice G7)

Date 2026-12-16. Slice G7 of the Bosman Editor full spec (decision Q684). Original: `clean-3968/cm0102.exe` 3.9.68,
virtual addresses, read in the disassembly.

## The two forms

Of the 50 database folders in `test-fixtures/databases`, 49 list staff (table id 6) in format 2 and have a table id 22
entry in format 1, both in `staff.dat`. Only the 3.9.68 data has staff in format 1 and no table id 22. The folders
"Original 3.9.60 Swedish_fixed" and "Original 3.9.65 Swedish_fixed" use the format 2 form too.

| Entry | Reader | Format check | Record |
|---|---|---|---|
| table id 6, format 2 | 0x54e630, called at 0x52c2b0 | box for any format but 2 (0x54e641) | 110 bytes (0x6e), plain fread |
| table id 6, format 1 | 0x54e780, called at 0x52c1f0 | box for any format but 1 | 157 bytes (0x9d), then converted |
| table id 22, format 1 | 0x54fc10, called at 0x52c370 | box for any format but 1 (0x54fc21) | 52 bytes (0x34), plain fread |

- The sizing loop gives table id 22 the entry's count plus the manager rows (0x529b9a, the block at [0xae23c8]).
- The staff_file conversion (0x52caa1) runs only when the format 1 block [0xae2404] exists. With format 2 the load
  goes straight to the id pass (jump to 0x52d1a1), so a staff row keeps the bytes of the file.
- A database with a format 1 staff entry and a table id 22 entry stops at an error box (0x52cb21, preferences block
  already there).
- The id pass makes each link of a staff row a row of its table (0x532718). The prefs field (+0x65) is a row of
  table id 22.

The 110-byte form is the staff record that the schema already gives for a save, with the same links. The hand port
of `src/cm3/database.c` does not read either form (`read_tables`: "The 110-byte reader FUN_0054e630 ... is not
ported").

## What the schema says

Within schema version 1, as growth:

- `database.table_ids` gains table id 22 at its end: table `preferences`, record `preferences`, format 1.
- `tables.preferences` gains its `database` key (table id 22).
- A new top-level list `database_formats` holds a second record for a table id in a format that `database.table_ids`
  does not list for it. Its one entry: table id 6, table `staff`, format 2, record `staff`. `database.table_ids` keeps
  one entry per table id, as the version 1 file promises.

An app of version 1 that does not know `database_formats` still reads the 3.9.68 data as before and still refuses
staff in format 2.

## Proof

`tests/schema/database_formats_check.py` runs the original's load (0x528540) in the emulator of the differential
test, on each data folder. Every index.dat entry with records, read through the schema, is byte for byte the rows
that the original holds after its reads (the club reader's reputation 0 to 1 allowed). For the staff rows in format
2 and the table id 22 rows, after the id pass every byte outside the links still equals the file, and every link that
names a row in range points at that row. All 50 folders pass. Control runs fail as they
should: a schema without `database_formats`, one with `staff_file` for format 2, one with the prefs link aimed at
`player`, one with the prefs and club links typed as s32, and one with a wrong index offset field.
