/* Do the rows of a .lng file still name the records of the database? (season_lng.c)
 *
 * The game reads a translated name by row: record i gets the names of .lng row i (database_load_language_names
 * 0x5339a0). The counts of the header say nothing of the rows themselves: an editor can delete a club and create
 * one in the same database, and every count stays the same while each later row now holds another club. The
 * records hold the English names of the data at the fit (season_lng.c), so the test is the English name of each
 * row: record i against eng.lng row i.
 *
 * An accent is left out of the test. The 3.9.68 data holds the two clubs Fenix (rows 3980 and 3981, "F\xe9nix" and
 * "F\xeanix") in the other order than eng.lng: the original reads them so, and the base game must take the same
 * path as before (no file written). Both rows still name a club Fenix. */
#include "season_lng_rows.h"

#include <stddef.h>

/* The letter without its accent, Windows-1252; any other byte is itself. */
static uint8_t plain(uint8_t c)
{
    static const char upper[] = "AAAAAA_CEEEEIIIIDNOOOOO_OUUUUY__";     /* 0xc0..0xdf */
    static const char lower[] = "aaaaaa_ceeeeiiiidnooooo_ouuuuy_y";     /* 0xe0..0xff */
    if (c >= 0xc0 && c <= 0xdf && upper[c - 0xc0] != '_') return (uint8_t)upper[c - 0xc0];
    if (c >= 0xe0 && lower[c - 0xe0] != '_') return (uint8_t)lower[c - 0xe0];
    switch (c) {
    case 0x8a: return 'S';
    case 0x9a: return 's';
    case 0x8e: return 'Z';
    case 0x9e: return 'z';
    case 0x9f: return 'Y';
    default: return c;
    }
}

int lng_same_name(const uint8_t *a, const uint8_t *b)
{
    for (int i = 0; i < 51; i++) {
        uint8_t x = a[i], y = b[i];
        if (!x || !y) return !x && !y;
        if (x != y && plain(x) != plain(y)) return 0;
    }
    return 1;
}

int lng_moved_rows(const uint8_t *const *names, int rows, const uint8_t *entries, uint32_t entry, int entry_rows,
                   int *first)
{
    int moved = 0;
    if (first) *first = -1;
    for (int i = 0; i < rows; i++) {
        if (!names[i]) continue;
        if (i < entry_rows && lng_same_name(names[i], entries + (size_t)i * entry)) continue;
        if (first && *first < 0) *first = i;
        moved++;
    }
    return moved;
}
