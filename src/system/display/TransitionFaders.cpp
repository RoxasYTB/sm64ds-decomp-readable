//cpp
#include "dFdBrightness_c.h"

/* The scene's brightness fader (dScene_c sets it, d_scene.cpp) and the
   active transition fader: a stage wipe (dFdWipe_c, set and cleared by
   d_s_stage_methods.cpp) or the cutscene colour fader gKuppaScriptFader
   (dFdColor_c), which KuppaScript.cpp points it at for KS_WHITE/BLACK_FADE_*
   and clears on KS_LOAD_LEVEL. Both classes derive from dFdBrightness_c. */
extern dFdBrightness_c *gActiveSceneFader;
extern dFdBrightness_c *gTransitionFader;

/* Advance the scene's fader. The frame start (BeginFrame) calls it every
   frame. */
void AdvanceActiveSceneFader(void) {
    dFdBrightness_c *fader = gActiveSceneFader;
    if (!fader)
        return;
    fader->AdvanceFade();
}

/* Advance the active transition fader. The frame start (BeginFrame) calls
   it when the scene's GraphCallback0 lets the frame through. */
void AdvanceTransitionFader(void) {
    dFdBrightness_c *fader = gTransitionFader;
    if (!fader)
        return;
    fader->AdvanceFade();
}
