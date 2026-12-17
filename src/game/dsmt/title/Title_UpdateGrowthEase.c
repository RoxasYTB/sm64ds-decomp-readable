#include "Ov007MenuState.h"
#include "Ov007Work.h"

extern int Title_GetGrowthEase(int x, int *out);

/* Eases modelGrowth over states[1]'s ticks (Title_GetGrowthEase). */
int Title_UpdateGrowthEase(void) {
    Ov007Work *w = gMenuWork;
    return Title_GetGrowthEase(w->states[1]->stateTicks, &w->modelGrowth);
}
