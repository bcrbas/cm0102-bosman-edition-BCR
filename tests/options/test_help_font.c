/* The pixel font of the Options box description line (help_font.c): the art of every glyph, the widths and the wrap. */
#include "help_font.h"

#include <stdio.h>
#include <string.h>

static int failures;
#define CHECK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); failures++; } } while (0)

static int count;
static int min_x, max_x, min_y, max_y;
static void pixel(void *ctx, int x, int y)
{
    (void)ctx;
    if (!count++) { min_x = max_x = x; min_y = max_y = y; }
    if (x < min_x) min_x = x;
    if (x > max_x) max_x = x;
    if (y < min_y) min_y = y;
    if (y > max_y) max_y = y;
}

int main(void)
{
    /* Every printable character has a glyph inside its cell, and only the space and nothing else is empty. */
    for (char c = ' '; c <= '~'; c++) {
        char s[2] = {c, 0};
        count = 0;
        help_font_draw(10, 20, s, -1, pixel, NULL);
        if (c == ' ') { CHECK(count == 0); continue; }
        if (!count) { printf("FAIL: glyph %c is empty\n", c); failures++; continue; }
        CHECK(min_x >= 10 && max_x < 10 + help_font_width(s, -1));
        CHECK(min_y >= 20 && max_y < 20 + HELP_FONT_H);
    }
    /* Only the letters with a tail use the last row. */
    for (char c = '!'; c <= '~'; c++) {
        char s[2] = {c, 0};
        count = 0;
        help_font_draw(0, 0, s, -1, pixel, NULL);
        int tail = max_y == HELP_FONT_H - 1;
        if (tail != (strchr("gjpqy,;", c) != NULL)) { printf("FAIL: glyph %c tail %d\n", c, tail); failures++; }
    }
    CHECK(help_font_width("ab", -1) == help_font_width("a", -1) + 1 + help_font_width("b", -1));
    CHECK(help_font_width("abc", 2) == help_font_width("ab", -1));
    CHECK(help_font_has_all("Plain text, 1 to 99."));
    CHECK(!help_font_has_all("T\xc3\xbcrkiye"));

    int starts[4], lengths[4];
    int w = help_font_width("one two", -1);
    CHECK(help_font_wrap("one two three", w, 4, starts, lengths) == 2);
    CHECK(starts[0] == 0 && lengths[0] == 7 && starts[1] == 8 && lengths[1] == 5);
    CHECK(help_font_wrap("one two three", w, 1, starts, lengths) == 2);
    CHECK(help_font_wrap("", w, 2, starts, lengths) == 0);
    CHECK(help_font_wrap("abcdefghijklmnopqrstuvwxyz", 20, 2, starts, lengths) == 3);   /* a word wider than a line */

    if (failures) { printf("help_font_test: %d failures\n", failures); return 1; }
    printf("help_font_test: ok\n");
    return 0;
}
