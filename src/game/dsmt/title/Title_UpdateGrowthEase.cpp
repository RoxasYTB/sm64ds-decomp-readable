#include "Ov007MenuState.h"
#include "Ov007Work.h"
#include "dsmt/title.h"

int Title_UpdateGrowthEase(void) {
    Ov007Work *work = gMenuWork;
    return Title_GetGrowthEase(work->states[STATES_STEP]->stateTicks, &work->modelGrowth);
}
