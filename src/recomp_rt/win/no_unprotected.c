/* Rule option "No unprotected contracts" (0.8.0 slice 6, GitHub issue 107).
 *
 * STAFF_CONTRACT::check_fifa_protected_period 0x868210 (contract in ecx; club, int *at_boundary, char *years; ret 0xc)
 * is the one test of contract protection. It gives 1 for a protected contract: before the new transfer regulations
 * (0xae233c is not 1, 0x86824d), for a contract signed before their date 0xae2330 (0x86828e..0x8682a1), and for the
 * first 3 years of a contract signed under the age of 28, or the first 2 years (0x8682fe, 0x868342). *at_boundary
 * starts as 0 (0x868246) and is 1 on the day the protection ends. *years is written only when the age is tested.
 *
 * With the option on, every contract of every club is protected: the function gives 1 and *at_boundary 0, as the
 * original does at 0x8682a1. Its callers are the transfer bid (0x8e5d60), the AI's shortlists (0x84b6f0), the new
 * deals of the AI clubs and the news on the day the protection ends (0x4c7ac0), the contract offer (0x4de5d0), the
 * search filter (0x807450) and the screens. The transfer windows, the compensation for young players and the wages
 * of the regulations stay.
 *
 * 0.8.6 (GitHub issue, forum report on 0.8.2): with the option on the game also shows no trace of the regulations as
 * a change to come or a date to compare with. Three places, each at its source:
 * - news_post_transfer_system_change 0x58a890 (cdecl, char announced; ret 0) posts the news "FIFA announce transfer
 *   system change" (announced 0: the contract renewal rush story, 25 days before the date 0xae2330; announced 1: the
 *   change itself). Its callers are game_run_to_start_date 0x5ccc34, the day loop 0x5cdbb6 and the load of a game
 *   0x82e300. With the option on it posts nothing. The state they set (0xae233c, 0xa83608) is not touched.
 * - The "Rules" button of the Offer Contract screen, the only link to the information screen 0x77b700 (command 0x31
 *   of 0x4e01e0, drawn at 0x4df3d9..0x4df425 when 0xae233c is 1). The test at 0x4df3c7 (tools/recomp/no_unprotected.py)
 *   goes to the code without the button. The news item was the other link and is not posted.
 * - The player screen 0x87cd90 writes the "Started" row. For a contract signed before the date 0xae2330 it writes
 *   "Signed before new transfer system came into force" (0xa866e8) in place of the date. The test at 0x87d0fb
 *   (tools/recomp/no_unprotected.py) takes the path that writes the date, as for a contract signed after it.
 * The "Protected" row says Yes for every contract, which is true. Other readers of 0xae233c do not write regulation
 * text (squad column "Contract Protected" 0x457e24, search filter 0x816e02, the dispute news "Sporting Just Cause"
 * stays with the regulation wages). */
#include "win.h"
#include "rules.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void o_00868210(void);
void o_0058a890(void);

/* RECOMP_RULE_LOG=1 (a test aid, tests/smoke/contracts_option_run.py): one line for each news of the regulations that the
 * original would post and for each test that writes regulation text, with the answer. */
static int test_log(void)
{
    static int on = -1;
    if (on < 0) {
        const char *v = getenv("RECOMP_RULE_LOG");
        on = v && !strcmp(v, "1");
    }
    return on;
}

/* 1 with the option on: the code of the original that tells of the regulations is skipped (tools/recomp/no_unprotected.py).
 * site is the address of the test. */
uint32_t rt_no_regulation_text(uint32_t site)
{
    uint32_t hidden = (uint32_t)rule_on(RULE_NO_UNPROTECTED);
    if (test_log()) fprintf(stderr, "recomp: regulation text 0x%x hidden %u\n", site, hidden);
    return hidden;
}

RT_WRAP(0058a890, news_post_transfer_system_change)
{
    int skip = rule_on(RULE_NO_UNPROTECTED);
    if (test_log()) fprintf(stderr, "recomp: regulation news announced %u %s\n", rd32(g_mem, cpu.esp + 4), skip ? "skipped" : "posted");
    if (skip) {
        rt_ret_cdecl(cpu.eax);      /* no news, no register changes the callers read */
        return;
    }
    o_0058a890();
}

RT_WRAP(00868210, check_fifa_protected_period)
{
    if (!rule_on(RULE_NO_UNPROTECTED)) {
        o_00868210();
        return;
    }
    uint32_t at_boundary = rt_arg(1);
    if (at_boundary) wr32(g_mem, at_boundary, 0);
    rt_ret_stdcall(1, 3);
}
