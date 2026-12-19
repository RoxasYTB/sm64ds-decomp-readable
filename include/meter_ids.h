#ifndef METER_IDS_H
#define METER_IDS_H

/* gMeterCounterSlideState: how the HUD's life and star counters slide on and
 * off screen around the health meter (dMeter_c::Behavior runs it,
 * dMeter_c::UpdateHealthMeter and the stage move it on). */
#define COUNTER_SLIDE_IDLE     0 /* on screen, nothing to do */
#define COUNTER_SLIDE_HIDDEN   1 /* off screen until the health meter fills */
#define COUNTER_SLIDE_START_IN 2 /* goes on to COUNTER_SLIDE_IN next frame */
#define COUNTER_SLIDE_IN       3 /* sliding on screen */
#define COUNTER_SLIDE_SHOWN    4 /* on screen, held for the health meter */
#define COUNTER_SLIDE_OUT      5 /* sliding off screen after the hold */
#define COUNTER_SLIDE_RETURN   6 /* sliding back on, then COUNTER_SLIDE_IDLE */

#endif
