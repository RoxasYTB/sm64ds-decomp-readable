#include "engine/display/fader_brightness.h"

extern dFdBrightness_c *g_active_scene_fader;
extern dFdBrightness_c *g_transition_fader;

void advance_active_scene_fader(void) {
    dFdBrightness_c *fader = g_active_scene_fader;
    if (!fader)
        return;
    fader->advance_fade();
}

void advance_transition_fader(void) {
    dFdBrightness_c *fader = g_transition_fader;
    if (!fader)
        return;
    fader->advance_fade();
}
