/* A league table with a blank row (F535, the French First Division of a reported save, 0.8.9).
 *
 * The reported save (October 2026 database, a game started on 0.8.6, game date 6 January 2028) holds a Ligue 1 table
 * of 18 rows whose last row names club 0 (UE Olot) with no game played and the values of League::init_table_row
 * 0x687430 (status +0x37 0xff, +0x39 1, +0x3a the club count). Angers SCO has the division Ligue 1 (club +0x57) and
 * no row. The other 17 rows played 34 games each, the results against Angers included, and the division's club list
 * in the league's part holds Angers with its form. So Angers played its 34 fixtures, and
 * League::apply_result_to_table 0x685f60 found no row for it: it finds a row by the club pointer at row +0, home at
 * fixture +0x1c and away at +0x20 (0x685faf..0x685ff9). The row history of positions (+9) of the other rows shows the
 * blank row from the first round on. League::check_complete 0x689ad0 compares the played games of each row (+0x11)
 * with the games of a club (+0xa7), so the edition never ends and FraFirst::start_new_season 0x5bc4d0, which moves
 * the clubs of Ligue 1, Ligue 2 and the National, never runs. The cause of the blank row is not found.
 *
 * The repair, at the load of a saved game. A league (comp +0x43 2) with a table (+0xb1, +0x3e rows of 0x3b bytes)
 * is repaired when exactly one row is blank (no club, or a club of another division, and no game played) and exactly
 * one club whose division is the league's record (+4) has no row. The club goes into the blank row.
 *
 * Its results come from the fixture files fixtures_<year>.tmp of the save (FIXTURE_MANAGER::save_fixtures 0x5ac060
 * writes a u32 count and then each fixture as its 0x4f bytes, 0x5ac1a2; load_fixtures 0x5ac3b0 reads them back), for
 * the edition year and the year after: the game keeps only the year of the game date in memory. A fixture holds the
 * club ids of home and away at +0x0c and +0x10 next to their pointers at +0x1c and +0x20, the record pointer at +0x14,
 * the year and day at +0x28 and +0x2a and the goals at +0x43 and +0x44 (-1 unplayed). The pointers in a file are
 * those of the game that wrote it, so the league's fixtures of a file are the played fixtures between clubs of the
 * table with the record pointer that most of them have (at least as many as the rows). Newest first, a fixture counts
 * when each table club in it still has games of its row to account for, so the fixtures of an earlier edition are
 * left out. The repair goes on only when the fixtures give every other row exactly its played games.
 *
 * Each fixture of the club is copied into game memory with the record and the two club pointers of this game, and goes
 * through apply_result_to_table (thiscall (fixture, rows, count, mark, NULL, NULL), ret 0x18) with the blank row alone
 * as the table. So the original counts the points, the home and away blocks and the totals (0x686452..0x6864b1), and
 * the other rows, which hold the result already, stay as they are. Mark 0 leaves the bytes +0x3d and +0x3e of the
 * copy alone. Head-to-head entries of the row (+5) are left out for the count (with one row the call would write the
 * entry of the other club at index -1, 0x686633), so they keep the values of the blank row. The statuses that the
 * table gave with the blank row in it (+0x37 0 to 7 and 0xfe) go back to 0xff, and the league's
 * update_positions_and_status (vtable +0x94, League 0x684cd0: it sorts the table with 0x6827d0 and sets each status
 * again) runs. Its news of a status may come a second time. The club's history of positions (+9, +0xa7 bytes) gets
 * its final place for each game played.
 *
 * A healthy save has no blank row, so the repair only reads its tables, and its game stays the same.
 * RECOMP_BLANK_ROW=off turns the repair off (tests). */
#include "win.h"
#include "league_blank_row.h"
#include "../rt.h"
#include "../rt_host.h"
#include "../host.h"

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define COMP_TABLE 0xadadfcu            /* Comp ** by record id */
#define COMP_SLOTS 0xadadf8u
#define CLUBS 0xae23b4u
#define CLUB_COUNT 0xae235cu
#define CLUB_SIZE 0x245u
#define TODAY 0xae2c90u                 /* s16 day, s16 year (checks_core.c CHK_GAME_DATE) */
#define ROW 0x3bu
#define FIX 0x4fu
#define F_APPLY 0x685f60u               /* League::apply_result_to_table */
#define MAX_ROWS 64
#define MAX_FIX 4096

static int readable(uint32_t p) { return p >= 0x10000u && p < 0xfff00000u; }

static uint32_t club_at(int32_t id)
{
    uint32_t base = rd32(g_mem, CLUBS);
    if (id < 0 || (uint32_t)id >= rd32(g_mem, CLUB_COUNT) || !readable(base)) return 0;
    return base + CLUB_SIZE * (uint32_t)id;
}

static int club_id(uint32_t club)
{
    uint32_t base = rd32(g_mem, CLUBS), n = rd32(g_mem, CLUB_COUNT);
    if (!readable(club) || !readable(base) || club < base || (club - base) % CLUB_SIZE) return -1;
    uint32_t i = (club - base) / CLUB_SIZE;
    return i < n ? (int)i : -1;
}

typedef struct { uint8_t b[FIX]; int date; } Fix;

static int32_t i32_at(const uint8_t *p) { int32_t v; memcpy(&v, p, 4); return v; }
static int i16_at(const uint8_t *p) { int16_t v; memcpy(&v, p, 2); return v; }

static int newest_first(const void *a, const void *b)
{
    const Fix *x = a, *y = b;
    return y->date - x->date;
}

/* The row of a club in the table, or -1. */
static int row_of(uint32_t table, int rows, uint32_t club)
{
    for (int i = 0; club && i < rows; i++)
        if (rd32(g_mem, table + ROW * (uint32_t)i) == club) return i;
    return -1;
}

/* A club of the table or the missing club. */
static int of_league(uint32_t table, int rows, uint32_t missing, int32_t id)
{
    uint32_t c = club_at(id);
    return c && (c == missing || row_of(table, rows, c) >= 0);
}

static int league_fixture(const uint8_t *f, uint32_t table, int rows, uint32_t missing)
{
    return (int8_t)f[0x43] >= 0 && of_league(table, rows, missing, i32_at(f + 0x0c)) &&
           of_league(table, rows, missing, i32_at(f + 0x10));
}

/* The played fixtures of the league in fixtures_<year>.tmp, added to out; the new count. */
static int file_fixtures(int year, uint32_t table, int rows, uint32_t missing, Fix *out, int n)
{
    char name[32], host[2048];
    snprintf(name, sizeof name, "fixtures_%d.tmp", year);
    if (!win_existing_file(name, host, sizeof host)) return n;
    int fd = host_open(host, O_RDONLY, 0);
    if (fd < 0) return n;
    int64_t size = host_seek(fd, 0, SEEK_END);
    uint8_t *d = size > 4 && size < (1 << 28) ? malloc((size_t)size) : NULL;
    if (d && (host_seek(fd, 0, SEEK_SET) != 0 || host_read(fd, d, (uint32_t)size) != size)) {
        free(d);
        d = NULL;
    }
    host_close(fd);
    if (!d) return n;
    uint32_t count = (uint32_t)i32_at(d);
    if ((uint64_t)count * FIX + 4u > (uint64_t)size) count = (uint32_t)((size - 4) / FIX);
    /* The record pointer that most played fixtures between clubs of the league have. */
    uint32_t best = 0;
    int best_n = 0;
    for (uint32_t k = 0; k < count; k++) {
        const uint8_t *f = d + 4 + FIX * k;
        uint32_t rec = (uint32_t)i32_at(f + 0x14);
        if (rec == best || !league_fixture(f, table, rows, missing)) continue;
        int c = 0;
        for (uint32_t j = 0; j < count; j++) {
            const uint8_t *g = d + 4 + FIX * j;
            c += (uint32_t)i32_at(g + 0x14) == rec && league_fixture(g, table, rows, missing);
        }
        if (c > best_n) { best = rec; best_n = c; }
    }
    if (best_n >= rows)
        for (uint32_t k = 0; k < count && n < MAX_FIX; k++) {
            const uint8_t *f = d + 4 + FIX * k;
            if ((uint32_t)i32_at(f + 0x14) != best || !league_fixture(f, table, rows, missing)) continue;
            memcpy(out[n].b, f, FIX);
            out[n].date = i16_at(f + 0x28) * 400 + i16_at(f + 0x2a);
            n++;
        }
    free(d);
    return n;
}

static int repair(uint32_t league)
{
    uint32_t table = rd32(g_mem, league + 0xb1u), rec = rd32(g_mem, league + 4u);
    int rows = (int16_t)rd16(g_mem, league + 0x3eu);
    if (!readable(table) || !readable(rec) || rows < 2 || rows > MAX_ROWS) return 0;
    int blank = -1, blanks = 0;
    for (int i = 0; i < rows; i++) {
        uint32_t row = table + ROW * (uint32_t)i, club = rd32(g_mem, row);
        int ours = club_id(club) >= 0 && rd32(g_mem, club + 0x57u) == rec;
        if (!ours && g_mem[row + 0x11u] == 0) { blank = i; blanks++; }
    }
    if (blanks != 1) return 0;
    /* The clubs of the division with no row. */
    uint32_t count = rd32(g_mem, CLUB_COUNT), missing = 0;
    int missings = 0;
    for (uint32_t i = 0; i < count && missings < 2; i++) {
        uint32_t club = club_at((int32_t)i);
        if (club && rd32(g_mem, club + 0x57u) == rec && row_of(table, rows, club) < 0) { missing = club; missings++; }
    }
    char name[52];
    snprintf(name, sizeof name, "%.50s", win_str(rec + 4u));
    if (missings != 1) {
        fprintf(stderr, "recomp: league table %s: row %d is blank and %d clubs of the division have no row; not "
                "repaired\n", name, blank, missings);
        return 0;
    }
    /* The fixtures of this edition: newest first, while the rows still have games to account for. */
    static Fix fix[MAX_FIX];
    static int mine[MAX_FIX];
    int n = 0, edition = (int16_t)rd16(g_mem, league + 0x40u), now = (int16_t)rd16(g_mem, TODAY + 2u);
    for (int y = edition - 1; y <= now && y <= edition + 1; y++) n = file_fixtures(y, table, rows, missing, fix, n);
    qsort(fix, (size_t)n, sizeof *fix, newest_first);
    int left[MAX_ROWS], m = 0;
    for (int i = 0; i < rows; i++) left[i] = i == blank ? 0 : (int8_t)g_mem[table + ROW * (uint32_t)i + 0x11u];
    for (int k = 0; k < n; k++) {
        uint32_t h = club_at(i32_at(fix[k].b + 0x0c)), a = club_at(i32_at(fix[k].b + 0x10));
        if (h == missing || a == missing) {
            int o = row_of(table, rows, h == missing ? a : h);
            if (o < 0 || o == blank || left[o] <= 0) continue;
            left[o]--;
            mine[m++] = k;
        } else {
            int x = row_of(table, rows, h), y = row_of(table, rows, a);
            if (x < 0 || y < 0 || left[x] <= 0 || left[y] <= 0) continue;
            left[x]--;
            left[y]--;
        }
    }
    int open = 0;
    for (int i = 0; i < rows; i++) open += left[i];
    int per_club = (int16_t)rd16(g_mem, league + 0xa7u);
    if (open || (per_club > 0 && m > per_club)) {
        fprintf(stderr, "recomp: league table %s: row %d is blank, %.50s has no row, and the fixtures of the save do not "
                "match the table (%d games open, %d of the club, %d fixtures read); not repaired\n", name, blank,
                win_str(missing + 4u), open, m, n);
        return 0;
    }
    uint32_t row = table + ROW * (uint32_t)blank, was = rd32(g_mem, row);
    int was_id = club_id(was);
    wr32(g_mem, row, missing);
    uint32_t h2h = rd32(g_mem, row + 5u);
    wr32(g_mem, row + 5u, 0);
    uint32_t copy = rt_alloc_zero(FIX + 1u);
    Cpu saved = cpu;
    for (int k = m - 1; k >= 0 && !rt_unwinding; k--) {      /* oldest first */
        const Fix *f = &fix[mine[k]];
        memcpy(g_mem + copy, f->b, FIX);
        wr32(g_mem, copy + 0x14u, rec);
        wr32(g_mem, copy + 0x1cu, club_at(i32_at(f->b + 0x0c)));
        wr32(g_mem, copy + 0x20u, club_at(i32_at(f->b + 0x10)));
        cpu.ecx = league;
        uint32_t args[6] = {copy, row, 1, 0, 0, 0};
        rt_callback(F_APPLY, 6, args);
        if (rt_unwinding) return 0;
        cpu = saved;
    }
    rt_free(copy);
    wr32(g_mem, row + 5u, h2h);
    for (int i = 0; i < rows; i++) {
        uint32_t st = table + ROW * (uint32_t)i + 0x37u;
        if (g_mem[st] <= 7 || g_mem[st] == 0xfe) g_mem[st] = 0xff;
    }
    uint32_t vt = rd32(g_mem, league), fn = readable(vt) ? rd32(g_mem, vt + 0x94u) : 0;
    if (readable(fn)) {
        cpu.ecx = league;
        rt_callback(fn, 0, NULL);
        if (rt_unwinding) return 0;
        cpu = saved;
    }
    int place = row_of(table, rows, missing);
    uint32_t hist = place >= 0 ? rd32(g_mem, table + ROW * (uint32_t)place + 9u) : 0;
    int played = place >= 0 ? (int8_t)g_mem[table + ROW * (uint32_t)place + 0x11u] : 0;
    if (readable(hist) && per_club > 0)
        for (int r = 0; r < per_club; r++) g_mem[hist + (uint32_t)r] = (uint8_t)(r < played ? place : 0);
    fprintf(stderr, "recomp: league table %s repaired: row %d of club %d (%.50s) is %.50s again, %d results counted, "
            "%d games played, place %d\n", name, blank, was_id, was_id >= 0 ? win_str(was + 4u) : "none",
            win_str(missing + 4u), m, played, place + 1);
    return 1;
}

int league_blank_row_repair(void)
{
    const char *e = getenv("RECOMP_BLANK_ROW");
    if (e && !strcmp(e, "off")) return 0;
    uint32_t comps = rd32(g_mem, COMP_TABLE), slots = rd32(g_mem, COMP_SLOTS);
    if (!readable(comps) || slots > 100000u) return 0;
    int done = 0;
    for (uint32_t id = 0; id < slots && !rt_unwinding; id++) {
        uint32_t c = rd32(g_mem, comps + 4u * id);
        if (readable(c) && g_mem[c + 0x43u] == 2) done += repair(c);
    }
    return done;
}
