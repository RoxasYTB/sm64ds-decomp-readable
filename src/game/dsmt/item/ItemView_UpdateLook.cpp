#include "types.h"
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_trig.h"
#include "Ov007MenuState.h"
#include "Ov007Sprite.h"
#include "Ov007Work.h"
#include "Ov007Settings.h"
#include "Ov007Item.h"
#include "nitro/fx/fx_cp.h"
#include "math/ProgressRatio.h"

extern "C" unsigned short Color_Blend(int fraction, int from, int to);
extern "C" void ItemView_UpdateFileSlot(Ov007ItemView *view);
extern "C" int Tween_Update(struct Ov007Tween *tween);

#define TITLE_WIGGLE_DEGREES_PER_FRAME 72
#define WIGGLE_TILT_FILE_SELECT 4
#define WIGGLE_TILT_OTHER 8
#define ITEM_DIM_COLOR 0x4210
#define ITEM_LIT_COLOR 0x7fff
#define ITEM_FULL_ALPHA (31 << FX32_SHIFT)

void ItemView_UpdateLook(Ov007ItemView *view) {
    Ov007Item *item = view->item;
    int dims = 0;
    int fades = 0;
    int slides = 0;

    if (item->layout->kind == 0) {
        if (item->wiggleTimer > 0) {
            int timer = item->wiggleTimer;
            int elapsed = item->wiggleFrames - timer;
            int progress;
            progress = ProgressRatio(elapsed, item->wiggleFrames);
            {
                int degrees = (progress * (item->wiggleFrames * TITLE_WIGGLE_DEGREES_PER_FRAME)) >> 0xc;
                int angle = FX_DivS32(degrees << 0x10, DEGREES_PER_TURN);
                fx16 sine;
                int decay;
                u16 id;
                int wave;
                int amplitude;
                int tilt;

                sine = FX_SinIdx((u16)angle >> 4);
                decay = FX32_ONE - progress;
                id = item->id;
                wave = FX_MUL(sine, decay);
                amplitude = (id == BUTTON_FILE_SELECT) ? WIGGLE_TILT_FILE_SELECT : WIGGLE_TILT_OTHER;
                tilt = (wave * amplitude) >> 0xc;
                view->sprite->rotZ = FX_DivS32(tilt << 0x10, DEGREES_PER_TURN);
            }
        } else {
            view->sprite->rotZ = 0;
        }
    }

    {
        u16 kind = item->layout->kind;
        int level;

        switch (kind) {
        case ITEM_VIEW_KIND_TITLE:
        case ITEM_VIEW_KIND_PICKER:
        case ITEM_VIEW_KIND_TITLE_FADE:
            fades = 1;
            break;
        case ITEM_VIEW_KIND_FILE_PAGE: {
            s16 itemState = view->item->state->currentState;
            if (itemState == ITEM_SLIDE_IN || itemState == ITEM_SLIDE_OUT) {
                slides = 1;
            } else {
                fades = 1;
            }
            break;
        }
        case ITEM_VIEW_KIND_SLIDER:
            slides = 1;
            break;
        case ITEM_VIEW_KIND_SETTINGS: {
            u16 id = item->id;
            Ov007BootArgs *bootArgs = gMenuWork->settings->bootArgs;
            s16 itemState = item->state->currentState;

            if ((itemState == ITEM_PRESSED &&
                 (id == BUTTON_SOUND_MODE || (id == BUTTON_BACKLIGHT_ON && bootArgs->backlightOn != 0) ||
                  (id == BUTTON_BACKLIGHT_OFF && bootArgs->backlightOn == 0))) ||
                (id == BUTTON_BACKLIGHT_ON && bootArgs->backlightOn == 0) ||
                (id == BUTTON_BACKLIGHT_OFF && bootArgs->backlightOn != 0)) {
                Ov007Sprite *sprite = view->sprite;
                sprite->texS = sprite->width;
            } else if (itemState != ITEM_PRESSED &&
                       (id == BUTTON_SOUND_MODE || (id == BUTTON_BACKLIGHT_ON && bootArgs->backlightOn != 0) ||
                        (id == BUTTON_BACKLIGHT_OFF && bootArgs->backlightOn == 0))) {
                view->sprite->texS = 0;
            }
            break;
        }
        case ITEM_VIEW_KIND_FILE_ACTION: {
            s16 itemState = view->item->state->currentState;
            if (itemState == ITEM_SLIDE_IN || itemState == ITEM_SLIDE_OUT) {
                slides = 1;
            } else {
                dims = 1;
            }
            break;
        }
        default:
            break;
        }

        level = (slides != 0) ? (FX32_ONE - item->slideOut) : item->fade;

        if (fades != 0 || slides != 0) {
            if (level >= FX32_ONE) {
                view->sprite->alpha = ITEM_FULL_ALPHA;
            } else if (level <= 0) {
                view->sprite->alpha = 0;
            } else {
                view->sprite->alpha = FX_MUL(level, ITEM_FULL_ALPHA);
            }
        }

        if (dims != 0) {
            if (level >= FX32_ONE) {
                view->sprite->color = ITEM_LIT_COLOR;
            } else if (level <= 0) {
                view->sprite->color = ITEM_DIM_COLOR;
            } else {
                view->sprite->color = Color_Blend(level, ITEM_DIM_COLOR, ITEM_LIT_COLOR);
            }
        }
    }

    if ((u32)(u16)(item->id + 0xfff2) <= MENU_NUM_FILES - 1u) {
        ItemView_UpdateFileSlot(view);
    }
    Tween_Update(view->slideTween);
}
