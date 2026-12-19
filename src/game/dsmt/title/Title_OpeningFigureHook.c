#include "types.h"
#include "dExtModel_c.h"
#include "Ov007MenuState.h"
#include "Ov007Touch.h"
#include "Ov007Item.h"
#include "Ov007Model.h"
#include "nitro/fx/fx_cp.h"

#include "decl_common.h"
#include "common.h"
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_trig.h"
#include "Ov007Work.h"
#include "Ov007Fixed.h"
#include "menu_sound_ids.h"
#include "Ov007Figure.h"
#include "math/ProgressRatio.h"
#include "math/MtxStack.h"

/* stateWork bits, by what this file does with them; medium confidence */
#define OPENING_TOUCH_FIRST_TICK 4 /* touches count from this tick of the step */
#define OPENING_TOUCH_X_MIN 0x60   /* the touch box around the figure, px */
#define OPENING_TOUCH_X_MAX 0xa0
#define OPENING_TOUCH_Y_MIN 0x40
#define OPENING_TOUCH_Y_MAX 0x80
#define OPENING_BOB_FRAMES 40      /* one up-and-down of the figure */
#define OPENING_ROCK_FRAMES 160    /* one full rock of the figure about z */
#define OPENING_ROCK_REACH_BIAS 0x2000 /* Q12 2.0, added to the reach sine so the swing is one-sided */
#define OPENING_ROCK_GAIN 0x82     /* Q12 gain of the swing sine in the tilt */
#define OPENING_ROCK_BASE_ANGLE 0x3fff /* the rest angle about z: a quarter turn less one */
#define OPENING_ROCK_ANGLE_RANGE 0x7fff /* the tilt's reach, about half a turn */
#define OPENING_RISE_TICKS 80      /* length of the rise */
#define OPENING_RISE_UNITS 30      /* how far it rises, in model units */
#define OV007_FIGURE_SWAY 1    /* rock the model and bob it (periods 160 and 40 ticks) */
#define OV007_FIGURE_TOUCHED 2 /* a touch landed in the box below; stop at the next rest */
#define OV007_FIGURE_RISE 4    /* lift it 30 units over the 80 ticks after gOpeningRiseTick */

/* The figure's update hook (Title_UpdateOpening installs it): on the first
 * tick shows the model and starts it swaying; a touch inside (0x60..0xa0,
 * 0x40..0x80) after tick 4 marks it touched and plays sound 0x34. While it
 * sways it rocks about z and bobs in y, clearing the hook at a rest once
 * touched; while it rises it lifts quadratically to 30 units and clears the
 * hook at the top. The offset lands in bone 0's translation. */
void Title_OpeningFigureHook(Ov007Figure *figure) {
    Ov007Model *model = figure->model;
    Ov007MenuState *step = gMenuWork->states[STATES_STEP];
    int ticks = step->stateTicks;
    Matrix4x3 *bone = model->model->transforms;
    int noSaveFiles = Menu_IsFirstBootWithNoSave();

    if (ticks == 1) {
        model->visible = 1;
        step->stateWork = OV007_FIGURE_SWAY;
        gOpeningTouchTick = 0;
        gOpeningRiseTick = 0;
        if (noSaveFiles == 0) {
            gMenuWork->figure->update = 0;
        }
    }

    {
        VecFx32 offset;
        offset.y = 0;
        offset.x = 0;
        offset.z = 0;

        if (!(step->stateWork & OV007_FIGURE_TOUCHED) && ticks >= OPENING_TOUCH_FIRST_TICK) {
            Ov007Touch *touch = gMenuWork->touch;
            if (touch->cur.touch != 0) {
                int x = touch->cur.x;
                if (x >= OPENING_TOUCH_X_MIN && x <= OPENING_TOUCH_X_MAX) {
                    int y = touch->cur.y;
                    if (y >= OPENING_TOUCH_Y_MIN && y <= OPENING_TOUCH_Y_MAX) {
                        step->stateWork |= OV007_FIGURE_TOUCHED;
                        gOpeningTouchTick = ticks;
                        MenuSound_Play(MENU_SOUND_TOUCH_STAR);
                        gMenuWork->itemNodes[ITEM_NODE_OPENING_PROMPT]->item->state->requestedState = ITEM_SLIDE_OUT;
                    }
                }
            }
        }

        if (step->stateWork & OV007_FIGURE_SWAY) {
            int bob, rock;
            /* The cartridge calls this once more and drops the result. */
            FX_ModS32(ticks, OPENING_BOB_FRAMES);
            bob = ProgressRatio(FX_ModS32(ticks, OPENING_BOB_FRAMES), OPENING_BOB_FRAMES);
            offset.y = FX_SinIdx((u16)((bob * ANGLE_TURN_MAX) >> 12) >> 4) >> 2;

            rock = ProgressRatio(FX_ModS32(ticks, OPENING_ROCK_FRAMES), OPENING_ROCK_FRAMES);
            MTX_Identity43_(bone);
            {
                int swing = FX_SinIdx((u16)(((rock * 2 + FX32_CONST(0.5)) * ANGLE_TURN_MAX) >> 12) >> 4);
                int reach = FX_SinIdx((u16)((rock * ANGLE_TURN_MAX) >> 12) >> 4);
                int tilt = FX_MUL((reach + OPENING_ROCK_REACH_BIAS) / 2, FX_MUL(swing, OPENING_ROCK_GAIN));
                Math_RotateZYX(bone, 0, 0, (u16)(short)(OPENING_ROCK_BASE_ANGLE + ((tilt * OPENING_ROCK_ANGLE_RANGE) >> 12)));
            }

            if ((step->stateWork & OV007_FIGURE_TOUCHED) && (bob == 0 || bob == FX32_CONST(0.5))) {
                gMenuWork->figure->update = 0;
            }
        }

        if (step->stateWork & OV007_FIGURE_RISE) {
            int sinceRise = ticks - gOpeningRiseTick;
            int ratio, riseSquared;
            /* FX_Div here, not FX_DivS32: the rise calls the SDK's out-of-line divide. */
            if (sinceRise <= 0) {
                ratio = 0;
            } else if (sinceRise >= OPENING_RISE_TICKS) {
                ratio = FX32_CONST(1.0);
            } else {
                ratio = FX_Div(sinceRise, OPENING_RISE_TICKS);
            }
            riseSquared = (fx32)(((fx64)ratio * ratio) >> FX32_SHIFT);
            offset.y = riseSquared * OPENING_RISE_UNITS;
            if (ratio >= FX32_CONST(1.0)) {
                gMenuWork->figure->update = 0;
            }
        }

        bone->t = offset;
    }
}
