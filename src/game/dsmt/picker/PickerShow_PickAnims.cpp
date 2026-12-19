//cpp
#include "nitro/fx/fx_cp.h"

#include "Ov007Picker.h"

#define PICK_CYCLE_LENGTH 8   /* the pattern of animations repeats every 8 cycles */
/* The eight steps of the pattern, named by the animations they pick. */
#define PICK_STEP_SWAY_A 0
#define PICK_STEP_WOBBLE 1
#define PICK_STEP_CIRCLE_A 2
#define PICK_STEP_BURSTS_A 3
#define PICK_STEP_SWAY_B 4
#define PICK_STEP_SWELL 5
#define PICK_STEP_CIRCLE_B 6
#define PICK_STEP_BURSTS_B 7
#define PICK_COIN_FLIP 2
#define PICK_MOVE_DROP_ODDS 4 /* one cycle in four drops the move animation */

extern "C" int Math_Random(int range);
/* PickerShow_Update's idle show: on the first tick of each cycle, picks the
 * picker's scale and move animations from the cycle number modulo 8, some at
 * random; one time in four the move is dropped (0). */
void PickerShow_PickAnims(int cycle, int cycleTick, int *scaleAnim, int *moveAnim) {
    int tick = cycleTick;
    int step = FX_ModS32(cycle, PICK_CYCLE_LENGTH);
    if (tick != 0)
        return;
    switch (step) {
    case PICK_STEP_SWAY_A:
    case PICK_STEP_SWAY_B:
        *scaleAnim = SCALE_ANIM_JITTER;
        *moveAnim = Math_Random(PICK_COIN_FLIP) ? MOVE_ANIM_SWAY_X : MOVE_ANIM_SWAY_Y;
        break;
    case PICK_STEP_CIRCLE_A:
    case PICK_STEP_CIRCLE_B:
        *scaleAnim = SCALE_ANIM_JITTER;
        *moveAnim = Math_Random(PICK_COIN_FLIP) ? MOVE_ANIM_CIRCLE_BACK : MOVE_ANIM_CIRCLE;
        break;
    case PICK_STEP_WOBBLE:
        *scaleAnim = SCALE_ANIM_WOBBLE;
        *moveAnim = MOVE_ANIM_STILL;
        break;
    case PICK_STEP_SWELL:
        *scaleAnim = SCALE_ANIM_SWELL;
        *moveAnim = MOVE_ANIM_SCATTER;
        break;
    case PICK_STEP_BURSTS_A:
    case PICK_STEP_BURSTS_B:
        *moveAnim = MOVE_ANIM_STILL;
        *scaleAnim = SCALE_ANIM_JITTER_BURSTS;
        break;
    }
    if (Math_Random(PICK_MOVE_DROP_ODDS) == 0)
        *moveAnim = MOVE_ANIM_STILL;
}
