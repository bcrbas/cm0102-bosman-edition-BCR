/* The format file of a database folder in a game (season_formats.h, docs/format-file.md).
 *
 * The part bosman_formats.dat, version 1, little endian:
 *   +0   u32 version (1)
 *   +4   u32 length of the part in bytes (16 + text length)
 *   +8   u32 the start year the formats count from
 *   +12  u32 text length
 *   +16  the bytes of the file as the game read them
 * The original never reads the part (season.c: it extracts only the parts whose name ends in .tmp). */
#include "win.h"
#include "season_formats.h"
#include "season.h"
#include "season_rules.h"
#include "season_sizes.h"
#include "save_part.h"
#include "../host.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PART_NAME "bosman_formats.dat"
#define PART_HEAD 16u
#define MAX_TEXT (4u << 20)        /* a format file of the whole world is far smaller (the rules table: 6 MB) */

static char *pending;              /* the file of the last data load, NULL for none */
static size_t pending_len;
static char pending_path[1200];
static char *active;               /* the text that counts in the game, NULL for none */
static size_t active_len;

static void put32(uint8_t *p, uint32_t v) { memcpy(p, &v, 4); }
static uint32_t get32(const uint8_t *p) { uint32_t v; memcpy(&v, p, 4); return v; }

static void drop_active(void)
{
    free(active);
    active = NULL;
    active_len = 0;
}

void season_formats_reset(void)
{
    drop_active();
    season_rules_formats_clear();
}

void season_formats_forget(void)
{
    free(pending);
    pending = NULL;
    pending_len = 0;
    pending_path[0] = 0;
}

/* 1 for a game whose rules come from the rules table: a start year after 2001/02, or changing rules on. The base game
 * (2001/02 with changing rules off) plays the original's formats and reads no row. */
static int season_game(int year, int changing_rules) { return year != SEASON_FIRST_YEAR || changing_rules; }

/* Applies text from year; on success it becomes the active text (a copy). 1 applied, 0 refused (logged). strict 0 for
 * the text of a save (season_rules_formats_apply). */
static int apply(const char *text, size_t len, int year, int strict, const char *from)
{
    char why[256];
    int n = season_rules_formats_apply(text, len, year, strict, why, sizeof why);
    if (n < 0) {
        fprintf(stderr, "recomp: format file %s refused, %s. The game plays the rules table.\n", from, why);
        season_formats_reset();
        return 0;
    }
    char *copy = malloc(len + 1);
    if (!copy) {
        fprintf(stderr, "recomp: format file %s: no memory. The game plays the rules table.\n", from);
        season_formats_reset();
        return 0;
    }
    memcpy(copy, text, len);
    copy[len] = 0;
    drop_active();
    active = copy;
    active_len = len;
    fprintf(stderr, "recomp: format file: %d rows from %s, from %d/%02d\n", n, from, year, (year + 1) % 100);
    /* A league class holds a largest count (season_size_caps): the size step brings the league to that count at most
     * (season_sizes.c step_want). G4 refuses such a row; until then the log says so. */
    for (int i = 0; i < season_rules_count(); i++) {
        const SeasonRule *r = season_rules_row(i);
        if (!season_rules_is_format_row(r) || r->clubs <= 0) continue;
        for (int k = 0; k < season_size_file_count; k++)
            if (!strcmp(season_size_files[k], r->comp_file) && season_size_caps[k] > 0 && r->clubs > season_size_caps[k])
                fprintf(stderr, "recomp: format file: row %s gives %s %d clubs, more than its class holds (%d): the "
                        "league keeps at most %d.\n", r->id, r->comp_file, r->clubs, season_size_caps[k],
                        season_size_caps[k]);
    }
    return 1;
}

void season_formats_data_load(const char *dir, int year, int changing_rules)
{
    season_formats_forget();
    season_formats_reset();
    if (dir && *dir) snprintf(pending_path, sizeof pending_path, "%s/%s", dir, SEASON_FORMATS_FILE);
    else snprintf(pending_path, sizeof pending_path, "%s/Data/%s", win_game_dir, SEASON_FORMATS_FILE);
    FILE *f = host_fopen(pending_path, "rb");
    if (!f) {
        pending_path[0] = 0;
        return;
    }
    char *buf = malloc(MAX_TEXT + 1);
    size_t got = buf ? fread(buf, 1, MAX_TEXT + 1, f) : 0;
    int bad = !buf || ferror(f);
    fclose(f);
    if (bad || got > MAX_TEXT) {
        fprintf(stderr, "recomp: format file %s refused, %s. The game plays the rules table.\n", pending_path,
                !buf ? "no memory" : bad ? "a read failed" : "the file is larger than 4 MB");
        free(buf);
        pending_path[0] = 0;
        return;
    }
    pending = buf;
    pending_len = got;
    if (season_game(year, changing_rules)) apply(pending, pending_len, year, 1, pending_path);
}

void season_formats_create(int year, int changing_rules)
{
    if (!pending) {
        season_formats_reset();
        return;
    }
    if (!season_game(year, changing_rules)) {
        season_formats_reset();
        fprintf(stderr, "recomp: format file %s not used: a 2001/02 game with changing rules off plays the original's "
                "formats.\n", pending_path);
        return;
    }
    if (active && season_rules_formats_year() == year) return;      /* applied at the data load */
    apply(pending, pending_len, year, 1, pending_path);
}

int season_formats_part_needed(void) { return active != NULL; }

int season_formats_write(const char *host)
{
    if (!active) return 0;
    uint32_t size = PART_HEAD + (uint32_t)active_len;
    uint8_t *data = malloc(size);
    if (!data) return 1;
    put32(data, 1);
    put32(data + 4, size);
    put32(data + 8, (uint32_t)season_rules_formats_year());
    put32(data + 12, (uint32_t)active_len);
    memcpy(data + PART_HEAD, active, active_len);
    int bad = save_part_add(host, PART_NAME, data, size);
    free(data);
    return bad;
}

int season_formats_read(const char *host)
{
    season_formats_reset();
    if (!host) return 0;
    uint8_t *data = NULL;
    uint32_t size = 0;
    int got = save_part_read(host, PART_NAME, PART_HEAD, PART_HEAD + MAX_TEXT, &data, &size);
    if (got <= 0) return got;
    uint32_t version = get32(data), length = get32(data + 4), year = get32(data + 8), len = get32(data + 12);
    /* A part of a later version is refused, as the other parts of a newer version are (season.c). */
    int ok = version == 1 && length == size && len == size - PART_HEAD;
    ok = ok && apply((const char *)data + PART_HEAD, len, (int)year, 0, "of the save");
    free(data);
    return ok ? 1 : -1;
}
