/* Do the rows of a .lng file still name the records of the database? (season_lng.c, season_lng_rows.c) */
#ifndef SEASON_LNG_ROWS_H
#define SEASON_LNG_ROWS_H

#include <stdint.h>

/* 1 when two names (51 bytes, Windows-1252, cut at the first 0) are the same name when an accent on a letter is
 * left out: "F\xe9nix" and "F\xeanix" are the same, "Grimsby Town" and "Grindavik" are not. */
int lng_same_name(const uint8_t *a, const uint8_t *b);

/* The rows of one section whose record has another name than the English .lng entry of the same row.
 * names[i]: the 51-byte name of the record of row i, NULL for a row with no record (it is never read).
 * entries: the section's entries in eng.lng, entry bytes each, entry_rows of them; a row with a record past them
 * counts too. first: the first such row, -1 for none (may be NULL). */
int lng_moved_rows(const uint8_t *const *names, int rows, const uint8_t *entries, uint32_t entry, int entry_rows,
                   int *first);

#endif
