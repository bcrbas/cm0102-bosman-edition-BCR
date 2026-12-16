/* The format check of a format file (Bosman Editor slice G4): season_format_check.h. The rules are those of
 * tools/seasons/make_format_table.py check_file, the reference that tests/seasons/format_check_agree.py compares this
 * code with; a change to one is a change to both. */
#include "season_format_check.h"
#include "season_rules.h"
#include "season_nation.h"

#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

#define NOT_PLAYED "not played in the game"     /* make_format_table.py NOT_PLAYED */

/* FNV-1a 64 of the fields, joined by 0x1f (make_format_table.py shape_hash). */
static uint64_t fnv(uint64_t h, const char *s)
{
    for (const unsigned char *p = (const unsigned char *)s; *p; p++) h = (h ^ *p) * 0x100000001b3ull;
    return h;
}

uint64_t season_format_shape_hash(const char *comp_file, const char *playoffs, const char *playoffs_text,
                                  const char *split, const char *split_text, const char *calendar, int held,
                                  int not_played, int unknown, int clubs_unknown)
{
    const char *texts[] = {comp_file, playoffs, playoffs_text, split, split_text, calendar};
    const int flags[] = {held, not_played, unknown, clubs_unknown};
    uint64_t h = 0xcbf29ce484222325ull;
    for (int i = 0; i < 6; i++) {
        if (i) h = (h ^ 0x1f) * 0x100000001b3ull;
        h = fnv(h, texts[i] ? texts[i] : "");
    }
    for (int i = 0; i < 4; i++) {
        h = (h ^ 0x1f) * 0x100000001b3ull;
        h = (h ^ (unsigned char)(flags[i] ? '1' : '0')) * 0x100000001b3ull;
    }
    return h;
}

static int digits(const char *s, int n)
{
    for (int i = 0; i < n; i++)
        if (s[i] < '0' || s[i] > '9') return 0;
    return 1;
}

const char *season_format_calendar(const char *id, const char *real_season)
{
    for (int i = 0; id && i < season_format_short_transition_count; i++)
        if (!strcmp(id, season_format_short_transitions[i])) return "transition";
    const char *rs = real_season ? real_season : "";
    size_t n = strlen(rs);
    if (n == 4 && digits(rs, 4)) return "calendar";
    /* \d{4}[/\u2013-]\d{2}: the en dash is 3 bytes in UTF-8 */
    if (n == 7 && digits(rs, 4) && (rs[4] == '/' || rs[4] == '-') && digits(rs + 5, 2)) return "split";
    if (n == 9 && digits(rs, 4) && !memcmp(rs + 4, "\xe2\x80\x93", 3) && digits(rs + 7, 2)) return "split";
    return "transition";
}

int season_format_text_playoff(const char *text)
{
    /* play-?offs?|play-?outs?|promoci[oó]n|barrage|test match|third division final round, without case */
    static const char *const words[] = {"playoff", "play-off", "playout", "play-out", "promocion", "promoci\xc3\xb3n",
                                        "promoci\xc3\x93n", "barrage", "test match", "third division final round"};
    if (!text || !*text) return 0;
    size_t n = strlen(text);
    char *low = malloc(n + 1);
    if (!low) return 0;
    for (size_t i = 0; i <= n; i++) low[i] = (text[i] >= 'A' && text[i] <= 'Z') ? (char)(text[i] - 'A' + 'a') : text[i];
    int hit = 0;
    for (size_t k = 0; k < sizeof words / sizeof words[0] && !hit; k++) hit = strstr(low, words[k]) != NULL;
    free(low);
    return hit;
}

/* ---- shape keys (make_format_table.py parse_key, same, same_form) ---- */

#define MAX_PIECES 24
typedef struct {
    const char *word;   /* points into Key.buf */
    int has;            /* 1: a value */
    int num;            /* the count, for a word other than form */
    const char *text;   /* the value of form, into Key.buf; no length limit, as the 1of: forms run to some 700 bytes */
} Piece;
typedef struct {
    char *buf;          /* the key's own copy, cut into words; free with key_free */
    const char *structure;
    Piece p[MAX_PIECES];
    int n;
} Key;

static int all_digits(const char *s)
{
    if (!*s) return 0;
    for (; *s; s++)
        if (*s < '0' || *s > '9') return 0;
    return 1;
}

static Piece *piece(Key *k, const char *word)
{
    for (int i = 0; i < k->n; i++)
        if (!strcmp(k->p[i].word, word)) return &k->p[i];
    return NULL;
}

static void drop(Key *k, const char *word)
{
    for (int i = 0; i < k->n; i++)
        if (!strcmp(k->p[i].word, word)) {
            k->p[i] = k->p[--k->n];
            return;
        }
}

static void key_free(Key *k)
{
    free(k->buf);
    k->buf = NULL;
}

/* 0 when out of memory. */
static int parse_key(const char *text, Key *k)
{
    memset(k, 0, sizeof *k);
    size_t len = strlen(text);
    k->buf = malloc(len + 1);
    if (!k->buf) return 0;
    memcpy(k->buf, text, len + 1);
    k->structure = "";
    int first = 1;
    for (char *p = k->buf; *p; ) {
        while (*p == ' ') p++;
        if (!*p) break;
        char *w = p;
        char *e = strchr(p, ' ');
        if (e) {
            *e = 0;
            p = e + 1;
        } else {
            p += strlen(p);
        }
        if (first) {
            k->structure = w;
            first = 0;
            continue;
        }
        char *colon = strchr(w, ':');
        const char *val = colon ? colon + 1 : "";
        if (colon) *colon = 0;
        Piece *q = piece(k, w);             /* a word twice: the last counts, as in a dict */
        if (!q) {
            if (k->n >= MAX_PIECES) continue;
            q = &k->p[k->n++];
        }
        memset(q, 0, sizeof *q);
        q->word = w;
        q->text = "";
        if (!strcmp(w, "form")) {
            q->has = *val != 0;
            q->text = val;
        } else if (all_digits(val)) {
            q->has = 1;
            q->num = atoi(val);
        }
    }
    return 1;
}

static int is_playoff_word(const char *w)
{
    static const char *const words[] = {"ladder", "playout", "europe", "group", "final", "title", "tiebreak", "unread",
                                        "form"};
    for (size_t i = 0; i < sizeof words / sizeof words[0]; i++)
        if (!strcmp(w, words[i])) return 1;
    return 0;
}

/* 1 when the sep list holds the item s of n bytes. */
static int in_list_n(const char *list, const char *s, size_t n, char sep)
{
    for (const char *p = list; ; ) {
        const char *e = strchr(p, sep);
        size_t len = e ? (size_t)(e - p) : strlen(p);
        if (len == n && !memcmp(p, s, n)) return 1;
        if (!e) return 0;
        p = e + 1;
    }
}

static int in_list(const char *list, const char *s, char sep) { return in_list_n(list, s, strlen(s), sep); }

/* Each item of the "|" list a is in b. */
static int list_within(const char *a, const char *b)
{
    for (const char *p = a; ; ) {
        const char *e = strchr(p, '|');
        size_t len = e ? (size_t)(e - p) : strlen(p);
        if (!in_list_n(b, p, len, '|')) return 0;
        if (!e) return 1;
        p = e + 1;
    }
}

static int same_form(const char *table, const char *game)
{
    if (!strncmp(table, "1of:", 4)) return in_list(table + 4, game, '|');
    return list_within(game, table) && list_within(table, game);
}

/* A copy of the form without the items that start with "q:" (drop_q 1) or that are "q:real" (drop_q 2). NULL when
 * out of memory; free it. */
static char *form_without(const char *form, int drop_q)
{
    char *out = malloc(strlen(form) + 1);
    if (!out) return NULL;
    size_t len = 0;
    out[0] = 0;
    for (const char *p = form; ; ) {
        const char *e = strchr(p, '|');
        size_t n = e ? (size_t)(e - p) : strlen(p);
        int skip = drop_q == 1 ? !strncmp(p, "q:", 2) : (n == 6 && !strncmp(p, "q:real", 6));
        if (!skip) {
            if (len) out[len++] = '|';
            memcpy(out + len, p, n);
            len += n;
            out[len] = 0;
        }
        if (!e) break;
        p = e + 1;
    }
    return out;
}

static int same_keys(Key *t, Key *g);

int season_format_same(const char *table, const char *game)
{
    Key t = {0}, g = {0};
    int ok = parse_key(table, &t) && parse_key(game, &g) ? same_keys(&t, &g) : 0;
    key_free(&t);
    key_free(&g);
    return ok;
}

static int same_keys(Key *tk, Key *gk)
{
    Key t = *tk, g = *gk;       /* the pieces point into the bufs that the caller frees */
    if (!strcmp(t.structure, "cup") || !strcmp(t.structure, "comp")) {
        drop(&g, "ladder");
        drop(&g, "playout");
    } else if (strcmp(t.structure, "gap") && strcmp(t.structure, g.structure)) {
        return 0;
    }
    if (piece(&t, "unread")) {
        for (int i = t.n - 1; i >= 0; i--)
            if (is_playoff_word(t.p[i].word)) t.p[i] = t.p[--t.n];
        for (int i = g.n - 1; i >= 0; i--)
            if (is_playoff_word(g.p[i].word)) g.p[i] = g.p[--g.n];
    }
    if (t.n != g.n) return 0;
    for (int i = 0; i < t.n; i++)
        if (!piece(&g, t.p[i].word)) return 0;
    Piece *tf = piece(&t, "form"), *gf = piece(&g, "form");
    if (gf && gf->has && !strcmp(gf->text, "late:cancelled") && tf && tf->has && !strncmp(tf->text, "late:", 5))
        return 1;
    if (gf && gf->has && in_list(gf->text, "q:real", '|') && tf && tf->has && strstr(tf->text, "q:")) {
        char *a = form_without(tf->text, 1), *b = form_without(gf->text, 2);
        int ok = a && b && same_form(a, b);
        free(a);
        free(b);
        return ok;
    }
    for (int i = 0; i < t.n; i++) {
        const Piece *x = &t.p[i], *y = piece(&g, x->word);
        if (!x->has) continue;
        if (strcmp(x->word, "form")) {
            if (y->has && y->num == x->num) continue;
            return 0;
        }
        if (y->has && !strcmp(x->text, y->text)) continue;
        if (y->has && in_list(x->text, y->text, '/')) continue;
        if (y->has && same_form(x->text, y->text)) continue;
        return 0;
    }
    return 1;
}

/* ---- the checks ---- */

static int cmp_shape(const void *a, const void *b)
{
    return strcmp(*(const char *const *)a, ((const SeasonFormatShape *)b)->id);
}

static const SeasonFormatShape *shape_of_id(const char *id)
{
    return bsearch(&id, season_format_shapes, (size_t)season_format_shape_count, sizeof *season_format_shapes,
                   cmp_shape);
}

static int cap_of(const char *file)
{
    for (int i = 0; i < season_format_cap_count; i++)
        if (!strcmp(season_format_caps[i].file, file)) return season_format_caps[i].cap;
    return 0;
}

/* The key of the shape texts (by their hash) of a league row of file in season, for up and down texts that name a
 * play-off or not (reading: up + 2 * down), or NULL when no league row of the table holds those texts. */
static const char *key_of_texts(const char *file, uint64_t hash, int season, int reading)
{
    int lo = 0, hi = season_format_text_count;
    while (lo < hi) {                       /* the first entry of the file and hash */
        int mid = (lo + hi) / 2;
        const SeasonFormatTexts *t = &season_format_texts[mid];
        int c = strcmp(t->file, file);
        if (c < 0 || (c == 0 && t->hash < hash)) lo = mid + 1;
        else hi = mid;
    }
    for (int i = lo; i < season_format_text_count; i++) {
        const SeasonFormatTexts *t = &season_format_texts[i];
        if (t->hash != hash || strcmp(t->file, file)) break;
        if (t->first <= season && season <= t->last) return t->key[reading];
    }
    return NULL;
}

typedef struct {
    SeasonFormatFault fn;
    void *ctx;
    int n;
} Out;

#if defined(__GNUC__)
__attribute__((format(printf, 5, 6)))
#endif
static void fault(Out *o, int line, const char *id, const char *code, const char *fmt, ...)
{
    char text[600];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(text, sizeof text, fmt, ap);
    va_end(ap);
    o->n++;
    if (o->fn) o->fn(o->ctx, line, id && *id ? id : "-", code, text);
}

static int same_tier(const SeasonRule *a, const SeasonRule *b)
{
    if (a->tier >= 0 || b->tier >= 0) return a->tier == b->tier;
    if (a->tier != b->tier) return 0;
    return a->tier != SEASON_TIER_OTHER || !strcmp(a->tier_code, b->tier_code);
}

static int count_of(int v) { return v > 0 ? v : 0; }

/* The checks of one file of row r (line of the file), the nth row of its competition in its season. */
static void check_file_of_row(Out *o, const SeasonRule *r, int line, const char *file, int files, int nth)
{
    int s = season_rules_structure_season(file, r->season);
    const SeasonRule *t = season_rules_table_row(file, s, nth);
    if (!t) return;
    if (!same_tier(r, t))
        fault(o, line, r->id, "tier", "tier %s, but the game plays %s at tier %s", r->tier_code, file, t->tier_code);
    const SeasonFormatShape *tf = shape_of_id(t->id);
    if (files > 1 || !tf) return;
    int clubs = r->clubs, cap = cap_of(file);
    const char *plural = clubs == 1 ? "" : "s";
    if (clubs >= 0 && clubs < 2) fault(o, line, r->id, "size", "%d club%s: a league needs 2 or more", clubs, plural);
    if (clubs >= 0 && cap && clubs > cap)
        fault(o, line, r->id, "cap", "%d club%s, more than the %d that %s holds", clubs, plural, cap, file);
    /* The shape key of the row (make_format_table.py file_row_shape): not_held and not_played first, else that of the
     * table's league row of the file with the same shape texts. */
    int held = !(r->clubs == SEASON_RULE_NOT_HELD || !strcmp(r->format, "not_held"));
    int not_played = r->notes && strstr(r->notes, NOT_PLAYED) != NULL;
    uint64_t h = season_format_shape_hash(file, r->playoffs, r->playoffs_text, r->split, r->split_text,
                                          season_format_calendar(r->id, r->real_season),
                                          held, not_played,
                                          !strcmp(r->playoffs, "unknown") ||
                                              (r->up == SEASON_RULE_UNKNOWN && r->down == SEASON_RULE_UNKNOWN),
                                          r->clubs == SEASON_RULE_UNKNOWN);
    int reading = season_format_text_playoff(r->up_text) + 2 * season_format_text_playoff(r->down_text);
    const char *key = !held ? "not_held" : not_played ? "not_played" : key_of_texts(file, h, r->season, reading);
    if (!key)
        fault(o, line, r->id, "text", "the play-off, split and season texts of %s are those of no row of the rules "
              "table: the game does not know the shape they ask for", file);
    else if (!season_format_same(key, tf->key))
        fault(o, line, r->id, "shape", "its shape %s is not the shape %s that the game plays from %d (row %s)", key,
              tf->key, t->season, t->id);
    if (clubs < 0) return;
    int direct = count_of(r->up) + count_of(r->down);
    if (direct > clubs || tf->up_last > clubs || (tf->exact && direct + tf->up_n + tf->down_n > clubs))
        fault(o, line, r->id, "places", "%d club%s cannot hold the promotion and relegation places of %s", clubs, plural,
              file);
    if (tf->zones && clubs != tf->zones)
        fault(o, line, r->id, "zones", "%d club%s, but %s plays zones of %d", clubs, plural, file, tf->zones);
    if (tf->split && clubs > tf->split)
        fault(o, line, r->id, "split", "%d club%s, but the split of %s holds %d", clubs, plural, file, tf->split);
}

int season_format_check_applied(SeasonFormatFault fn, void *ctx)
{
    Out o = {fn, ctx, 0};
    int n = season_rules_formats_file_rows();
    for (int i = 0; i < n; i++) {
        int line, counts;
        const SeasonRule *r = season_rules_formats_file_row(i, &line, &counts);
        if (!r || !counts || !strcmp(r->comp_file, "new")) continue;
        /* A nation row (version 2, G5): the reader checked its values; the game holds foreign player rules for the
         * nations of season_nation_table.c only (the rules objects of TRANSFER_MANAGER, season_kind_nation.c). */
        if (!strcmp(r->comp_file, "na")) {
            if (!season_nation_find(r->nation)) {
                fault(&o, line, r->id, "nation", "the game holds no foreign player rules for the nation %s", r->nation);
                continue;
            }
            /* A match squad number changes only a limit of the kind that the game's own rule of the nation sets, so a
             * number of another kind would do nothing (season_nation_squad_kind). squad_non_eu with squad_foreign none
             * turns a foreign limit into a non-EU limit (season_nation_squad_record). */
            int kind = season_nation_squad_kind(r->nation);
            if (r->squad_foreign >= 0 && kind != SEASON_NATION_KIND_FOREIGN)
                fault(&o, line, r->id, "kind", "squad_foreign %d: the game's match squad rule of %s holds no foreign player "
                      "limit", r->squad_foreign, r->nation);
            if (r->squad_non_eu >= 0 && kind != SEASON_NATION_KIND_NON_EU &&
                !(kind == SEASON_NATION_KIND_FOREIGN && r->squad_foreign == SEASON_RULE_NONE))
                fault(&o, line, r->id, "kind", "squad_non_eu %d: the game's match squad rule of %s holds no non-EU limit%s",
                      r->squad_non_eu, r->nation,
                      kind == SEASON_NATION_KIND_FOREIGN ? " (give squad_foreign none to make its foreign limit one)" : "");
            continue;
        }
        /* The rows of a competition and season are its stages, in order: the nth is checked against the nth row of
         * the table's season (the Irish season of 2002 and its transition row). */
        int nth = 0;
        for (int j = 0; j < i; j++) {
            int cj;
            const SeasonRule *q = season_rules_formats_file_row(j, NULL, &cj);
            nth += q && cj && q->season == r->season && !strcmp(q->comp_file, r->comp_file);
        }
        int files = 1;
        for (const char *p = r->comp_file; *p; p++) files += *p == ';';
        for (const char *p = r->comp_file; *p; ) {
            const char *e = strchr(p, ';');
            size_t len = e ? (size_t)(e - p) : strlen(p);
            char file[128];
            if (len && len < sizeof file) {
                memcpy(file, p, len);
                file[len] = 0;
                check_file_of_row(&o, r, line, file, files, nth);
            }
            if (!e) break;
            p = e + 1;
        }
    }
    return o.n;
}

int season_format_check(const char *text, size_t len, int year, SeasonFormatFault fn, void *ctx)
{
    char why[300];
    if (season_rules_formats_apply(text, len, year, 1, why, sizeof why) < 0) {
        int line = 0;
        const char *reason = why;
        if (!strncmp(why, "line ", 5)) {
            line = atoi(why + 5);
            const char *c = strstr(why, ": ");
            if (c) reason = c + 2;
        }
        Out o = {fn, ctx, 0};
        fault(&o, line, "-", "file", "%s", reason);
        return 1;
    }
    int n = season_format_check_applied(fn, ctx);
    season_rules_formats_clear();
    return n;
}

static void report_line(void *ctx, int line, const char *id, const char *code, const char *text)
{
    FILE *out = ctx;
    fprintf(out, "fault\t%d\t%s\t%s\t", line, id, code);
    for (const char *p = text; *p; p++) fputc(*p == '\t' || *p == '\n' || *p == '\r' ? ' ' : *p, out);
    fputc('\n', out);
}

int season_format_report(FILE *out, const char *text, size_t len, int year)
{
    fprintf(out, "#bosman-format-check\t1\n");
    int n = season_format_check(text, len, year, report_line, out);
    fprintf(out, "result\t%s\t%d\n", n ? "refused" : "pass", n);
    fflush(out);
    return n;
}
