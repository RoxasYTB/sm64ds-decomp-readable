//cpp
#include "types.h"
#include "nitro/fx/fx.h"
#include "Ov007MenuState.h"
#include "Ov007Touch.h"
#include "Ov007Work.h"
#include "Ov007Item.h"
#include "Ov007LayerSlot.h"
#include "Ov007Pad.h"
#include "Ov007Figure.h"
#include "Ov007Model.h"
#include "nitro/fx/fx_cp.h"
#include "math/ProgressRatio.h"

extern "C" int Menu_IsFirstBootWithNoSave(void);
extern "C" void RequestScreenFade(int kind, int flags, void (*onEnd)(void));
extern "C" void Camera_ApplyPreset(int preset);
extern "C" void Title_OpeningFigureHook(Ov007Figure *figure);
extern "C" void BgLayer_Scroll(void *layer, int x, int y, unsigned short tile);
extern void MenuText_ClearMainPlane(void);
extern "C" int MenuSound_Play(int idx);
extern void MenuSound_Stop(int idx, int arg);
extern "C" void Title_ResetPanels(void);

/* states[1]'s state 11 (Title_Update), the figure's opening
 * animation. On its first tick it requests screen fade 4, applies camera
 * preset 4, installs Title_OpeningFigureHook as the figure's hook and starts
 * animation 1; with no save file in use the figure's scale follows the
 * animation's frames 0x10..0x14. Once save files exist, a new button press
 * or stylus tap from tick 4 skips to the end. 0x1f frames before the end it
 * requests fade 3, 6 before it hands over to state 10. */
extern "C" void Title_UpdateOpening(void) {
    Ov007Model *model;
    int ticks;
    int done;
    int startFade;
    int noSaveFiles;
    Ov007Work *g;

    done = 0;
    startFade = 0;
    g = gMenuWork;
    model = g->figure->model;
    ticks = g->states[1]->stateTicks;
    noSaveFiles = Menu_IsFirstBootWithNoSave();

    if (ticks == 0) {
        RequestScreenFade(4, 6, 0);
        Camera_ApplyPreset(4);
        gMenuWork->figure->update = Title_OpeningFigureHook;
        gMenuWork->figure->StartAnim(1, 0);
        gMenuWork->figure->HoldAnim();
        BgLayer_Scroll(gMenuWork->layerSlots[6]->layer, 0, 0, 0);
        MenuText_ClearMainPlane();
        model->scale.z = (Menu_IsFirstBootWithNoSave() == 0) ? 0xDAC : 0x1770;
        model->scale.y = model->scale.z;
        model->scale.x = model->scale.y;
    }
    if (ticks == 1) {
        if (noSaveFiles != 0) {
            MenuSound_Play(0x32);
            gMenuWork->itemNodes[8]->item->state->requestedState = 0;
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
            /* scale falls from 0x1770 to 0xdac over frames 0x10..0x14 */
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
    gMenuWork->states[1]->requestedState = 0xA;
    gMenuWork->figure->update = 0;
    model->scale.z = 0x1000;
    model->scale.y = model->scale.z;
    model->scale.x = model->scale.y;
    gMenuWork->itemNodes[8]->item->state->requestedState = 1;
}
