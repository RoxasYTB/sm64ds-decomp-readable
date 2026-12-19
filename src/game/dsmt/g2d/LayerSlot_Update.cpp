//cpp
#include "types.h"
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_trig.h"
#include "Ov007MenuState.h"
#include "Ov007Work.h"
#include "Ov007Transition.h"
#include "Ov007BgLayer.h"
#include "Ov007Item.h"
#include "Ov007Model.h"
#include "Ov007LayerSlot.h"
#include "Ov007Figure.h"
#include "nitro/fx/fx_cp.h"
#include "math/ProgressRatio.h"

/* LayerSlot::kind is the layer's index; these are the ones LayerSlot_Update treats apart. */
#define LAYER_SLOT_FOLLOW_A        1 /* follow the item view's slide with a scroll */
#define LAYER_SLOT_FOLLOW_B        6
#define LAYER_FOLLOWED_ITEM_VIEW   8 /* the item view whose slide they follow */
/* LayerSlot_Update's states for the title shake layer (0 is idle). */
#define LAYER_SHAKE_LONG  1
#define LAYER_SHAKE_SHORT 2
#define LAYER_SHAKE_TURNS 10 /* turns of the long shake */
#define LAYER_PRIORITY_OPENING     3
#define LAYER_PRIORITY_NORMAL      2
#define LAYER_SHAKE_LONG_FRAMES    80 /* ten turns of vertical shake */
#define LAYER_SHAKE_SHORT_FRAMES   8 /* one turn */
#define LAYER_SHAKE_MIN_AMPLITUDE  0x50
#define LAYER_SHAKE_PIXELS         25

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
    case LAYER_SLOT_FOLLOW_A:
    case LAYER_SLOT_FOLLOW_B: {
        Ov007Item *item = gMenuWork->itemViews[LAYER_FOLLOWED_ITEM_VIEW]->item;
        s16 itemState = item->state->currentState;
        if (itemState == ITEM_SLIDE_IN || itemState == ITEM_SLIDE_OUT) {
            BgLayer_Scroll(slot->layer, 0, (item->posY >> 12) - item->layout->homeY, 0);
        }
        return;
    }
    case LAYER_SLOT_FILE_BACKDROP:
        if (mainState->currentState != SCREEN_FILE_SELECT) {
            return;
        }
        if (mainState->stateTicks == 0) {
            BgScreen_Fill(slot->layer->screen, LAYER_FILL_ROWS, LAYER_FILL_TILE);
        }
        if (gMenuWork->paletteState->stateTicks != 0) {
            return;
        }
        RequestScreenFade(SCREEN_FADE_CROSSFADE, 0, LayerSlot_LoadThemePalette);
        BgScreen_Fill(slot->layer->screen, LAYER_FILL_ROWS, LAYER_FILL_TILE + 1);
        slot->layer->dirty = 1;
        InputLock_Set(0);
        return;
    case LAYER_SLOT_TITLE_SHAKE:
        switch (slot->state->currentState) {
        case 0: {
            s16 titleStep;
            if (mainState->currentState != SCREEN_TITLE) {
                return;
            }
            titleStep = menuState->currentState;
            if (titleStep == TITLE_OPENING && menuState->stateTicks == 0) {
                slot->layer->priority = LAYER_PRIORITY_OPENING;
            } else if (titleStep == TITLE_SHORT_OPENING && menuState->stateTicks == 0) {
                slot->layer->priority = LAYER_PRIORITY_NORMAL;
                slot->state->requestedState = LAYER_SHAKE_LONG;
            }
            if (gMenuWork->figureIndex != 1) {
                return;
            }
            if (gMenuWork->model->boneAnim->anim != 0) {
                return;
            }
            {
                u16 frame = gMenuWork->altFigure->model->boneAnim->frame;
                /* the alternate figure's bone-animation frames on which the layer shakes */
                if (frame == 0x11d || frame == 0x12c || frame == 0x13d || frame == 0x163 || // frames 285, 300, 317, 355
                    frame == 0x178 || frame == 0x18f) { // frames 376, 399
                    slot->state->requestedState = LAYER_SHAKE_SHORT;
                }
            }
            return;
        }
        case LAYER_SHAKE_LONG: {
            /* ten turns over the step, dying away as (1 - progress)^4 */
            int progress = ProgressRatio(ticks, LAYER_SHAKE_LONG_FRAMES);
            u16 angle = FX_DivS32(FX_MUL(progress, DEGREES_PER_TURN * LAYER_SHAKE_TURNS) << 16, DEGREES_PER_TURN);
            int remaining = FX32_ONE - progress;
            int amplitude = (fx32)(((fx64)remaining * remaining) >> FX32_SHIFT);
            amplitude = (fx32)(((fx64)amplitude * amplitude) >> FX32_SHIFT);
            if (amplitude < LAYER_SHAKE_MIN_AMPLITUDE) {
                amplitude = 0;
            }
            slot->layer->scrollY = FX_MUL(amplitude, FX_SinIdx(angle >> 4) * LAYER_SHAKE_PIXELS);
            if (progress >= FX32_ONE) {
                slot->state->requestedState = 0;
            }
            return;
        }
        case LAYER_SHAKE_SHORT: {
            /* one turn over the step, from full height down to half */
            int progress = ProgressRatio(ticks, LAYER_SHAKE_SHORT_FRAMES);
            int remaining = FX32_ONE - progress;
            int remainingSquared = (fx32)(((fx64)remaining * remaining) >> FX32_SHIFT);
            u16 angle = (u32)(progress * (DEG(360) - 1)) >> FX32_SHIFT;
            slot->layer->scrollY = -FX_MUL(remainingSquared / 2 + FX32_CONST(0.5), FX_SinIdx(angle >> 4));
            if (progress >= FX32_ONE) {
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
