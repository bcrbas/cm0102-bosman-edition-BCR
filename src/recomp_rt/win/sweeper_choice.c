/* A computer club takes a sweeper tactic only with a natural sweeper (0.8.9, season games). Fault F534.
 *
 * pick_team 0x6dbc50 picks the players, then calls choose_computer_tactic 0x6e0230 (0x6dd057), then places the same
 * players in the new tactic (0x6dd37e, 0x6e2000). Nothing checks for a sweeper, and the score 0x6e2f20 of a sweeper
 * place reads the sweeper rating only (0x6e30d1), so most players score the same there and a spare forward can get
 * the place.
 *
 * 0x6e0230 has two ways to a tactic, and this file has one hook for each.
 *
 * 1. A full match engine match rates each stored tactic (0x6e05e1..0x6e0bb9). The rating is a product with the
 *    double at [esp+0x30] (stored at 0x6e06b9), and the best one wins by a compare (0x6e0b83..0x6e0b8c). The loop
 *    fetches each tactic block with 0x896570 at 0x6e06bf. At that call, for a rejected tactic, the double becomes a
 *    NaN. The compare is then unordered, and the club takes the best rated other tactic. The first block (4-4-2) is
 *    never rejected: the loop takes it without a compare (0x6e0b74).
 * 2. A quick match (match byte +0, 0x6e0286..0x6e028c) takes a random tactic (0x6e02a2). Both ways store the index
 *    with 0x8967d0 at 0x6e0be9, its only caller. A rejected index becomes the next one, in the order of the store,
 *    without a sweeper place. No new random number is drawn.
 *
 * Only a season game: the base game keeps the original. Only a computer club: a side or club of a human manager
 * keeps the original (the test of 0x6e02d5..0x6e02ed). The sweeper players are the list that 0x6e0230 got
 * ([ebp+8], count [ebp+0xc]): the picked players, with the substitutes.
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
#define STORE 0xde1d08u             /* the tactic store (tactics.c): 17 presets, then the computer's own */
#define BLOCK 0x18e3u

extern const uint32_t rt_site_tactic_rate_block;
void o_00896570(void);
void o_008967d0(void);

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

/* 1 when the computer side man must not take the tactic block. list and n are the players of 0x6e0230. */
static int rejected(uint32_t block, uint32_t man, uint32_t list, int n)
{
    if (human(rd32(g_mem, man + M_MANAGER))) return 0;
    uint32_t club = rd32(g_mem, man + M_CLUB);
    if (club && human(rd32(g_mem, club + CLUB_MANAGER))) return 0;

    uint16_t masks[11];
    for (uint32_t i = 0; i < 11; i++) masks[i] = rd16(g_mem, block + BLOCK_MASKS + 2 * i);
    int8_t ratings[128];
    int count = 0;
    for (int i = 0; i < n; i++) {
        uint32_t player = rd32(g_mem, list + 4 * (uint32_t)i);
        uint32_t data = player ? rd32(g_mem, player + 0x61u) : 0;
        if (data) ratings[count++] = (int8_t)g_mem[data + 0x10u];
    }
    return sweeper_choice_rejects(masks, ratings, count);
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
    if (rt_unwinding || !cpu.eax || index == 0 || !rejected(cpu.eax, man, list, n)) return;
    static const uint8_t nan64[8] = {0, 0, 0, 0, 0, 0, 0xf8, 0x7f};
    memcpy(g_mem + frame + 0x30, nan64, sizeof nan64);
}

/* The block of a tactic index, as 0x896570 finds it with presets 0; 0 when out of range. */
static uint32_t block_of(uint32_t store, int index, int presets, int others)
{
    if (index < 0 || index >= presets + others) return 0;
    if (index < presets) return rd32(g_mem, store + 0x5f9) + (uint32_t)index * BLOCK;
    return rd32(g_mem, store + 0x5f1) + (uint32_t)(index - presets) * BLOCK;
}

/* Tactics::set_club_tactic_index, thiscall (club, index, second), ret 0xc. Its only caller is 0x6e0230, so ebp is
 * that frame and esi the MATCH_MAN (0x6e0bd5). */
RT_WRAP(008967d0, set_club_tactic_index)
{
    uint32_t store = rd32(g_mem, STORE);
    if (active() && store) {
        uint32_t list = rd32(g_mem, cpu.ebp + 8);
        int n = (int8_t)g_mem[cpu.ebp + 12];
        int presets = (int32_t)rd32(g_mem, store + 0x5fd), others = (int32_t)rd32(g_mem, store + 0x5f5);
        int index = (int16_t)rt_arg(1), total = presets + others;
        uint32_t block = block_of(store, index, presets, others);
        for (int step = 1; block && rejected(block, cpu.esi, list, n) && step < total; step++) {
            int next = (index + step) % total;
            block = block_of(store, next, presets, others);
            if (block && !rejected(block, cpu.esi, list, n)) wr32(g_mem, cpu.esp + 8, (uint32_t)next);
        }
    }
    o_008967d0();
}
