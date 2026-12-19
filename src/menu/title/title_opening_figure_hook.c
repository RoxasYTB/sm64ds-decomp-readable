#include "base_types.h"
#include "engine/model/model_base.h"
#include "menu/core/menu_state.h"
#include "menu/core/touch_state.h"
#include "menu/item/item_state.h"
#include "menu/gfx3d/menu_model.h"
#include "nitro/fx/fx_coprocessor.h"

#include "game/game_common.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "menu/core/menu_work.h"
#include "menu/util/fixed_point.h"
#include "menu/core/menu_sound_ids.h"
#include "menu/gfx3d/figure_model.h"
#include "engine/math/progress_fraction.h"
#include "engine/math/matrix_stack.h"
#include "menu/util/menu_math.h"
#include "menu/core/menu.h"
#include "menu/core/menu_sounds.h"
#include "menu/title/title_screen.h"

#define OPENING_TOUCH_FIRST_TICK 4
#define OPENING_TOUCH_X_MIN 0x60
#define OPENING_TOUCH_X_MAX 0xa0
#define OPENING_TOUCH_Y_MIN 0x40
#define OPENING_TOUCH_Y_MAX 0x80
#define OPENING_BOB_FRAMES 40
#define OPENING_ROCK_FRAMES 160
#define OPENING_ROCK_REACH_BIAS 0x2000
#define OPENING_ROCK_GAIN 0x82
#define OPENING_ROCK_BASE_ANGLE 0x3fff
#define OPENING_ROCK_ANGLE_RANGE 0x7fff
#define OPENING_RISE_TICKS 80
#define OPENING_RISE_UNITS 30
#define OV007_FIGURE_SWAY 1
#define OV007_FIGURE_TOUCHED 2
#define OV007_FIGURE_RISE 4

void title_opening_figure_hook(Ov007Figure* figure)
{
    Ov007Model* model = figure->model;
    Ov007MenuState* step = g_menu_work->states[STATES_STEP];
    int ticks = step->state_ticks;
    Matrix4x3* bone = model->model->transforms;
    int no_save_files = menu_is_first_boot_with_no_save();

    if (ticks == 1) {
        model->visible = 1;
        step->state_work = OV007_FIGURE_SWAY;
        g_opening_touch_tick = 0;
        g_opening_rise_tick = 0;
        if (no_save_files == 0) {
            g_menu_work->figure->update = 0;
        }
    }

    {
        VecFx32 offset;
        offset.y = 0;
        offset.x = 0;
        offset.z = 0;

        if (!(step->state_work & OV007_FIGURE_TOUCHED) && ticks >= OPENING_TOUCH_FIRST_TICK) {
            Ov007Touch* touch = g_menu_work->touch;
            if (touch->cur.touch != 0) {
                int x = touch->cur.x;
                if (x >= OPENING_TOUCH_X_MIN && x <= OPENING_TOUCH_X_MAX) {
                    int y = touch->cur.y;
                    if (y >= OPENING_TOUCH_Y_MIN && y <= OPENING_TOUCH_Y_MAX) {
                        step->state_work |= OV007_FIGURE_TOUCHED;
                        g_opening_touch_tick = ticks;
                        menu_sound_play(MENU_SOUND_TOUCH_STAR);
                        g_menu_work->item_nodes[ITEM_NODE_OPENING_PROMPT]->item->state->requested_state
                                = ITEM_SLIDE_OUT;
                    }
                }
            }
        }

        if (step->state_work & OV007_FIGURE_SWAY) {
            int bob, rock;
            FX_ModS32(ticks, OPENING_BOB_FRAMES);
            bob = progress_ratio(FX_ModS32(ticks, OPENING_BOB_FRAMES), OPENING_BOB_FRAMES);
            offset.y = FX_SinIdx((u16)((bob * ANGLE_TURN_MAX) >> 12) >> 4) >> 2;

            rock = progress_ratio(FX_ModS32(ticks, OPENING_ROCK_FRAMES), OPENING_ROCK_FRAMES);
            MTX_Identity43_(bone);
            {
                int swing = FX_SinIdx((u16)(((rock * 2 + FX32_CONST(0.5)) * ANGLE_TURN_MAX) >> 12) >> 4);
                int reach = FX_SinIdx((u16)((rock * ANGLE_TURN_MAX) >> 12) >> 4);
                int tilt = FX_MUL((reach + OPENING_ROCK_REACH_BIAS) / 2, FX_MUL(swing, OPENING_ROCK_GAIN));
                math_rotate_zyx(
                        bone,
                        0,
                        0,
                        (u16)(short)(OPENING_ROCK_BASE_ANGLE + ((tilt * OPENING_ROCK_ANGLE_RANGE) >> 12))
                );
            }

            if ((step->state_work & OV007_FIGURE_TOUCHED) && (bob == 0 || bob == FX32_CONST(0.5))) {
                g_menu_work->figure->update = 0;
            }
        }

        if (step->state_work & OV007_FIGURE_RISE) {
            int sinceRise = ticks - g_opening_rise_tick;
            int ratio, rise_squared;
            if (sinceRise <= 0) {
                ratio = 0;
            } else if (sinceRise >= OPENING_RISE_TICKS) {
                ratio = FX32_CONST(1.0);
            } else {
                ratio = FX_Div(sinceRise, OPENING_RISE_TICKS);
            }
            rise_squared = (fx32)(((fx64)ratio * ratio) >> FX32_SHIFT);
            offset.y = rise_squared * OPENING_RISE_UNITS;
            if (ratio >= FX32_CONST(1.0)) {
                g_menu_work->figure->update = 0;
            }
        }

        bone->t = offset;
    }
}
