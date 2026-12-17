//cpp
#include "types.h"
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_trig.h"
#include "Ov007MenuState.h"
#include "Ov007Work.h"
#include "Ov007BgLayer.h"
#include "Ov007Item.h"
#include "Ov007Model.h"
#include "Ov007LayerSlot.h"
#include "Ov007Figure.h"
#include "nitro/fx/fx_cp.h"
#include "math/ProgressRatio.h"

extern "C" void MenuState_Update(Ov007MenuState *state);
extern "C" void BgLayer_Scroll(Ov007BgLayer *layer, int x, int y, u16 tile);
extern "C" void BgScreen_Fill(void *screen, int rows, u16 tile);
extern "C" void RequestScreenFade(int kind, int flags, void (*onEnd)(void));
extern "C" void InputLock_Set(int a);
extern void LayerSlot_LoadThemePalette(void);

/* Per-frame update of one BG layer slot (Menu_UpdateScreens runs all eight):
 * slots 1/6 follow item view 8's slide, slot 5 covers the sub screen while the
 * file select swaps palettes, slot 2 shakes as the intro starts and bounces on
 * Yoshi's animation beats. */
void LayerSlot_Update(Ov007LayerSlot *slot) {
    Ov007MenuState *mainState;
    Ov007MenuState *menuState;
    int ticks;

    mainState = gMenuWork->states[STATES_SCREEN];
    menuState = gMenuWork->states[STATES_STEP];

    if (slot->layer->visible == 0) {
        return;
    }

    MenuState_Update(slot->state);

    ticks = slot->state->stateTicks;

    switch (slot->kind) {
    case 1:
    case 6: {
        Ov007Item *item = gMenuWork->itemViews[8]->item;
        s16 itemState = item->state->currentState;
        if (itemState == ITEM_SLIDE_IN || itemState == ITEM_SLIDE_OUT) {
            BgLayer_Scroll(slot->layer, 0, (item->posY >> 12) - item->layout->homeY, 0);
        }
        return;
    }
    case 5:
        if (mainState->currentState != SCREEN_FILE_SELECT) {
            return;
        }
        if (mainState->stateTicks == 0) {
            BgScreen_Fill(slot->layer->screen, 24, 0x300);
        }
        if (gMenuWork->paletteState->stateTicks != 0) {
            return;
        }
        RequestScreenFade(9, 0, LayerSlot_LoadThemePalette);
        BgScreen_Fill(slot->layer->screen, 24, 0x301);
        slot->layer->dirty = 1;
        InputLock_Set(0);
        return;
    case 2:
        switch (slot->state->currentState) {
        case 0: {
            s16 titleStep;
            if (mainState->currentState != SCREEN_TITLE) {
                return;
            }
            titleStep = menuState->currentState;
            if (titleStep == TITLE_OPENING && menuState->stateTicks == 0) {
                slot->layer->priority = 3;
            } else if (titleStep == TITLE_SHORT_OPENING && menuState->stateTicks == 0) {
                slot->layer->priority = 2;
                slot->state->requestedState = 1;
            }
            if (gMenuWork->figureIndex != 1) {
                return;
            }
            if (gMenuWork->model->boneAnim->anim != 0) {
                return;
            }
            {
                u16 frame = gMenuWork->altFigure->model->boneAnim->frame;
                if (frame == 0x11d || frame == 0x12c || frame == 0x13d || frame == 0x163 ||
                    frame == 0x178 || frame == 0x18f) {
                    slot->state->requestedState = 2;
                }
            }
            return;
        }
        case 1: {
            /* ten turns over the step, dying away as (1 - progress)^4 */
            int progress = ProgressRatio(ticks, 80);
            u16 angle = FX_DivS32(FX_MUL(progress, 3600) << 16, 360);
            int remaining = FX32_ONE - progress;
            int amplitude = (fx32)(((fx64)remaining * remaining) >> FX32_SHIFT);
            amplitude = (fx32)(((fx64)amplitude * amplitude) >> FX32_SHIFT);
            if (amplitude < 0x50) {
                amplitude = 0;
            }
            slot->layer->scrollY = FX_MUL(amplitude, FX_SinIdx(angle >> 4) * 25);
            if (progress >= FX32_ONE) {
                slot->state->requestedState = 0;
            }
            return;
        }
        case 2: {
            /* one turn over the step, from full height down to half */
            int progress = ProgressRatio(ticks, 8);
            int remaining = FX32_ONE - progress;
            int remainingSquared = (fx32)(((fx64)remaining * remaining) >> FX32_SHIFT);
            u16 angle = (u32)(progress * 0xffff) >> 12;
            slot->layer->scrollY = -FX_MUL(remainingSquared / 2 + 0x800, FX_SinIdx(angle >> 4));
            if (progress >= 0x1000) {
                slot->state->requestedState = 0;
            }
            return;
        }
        default:
            return;
        }
    default:
        return;
    }
}
