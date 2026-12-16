/* A computer club takes a sweeper tactic only with a natural sweeper (0.8.8, season games). Research: the fault row
 * in docs/faults/faults.tsv.
 *
 * pick_team 0x6dbc50 picks the players, then calls choose_computer_tactic 0x6e0230 (0x6dd057), then places the same
 * players in the new tactic (0x6dd37e, 0x6e2000). 0x6e0230 rates each stored tactic (0x6e05e1..0x6e0bb9) from the
 * two best scores for each position. Nothing checks for a sweeper, and the score 0x6e2f20 of a sweeper place reads
 * the sweeper rating only (0x6e30d1), so most players score the same there and a spare forward gets the place.
 *
 * The rating of a tactic is a product with the double at [esp+0x30] of 0x6e0230 (stored at 0x6e06b9, read at
 * 0x6e06fd..0x6e0b64), and the best rating wins by a compare (0x6e0b83..0x6e0b8c). The rating loop fetches each
 * tactic block with 0x896570 at 0x6e06bf. At that call, for a rejected tactic, this file makes the double a NaN.
 * The compare is then unordered and the tactic does not win. The club takes the best rated other tactic. The rating
 * of the other tactics is as before. The first block (4-4-2) is never rejected: the loop takes it without a
 * compare (0x6e0b74).
 *
 * Only a season game: the base game keeps the original. Only a computer club: a side or club of a human manager
 * keeps the original (the test of 0x6e02d5..0x6e02ed). The sweeper players are the list that 0x6e0230 got
 * ([ebp+8], count [ebp+0xc]): the picked players, with the substitutes. 0x6e0230 draws no random number in the
 * rating loop.
 *
 * Test switch RECOMP_SWEEPER_CHOICE=original turns the change off. */
#include "win.h"
#include "season.h"
#include "sweeper_choice.h"

#include <stdlib.h>
#include <string.h>

#define BLOCK_MASKS 0x12du          /* tactic block: 11 u16 position masks */
#define M_MANAGER 0x1bu             /* MATCH_MAN: the side's manager, the club */
#define M_CLUB 0x2fu
#define CLUB_MANAGER 0xcfu
#define STAFF_COUNT 0xae2364u

extern const uint32_t rt_site_tactic_rate_block;
void o_00896570(void);

static int human(uint32_t manager)
{
    if (!manager) return 0;
    int32_t id = (int32_t)rd32(g_mem, manager), staff = (int32_t)rd32(g_mem, STAFF_COUNT);
    return id >= staff - 0x10 && id < staff && g_mem[manager + 0x5f];
}

static int active(void)
{
    static int off = -1;
    if (off < 0) { const char *v = getenv("RECOMP_SWEEPER_CHOICE"); off = v && !strcmp(v, "original"); }
    return !off && season_code_on() && (season_start_year() != SEASON_FIRST_YEAR || season_changing_rules());
}

/* Tactics::get_tactic_block, thiscall (s16 index, int presets), ret 8. */
RT_WRAP(00896570, get_tactic_block)
{
    if (rd32(g_mem, cpu.esp) != rt_site_tactic_rate_block || !active()) {
        o_00896570();
        return;
    }
    int index = (int16_t)rt_arg(0);
    uint32_t frame = cpu.esp + 12;                  /* esp of 0x6e0230 after the return */
    uint32_t list = rd32(g_mem, cpu.ebp + 8);
    int n = (int8_t)g_mem[cpu.ebp + 12];
    uint32_t man = rd32(g_mem, frame + 0x2c);
    o_00896570();
    uint32_t block = cpu.eax;
    if (rt_unwinding || !block || index == 0) return;
    if (human(rd32(g_mem, man + M_MANAGER))) return;
    uint32_t club = rd32(g_mem, man + M_CLUB);
    if (club && human(rd32(g_mem, club + CLUB_MANAGER))) return;

    uint16_t masks[11];
    for (uint32_t i = 0; i < 11; i++) masks[i] = rd16(g_mem, block + BLOCK_MASKS + 2 * i);
    int8_t ratings[128];
    int count = 0;
    for (int i = 0; i < n; i++) {
        uint32_t player = rd32(g_mem, list + 4 * (uint32_t)i);
        uint32_t data = player ? rd32(g_mem, player + 0x61u) : 0;
        if (data) ratings[count++] = (int8_t)g_mem[data + 0x10u];
    }
    if (!sweeper_choice_rejects(masks, ratings, count)) return;
    static const uint8_t nan64[8] = {0, 0, 0, 0, 0, 0, 0xf8, 0x7f};
    memcpy(g_mem + frame + 0x30, nan64, sizeof nan64);
}
