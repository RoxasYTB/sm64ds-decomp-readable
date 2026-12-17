//cpp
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

#define ITEM_DIM_COLOR 0x4210   /* grey, GX_RGB(16, 16, 16) */
#define ITEM_LIT_COLOR 0x7fff   /* white, GX_RGB(31, 31, 31) */
#define ITEM_FULL_ALPHA (31 << FX32_SHIFT)

/* One frame of a menu item's look. Kind 0 items wiggle: rotZ follows a
 * sine at 72 degrees per frame, decaying over wiggleFrames, 4 degrees deep
 * for item 0 and 8 for the rest. The kind then picks how the item's level
 * shows as the sprite's alpha: fade for kinds 0, 2 and 6; 1 - slideOut for
 * kind 8 in any state and for kinds 3 and 4 in states 3 and 4; otherwise
 * kind 4 fades and kind 3 shows fade as its colour, from grey to white.
 * Kind 7 moves the texture origin by width for the backlight buttons: the one
 * that would change the setting (turn on while the backlight is off, turn off
 * while it is on) always, and item 9 and the button for the current setting
 * only while pressed. The three file buttons also run
 * ItemView_UpdateFileSlot, and the slide tween steps. */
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
                int degrees = (progress * (item->wiggleFrames * 72)) >> 0xc;
                int angle = FX_DivS32(degrees << 0x10, 360);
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
                amplitude = (id == 0) ? 4 : 8;
                tilt = (wave * amplitude) >> 0xc;
                view->sprite->rotZ = FX_DivS32(tilt << 0x10, 360);
            }
        } else {
            view->sprite->rotZ = 0;
        }
    }

    {
        u16 kind = item->layout->kind;
        int level;

        switch (kind) {
        case 0:
        case 2:
        case 6:
            fades = 1;
            break;
        case 4: {
            s16 itemState = view->item->state->currentState;
            if (itemState == ITEM_SLIDE_IN || itemState == ITEM_SLIDE_OUT) {
                slides = 1;
            } else {
                fades = 1;
            }
            break;
        }
        case 8:
            slides = 1;
            break;
        case 7: {
            u16 id = item->id;
            Ov007BootArgs *bootArgs = gMenuWork->settings->bootArgs;
            s16 itemState = item->state->currentState;

            if ((itemState == ITEM_PRESSED &&
                 (id == 9 || (id == BUTTON_BACKLIGHT_ON && bootArgs->backlightOn != 0) ||
                  (id == BUTTON_BACKLIGHT_OFF && bootArgs->backlightOn == 0))) ||
                (id == BUTTON_BACKLIGHT_ON && bootArgs->backlightOn == 0) ||
                (id == BUTTON_BACKLIGHT_OFF && bootArgs->backlightOn != 0)) {
                Ov007Sprite *sprite = view->sprite;
                sprite->texS = sprite->width;
            } else if (itemState != ITEM_PRESSED &&
                       (id == 9 || (id == BUTTON_BACKLIGHT_ON && bootArgs->backlightOn != 0) ||
                        (id == BUTTON_BACKLIGHT_OFF && bootArgs->backlightOn == 0))) {
                view->sprite->texS = 0;
            }
            break;
        }
        case 3: {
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

    /* the three file buttons, BUTTON_FILE_A to BUTTON_FILE_C */
    if ((u32)(u16)(item->id + 0xfff2) <= 2u) {
        ItemView_UpdateFileSlot(view);
    }
    Tween_Update(view->slideTween);
}
