/* The .lng rows against the records (src/recomp_rt/win/season_lng_rows.h, season_lng.c).
 *
 * 1. Names: the same name, an accent left out ("F\xe9nix" and "F\xeanix"), a case is not an accent, another
 *    name, one name the start of the other, 51 bytes with no 0.
 * 2. Rows that fit: no row moved, the first row -1.
 * 3. The two Fenix rows of the 3.9.68 data (each names the other's accent) fit: the base game writes nothing.
 * 4. A delete and a create with equal counts: a club out at row 2, a new club last. Every row from 2 on moved.
 * 5. A row with no record is never read, so it never moves. A record past the rows of the file moves.
 * 6. A rename at equal counts moves its row only. */
#include "season_lng_rows.h"

#include <stdio.h>
#include <string.h>

#define ENTRY 0x4f

static int fails;

static void expect(int got, int want, const char *what)
{
    if (got == want) return;
    printf("FAIL %s: %d, not %d\n", what, got, want);
    fails++;
}

static void name51(uint8_t *out, const char *s)
{
    memset(out, 0, 51);
    memcpy(out, s, strlen(s) < 51 ? strlen(s) : 51);
}

/* An eng.lng section of ENTRY-byte entries, a junk byte after each name so that a test that reads past 51 fails. */
static void file_of(uint8_t *file, const char *const *names, int n)
{
    memset(file, 0x55, (size_t)n * ENTRY);
    for (int i = 0; i < n; i++) name51(file + (size_t)i * ENTRY, names[i]);
}

static int moved(const char *const *records, int rows, const uint8_t *file, int file_rows, int *first)
{
    uint8_t store[16][51];
    const uint8_t *names[16];
    for (int i = 0; i < rows; i++) {
        if (records[i]) name51(store[i], records[i]), names[i] = store[i];
        else names[i] = NULL;
    }
    return lng_moved_rows(names, rows, file, ENTRY, file_rows, first);
}

int main(void)
{
    uint8_t a[51], b[51];
    /* 1 */
    name51(a, "Arsenal"), name51(b, "Arsenal");
    expect(lng_same_name(a, b), 1, "the same name");
    name51(a, "F\xe9nix"), name51(b, "F\xeanix");
    expect(lng_same_name(a, b), 1, "an accent left out");
    name51(a, "\xc5lesund"), name51(b, "Alesund");
    expect(lng_same_name(a, b), 1, "an accent on a capital");
    name51(a, "Fenix"), name51(b, "FENIX");
    expect(lng_same_name(a, b), 0, "a case is not an accent");
    name51(a, "Grimsby Town"), name51(b, "Grindav\xedk");
    expect(lng_same_name(a, b), 0, "another name");
    name51(a, "Bury"), name51(b, "Bury Town");
    expect(lng_same_name(a, b), 0, "one name the start of the other");
    expect(lng_same_name(b, a), 0, "one name the start of the other, turned");
    name51(a, "\xe6"), name51(b, "a");
    expect(lng_same_name(a, b), 0, "a letter with no plain form stays itself");
    memset(a, 'x', 51), memset(b, 'x', 51);
    expect(lng_same_name(a, b), 1, "51 bytes with no 0");
    b[50] = 'y';
    expect(lng_same_name(a, b), 0, "51 bytes with no 0, the last differs");

    uint8_t file[16 * ENTRY];
    int first;
    /* 2 */
    static const char *const base[] = {"Arsenal", "Bury", "Grimsby Town", "Grindav\xedk", "Hull City", "England"};
    file_of(file, base, 6);
    expect(moved(base, 6, file, 6, &first), 0, "rows that fit");
    expect(first, -1, "rows that fit: first");
    /* 3 */
    static const char *const fenix_file[] = {"Arsenal", "F\xeanix", "F\xe9nix", "Hull City"};
    static const char *const fenix_data[] = {"Arsenal", "F\xe9nix", "F\xeanix", "Hull City"};
    file_of(file, fenix_file, 4);
    expect(moved(fenix_data, 4, file, 4, &first), 0, "the two Fenix rows of 3.9.68");
    /* 4 */
    static const char *const swap[] = {"Arsenal", "Bury", "Grindav\xedk", "Hull City", "Bosman Town", "England"};
    file_of(file, base, 6);
    expect(moved(swap, 6, file, 6, &first), 3, "a delete and a create: rows 2, 3 and 4 moved");
    expect(first, 2, "a delete and a create: first");
    /* 5 */
    static const char *const holes[] = {"Arsenal", NULL, "Grimsby Town", NULL, "Hull City", "England", "Wales"};
    expect(moved(holes, 6, file, 6, &first), 0, "rows with no record");
    expect(moved(holes, 7, file, 6, &first), 1, "a record past the file");
    expect(first, 6, "a record past the file: first");
    /* 6 */
    static const char *const renamed[] = {"Arsenal", "Bury", "Grimsby", "Grindav\xedk", "Hull City", "England"};
    expect(moved(renamed, 6, file, 6, &first), 1, "a rename");
    expect(first, 2, "a rename: first");

    if (fails) return 1;
    printf("lng_rows: all passed\n");
    return 0;
}
