/* The league table check (0.8.10, F535 follow-up; league_table_check.c). It only reads. */
#ifndef LEAGUE_TABLE_CHECK_H
#define LEAGUE_TABLE_CHECK_H

/* At the end of new-game setup. */
void league_table_check_new_game(void);
/* At each human turn: the check runs on the first day of a season, when the edition of a league changes. */
void league_table_check_turn(void);
/* RECOMP_TABLE_CHECK=load: also at a load (test aid). */
void league_table_check_load(void);
/* A game ended: the next game starts its own record. */
void league_table_check_reset(void);

#endif
