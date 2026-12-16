/* Test of the format check of a format file (Bosman Editor slice G4, src/recomp_rt/win/season_format_check.c).
 *
 * Usage:
 *   season_format_check_test <rules.tsv>                        the checks below
 *   season_format_check_test <rules.tsv> --file <formats.tsv> --year <Y>
 *                                                               the report of the command line for one file
 *                                                               (tests/seasons/format_check_agree.py runs it)
 *
 * The checks: every shipped rules row passes. For each competition and season of the table, a file of the rows of
 * that competition and season (as the editor writes the database year's rows) passes at that year. Where the
 * competition is joined with another in a row of the table (a file must then name both), the file also holds the
 * other's latest row. Then planted rows of each fault code, each refused with its code, and
 * edits that the game plays, each passed. A check leaves the table as it was. */
#include "season_format_check.h"
#include "season_rules.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;

#define CHECK(cond, ...) do { if (!(cond)) { failures++; fprintf(stderr, "FAIL %s:%d: ", __FILE__, __LINE__); \
    fprintf(stderr, __VA_ARGS__); fputc('\n', stderr); } } while (0)

static char *read_text(const char *path, size_t *len)
{
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *buf = malloc((size_t)n + 1);
    if (buf && fread(buf, 1, (size_t)n, f) != (size_t)n) { free(buf); buf = NULL; }
    fclose(f);
    if (buf) { buf[n] = 0; *len = (size_t)n; }
    return buf;
}

/* The lines of the rules table: line 2 (the columns) and the line of each row, by row number. */
static char *table_text;
static char *columns;
static char **row_line;

static int index_lines(int n)
{
    row_line = calloc((size_t)n + 1, sizeof *row_line);
    char *p = table_text;
    int k = -2;
    while (p && *p) {
        char *e = strchr(p, '\n');
        if (e) *e = 0;
        if (e && e > p && e[-1] == '\r') e[-1] = 0;
        if (k == -1) columns = p;
        else if (k >= 0 && k < n) row_line[k] = p;
        k++;
        p = e ? e + 1 : NULL;
    }
    return k == n;
}

/* The fields of a line (pointers into a copy that the caller frees). */
static int fields(const char *line, char **copy, char **f, int room)
{
    *copy = strdup(line);
    int n = 0;
    for (char *p = *copy; n < room; ) {
        f[n++] = p;
        char *e = strchr(p, '\t');
        if (!e) break;
        *e = 0;
        p = e + 1;
    }
    return n;
}

/* Appends the line of row r to out, with comp_file the competition's key for a row of comp_file new, and fields
 * col_a and col_b set to val_a and val_b (-1 for none). */
static void put_row(char **out, size_t *len, size_t *room, int row, int col_a, const char *val_a, int col_b,
                    const char *val_b)
{
    const SeasonRule *r = season_rules_row(row);
    char *copy, *f[40];
    int n = fields(row_line[row], &copy, f, 40);
    char key[300] = "";
    if (!strcmp(r->comp_file, "new")) {
        const char *own = season_rules_new_cup_file(r);
        if (own) snprintf(key, sizeof key, "%s", own);
        else {
            size_t k = (size_t)snprintf(key, sizeof key, "new_");
            for (const char *c = r->comp; *c && k + 1 < sizeof key; c++)
                key[k++] = *c == ' ' ? '_' : (*c >= 'A' && *c <= 'Z') ? (char)(*c - 'A' + 'a') : *c;
            key[k] = 0;
        }
    }
    for (int i = 0; i < n; i++) {
        const char *v = i == col_a ? val_a : i == col_b ? val_b : (i == 3 && key[0]) ? key : f[i];
        size_t need = strlen(v) + 2;
        if (*len + need + 1 > *room) {
            *room = (*room + need) * 2;
            *out = realloc(*out, *room);
        }
        *len += (size_t)sprintf(*out + *len, "%s%s", v, i + 1 < n ? "\t" : "\n");
    }
    free(copy);
}

static char *file_of(const int *rows, int n, int col_a, const char *val_a, int col_b, const char *val_b, size_t *len)
{
    size_t room = 4096;
    char *out = malloc(room);
    *len = (size_t)sprintf(out, "#bosman-formats\t1\t%d\n%s\n", n, columns);
    for (int i = 0; i < n; i++) put_row(&out, len, &room, rows[i], col_a, val_a, col_b, val_b);
    return out;
}

typedef struct {
    int n;
    char codes[400];
    char first[600];
} Got;

static void collect(void *ctx, int line, const char *id, const char *code, const char *text)
{
    Got *g = ctx;
    if (!g->n) snprintf(g->first, sizeof g->first, "line %d %s %s: %s", line, id, code, text);
    g->n++;
    if (!strstr(g->codes, code) && strlen(g->codes) + strlen(code) + 2 < sizeof g->codes) {
        if (g->codes[0]) strcat(g->codes, ",");
        strcat(g->codes, code);
    }
}

static int is_format_row(const SeasonRule *r)
{
    return strcmp(r->comp_file, "na") && strcmp(r->comp, "nation rules");
}

/* 1 when the ";" list holds file. */
static int holds(const char *list, const char *file)
{
    size_t n = strlen(file);
    for (const char *p = list; ; ) {
        const char *e = strchr(p, ';');
        size_t len = e ? (size_t)(e - p) : strlen(p);
        if (len == n && !memcmp(p, file, n)) return 1;
        if (!e) return 0;
        p = e + 1;
    }
}

/* 1 when rows a and b are of one competition: the same comp_file (and comp for new), or a row of the table names a
 * file of each (wc_oceania_league;wc_europe_league joins the two: a file must name both, docs/format-file.md). */
static const char *joints[64];
static int njoints = -1;

static int joined(int n, const SeasonRule *a, const SeasonRule *b)
{
    if (!strcmp(a->comp_file, b->comp_file)) return strcmp(a->comp_file, "new") || !strcmp(a->comp, b->comp);
    if (!strcmp(a->comp_file, "new") || !strcmp(b->comp_file, "new")) return 0;
    if (njoints < 0) {                  /* the distinct comp_file lists of two or more files, once */
        njoints = 0;
        for (int i = 0; i < n; i++) {
            const char *j = season_rules_row(i)->comp_file;
            int seen = !strchr(j, ';');
            for (int k = 0; k < njoints && !seen; k++) seen = !strcmp(joints[k], j);
            if (!seen && njoints < 64) joints[njoints++] = j;
        }
    }
    for (int i = 0; i < njoints; i++) {
        const char *j = joints[i];
        int ha = 0, hb = 0;
        char *copy = strdup(a->comp_file);
        for (char *t = strtok(copy, ";"); t; t = strtok(NULL, ";")) ha |= holds(j, t);
        free(copy);
        copy = strdup(b->comp_file);
        for (char *t = strtok(copy, ";"); t; t = strtok(NULL, ";")) hb |= holds(j, t);
        free(copy);
        if (ha && hb) return 1;
    }
    return 0;
}

/* Every shipped row: for each competition and season, a file of the rows of that competition and season at that
 * season, as the editor writes the database year's rows. A competition joined with another in a row of the table
 * also gets the other's latest row at or before the season. */
static void shipped(int n)
{
    char *done = calloc((size_t)n, 1);
    int files = 0, rows = 0, joined_files = 0, other = 0;
    int *group = malloc((size_t)n * sizeof *group);
    for (int i = 0; i < n; i++) {
        const SeasonRule *r = season_rules_row(i);
        if (done[i] || !is_format_row(r)) continue;
        int k = 0;
        for (int j = i; j < n; j++) {
            const SeasonRule *s = season_rules_row(j);
            if (!done[j] && s->season == r->season && is_format_row(s) && joined(n, r, s)) {
                group[k++] = j;
                done[j] = 1;
            }
        }
        /* A joined competition with no row in this season: its latest row before it. */
        int joins = 0;
        for (int j = 0; j < n; j++) {
            const SeasonRule *s = season_rules_row(j);
            if (s->season >= r->season || !is_format_row(s) || !joined(n, r, s) || !strcmp(s->comp_file, r->comp_file))
                continue;
            int have = 0, later = 0;
            for (int g = 0; g < k; g++) have |= !strcmp(season_rules_row(group[g])->comp_file, s->comp_file);
            for (int x = 0; x < n; x++) {
                const SeasonRule *q = season_rules_row(x);
                later |= x != j && !strcmp(q->comp_file, s->comp_file) && q->season > s->season && q->season < r->season;
            }
            if (!have && !later) {
                for (int g = 0; g < k; g++)       /* the same season twice (stages): keep the first */
                    have |= !strcmp(season_rules_row(group[g])->comp_file, s->comp_file);
                if (!have) { group[k++] = j; joins = 1; }
            }
        }
        size_t len;
        char *text = file_of(group, k, -1, NULL, -1, NULL, &len);
        Got g = {0};
        int faults = season_format_check(text, len, r->season, collect, &g);
        files++;
        rows += k;
        joined_files += joins;
        if (faults && other++ < 20) fprintf(stderr, "FAIL shipped %s %d (%d rows): %s\n", r->comp_file, r->season, k,
                                            g.first);
        CHECK(!season_rules_formats_on(), "the check left a format file on");
        free(text);
    }
    failures += other;
    printf("shipped: %d rows of the table in %d files (%d with a joined competition's earlier row): %d pass, %d "
           "refused\n", rows, files, joined_files, files - other, other);
    free(done);
    free(group);
}

static int find_row(const char *id)
{
    for (int i = 0; i < season_rules_count(); i++)
        if (!strcmp(season_rules_row(i)->id, id)) return i;
    return -1;
}

/* Column numbers of the rules table (make_rules.py OUT_COLUMNS). */
enum { C_ID, C_SEASON, C_NATION, C_FILE, C_COMP, C_TIER, C_NAME, C_CLUBS, C_UP, C_DOWN, C_SUBS, C_BENCH, C_PLAYOFFS,
       C_SPLIT, C_FORMAT, C_CLUBS_T, C_UP_T, C_DOWN_T, C_SUBS_T, C_BENCH_T, C_PLAYOFFS_T, C_SPLIT_T };

static void planted(const char *id, int col_a, const char *val_a, int col_b, const char *val_b, const char *want)
{
    int row = find_row(id);
    CHECK(row >= 0, "row %s", id);
    if (row < 0) return;
    size_t len;
    char *text = file_of(&row, 1, col_a, val_a, col_b, val_b, &len);
    Got g = {0};
    season_format_check(text, len, season_rules_row(row)->season, collect, &g);
    if (!*want) CHECK(g.n == 0, "%s %s=%s: want a pass, got %s", id, columns ? "" : "", val_a ? val_a : "", g.first);
    else CHECK(!strcmp(g.codes, want), "%s: want %s, got %s (%s)", id, want, g.codes, g.first);
    free(text);
}

/* Version 2 (Bosman Editor G5): a file of the Premier League row eng-48 and the nation rules row of the nation in
 * 2003, with the four foreign player values; the codes of its check at 2003. */
static void nation_case(const char *nation, const char *four, const char *want)
{
    int lg = find_row("eng-48"), na = -1;
    for (int i = 0; i < season_rules_count() && na < 0; i++) {
        const SeasonRule *r = season_rules_row(i);
        if (r->season == 2003 && !strcmp(r->comp_file, "na") && !strcmp(r->comp, "nation rules") &&
            !strcmp(r->nation, nation))
            na = i;
    }
    CHECK(lg >= 0 && na >= 0, "rows eng-48 and the nation rules of %s 2003", nation);
    if (lg < 0 || na < 0) return;
    size_t room = strlen(row_line[lg]) + strlen(row_line[na]) + strlen(columns) + 400;
    char *text = malloc(room);
    snprintf(text, room, "#bosman-formats\t2\t2\n%s\tsquad_non_eu\tsquad_foreign\tsign_non_eu\tsign_foreign\n"
             "%s\tna\tna\tna\tna\n%s\t%s\n", columns, row_line[lg], row_line[na], four);
    Got g = {0};
    season_format_check(text, strlen(text), 2003, collect, &g);
    if (!*want) CHECK(g.n == 0, "%s %s: want a pass, got %s", nation, four, g.first);
    else CHECK(!strcmp(g.codes, want), "%s %s: want %s, got %s (%s)", nation, four, want, g.codes, g.first);
    CHECK(!season_rules_formats_on(), "the check leaves the table as it was");
    free(text);
}

int main(int argc, char **argv)
{
    if (argc < 2) {
        fprintf(stderr, "usage: season_format_check_test <rules.tsv> [--file <formats.tsv> --year <Y>]\n");
        return 2;
    }
    int n = season_rules_load(argv[1]);
    if (n <= 0) { fprintf(stderr, "cannot read %s\n", argv[1]); return 2; }
    if (argc == 6 && !strcmp(argv[2], "--file") && !strcmp(argv[4], "--year")) {
        size_t len;
        char *text = read_text(argv[3], &len);
        if (!text) { fprintf(stderr, "cannot read %s\n", argv[3]); return 2; }
        int faults = season_format_report(stdout, text, len, atoi(argv[5]));
        free(text);
        return faults ? 1 : 0;
    }
    size_t len;
    if (!(table_text = read_text(argv[1], &len)) || !index_lines(n)) { fprintf(stderr, "bad table\n"); return 2; }

    shipped(n);

    /* The Premier League of 2003/04 (eng-48, 20 clubs, 3 down, no play-off). */
    planted("eng-48", C_CLUBS, "18", -1, NULL, "");                 /* the G3 soak: 18 clubs plays */
    planted("eng-48", C_CLUBS, "20", C_DOWN, "4", "");
    planted("eng-48", C_CLUBS, "22", -1, NULL, "cap");              /* the class holds 20 */
    planted("eng-48", C_CLUBS, "1", -1, NULL, "size,places");
    planted("eng-48", C_TIER, "2", -1, NULL, "tier");
    planted("eng-48", C_CLUBS, "4", C_DOWN, "5", "places");
    planted("eng-48", C_PLAYOFFS_T, "the 3rd to 6th play off for one place", C_PLAYOFFS, "text", "text");
    planted("eng-48", C_CLUBS, "not_held", -1, NULL, "shape");
    /* The Championship of 2003/04 (eng-49, 24 clubs, play-off of the 3rd to the 6th). */
    planted("eng-49", C_CLUBS, "5", C_DOWN, "0", "places");
    planted("eng-49", C_CLUBS, "20", -1, NULL, "");
    /* Version 2: nation rows. England, Germany: the game holds their rules. World (FIFA): it holds none. */
    nation_case("England", "2\tkeep\t3\tnone", "");
    nation_case("Germany", "keep\tnone\t0\t50", "");
    nation_case("World (FIFA)", "2\tkeep\tkeep\tkeep", "nation");
    nation_case("England", "21\tkeep\tkeep\tkeep", "file");
    /* Match squad numbers of a kind that the nation's rule does not hold. */
    nation_case("England", "keep\t3\tkeep\tkeep", "kind");
    nation_case("Wales", "2\tkeep\tkeep\tkeep", "kind");
    nation_case("Croatia", "6\tkeep\tkeep\tkeep", "");     /* counts in the seasons whose squad_foreign is none */
    nation_case("Finland", "3\tkeep\tkeep\tkeep", "kind");
    nation_case("Croatia", "6\tnone\tkeep\tkeep", "");
    nation_case("Croatia", "keep\t3\tkeep\tkeep", "");
    nation_case("Wales", "none\tnone\t2\t5", "");
    /* A damaged file: one fault "file". */
    {
        Got g = {0};
        CHECK(season_format_check("#bosman-formats\t1\t0\n", 21, 2003, collect, &g) == 1 && !strcmp(g.codes, "file"),
              "a file with no line 2: %s", g.first);
    }
    /* Shape keys (make_format_table.py same). */
    CHECK(season_format_same("table ladder:4", "table ladder:4"), "same key");
    CHECK(!season_format_same("table ladder:4", "table ladder:2"), "another count");
    CHECK(season_format_same("table ladder", "table ladder:2"), "a piece with no count");
    CHECK(!season_format_same("table", "split:6+6"), "another structure");
    CHECK(season_format_same("gap ladder:2", "split:6+6 ladder:2"), "gap matches any structure");
    CHECK(season_format_same("table unread", "table ladder:2"), "unread drops the play-off pieces");
    /* A 1of: form of some 700 bytes (nir_prm 2025/26, from the generated table): the last alternative matches, a
     * near one does not. A fixed 200-byte buffer once cut this list (review of G4). */
    {
        static const char *const long_key =
        "split:6+6 europe form:1of:1v2.1a|2v3.1a,1vW1.1a|1v4.1a,2v3.1a,W1vW2.1h|4v5.1a,1vW1.1a,2v3.1a,W2vW3.1"
        "h|3v6.1a,4v5.1a,1vB12.1a,2vH12.1a,W3vW4.1h|2v3.1a,W1v1.1h|1v3.1a,W1v2.1h|1v2.1a,W1v3.1h|3v4.1a,2vW1."
        "1a,W2v1.1h|3v4.1a,1vW1.1a,W2v2.1h|2v4.1a,1vW1.1a,W2v3.1h|2v3.1a,1vW1.1a,W2v4.1h|2v5.1a,3v4.1a,W1vW2."
        "1h,W3v1.1h|1v5.1a,3v4.1a,W1vW2.1h,W3v2.1h|1v5.1a,2v4.1a,W1vW2.1h,W3v3.1h|1v5.1a,2v3.1a,W1vW2.1h,W3v4"
        ".1h|1v4.1a,2v3.1a,W1vW2.1h,W3v5.1h|5v6.1a,2vW1.1a,3v4.1a,W2vW3.1h,W4v1.1h|5v6.1a,1vW1.1a,3v4.1a,W2vW"
        "3.1h,W4v2.1h|5v6.1a,1vW1.1a,2v4.1a,W2vW3.1h,W4v3.1h|5v6.1a,1vW1.1a,2v3.1a,W2vW3.1h,W4v4.1h|4v6.1a,1v"
        "W1.1a,2v3.1a,W2vW3.1h,W4v5.1h|4v5.1a,1vW1.1a,2v3.1a,W2vW3.1h,W4v6.1h|3v6.1a,4v5.1a,1vB12.1a,2vH12.1a"
        ",W3vW4.1h,W5v7.1h playout:1";
        CHECK(season_format_same(long_key, "split:6+6 europe form:3v6.1a,4v5.1a,1vB12.1a,2vH12.1a,W3vW4.1h,W5v7.1h "
                                           "playout:1"), "the last alternative of a long 1of: form");
        CHECK(!season_format_same(long_key, "split:6+6 europe form:3v6.1a,4v5.1a,1vB12.1a,2vH12.1a,W3vW4.1h,W5v8.1h "
                                            "playout:1"), "a form that is no alternative of a long 1of: form");
    }
    CHECK(season_format_text_playoff("3rd plays a Play-Off") && !season_format_text_playoff("3 relegated"),
          "play-off text");

    printf("%s\n", failures ? "FAILED" : "all passed");
    return failures ? 1 : 0;
}
