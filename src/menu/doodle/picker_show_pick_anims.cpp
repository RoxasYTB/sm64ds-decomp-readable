#include "nitro/fx/fx_coprocessor.h"

#include "menu/doodle/picker.h"
#include "menu/util/menu_math.h"
#include "menu/doodle/doodle.h"

#define PICK_CYCLE_LENGTH 8
#define PICK_STEP_SWAY_A 0
#define PICK_STEP_WOBBLE 1
#define PICK_STEP_CIRCLE_A 2
#define PICK_STEP_BURSTS_A 3
#define PICK_STEP_SWAY_B 4
#define PICK_STEP_SWELL 5
#define PICK_STEP_CIRCLE_B 6
#define PICK_STEP_BURSTS_B 7
#define PICK_COIN_FLIP 2
#define PICK_MOVE_DROP_ODDS 4

void picker_show_pick_anims(int cycle, int cycle_tick, int* scaleAnim, int* move_anim)
{
    int tick = cycle_tick;
    int step = FX_ModS32(cycle, PICK_CYCLE_LENGTH);
    if (tick != 0)
        return;
    switch (step) {
        case PICK_STEP_SWAY_A:
        case PICK_STEP_SWAY_B:
            *scaleAnim = SCALE_ANIM_JITTER;
            *move_anim = math_random(PICK_COIN_FLIP) ? MOVE_ANIM_SWAY_X : MOVE_ANIM_SWAY_Y;
            break;
        case PICK_STEP_CIRCLE_A:
        case PICK_STEP_CIRCLE_B:
            *scaleAnim = SCALE_ANIM_JITTER;
            *move_anim = math_random(PICK_COIN_FLIP) ? MOVE_ANIM_CIRCLE_BACK : MOVE_ANIM_CIRCLE;
            break;
        case PICK_STEP_WOBBLE:
            *scaleAnim = SCALE_ANIM_WOBBLE;
            *move_anim = MOVE_ANIM_STILL;
            break;
        case PICK_STEP_SWELL:
            *scaleAnim = SCALE_ANIM_SWELL;
            *move_anim = MOVE_ANIM_SCATTER;
            break;
        case PICK_STEP_BURSTS_A:
        case PICK_STEP_BURSTS_B:
            *move_anim = MOVE_ANIM_STILL;
            *scaleAnim = SCALE_ANIM_JITTER_BURSTS;
            break;
    }
    if (math_random(PICK_MOVE_DROP_ODDS) == 0)
        *move_anim = MOVE_ANIM_STILL;
}
