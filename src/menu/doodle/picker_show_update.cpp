#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/item/item_state.h"
#include "nitro/fx/fx_coprocessor.h"
#include "menu/doodle/doodle.h"
#include "menu/doodle/doodle_stage.h"

typedef char
    Ov007WorkItemNodesMustBeAt0xa4[(int)&((Ov007Work *)0)->item_nodes == 0xa4 ? 1 : -1];

#define SHOW_INTRO_TICKS 60
#define SHOW_CYCLE_TICKS 240
#define SHOW_WIGGLE_FRAMES 60

void picker_show_update(void) {
    int reset_anims = 0;
    int show_ticks = g_menu_work->states[STATES_STEP]->state_ticks - SHOW_INTRO_TICKS;
    if (show_ticks >= 0) {
        int cycle_tick = FX_ModS32(show_ticks, SHOW_CYCLE_TICKS);
        int cycle = FX_DivS32(show_ticks - cycle_tick, SHOW_CYCLE_TICKS);
        if (cycle_tick == 0) {
            Ov007Item *item = g_menu_work->item_nodes[1]->item;
            item->wiggle_frames = SHOW_WIGGLE_FRAMES;
            item->wiggle_timer = item->wiggle_frames;
        }
        int came_from_draw = g_menu_work->states[STATES_SCREEN]->previous_state == SCREEN_PICKER_DRAW;
        if (picker_scene_is_idle() != 0 && cycle >= came_from_draw) {
            int scaleAnim = -1, move_anim = -1;
            picker_show_pick_anims(cycle, cycle_tick, &scaleAnim, &move_anim);
            if (scaleAnim != -1)
                picker_scene_get_scale_anim_state()->requested_state = (short)scaleAnim;
            if (move_anim != -1)
                picker_scene_get_move_anim_state()->requested_state = (short)move_anim;
        } else {
            reset_anims = 1;
        }
    } else {
        reset_anims = 1;
    }
    if (reset_anims) {
        picker_scene_get_scale_anim_state()->requested_state = 0;
        picker_scene_get_move_anim_state()->requested_state = 0;
    }
    picker_scene_update();
}
