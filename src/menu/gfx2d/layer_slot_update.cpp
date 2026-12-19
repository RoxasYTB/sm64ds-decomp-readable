#include "base_types.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "menu/core/menu_state.h"
#include "menu/core/menu_work.h"
#include "menu/core/transition_state.h"
#include "menu/gfx2d/bg_layer.h"
#include "menu/item/item_state.h"
#include "menu/gfx3d/menu_model.h"
#include "menu/gfx2d/layer_slot.h"
#include "menu/gfx3d/figure_model.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/progress_fraction.h"
#include "menu/gfx2d/gfx2d.h"
#include "menu/core/menu_input_lock.h"
#include "menu/core/menu.h"
#include "menu/core/menu_screen_fade.h"

#define LAYER_SLOT_FOLLOW_A        1
#define LAYER_SLOT_FOLLOW_B        6
#define LAYER_FOLLOWED_ITEM_VIEW   8
#define LAYER_SHAKE_LONG  1
#define LAYER_SHAKE_SHORT 2
#define LAYER_SHAKE_TURNS 10
#define LAYER_PRIORITY_OPENING     3
#define LAYER_PRIORITY_NORMAL      2
#define LAYER_SHAKE_LONG_FRAMES    80
#define LAYER_SHAKE_SHORT_FRAMES   8
#define LAYER_SHAKE_MIN_AMPLITUDE  0x50
#define LAYER_SHAKE_PIXELS         25

void Ov007LayerSlot::Update() {
    Ov007MenuState *mainState;
    Ov007MenuState *menuState;
    int ticks;

    mainState = gMenuWork->states[STATES_SCREEN];
    menuState = gMenuWork->states[STATES_STEP];

    if (layer->visible == 0) {
        return;
    }

    MenuState_Update(state);

    ticks = state->stateTicks;

    switch (kind) {
    case LAYER_SLOT_FOLLOW_A:
    case LAYER_SLOT_FOLLOW_B: {
        Ov007Item *item = gMenuWork->itemViews[LAYER_FOLLOWED_ITEM_VIEW]->item;
        s16 itemState = item->state->currentState;
        if (itemState == ITEM_SLIDE_IN || itemState == ITEM_SLIDE_OUT) {
            layer->Scroll(0, (item->posY >> 12) - item->layout->homeY, 0);
        }
        return;
    }
    case LAYER_SLOT_FILE_BACKDROP:
        if (mainState->currentState != SCREEN_FILE_SELECT) {
            return;
        }
        if (mainState->stateTicks == 0) {
            BgScreen_Fill(layer->screen, LAYER_FILL_ROWS, LAYER_FILL_TILE);
        }
        if (gMenuWork->paletteState->stateTicks != 0) {
            return;
        }
        RequestScreenFade(SCREEN_FADE_CROSSFADE, 0, LayerSlot_LoadThemePalette);
        BgScreen_Fill(layer->screen, LAYER_FILL_ROWS, LAYER_FILL_TILE + 1);
        layer->dirty = 1;
        InputLock_Set(0);
        return;
    case LAYER_SLOT_TITLE_SHAKE:
        switch (state->currentState) {
        case 0: {
            s16 titleStep;
            if (mainState->currentState != SCREEN_TITLE) {
                return;
            }
            titleStep = menuState->currentState;
            if (titleStep == TITLE_OPENING && menuState->stateTicks == 0) {
                layer->priority = LAYER_PRIORITY_OPENING;
            } else if (titleStep == TITLE_SHORT_OPENING && menuState->stateTicks == 0) {
                layer->priority = LAYER_PRIORITY_NORMAL;
                state->requestedState = LAYER_SHAKE_LONG;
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
                    state->requestedState = LAYER_SHAKE_SHORT;
                }
            }
            return;
        }
        case LAYER_SHAKE_LONG: {
            int progress = ProgressRatio(ticks, LAYER_SHAKE_LONG_FRAMES);
            u16 angle = FX_DivS32(FX_MUL(progress, DEGREES_PER_TURN * LAYER_SHAKE_TURNS) << 16, DEGREES_PER_TURN);
            int remaining = FX32_ONE - progress;
            int amplitude = (fx32)(((fx64)remaining * remaining) >> FX32_SHIFT);
            amplitude = (fx32)(((fx64)amplitude * amplitude) >> FX32_SHIFT);
            if (amplitude < LAYER_SHAKE_MIN_AMPLITUDE) {
                amplitude = 0;
            }
            layer->scrollY = FX_MUL(amplitude, FX_SinIdx(angle >> 4) * LAYER_SHAKE_PIXELS);
            if (progress >= FX32_ONE) {
                state->requestedState = 0;
            }
            return;
        }
        case LAYER_SHAKE_SHORT: {
            int progress = ProgressRatio(ticks, LAYER_SHAKE_SHORT_FRAMES);
            int remaining = FX32_ONE - progress;
            int remainingSquared = (fx32)(((fx64)remaining * remaining) >> FX32_SHIFT);
            u16 angle = (u32)(progress * (DEG(360) - 1)) >> FX32_SHIFT;
            layer->scrollY = -FX_MUL(remainingSquared / 2 + FX32_CONST(0.5), FX_SinIdx(angle >> 4));
            if (progress >= FX32_ONE) {
                state->requestedState = 0;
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
