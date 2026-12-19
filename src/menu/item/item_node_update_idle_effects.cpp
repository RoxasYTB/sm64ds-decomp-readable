#include "base_types.h"
#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/item/item_state.h"
#include "menu/util/fixed_point.h"
#include "nitro/fx/fx_trigonometry.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/progress_fraction.h"
#include "menu/item/menu_item.h"

#define BANNER_WIGGLE_FIRST_TICK 40
#define BANNER_WIGGLE_PERIOD 270
#define WIGGLE_FRAMES 60
#define BOBBER_PERIOD_FRAMES 50
#define BOBBER_PIXELS 3

typedef char Ov007WorkItemViewsMustBeAt0x114[(int)&((Ov007Work*)0)->item_views == 0x114 ? 1 : -1];

void Ov007ItemNode::update_idle_effects()
{
    Ov007Item* item = this->item;
    u16 id = item->id;
    int ticks = item->state->state_ticks;

    switch (id) {
        case ITEM_NODE_BANNER: {
            Ov007Work* work = g_menu_work;
            short screen = work->states[STATES_SCREEN]->current_state;
            if (screen == SCREEN_TITLE) {
                short step = work->states[STATES_STEP]->current_state;
                if (step == TITLE_IDLE)
                    return;
            }
            if (screen == SCREEN_PICKER_SHOW)
                return;
            if (ticks < BANNER_WIGGLE_FIRST_TICK)
                return;
            if (FX_ModS32(ticks - BANNER_WIGGLE_FIRST_TICK, BANNER_WIGGLE_PERIOD) != 0)
                return;
            {
                Ov007Item* wiggling = this->item;
                wiggling->wiggle_frames = WIGGLE_FRAMES;
                wiggling->wiggle_timer = wiggling->wiggle_frames;
            }
            return;
        }
        case ITEM_NODE_BOBBER: {
            int phase = FX_ModS32(ticks, BOBBER_PERIOD_FRAMES);
            int angle;
            short sine, base;
            Ov007Item* work;
            phase = progress_ratio(phase, BOBBER_PERIOD_FRAMES);
            angle = (-phase) * ANGLE_TURN_MAX;
            angle = ((unsigned)(angle << 4)) >> 0x10;
            sine = FX_SinIdx(angle >> 4);
            work = this->item;
            base = work->layout->home_y;
            work->pos_y = sine * BOBBER_PIXELS + (base << 12);
            return;
        }
        case ITEM_NODE_SETTINGS_CURSOR: {
            Ov007Work* work = g_menu_work;
            Ov007ItemView* view = work->item_views[BUTTON_SETTINGS_OK];
            Ov007Item* viewItem = view->item;
            short view_state = viewItem->state->current_state;
            if (view_state == ITEM_SHOWN) {
                if (item->visible == 0)
                    item->visible = 1;
            } else {
                if (item->visible != 0)
                    item->visible = 0;
            }
            return;
        }
    }
}
