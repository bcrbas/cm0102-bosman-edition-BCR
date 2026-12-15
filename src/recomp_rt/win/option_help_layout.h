/* The place of the description line of the Options box (option_help.c), in the numbers of the 800x600 layout: under
 * the ninth row (y 176 + 8 * 35 + 32 = 488) and above Close (509), from the left edge of the labels to the right edge of
 * the rows. Widescreen scales it as every area. The description of every option must fit OPTION_HELP_LINES lines of
 * OPTION_HELP_WIDTH pixels at classic size (ctest options_doc): in widescreen the line is wider. */
#ifndef RECOMP_OPTION_HELP_LAYOUT_H
#define RECOMP_OPTION_HELP_LAYOUT_H

#define OPTION_HELP_X1 164
#define OPTION_HELP_X2 729
#define OPTION_HELP_Y1 491
#define OPTION_HELP_Y2 507
#define OPTION_HELP_WIDTH (OPTION_HELP_X2 - OPTION_HELP_X1 + 1)
#define OPTION_HELP_LINES 2

#endif
