#include "engine/display/fader_brightness.h"

extern dFdBrightness_c *gActiveSceneFader;
extern dFdBrightness_c *gTransitionFader;

void AdvanceActiveSceneFader(void) {
    dFdBrightness_c *fader = gActiveSceneFader;
    if (!fader)
        return;
    fader->AdvanceFade();
}

void AdvanceTransitionFader(void) {
    dFdBrightness_c *fader = gTransitionFader;
    if (!fader)
        return;
    fader->AdvanceFade();
}
