/* The rule of the manager style fix, without game memory (style_fix.h). */
#include "style_fix.h"

#define ATTACKING 0x0eu
#define DIRECTNESS 0x13u
#define PRESSING 0x1fu

int style_fix_draw_band(const StyleFirstDay *list, uint32_t n, int band)
{
    uint32_t count[STYLE_BANDS] = {0};
    for (uint32_t i = 0; i < n; i++)
        if (list[i].band < STYLE_BANDS) count[list[i].band]++;
    if (band < 0) band = 0;
    if (band >= STYLE_BANDS) band = STYLE_BANDS - 1;
    for (int d = 0; d < STYLE_BANDS; d++) {
        if (band - d >= 0 && count[band - d]) return band - d;
        if (band + d < STYLE_BANDS && count[band + d]) return band + d;
    }
    return -1;
}

int style_fix_refill(StyleFixPerson *p, int marks_known, int human, int national, int shared, StyleFixRandom random)
{
    if (!marks_known) return STYLE_FIX_NO_MARKS;
    if (human) return STYLE_FIX_HUMAN;
    if (national) return STYLE_FIX_NATIONAL;
    if (!p->record) return STYLE_FIX_NO_RECORD;
    if (shared) return STYLE_FIX_SHARED;
    if ((p->marks & STYLE_FIX_BITS) == STYLE_FIX_BITS) return STYLE_FIX_RESEARCHED;
    int band = style_fix_draw_band(p->list, p->list ? p->list_n : 0, style_band(p->reputation));
    if (band < 0) return STYLE_FIX_NO_LIST;
    int people = 0;
    for (uint32_t i = 0; i < p->list_n; i++) people += p->list[i].band == band;
    int k = random(people);
    if (k < 0 || k >= people) k = 0;
    const StyleFirstDay *from = NULL;
    for (uint32_t i = 0; i < p->list_n && !from; i++)
        if (p->list[i].band == band && k-- == 0) from = &p->list[i];
    if (!(p->marks & 0x01)) p->record[ATTACKING] = (uint8_t)from->attacking;
    if (!(p->marks & 0x02)) p->record[DIRECTNESS] = (uint8_t)from->directness;
    if (!(p->marks & 0x08)) p->record[PRESSING] = (uint8_t)from->pressing;
    return STYLE_FIX_DONE;
}

int style_fix_repair_due(int positioning_done, int style_on, int style_done, int marks_known)
{
    return (positioning_done ? 0 : STYLE_REPAIR_POSITIONING) |
           (style_on && !style_done && marks_known ? STYLE_REPAIR_STYLE : 0);
}

const char *style_fix_confirm_text(int turn_on, int due)
{
    static const char *const texts[4] = {
        "Turn on for this game? From now on a new manager of a computer club gets a style that fits the club. "
        "Repair then does the same for the current managers. Save the game to keep it.",
        "Repair this game? Every player's Positioning goes back to the range of a new 2001 game. The best stay the best. "
        "Save the game to keep it.",
        "Repair this game? The manager of each computer club gets a style that fits the club. Researched styles stay. "
        "Save the game to keep it.",
        "Repair this game? Every player's Positioning goes back to the range of a new 2001 game. The manager of each "
        "computer club gets a style that fits the club. Researched styles stay. Save the game to keep it."};
    return texts[turn_on ? 0 : due & 3];
}
