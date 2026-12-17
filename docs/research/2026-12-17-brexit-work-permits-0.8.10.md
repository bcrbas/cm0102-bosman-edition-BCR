# The Brexit permit rule, 2021 to 2026: the real rule and the game (0.8.10, work-permits slice)

Researched 17 December 2026. Own wording. Every fact has a source. Facts that I could not confirm are in the last section.

## The real rule

| Fact | Source |
|---|---|
| From 1 January 2021 a player who is not a UK or Irish citizen needs a Governing Body Endorsement (GBE) to sign for a UK club. EU players are no longer exempt. | [The FA, 1 Dec 2020](https://www.thefa.com/news/2020/dec/01/gbe-points-based-system-launched-011220) |
| The GBE is a points system. Points come from senior international matches, the league and finish of the selling club, continental progress and the minutes played in domestic and European matches. | same page |
| A man needs 15 points over six categories, or an "auto pass" by share of national team matches (the share depends on the national team's FIFA ranking). 10 to 14 points can go to an Exceptions Panel only with exceptional circumstances. The Scottish Premiership is league Band 3. | [Mills & Reeve, men's GBE criteria](https://www.mills-reeve.com/stand-alone-pages/faqs-on-the-fa-s-governing-body-endorsement-requirements/mens-gbe-criteria/) |
| Scottish clubs: the Exceptions Panel stays for Scottish football, so a player below the points can still be judged case by case. | [STV, 2021](https://news.stv.tv/sport/deal-agreed-to-help-spfl-clubs-continue-to-sign-overseas-players) |
| The criteria apply to a player who is not a UK or Irish citizen and holds no settled or pre-settled status under the EU Settlement Scheme. A player who was in the UK on or before 31 December 2020 could apply to that scheme until 30 June 2021. A player with that status needs no GBE. | Summaries of law firms and sports sites, read in a search result only: [Freeths, 16 Dec 2020](https://www.freeths.co.uk/insights-events/legal-articles/2020/could-new-immigration-rules-lead-to-football-clubs-scoring-an-own-goal/) (the deadline), [Mills & Reeve PDF](https://www.mills-reeve.com/media/avnl2waf/the-fas-governing-body-endorsement-requirements-final.pdf) and [GBE rules explained](https://www.liamhenshaw.com/writing/gbe-rules-explained) (the exemption) |

## Not confirmed

- I read no official FA, SFA or SPFL page that states the settled status exemption. The exemption comes from secondary summaries.
- No source I read says that a player with a UK club contract before 1 January 2021 is exempt as such. The exemption follows the status, not the contract.
- I found no Scottish points table and no Scottish text of the settled status rule. The Scottish FA endorses on its own system. The sources describe the English criteria.
- Two sources disagree on the Exceptions Panel: one says it was only for January 2021, one says it was not open in that window. The STV page says it became permanent for Scotland.
- I could not find how many EU players Rangers or other SPFL clubs signed after 2021.
- The criteria are re-issued every June (a secondary source). I did not read the 2022 to 2026 versions.

## What the game does

- From 1 January 2021, with changing rules on, `player_needs_work_permit` 0x8c7560 answers 1 at the signing checks for every EU player who is not a citizen of the UK or Ireland, in England, Scotland, Wales and Northern Ireland (`season_brexit_blocks`, `season_nation.c`; Q249, Q374).
- The signing then goes to the original's permit decision `is_work_permit_granted` 0x8c7950. That function is the non-EU test of 2001: permit history, reputation, fee, age, ability and recent international matches. It does not know the real points system.
- A player already at an English or Scottish club has no permit record, because an EU player needed none before 2021. He goes through the same decision as a player from abroad.
- The rule does not look at where the player plays now, at settled status or at the date he came.
- The option "No work permits" (0.8.0) turns the whole permit off.

## Test: turbo 6 from October 2026

`tests/seasons/permit_brexit_run.py` plays October 2026 (changing rules on, England and Scotland loaded, `RECOMP_TURBO=6`) and counts each call of the permit decision at a signing (`RECOMP_PERMIT_STATS=1`). A call is a decision, not one signing: the same player can be asked more than once. The run covers the first months only. Evidence: `run-logs/0810-work-permits/on2026` and `ctl2026`.

| Buyer, player | Granted | Refused |
|---|---|---|
| Scotland, EU player, plays in the UK | 2 | 60 |
| England, EU player, plays in the UK | 49 | 246 |
| England, EU player, plays abroad | 0 | 10 |
| Scotland, non-EU player | 2 | 25 |
| England, non-EU player | 22 | 44 |

With the date of the rule moved to 2099 (control) no EU player reaches the decision, and the non-EU counts stay near the same (Scotland 2 and 20, England 21 and 45). So the game does treat an EU player at an English or Scottish club as needing a permit, and the decision refuses most of them.

## What was changed (Max chose option 1, 17 December 2026)

See the options below. Option 1 is built: in the wrap of 0x8c7560 an EU player whose own club (+0x39) is a club of a UK nation is not sent to the permit decision. A turbo run from October 2026 then has no EU decision for a player at a UK club. Ten decisions for EU players from abroad stay, all refused. The same-save new game check passes against a build of the commit before. The proxy is wider than the real rule: it also exempts a player who joined a UK club after 2021 with a GBE.

## Why the first version did not change the game

A change needs a way to tell a player who came before 2021 from one who came later. A 2026 start has no such date in the data that I found. "Plays at a UK club now" would exempt players who signed after 2021 under the points system, so it is wider than the real rule. The real points system is not in the game. Max decides:

1. Follow the settled status exemption with the proxy "an EU player at a UK club needs no permit to move inside the UK". It is simple and matches what Rangers and others did, but it is wider than the real rule.
2. Add a date check (the first day of the game from 2021, or the contract start) so only players with a UK club before 1 January 2021 are exempt. Needs a field that I have not found, and does not help a 2026 start.
3. Leave the rule. The "No work permits" option already removes it.
