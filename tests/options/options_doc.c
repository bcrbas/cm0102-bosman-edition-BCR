/* The options on the site, made from the one source of the option texts (options.c and rules_list.h), so that the
 * Options box, settings.txt and the site say the same.
 *
 * Usage:
 *   options_doc --html                 prints the block of site/index.html between the two marks
 *   options_doc --check <index.html>   fails when the block of the file differs, or when a description breaks a rule
 *   options_doc --write <index.html>   puts the block into the file
 *
 * The rules of a description: it is not empty, it is plain printable ASCII (the font of the Options box line,
 * help_font.c, has no other character), it ends with a full stop, it has no semicolon and no double space, and it fits
 * two lines of the box in classic mode (OPTION_HELP_WIDTH pixels, help_font_wrap). The comment of settings.txt holds
 * it (options_comment). ctest options_doc runs --check. */
#include "options.h"
#include "rules_list.h"
#include "help_font.h"
#include "option_help_layout.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BEGIN_MARK "<!-- options:begin"
#define END_MARK "<!-- options:end -->"

typedef struct { char *s; size_t n, cap; } Buf;

static void put(Buf *b, const char *s)
{
    size_t n = strlen(s);
    if (b->n + n + 1 > b->cap) {
        b->cap = (b->n + n + 1) * 2;
        b->s = realloc(b->s, b->cap);
        if (!b->s) exit(2);
    }
    memcpy(b->s + b->n, s, n + 1);
    b->n += n;
}

static void put_html(Buf *b, const char *s)
{
    char c[2] = {0, 0};
    for (; *s; s++) {
        if (*s == '&') put(b, "&amp;");
        else if (*s == '<') put(b, "&lt;");
        else if (*s == '>') put(b, "&gt;");
        else { c[0] = *s; put(b, c); }
    }
}

/* One list item: the label, the line of settings.txt with its default, the other values, the description. */
static void item(Buf *b, OptionId id)
{
    put(b, "          <li>");
    put_html(b, options_label(id));
    put(b, ", <code>");
    put_html(b, options_name(id));
    put(b, " = ");
    put_html(b, options_default(id));
    put(b, "</code>");
    const char *values = options_values(id), *def = options_default(id);
    if (values[0] != '<') {
        int others = 0;
        for (const char *p = values; *p;) {
            const char *end = strchr(p, '|');
            size_t n = end ? (size_t)(end - p) : strlen(p);
            if (n != strlen(def) || strncmp(p, def, n)) {
                char word[64];
                snprintf(word, sizeof word, "%.*s", (int)n, p);
                put(b, others++ ? ", <code>" : " (or <code>");
                put_html(b, word);
                put(b, "</code>");
            }
            p = end ? end + 1 : p + n;
        }
        if (others) put(b, ")");
    }
    put(b, ". ");
    put_html(b, options_description(id));
    put(b, "</li>\n");
}

static void block(Buf *b)
{
    static const char *const tabs[] = {"", "Graphics", "Game", "Network", "Squads"};
    static const char *const headings[] = {RULE_HEADING_NAMES};
    static const struct { OptionId id; int heading; } rules[] = {
#define X(NAME, id, heading, key, values, first, label, desc) {OPT_RULE_##NAME, heading},
        RULE_LIST(X)
#undef X
    };
    put(b, BEGIN_MARK " (made by options_doc from options.c and rules_list.h: build/options_doc --write site/index.html) -->\n");
    for (int t = 1; t <= 4; t++) {
        put(b, "        <p>The ");
        put(b, tabs[t]);
        put(b, " tab:</p>\n        <ul>\n");
        for (int id = 0; id < OPT_COUNT; id++)
            if (options_tab((OptionId)id) == t) item(b, (OptionId)id);
        put(b, "        </ul>\n");
    }
    put(b, "        <p>Set on other screens, with no row on a tab:</p>\n        <ul>\n");
    for (int id = 0; id < OPT_COUNT; id++)
        if (options_tab((OptionId)id) == 0) item(b, (OptionId)id);
    put(b, "        </ul>\n");
    int heading = -1;
    for (size_t i = 0; i < sizeof rules / sizeof rules[0]; i++) {
        if (rules[i].heading != heading) {
            if (heading >= 0) put(b, "        </ul>\n");
            heading = rules[i].heading;
            put(b, "        <p>The Rules tab, ");
            put(b, headings[heading]);
            put(b, ":</p>\n        <ul>\n");
        }
        item(b, rules[i].id);
    }
    put(b, "        </ul>\n        " END_MARK);
}

/* The rules of each description. Returns the number of faults, each printed. */
static int check_texts(void)
{
    int faults = 0;
    for (int id = 0; id < OPT_COUNT; id++) {
        const char *d = options_description((OptionId)id), *name = options_name((OptionId)id);
        size_t n = strlen(d);
        int starts[3], lengths[3];
        const char *why = !n                                ? "is empty"
                          : !help_font_has_all(d)           ? "has a character that is not plain printable ASCII"
                          : d[n - 1] != '.'                 ? "does not end with a full stop"
                          : strchr(d, ';')                  ? "has a semicolon"
                          : strstr(d, "  ")                 ? "has a double space"
                          : help_font_wrap(d, OPTION_HELP_WIDTH, OPTION_HELP_LINES, starts, lengths) > OPTION_HELP_LINES
                              ? "does not fit two lines of the Options box in classic mode"
                          : !options_label((OptionId)id)[0] ? "has no label"
                          : !strstr(options_comment((OptionId)id), d) ? "is not in its settings.txt comment"
                                                                      : NULL;
        if (why) {
            printf("FAIL  the description of %s %s\n", name, why);
            faults++;
        }
    }
    return faults;
}

static char *read_file(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *s = malloc((size_t)n + 1);
    if (!s || fread(s, 1, (size_t)n, f) != (size_t)n) {
        fclose(f);
        free(s);
        return NULL;
    }
    fclose(f);
    s[n] = 0;
    return s;
}

int main(int argc, char **argv)
{
    Buf b = {0};
    block(&b);
    if (argc == 2 && !strcmp(argv[1], "--html")) {
        printf("%s\n", b.s);
        return check_texts() ? 1 : 0;
    }
    if (argc != 3 || (strcmp(argv[1], "--check") && strcmp(argv[1], "--write"))) {
        fprintf(stderr, "usage: options_doc --html | --check <index.html> | --write <index.html>\n");
        return 2;
    }
    char *site = read_file(argv[2]);
    if (!site) {
        printf("FAIL  cannot read %s\n", argv[2]);
        return 1;
    }
    char *begin = strstr(site, BEGIN_MARK), *end = begin ? strstr(begin, END_MARK) : NULL;
    if (!begin || !end) {
        printf("FAIL  %s has no block between \"%s\" and \"%s\"\n", argv[2], BEGIN_MARK, END_MARK);
        return 1;
    }
    end += strlen(END_MARK);
    if (!strcmp(argv[1], "--write")) {
        FILE *f = fopen(argv[2], "wb");
        if (!f) return 1;
        fwrite(site, 1, (size_t)(begin - site), f);
        fputs(b.s, f);
        fputs(end, f);
        fclose(f);
        printf("options_doc: wrote the options block of %s\n", argv[2]);
        return check_texts() ? 1 : 0;
    }
    int faults = check_texts();
    if ((size_t)(end - begin) != b.n || memcmp(begin, b.s, b.n)) {
        printf("FAIL  the options block of %s differs from options.c and rules_list.h: run build/options_doc --write %s\n",
               argv[2], argv[2]);
        faults++;
    }
    if (faults) return 1;
    printf("options_doc: the site, settings.txt and the Options box have the same %d option descriptions\n", OPT_COUNT);
    return 0;
}
