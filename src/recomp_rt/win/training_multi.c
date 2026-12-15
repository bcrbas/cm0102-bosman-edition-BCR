/* Training screen: select several players and move them to a schedule in one drag (issue 210).
 *
 * The original moves one player at a time: the player presses on a name (widget id 12, data the staff record)
 * and releases on a schedule tab (widget id 1, data the schedule number). The input 0x8b83f0 gets the widget
 * of the press as its argument, and the widget under the release is the s16 at +0x7e of the press widget
 * (0x8b8f4d compares it with the press for the click that opens the profile; 0x8b8f7a reads the schedule
 * number from it). The call that moves the player is the edit session's 0x8b0dc0 (session, player, group).
 *
 * This file adds the selection. A click on a name with shift selects the range from the last chosen name to this
 * one, a click with cmd (Mac) or ctrl (Windows and Linux) adds or removes the name, and the Select all button
 * (an area of its own beside the View button) selects every name of the list. A selected row has yellow text.
 * A drag that starts on a selected name and ends on a schedule tab moves every selected player: the runtime
 * makes the original's own call for each of the others, then lets the original move the dragged player. The
 * result is the same as moving each player by itself, so there is no option (the test is
 * tests/smoke/training_multi_run.py). A click without a key, and a drag of a name that is not selected, are the
 * original's.
 *
 * The selection only lives on the screen: the runtime keeps it in its own memory, and it leaves the game's heap and
 * the saved game as they were. The names of the list change when the tab changes, so each draw drops the selected
 * players that the list no longer shows. */
#include "win.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SCREENS 0xb74450u        /* the screen stack: this of 0x7ff010 and 0x8040a0 */
#define NODE_SLOT 0x7ff010u      /* thiscall (slot): slot 0 is the edit session */
#define SET_GROUP 0x8b0dc0u      /* thiscall on the session (player, group), ret 8 */
#define AREA_CREATE 0x55fba0u    /* thiscall on a Display, 11 args */
#define CELL_BUTTON 0x8040a0u    /* thiscall on 0xb74450, 11 args: the widget number in ax */
#define DISPLAYS 0xb74c4cu
#define PLAYER_SLOT 0xb77c7au
#define WIDGETS 0xba95eu
#define WIDGET_SIZE 0x18cu
#define MAX_WIDGETS 1200
#define NAME_ID 12               /* the id of a name, and of the row it presses on */
#define NAME_FLAGS 0x46u
#define TAB_ID 1                 /* the id of a schedule tab */
#define SELECT_ID 0x5au          /* the id of the Select all button; the screen uses 1 to 0x11 */
#define BUTTON_COLOUR 0xae317eu  /* u16 colours of the screen's other buttons */
#define BUTTON_TEXT 0xae3184u
#define POPUP_COLOUR 0xae31aau
#define SELECTED 0xffe0u         /* the text colour of a selected row, RGB565 yellow */
#define REBUILD 0xfffffff5u      /* -0xb: the screen loop builds the screen again */
#define SESSION_SCHEDULE 0x7d9u  /* session s8: the selected schedule; 0xff in a data field means that one */
#define SESSION_SIZE 0x7cu       /* one schedule of the session */
#define SESSION_TYPE 0x10fu      /* in a schedule: its type, 7 is an unused slot */
#define MAX_SELECTED 128
#define FILTER_BUTTON_W 125      /* the width of the Coaches and Filter buttons of the screen */

void o_008b5a10(void);
void o_008b83f0(void);

static uint32_t selected[MAX_SELECTED];
static int selected_count;
static uint32_t anchor;          /* the staff record that the last click chose */
static uint32_t last_session;    /* the session of the selection: a new screen starts with none */
static uint32_t label_all, label_none;

/* RECOMP_TRAINING_MULTI=0 turns the feature off (the same-save run training-off): both wraps then call the original. */
static int off(void)
{
    static int v = -1;
    if (v < 0) v = getenv("RECOMP_TRAINING_MULTI") && !strcmp(getenv("RECOMP_TRAINING_MULTI"), "0");
    return v;
}

static uint32_t call_this(uint32_t fn, uint32_t self, int n, const uint32_t *args)
{
    Cpu saved = cpu;
    cpu.ecx = self;
    uint32_t r = rt_callback(fn, n, args);
    cpu = saved;
    return r;
}

static uint32_t session(void)
{
    uint32_t a[1] = {0};
    return call_this(NODE_SLOT, SCREENS, 1, a);
}

static uint32_t display(void)
{
    return rd32(g_mem, DISPLAYS + (uint32_t)(int32_t)(int16_t)rd16(g_mem, PLAYER_SLOT) * 0x300u);
}

static uint32_t widget_at(uint32_t d, int i) { return d + WIDGETS + (uint32_t)i * WIDGET_SIZE; }
static int widget_count(uint32_t d)
{
    int n = (int16_t)rd16(g_mem, d + 0x12e9a0u);
    return n < 0 ? 0 : n > MAX_WIDGETS ? MAX_WIDGETS : n;
}

static int is_name(uint32_t w)
{
    return (int32_t)rd32(g_mem, w + 8) == NAME_ID && rd32(g_mem, w + 0xc) == NAME_FLAGS && rd32(g_mem, w + 0x48);
}

/* The names of the list, in the order of the screen: the staff records, and the widget of each. */
static int list_players(uint32_t d, uint32_t *staff, int *widget, int max)
{
    int n = 0, count = widget_count(d);
    for (int i = 0; i < count && n < max; i++) {
        uint32_t w = widget_at(d, i);
        if (!is_name(w)) continue;
        staff[n] = rd32(g_mem, w + 0x48);
        if (widget) widget[n] = i;
        n++;
    }
    return n;
}

static int find_selected(uint32_t staff)
{
    for (int i = 0; i < selected_count; i++)
        if (selected[i] == staff) return i;
    return -1;
}

static void select_add(uint32_t staff)
{
    if (find_selected(staff) < 0 && selected_count < MAX_SELECTED) selected[selected_count++] = staff;
}

static void select_remove(uint32_t staff)
{
    int i = find_selected(staff);
    if (i >= 0) selected[i] = selected[--selected_count];
}

/* A new screen (another session) starts with no selection. */
static void sync_session(void)
{
    uint32_t s = session();
    if (s != last_session) {
        last_session = s;
        selected_count = 0;
        anchor = 0;
    }
}

/* A click on a name with a key: shift takes the range from the last chosen name; cmd or ctrl adds or removes it. */
static void click_name(uint32_t d, uint32_t staff)
{
    uint32_t list[256];
    int n = list_players(d, list, NULL, 256), shift = win_modifier_shift(), toggle = win_modifier_toggle();
    int from = -1, to = -1;
    for (int i = 0; i < n; i++) {
        if (list[i] == anchor) from = i;
        if (list[i] == staff) to = i;
    }
    if (shift && from >= 0 && to >= 0) {
        if (!toggle) selected_count = 0;
        int lo = from < to ? from : to, hi = from < to ? to : from;
        for (int i = lo; i <= hi; i++) select_add(list[i]);
        return;                                  /* the range keeps its first end as the anchor */
    }
    if (toggle && find_selected(staff) >= 0) select_remove(staff);
    else {
        if (!toggle) selected_count = 0;
        select_add(staff);
    }
    anchor = staff;
}

static void select_all(uint32_t d)
{
    uint32_t list[256];
    int n = list_players(d, list, NULL, 256), all = n > 0;
    for (int i = 0; i < n; i++)
        if (find_selected(list[i]) < 0) all = 0;
    selected_count = 0;
    if (!all)
        for (int i = 0; i < n; i++) select_add(list[i]);
    anchor = 0;
}

/* The row of a name: the cell before it (the schedule, or a status icon with the schedule before that) and the
 * seven after it (position to value). The text colour is the u16 at +0x78 of a widget. */
static void colour_row(uint32_t d, int name)
{
    int count = widget_count(d);
    int first = name - 1;
    if (first >= 0 && (int32_t)rd32(g_mem, widget_at(d, first) + 8) != 0) first--;
    for (int i = first < 0 ? 0 : first; i <= name + 7 && i < count; i++) {
        uint32_t w = widget_at(d, i);
        if ((int32_t)rd32(g_mem, w + 8) != 0 && i != name) continue;     /* an icon button keeps its look */
        wr16(g_mem, w + 0x78, SELECTED);
    }
}

/* The Select all button: an area of its own between the View and Coaches buttons, classic 365 to 490. It sits left of
 * the Filter button by the same distance in every display mode (Filter has its place in the widget list). */
static void make_button(uint32_t d, int filter)
{
    if (!label_all) {
        label_all = win_static_alloc(16);
        label_none = win_static_alloc(16);
        win_put_str(label_all, "Select all", 16);
        win_put_str(label_none, "Select none", 16);
    }
    uint32_t f = widget_at(d, filter);
    int x2 = (int32_t)rd32(g_mem, f + 0x10) - 5 - FILTER_BUTTON_W - 5 - 20, y1 = (int32_t)rd32(g_mem, f + 0x14),
        y2 = (int32_t)rd32(g_mem, f + 0x1c);
    int x1 = x2 - FILTER_BUTTON_W;
    uint32_t list[256];
    int n = list_players(d, list, NULL, 256), all = n > 0;
    for (int i = 0; i < n; i++)
        if (find_selected(list[i]) < 0) all = 0;
    uint32_t a[11] = {(uint32_t)x1, (uint32_t)y1, (uint32_t)x2, (uint32_t)y2, 1, 0, 1, 0, 1, 0, (uint32_t)-1};
    uint32_t area = (uint32_t)(int32_t)(int16_t)call_this(AREA_CREATE, d, 11, a);
    uint32_t b[11] = {area, 0, 0, 0x30, rd16(g_mem, BUTTON_COLOUR), 0xc, 1, rd16(g_mem, BUTTON_TEXT),
                      all ? label_none : label_all, SELECT_ID, 0};
    call_this(CELL_BUTTON, SCREENS, 11, b);
}

/* The Filter button is the top level widget at the right of the buttons row: the last widget with no owner area and
 * a rectangle that is 125 wide (655 to 780 in classic). */
static int find_filter(uint32_t d)
{
    int found = -1, count = widget_count(d);
    for (int i = 0; i < count; i++) {
        uint32_t w = widget_at(d, i);
        if ((int16_t)rd16(g_mem, w + 0x7a) != -1 || !(rd32(g_mem, w + 0xc) & 2)) continue;
        int x1 = (int32_t)rd32(g_mem, w + 0x10), x2 = (int32_t)rd32(g_mem, w + 0x18);
        int y1 = (int32_t)rd32(g_mem, w + 0x14), y2 = (int32_t)rd32(g_mem, w + 0x1c);
        if (x2 - x1 == FILTER_BUTTON_W && y2 - y1 == 20 && y1 < 200) found = i;
    }
    return found;
}

/* Building the screen draws one number from the game's random generator (the pool pointer 0xde1f60, its offset
 * 0xde1f5c and the seed 0xad6c30 of utils_random 0x90cfc0; fork.c keeps the same three words). A click that only
 * changes the selection builds the screen again, and must not move the game's random numbers: moving the
 * players one by one and in one drag then play the same game. The build after such a click gives the numbers back. */
#define RND_PTR 0xde1f60u
#define RND_OFFSET 0xde1f5cu
#define RND_SEED 0xad6c30u
#define RANDOM 0x90cfc0u         /* utils_random, cdecl (range); one build makes two calls (pool pointer +8) */
#define DRAW_RANDOMS 2
static int redraw_only;

RT_WRAP(008b5a10, training_draw)
{
    if (off()) {
        o_008b5a10();
        return;
    }
    uint32_t keep[3] = {rd32(g_mem, RND_PTR), rd32(g_mem, RND_OFFSET), rd32(g_mem, RND_SEED)};
    int same = redraw_only;
    redraw_only = 0;
    o_008b5a10();
    if (same && !rt_unwinding) {
        wr32(g_mem, RND_PTR, keep[0]);
        wr32(g_mem, RND_OFFSET, keep[1]);
        wr32(g_mem, RND_SEED, keep[2]);
    }
    if (rt_unwinding) return;
    sync_session();
    uint32_t d = display();
    uint32_t list[256];
    int widget[256];
    int n = list_players(d, list, widget, 256);
    for (int i = selected_count - 1; i >= 0; i--) {         /* only the players of this list stay selected */
        int in = 0;
        for (int k = 0; k < n; k++)
            if (list[k] == selected[i]) in = 1;
        if (!in) select_remove(selected[i]);
    }
    for (int k = 0; k < n; k++)
        if (find_selected(list[k]) >= 0) colour_row(d, widget[k]);
    int filter = find_filter(d);
    if (filter >= 0) make_button(d, filter);
    if (getenv("RECOMP_TRAIN_LOG"))
        fprintf(stderr, "recomp: training: %d names, %d selected, filter widget %d\n", n, selected_count, filter);
}

/* The input, cdecl (s16 widget; -1 for none). */
RT_WRAP(008b83f0, training_input)
{
    int16_t a = (int16_t)rt_arg(0);
    if (a < 0 || off()) {
        o_008b83f0();
        return;
    }
    uint32_t d = display();
    if (a >= widget_count(d)) {
        o_008b83f0();
        return;
    }
    uint32_t w = widget_at(d, a);
    int32_t id = (int32_t)rd32(g_mem, w + 8);
    if (id == SELECT_ID) {
        select_all(d);
        redraw_only = 1;
        rt_ret_cdecl(REBUILD);
        return;
    }
    if (id != NAME_ID || !is_name(w)) {
        o_008b83f0();
        return;
    }
    uint32_t staff = rd32(g_mem, w + 0x48);
    int target = (int16_t)rd16(g_mem, w + 0x7e);
    if (target == a) {                                       /* a click, not a drag */
        if (win_modifier_shift() || win_modifier_toggle()) {
            click_name(d, staff);
            if (getenv("RECOMP_TRAIN_LOG")) fprintf(stderr, "recomp: training: %d selected\n", selected_count);
            redraw_only = 1;
            rt_ret_cdecl(REBUILD);
            return;
        }
        o_008b83f0();
        return;
    }
    if (selected_count > 1 && find_selected(staff) >= 0 && target >= 0 && target < widget_count(d)) {
        uint32_t t = widget_at(d, target), s = session();
        int32_t tid = (int32_t)rd32(g_mem, t + 8);
        uint8_t group = rd8(g_mem, t + 0x48);
        if (tid != NAME_ID && tid != 0 && group != 0 && s) {  /* the original's own tests (0x8b8f7a to 0x8b8fa3) */
            int g = group == 0xff ? (int8_t)rd8(g_mem, s + SESSION_SCHEDULE) : group;
            if (rd8(g_mem, s + (uint32_t)g * SESSION_SIZE + SESSION_TYPE) != 7) {
                uint32_t others[MAX_SELECTED];
                int n = 0;
                for (int i = 0; i < selected_count; i++)
                    if (selected[i] != staff) others[n++] = selected[i];
                for (int i = 0; i < n; i++) {
                    uint32_t args[2] = {others[i], group};
                    call_this(SET_GROUP, s, 2, args);
                    /* Each drag of one player builds the screen, and the build takes two random numbers (above).
                     * The random numbers of the others are taken here, so that the game goes on as after n drags. */
                    for (int k = 0; k < DRAW_RANDOMS; k++) {
                        uint32_t range[1] = {2};
                        Cpu saved = cpu;
                        rt_callback(RANDOM, 1, range);
                        cpu = saved;
                    }
                }
                if (getenv("RECOMP_TRAIN_LOG"))
                    fprintf(stderr, "recomp: training: moved %d selected players to schedule %d\n", n + 1, g);
            }
        }
    }
    o_008b83f0();
}
