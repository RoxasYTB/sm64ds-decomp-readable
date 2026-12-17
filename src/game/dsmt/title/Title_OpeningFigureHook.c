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
#include "Ov007Figure.h"
#include "math/ProgressRatio.h"
#include "math/MtxStack.h"

/* stateWork bits, by what this file does with them; medium confidence */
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

        if (!(step->stateWork & OV007_FIGURE_TOUCHED) && ticks >= 4) {
            Ov007Touch *touch = gMenuWork->touch;
            if (touch->cur.touch != 0) {
                int x = touch->cur.x;
                if (x >= 0x60 && x <= 0xa0) {
                    int y = touch->cur.y;
                    if (y >= 0x40 && y <= 0x80) {
                        step->stateWork |= OV007_FIGURE_TOUCHED;
                        gOpeningTouchTick = ticks;
                        MenuSound_Play(0x34);
                        gMenuWork->itemNodes[8]->item->state->requestedState = ITEM_SLIDE_OUT;
                    }
                }
            }
        }

        if (step->stateWork & OV007_FIGURE_SWAY) {
            int bob, rock;
            /* The cartridge calls this once more and drops the result. */
            FX_ModS32(ticks, 40);
            bob = ProgressRatio(FX_ModS32(ticks, 40), 40);
            offset.y = FX_SinIdx((u16)((bob * 0xffff) >> 12) >> 4) >> 2;

            rock = ProgressRatio(FX_ModS32(ticks, 160), 160);
            MTX_Identity43_(bone);
            {
                int swing = FX_SinIdx((u16)(((rock * 2 + 0x800) * 0xffff) >> 12) >> 4);
                int reach = FX_SinIdx((u16)((rock * 0xffff) >> 12) >> 4);
                int tilt = FX_MUL((reach + 0x2000) / 2, FX_MUL(swing, 0x82));
                Math_RotateZYX(bone, 0, 0, (u16)(short)(0x3fff + ((tilt * 0x7fff) >> 12)));
            }

            if ((step->stateWork & OV007_FIGURE_TOUCHED) && (bob == 0 || bob == 0x800)) {
                gMenuWork->figure->update = 0;
            }
        }

        if (step->stateWork & OV007_FIGURE_RISE) {
            int sinceRise = ticks - gOpeningRiseTick;
            int ratio, riseSquared;
            /* FX_Div here, not FX_DivS32: the rise calls the SDK's out-of-line divide. */
            if (sinceRise <= 0) {
                ratio = 0;
            } else if (sinceRise >= 80) {
                ratio = 0x1000;
            } else {
                ratio = FX_Div(sinceRise, 80);
            }
            riseSquared = (fx32)(((fx64)ratio * ratio) >> FX32_SHIFT);
            offset.y = riseSquared * 30;
            if (ratio >= 0x1000) {
                gMenuWork->figure->update = 0;
            }
        }

        bone->t = offset;
    }
}
