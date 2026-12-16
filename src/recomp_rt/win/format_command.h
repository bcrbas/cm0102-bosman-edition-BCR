/* The command line of the format check (Bosman Editor slice G4): format_command.c, docs/format-file.md. */
#ifndef RECOMP_FORMAT_COMMAND_H
#define RECOMP_FORMAT_COMMAND_H

/* argv[0] is the first argument after --game <folder>. For --check-formats: runs the check and returns the exit code
 * (0, 1 or 2). For --play-formats: sets up the test season (the environment, the user folder, the log) and returns -2,
 * so the game runs with no argument of its own; at its exit the report is written and the program ends with 0 or 1; on
 * a fault of the set-up it returns 2. For any other argument: -1, nothing done. game_dir: the game folder (for
 * Seasons/rules.tsv). Call it before the program reads RECOMP_USER_DIR or any other test variable. */
int format_command(int argc, char **argv, const char *game_dir);

/* The program stops before format_command (no game folder): for a format command, writes the error report with text
 * and returns 2; for any other argument -1. */
int format_command_refuse(int argc, char **argv, const char *text);

/* The click scripts of the test season (RECOMP_SCRIPT), for the test that compares them with the smoke tools. */
extern const char *const format_play_steps_all;
extern const char *const format_play_steps_england;

#endif
