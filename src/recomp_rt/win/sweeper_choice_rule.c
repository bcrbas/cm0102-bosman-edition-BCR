/* The rule of sweeper_choice.c without game memory: sweeper_choice.h. */
#include "sweeper_choice.h"

int sweeper_choice_rejects(const uint16_t masks[11], const int8_t *ratings, int n)
{
    int place = 0;
    for (int i = 0; i < 11; i++) place |= masks[i] & SWEEPER_PLACE;
    if (!place) return 0;
    for (int i = 0; i < n; i++)
        if (ratings[i] >= SWEEPER_NATURAL) return 0;
    return 1;
}
