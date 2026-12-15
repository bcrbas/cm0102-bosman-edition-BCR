# Unprotected contracts and private bids (0.8.0 slice 6)

Read in the 3.9.68 executable.

## No unprotected contracts (`no_unprotected.c`)

| Address | What it does | What we change |
|---|---|---|
| 0x868210 | The one test of contract protection. 1 is protected. Protected: regulations not in force (0xae233c), contract signed before 0xae2330 (31 July 2001, 0x524cd2), or less than 3 years old (signed under 28) or 2 years. Its second argument becomes 1 on the day the protection ends | With the option on: 1, and 0 in the second argument |
| 0x8e5d60, 0x84b6f0, 0x4c7ac0, 0x4de5d0, 0x807450 | Bid, AI shortlist, daily contract update with the news, contract offer, search filter | None, they take the protected path |
| 0x8d0780 | Compensation, half of the asked price for an unprotected contract | None, not reached for that case |
| 0x58a890 | `news_post_transfer_system_change(char announced)`, cdecl. Posts "FIFA announce transfer system change" (0x9c7034 text): announced 0 on the day 25 days before 0xae2330 (the contract renewal rush story), announced 1 on the day the regulations start. Callers 0x5ccc34 (game_run_to_start_date), 0x5cdbb6 (day loop 0x5cccd0) and 0x82e300 (game load 0x827d50) | 0.8.6: with the option on it posts nothing (`no_unprotected.c`). The state the callers set (0xae233c, 0xa83608) stays |
| 0x77b700, 0x77b850 | Opens and draws the information screen of the regulations. Links: the news item (not posted now) and the "Rules" button (0x9afed4, command 0x31, handled at 0x4e0350 in 0x4e01e0) of the Offer Contract screen 0x4deac0, drawn at 0x4df3d9..0x4df425 when 0xae233c is 1 | 0.8.6: with the option on the test at 0x4df3c7 skips the button (`tools/recomp/no_unprotected.py`). The screen stays for a game that has no option |
| 0x87cd90 (player screen, contract block 0x87d08e..0x87d23d) | Rows Started, Protected, Expires. Started: for a contract that starts before 0xae2330 the row holds "Signed before new transfer system came into force" (0xa866e8) or "N/A" (0xa86748, 0x87d152), after it the date. Protected: Yes (0xa866b0) or "No (At least N years since start of contract)" from 0x868210 | 0.8.6: with the option on the test at 0x87d0fb takes the date path (`no_unprotected.py`). Protected says Yes for every contract, which is true |

Other readers of 0xae233c (contract length, wages, compensation, disputes) keep the regulations. Squad column "Contract Protected" (0x457e24) and the search filter "Unprotected" (0x816e02) stay: they say Protected and find nobody. The dispute news "Sporting Just Cause" (0x569e30, 0x56a100) stays with the regulation wages.

0.8.6 (forum report on 0.8.2: with the option on the game still announced the new contract system and the player screen still said "Signed before new transfer system came into force"): the first table said that the news and the information screen stay. Max decided on 15 December 2026 that with the option on these traces go. Test: `tests/smoke/contracts_option_run.py` (new game start.sav of 14 July 2001 played past 31 August 2001, log lines "regulation news" and "regulation text" of RECOMP_RULE_LOG=1) and `contracts_bids_test`.

## Hide private bids (`private_bids.c`)

| Address | What it does | What we change |
|---|---|---|
| 0x8d1130 | Recipients of the news of an offer. Flags: 1 bidder, 2 selling club, 4 the loan club and the other bidders whose offers are open (0x8d12f5), 8 the player's club and the human clubs with the player on the shortlist, 0x10 press, with 0x20 only for a public offer (+0x2d not 0) | None |
| 0x842180 | Collects the clubs interested in a player. Argument 3 (humans) = 3 takes no human manager (0x8421a0). Argument 4 = 1 takes no club shortlist | In the call at 0x8d1479, with the option on, +0x2d = 0 and a computer bidder (+8), argument 3 becomes 3 |
| 0x8cde70 | The under-offer mark. The human's view also marks a shortlisted player with a private bid (0x8ce050) | At 0x8ce052 a hidden bid does not count (`tools/recomp/private_bids.py`) |
| 0x8c0080 | Accepts a bid. It makes the offer public only with its last argument; the calls of the computer clubs (0x8c8090, 0x8c63a0) pass 0 | None |
| 0x8c1290 | Makes the bid of a club of high reputation public at random | None |

The offer's public mark: 0 private, 1 public, 2 set by a human ("Make transfer bid public", 0x8ec420). The choice covers
transfer and loan offers at every step up to the completed deal. The news of contract agreements at the end of a
contract (0x4d49a0) is not the news of a bid and stays.
