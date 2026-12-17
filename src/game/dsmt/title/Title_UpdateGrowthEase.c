#include "Ov007MenuState.h"
#include "Ov007Work.h"

extern int Title_GetGrowthEase(int frame, int *out);

/* TITLE_GROWTH_EASE: shrinks the figure away over 60 frames
 * (Title_GetGrowthEase). */
int Title_UpdateGrowthEase(void) {
    Ov007Work *work = gMenuWork;
    return Title_GetGrowthEase(work->states[STATES_STEP]->stateTicks, &work->modelGrowth);
}
