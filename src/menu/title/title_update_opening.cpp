#include "base_types.h"
#include "nitro/fx/fx_types.h"
#include "menu/core/menu_state.h"
#include "menu/core/touch_state.h"
#include "menu/core/menu_work.h"
#include "menu/item/item_state.h"
#include "menu/gfx2d/layer_slot.h"
#include "menu/core/menu_pad.h"
#include "menu/gfx3d/figure_model.h"
#include "menu/gfx3d/menu_model.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/progress_fraction.h"
#include "menu/gfx2d/gfx2d.h"
#include "menu/gfx3d/gfx3d.h"
#include "menu/core/menu.h"
#include "menu/core/menu_sounds.h"
#include "menu/core/menu_message_window.h"
#include "menu/core/menu_screen_fade.h"
#include "menu/title/title_screen.h"

void Title_UpdateOpening(void) {
    Ov007Model *model;
    int ticks;
    int done;
    int startFade;
    int noSaveFiles;
    Ov007Work *work;

    done = 0;
    startFade = 0;
    work = gMenuWork;
    model = work->figure->model;
    ticks = work->states[STATES_STEP]->stateTicks;
    noSaveFiles = Menu_IsFirstBootWithNoSave();

    if (ticks == 0) {
        RequestScreenFade(4, 6, 0);
        Camera_ApplyPreset(4);
        gMenuWork->figure->update = Title_OpeningFigureHook;
        gMenuWork->figure->StartAnim(1, 0);
        gMenuWork->figure->HoldAnim();
        gMenuWork->layerSlots[6]->layer->Scroll(0, 0, 0);
        MenuText_ClearMainPlane();
        model->scale.z = (Menu_IsFirstBootWithNoSave() == 0) ? 0xDAC : 0x1770;
        model->scale.y = model->scale.z;
        model->scale.x = model->scale.y;
    }
    if (ticks == 1) {
        if (noSaveFiles != 0) {
            MenuSound_Play(0x32);
            gMenuWork->itemNodes[8]->item->state->requestedState = ITEM_SHOWN;
        } else {
            MenuSound_Play(0x33);
        }
    }
    if (ticks == 30) {
        RequestScreenFade(7, 0x18, 0);
    }
    if (gMenuWork->figure->update == 0) {
        if (model->boneAnim->state != 0) {
            gMenuWork->figure->StartAnim(1, 0);
        } else if (noSaveFiles != 0) {
            int shrink = RangeRatio(model->boneAnim->frame, 0x10, 0x14);
            model->scale.z = 0x1770 - FX_MUL(shrink, 0x9C4);
            model->scale.y = model->scale.z;
            model->scale.x = model->scale.y;
        }
    }
    if (model->boneAnim->anim != -1 &&
        model->boneAnim->frame == model->boneAnim->frameCount - 0x1F) {
        startFade = 1;
    } else if (model->boneAnim->anim != -1 &&
               model->boneAnim->frame == model->boneAnim->frameCount - 6) {
        done = 1;
    }
    if (((gMenuWork->pad->keys & ~gMenuWork->pad->prevKeys) ||
         (gMenuWork->touch->cur.touch != 0 && gMenuWork->touch->prev.touch == 0)) &&
        ticks >= 4 && noSaveFiles == 0 && model->boneAnim->anim != -1 &&
        model->boneAnim->frame <= model->boneAnim->frameCount - 0x1F) {
        done = 1;
        startFade = 1;
        if (noSaveFiles != 0) {
            MenuSound_Stop(0x32, 0x1E);
        } else {
            MenuSound_Stop(0x33, 0x1E);
        }
        gMenuWork->figure->HoldAnim();
        model->boneAnim->framePos = (model->boneAnim->frameCount - 1) << 12;
    }
    if (startFade != 0) {
        RequestScreenFade(3, 0xA, 0);
    }
    if (done == 0) {
        return;
    }
    Title_ResetPanels();
    gMenuWork->states[STATES_STEP]->requestedState = TITLE_SHORT_OPENING;
    gMenuWork->figure->update = 0;
    model->scale.z = FX32_ONE;
    model->scale.y = model->scale.z;
    model->scale.x = model->scale.y;
    gMenuWork->itemNodes[8]->item->state->requestedState = ITEM_HIDDEN;
}
