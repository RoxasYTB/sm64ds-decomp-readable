#include "types.h"
#include "nitro/fx/fx.h"
#include "Ov007MenuState.h"
#include "Ov007Sprite.h"
#include "Ov007Touch.h"
#include "Ov007Work.h"
#include "Ov007Settings.h"
#include "Ov007Item.h"
#include "Ov007Pad.h"
#include "nitro/fx/fx_cp.h"
#include "nitro/gx/g3imm_cmd.h"
#include "math/ProgressRatio.h"
#include "Ov007MenuMem.h"
#include "nitro/gx/g3imm.h"
#include "nitro/pad/pad.h"

#define ITEMVIEW_POP_FRAMES   0x18
#define ITEMVIEW_PRESS_FRAMES 8
#define ITEMVIEW_POP_FIRST_PART   (FX32_CONST(1.0) / 3)
#define ITEMVIEW_POP_SHRINK       0x4b0
#define ITEMVIEW_POP_GROW         0x640
#define ITEMVIEW_PRESS_SQUASH     0x514
#define ITEMVIEW_PRESS_SLOPE_A    0x2ec
#define ITEMVIEW_PRESS_SLOPE_B    0xa28
#define ITEMVIEW_SLIDE_PIXELS     8

#define ITEM_TEXTURE_PICKER       1
#define ITEM_TEXTURE_FILE_SELECT  2
#define ITEM_TEXTURE_TITLE        6
#define ITEM_TEXTURE_OK_LOCALIZED 7
#define ITEM_TEXTURE_SETTINGS     8

#define ITEMROW_NEVER_SELECTABLE  1
#define ITEMROW_SELECTABLE_EARLY  2

#define ITEM_VIEW_KIND_NONE          0xa
#define ITEMVIEW_STATE_WORK_LOCKED   0xff

#define ITEMVIEW_BACKLIGHT_X_MIN 8
#define ITEMVIEW_BACKLIGHT_X_MAX 0x66
#define ITEMVIEW_BACKLIGHT_Y_MIN 0x50
#define ITEMVIEW_BACKLIGHT_Y_MAX 0x60
#define ITEMVIEW_SOUND_X_MIN     8
#define ITEMVIEW_SOUND_X_MAX     0x48
#define ITEMVIEW_SOUND_Y_MIN     0x20
#define ITEMVIEW_SOUND_Y_MAX     0x30
#define ITEMVIEW_HOLD_CHOOSE_FRAMES 0x3a
#define ITEMVIEW_PICKER_DISPLAY_SHOW 5

#define ITEMVIEW_POLYGON_ID           0x1b
#define ITEMVIEW_POLYGON_ID_FILE_MENU 0x1c
#define ITEMVIEW_ALT_LANG_WIDTH       72
#define ITEMVIEW_ALT_LANG_DEPTH_SHIFT 0xc
#define ITEMVIEW_NUMBER_DEPTH         0x14
#define ITEMVIEW_NUM_DIGITS           3
#define ITEMVIEW_DIGIT_BASE           10
#define ITEMVIEW_ALPHA_FULL           FX32_CONST(31)

typedef struct Ov007ItemRow {
    s32 hitBoxIndex;
    u32 flags;
    u8 spriteMode;
    u8 depthIndex;
    char pad_0a[2];
} Ov007ItemRow;

int gChoiceState;

extern const Ov007ItemRow gItemRows[];
extern const Ov007ItemLayout gItemLayouts[];
extern const Ov007ItemLayout gItemLayoutsEs[];
extern const Ov007HitBox gItemHitBoxes[];
extern const Ov007HitBox gItemHitBoxesEs[];
extern const Ov007HitBox gItem8HitBoxDe;
extern const Ov007HitBox gItem8HitBoxIt;

extern const u8 gItemSpriteSizes[][2];
extern const s32 gItemDepths[];
extern const u16 gItemTexSFiles[];
extern const u16 gItemTexTFiles[];
extern const u16 gItemTexSModes[];
extern const u16 gItemTexTModes[];
extern const u16 gItemTexSPanel[];
extern const u16 gItemTexTPanel[];

extern const s16 gNumberSpritePositions[][2];
extern const u8 gNumberSpriteSizes[][2];
extern const u8 gNumberSpriteTexS[];
extern const u8 gNumberSpriteTexT[];
extern const unsigned char gDigitWidths[];

extern "C" void Item_UpdateState(Ov007Item *item);
extern "C" Ov007Item *Item_Create(int id, Ov007ItemLayout *layout, Ov007HitBox *hitBox);
extern "C" void Item_Destroy(Ov007Item *item);
extern "C" void Menu_Choose(int choice);
extern "C" int ItemView_PickItemState(Ov007ItemView *view);
extern void ItemView_UpdateLook(Ov007ItemView *view);
extern void FileSelect_OnSlotTapped(int a);
extern "C" int ItemView_PlayChooseSound(int id);
extern "C" void ItemView_Choose(Ov007ItemView *view);
extern "C" void ItemView_RequestItemState(int r0, int r1, short r2);
extern "C" void Settings_StepSoundMode(int dir);
extern "C" int MessageWindow_IsOpen(void);
extern "C" void MessageWindow_Close(void);
extern "C" void MessageWindow_Open(int kind);
extern "C" Ov007MenuState *PickerScene_GetDisplayState(void);
extern int PickerScene_IsAwaitingTap(void);
extern "C" void InputLock_Clear(int i);
extern "C" void InputLock_Set(int i);
extern int InputLock_IsSet(int i);
extern int Math_SplitDigits(int value, int count, char *digits, int base);
extern "C" void Tween_Free(void *tween);
extern "C" struct Ov007Tween *Tween_Create(s32 *out);

void ItemView_TryChoose(Ov007ItemView *view);

void ItemView_UpdateChosen(Ov007ItemView *view) {
    Ov007Item *item;
    u16 id;
    int t;
    int scale;
    int pops;
    int thresh;
    Ov007MenuState *pv;
    Ov007BootArgs *bootArgs;
    int kind;
    int posX;
    Ov007ItemLayout *layout;

    item = view->item;
    id = item->id;
    layout = item->layout;
    bootArgs = gMenuWork->settings->bootArgs;
    t = item->state->stateTicks;
    kind = layout->kind;
    pops = (id == BUTTON_PICKER_SHOW || id == BUTTON_PICKER_DRAW);
    thresh = pops ? ITEMVIEW_POP_FRAMES : ITEMVIEW_PRESS_FRAMES;
    pv = gMenuWork->states[STATES_STEP];
    posX = layout->homeX << 12;
    scale = FX32_CONST(1.0);

    if (t == 0) {
        InputLock_Set(0);
        if (kind == ITEM_VIEW_KIND_TITLE) {
            ItemView_RequestItemState(view->item->id, BUTTON_FILE_SELECT, ITEM_FADE_OUT);
            ItemView_RequestItemState(view->item->id, BUTTON_VS, ITEM_FADE_OUT);
            ItemView_RequestItemState(view->item->id, BUTTON_MINIGAMES, ITEM_FADE_OUT);
            ItemView_RequestItemState(view->item->id, BUTTON_SETTINGS, ITEM_FADE_OUT);
        } else if ((u32)(id - BUTTON_FILE_A) <= BUTTON_FILE_C - BUTTON_FILE_A && pv->currentState == FILE_ACTION_BUTTONS) {
            ItemView_RequestItemState(view->item->id, BUTTON_FILE_A, ITEM_SLIDE_OUT);
            ItemView_RequestItemState(view->item->id, BUTTON_FILE_B, ITEM_SLIDE_OUT);
            ItemView_RequestItemState(view->item->id, BUTTON_FILE_C, ITEM_SLIDE_OUT);
            ItemView_RequestItemState(view->item->id, BUTTON_FILE_MENU, ITEM_SLIDE_OUT);
            ItemView_RequestItemState(view->item->id, BUTTON_BACK, ITEM_SLIDE_OUT);
        }
        {
            int flag;
            flag = 1;
            ItemView_PlayChooseSound(id);
            switch (item->id) {
            case BUTTON_SOUND_MODE:
                break;
            case BUTTON_SOUND_NEXT:
                Settings_StepSoundMode(1);
                break;
            case BUTTON_SOUND_PREVIOUS:
                Settings_StepSoundMode(-1);
                break;
            case BUTTON_BACKLIGHT_ON:
                if (bootArgs->backlightOn == 0) {
                    gMenuWork->callback(MENU_CMD_BACKLIGHT_ON);
                }
                break;
            case BUTTON_BACKLIGHT_OFF:
                if (bootArgs->backlightOn != 0) {
                    gMenuWork->callback(MENU_CMD_BACKLIGHT_OFF);
                }
                break;
            default:
                flag = 0;
                break;
            }
            if (flag != 0) {
                gMenuWork->settings->bootArgs->DrawSoundAndBacklightText();
            }
        }
    }

    if (t < thresh) {
        int q;
        q = ProgressRatio(t, thresh);
        if (pops != 0) {
            if (q < ITEMVIEW_POP_FIRST_PART) {
                int c;
                int w;
                w = q * 3;
                w <<= 2;
                if (w <= FX32_CONST(1.0)) {
                    c = FX_MUL(w, FX32_CONST(1.0));
                } else if (w <= FX32_CONST(3.0)) {
                    c = FX_MUL(w - FX32_CONST(1.0), FX32_CONST(0.5)) + FX32_CONST(1.0);
                } else {
                    c = FX_MUL(w - FX32_CONST(3.0), -FX32_CONST(2.0)) + FX32_CONST(2.0);
                }
                scale = FX32_ONE - FX_MUL(c, ITEMVIEW_POP_SHRINK);
            } else {
                int c;
                int w;
                w = ((q * 3 - FX32_CONST(1.0)) / 2) * 4;
                if (w <= FX32_CONST(1.0)) {
                    c = FX_MUL(w, FX32_CONST(0.5));
                } else if (w <= FX32_CONST(3.0)) {
                    c = FX_MUL(w - FX32_CONST(1.0), FX32_CONST(0.25)) + FX32_CONST(0.5);
                } else {
                    c = FX_MUL(w - FX32_CONST(3.0), -FX32_CONST(1.0)) + FX32_CONST(1.0);
                }
                scale = FX_MUL(c, ITEMVIEW_POP_GROW) + FX32_CONST(1.0);
            }
        } else {
            u16 s2;
            s2 = item->id;
            if (s2 == BUTTON_SOUND_PREVIOUS || s2 == BUTTON_SOUND_NEXT) {
                int dir;
                int w;
                int d8;
                dir = (s2 == BUTTON_SOUND_PREVIOUS) ? -1 : 1;
                w = q * 2;
                if (w > FX32_CONST(1.0)) {
                    w = -(w - FX32_CONST(2.0));
                }
                d8 = dir * ITEMVIEW_SLIDE_PIXELS;
                posX += d8 * w;
            } else {
                int c;
                int w;
                w = q * 4;
                if (w <= FX32_CONST(1.0)) {
                    c = FX_MUL(w, FX32_CONST(1.0));
                } else if (w <= FX32_CONST(3.0)) {
                    c = FX_MUL(w - FX32_CONST(1.0), -ITEMVIEW_PRESS_SLOPE_A) + FX32_CONST(1.0);
                } else {
                    c = FX_MUL(w - FX32_CONST(3.0), -ITEMVIEW_PRESS_SLOPE_B) + ITEMVIEW_PRESS_SLOPE_B;
                }
                scale = FX32_ONE - FX_MUL(c, ITEMVIEW_PRESS_SQUASH);
            }
        }
    } else {
        Ov007Sprite *p;
        int next;
        u16 s;
        p = view->sprite;
        next = 0;
        p->scaleY = FX32_CONST(1.0);
        p->scaleX = p->scaleY;
        s = item->id;
        switch (s) {
        case BUTTON_FILE_SELECT:
            Menu_Choose(MENU_CHOICE_FILE_SELECT);
            break;
        case BUTTON_VS:
            Menu_Choose(MENU_CHOICE_VS);
            break;
        case BUTTON_MINIGAMES:
            Menu_Choose(MENU_CHOICE_MINIGAMES);
            break;
        case BUTTON_SETTINGS:
            pv->requestedState = TITLE_SETTINGS;
            next = ITEM_FADE_OUT;
            break;
        case BUTTON_PICKER_SHOW:
            next = ITEM_HIDDEN;
            gMenuWork->states[STATES_SCREEN]->requestedState = SCREEN_PICKER_SHOW;
            break;
        case BUTTON_PICKER_DRAW:
            next = ITEM_HIDDEN;
            gMenuWork->states[STATES_SCREEN]->requestedState = SCREEN_PICKER_DRAW;
            break;
        case BUTTON_PICKER_EXIT:
            gMenuWork->states[STATES_SCREEN]->requestedState = SCREEN_PICKER_EXIT;
            break;
        case BUTTON_SETTINGS_OK:
            pv->requestedState = next;
            break;
        case BUTTON_FILE_A:
        case BUTTON_FILE_B:
        case BUTTON_FILE_C:
            FileSelect_OnSlotTapped(s - BUTTON_FILE_A);
            break;
        case BUTTON_FILE_MENU:
            pv->requestedState = FILE_SLOTS;
            break;
        case BUTTON_RECORDS:
            pv->requestedState = FILE_RECORDS_PICK;
            break;
        case BUTTON_COPY:
            pv->requestedState = FILE_COPY_PICK;
            break;
        case BUTTON_ERASE:
            pv->requestedState = FILE_ERASE_PICK;
            break;
        case BUTTON_BACK:
            switch (pv->currentState) {
            case FILE_ACTION_BUTTONS:
                pv->requestedState = FILE_LEAVE;
                break;
            case FILE_SLOTS:
                pv->requestedState = next;
                break;
            case FILE_RECORDS_WAIT:
                pv->requestedState = FILE_RECORDS_HIDE;
                break;
            case FILE_RECORDS_PICK:
            case FILE_ERASE_PICK:
                pv->requestedState = FILE_SLOTS;
                break;
            case FILE_COPY_PICK: {
                Ov007Work *d;
                d = gMenuWork;
                if (d->selectedSlot != -1) {
                    d->selectedSlot = -1;
                } else {
                    pv->requestedState = FILE_SLOTS;
                }
                break;
            }
            case FILE_CHOICE_READY:
                break;
            }
            break;
        case BUTTON_YES:
        case BUTTON_NO:
            if (s == BUTTON_YES) {
                gChoiceState = CHOICE_YES;
                gMenuWork->itemViews[BUTTON_NO]->item->state->requestedState = ITEM_SLIDE_OUT;
            } else if (s == BUTTON_NO) {
                gChoiceState = CHOICE_NO;
                gMenuWork->itemViews[BUTTON_YES]->item->state->requestedState = ITEM_SLIDE_OUT;
            }
            MessageWindow_Close();
            next = ITEM_SLIDE_OUT;
            break;
        }
        item->state->requestedState = next;
    }

    view->sprite->scaleY = scale;
    view->sprite->scaleX = view->sprite->scaleY;
    view->item->posX = posX;
}

void ItemView_UpdateIdle(Ov007ItemView *view) {
    u16 id = view->item->id;
    Ov007Pad *pad;

    if (id != BUTTON_SETTINGS_OK && id != BUTTON_BACK && id != BUTTON_NO)
        return;

    pad = gMenuWork->pad;
    if (!(pad->keys & PAD_BUTTON_B))
        return;
    if (pad->prevKeys & PAD_BUTTON_B)
        return;
    if (InputLock_IsSet(0))
        return;
    ItemView_TryChoose(view);
}

extern "C" Ov007ItemView *ItemView_Create(int id) {
    Ov007ItemView *view;
    Ov007Sprite *sprite;
    s32 hitBoxIndex;
    u8 t;

    view = (Ov007ItemView *)MenuMem_Alloc(0, sizeof(Ov007ItemView));
    hitBoxIndex = gItemRows[id].hitBoxIndex;
    view->item = Item_Create(id, (Ov007ItemLayout *)&gItemLayouts[id],
                                     (Ov007HitBox *)&gItemHitBoxes[hitBoxIndex]);
    view->sprite = Sprite_Create(gItemRows[view->item->id].spriteMode);
    sprite = view->sprite;
    if (id == BUTTON_FILE_MENU) {
        sprite->polygonId = ITEMVIEW_POLYGON_ID_FILE_MENU;
    } else {
        sprite->polygonId = ITEMVIEW_POLYGON_ID;
    }
    sprite->texRepeat = GX_TEXREPEAT_ST;
    sprite->texFlip = 0;
    sprite->texColor0 = 1;
    sprite->width = gItemSpriteSizes[gItemRows[view->item->id].hitBoxIndex][0];
    sprite->height = gItemSpriteSizes[gItemRows[view->item->id].hitBoxIndex][1];
    sprite->depth = gItemDepths[gItemRows[view->item->id].depthIndex];
    view->pad_08 = 0;
    view->slideTween = Tween_Create(&view->slideT);
    view->slideT = 0;
    view->slideToX = view->item->layout->homeX;
    view->slideFromX = view->slideToX;
    view->slideToY = view->item->layout->homeY;
    view->slideFromY = view->slideToY;

    if (id >= BUTTON_FILE_SELECT && id <= BUTTON_MINIGAMES) {
        sprite->frames[0] = gMenuWork->textures[ITEM_TEXTURE_TITLE];
        sprite->texS = gItemTexSFiles[id];
        sprite->texT = gItemTexTFiles[id];
        if (gMenuWork->settings->language == MENU_LANGUAGE_ITALIAN) {
            view->item->hitBox = (Ov007HitBox *)&gItemHitBoxesEs[hitBoxIndex - 1];
            view->item->layout = (Ov007ItemLayout *)&gItemLayoutsEs[id];
            if (id != 0) {
                sprite->width = ITEMVIEW_ALT_LANG_WIDTH;
            } else {
                sprite->depth += ITEMVIEW_ALT_LANG_DEPTH_SHIFT;
            }
        }
    } else if (id >= BUTTON_PICKER_SHOW && id <= BUTTON_PICKER_EXIT) {
        sprite->frames[0] = gMenuWork->textures[ITEM_TEXTURE_PICKER];
        sprite->texS = gItemTexSModes[id - BUTTON_PICKER_SHOW];
        sprite->texT = gItemTexTModes[id - BUTTON_PICKER_SHOW];
    } else if (id >= BUTTON_SETTINGS && id <= BUTTON_BACKLIGHT_OFF) {
        if (id == BUTTON_SETTINGS) {
            sprite->frames[0] = gMenuWork->textures[ITEM_TEXTURE_TITLE];
        } else {
            sprite->frames[0] = gMenuWork->textures[ITEM_TEXTURE_SETTINGS];
        }
        switch (id) {
        case BUTTON_SETTINGS:
            sprite->texS = 0x60;
            break;
        case BUTTON_SETTINGS_OK:
            sprite->texS = 0xc0;
            sprite->texT = 0x20;
            t = gMenuWork->settings->language;
            switch (t) {
            case MENU_LANGUAGE_GERMAN:
                sprite->frames[0] = gMenuWork->textures[ITEM_TEXTURE_OK_LOCALIZED];
                sprite->texS = 0;
                sprite->texT = 0;
                sprite->width = 80;
                view->item->hitBox = (Ov007HitBox *)&gItem8HitBoxDe;
                break;
            case MENU_LANGUAGE_SPANISH:
                sprite->frames[0] = gMenuWork->textures[ITEM_TEXTURE_OK_LOCALIZED];
                sprite->texS = 0x50;
                sprite->texT = 0;
                sprite->width = 96;
                view->item->hitBox = (Ov007HitBox *)&gItem8HitBoxIt;
                break;
            }
            break;
        case BUTTON_SOUND_MODE:
            break;
        case BUTTON_SOUND_PREVIOUS:
            sprite->texS = 0x90;
            sprite->texT = 0x20;
            break;
        case BUTTON_SOUND_NEXT:
            sprite->texS = 0x90;
            sprite->texT = 0x30;
            break;
        default:
            sprite->texT = 0x20;
            break;
        }
    } else if (id >= BUTTON_FILE_A && id <= BUTTON_FILE_MENU) {
        sprite->frames[0] = gMenuWork->textures[ITEM_TEXTURE_FILE_SELECT];
        sprite->texS = gItemTexSPanel[id - BUTTON_FILE_A];
        sprite->texT = gItemTexTPanel[id - BUTTON_FILE_A];
    } else if (id >= BUTTON_YES && id <= BUTTON_NO) {
        sprite->frames[0] = gMenuWork->textures[ITEM_TEXTURE_FILE_SELECT];
        sprite->texS = (id - BUTTON_YES) * 0x48;
        sprite->texT = 0x80;
    }
    return view;
}

extern "C" void ItemView_Destroy(Ov007ItemView *view) {
    Tween_Free(view->slideTween);
    Item_Destroy(view->item);
    Sprite_Destroy(view->sprite);
    MenuMem_Free(view);
}

extern "C" void ItemView_ResetSprite(Ov007ItemView *view, Ov007Camera *camera) {
    Ov007Sprite *o = view->sprite;
    o->scaleY = FX32_CONST(1.0);
    o->scaleX = o->scaleY;
    Sprite_SizeForCamera(o, camera);
    o->alpha = ITEMVIEW_ALPHA_FULL;
    o->color = GX_RGB(31, 31, 31);
    o->screenX = view->item->layout->homeX << 0xc;
    o->screenY = view->item->layout->homeY << 0xc;
    Sprite_PlaceInWorld(o, camera);
}

static inline int elem_selectable(Ov007ItemView *elem) {
    Ov007Item *obj = elem->item;
    int sel = 0;
    int gate2 = 0;
    int gate1 = 0;
    if (obj->state->currentState == 0) {
        if (obj->fade >= FX32_CONST(1.0) || (gItemRows[elem->item->id].flags & ITEMROW_SELECTABLE_EARLY))
            gate1 = 1;
    }
    if (gate1) {
        if (!(gItemRows[elem->item->id].flags & ITEMROW_NEVER_SELECTABLE))
            gate2 = 1;
    }
    if (gate2) {
        int ok = 1;
        if (MessageWindow_IsOpen()) {
            int sub = 0;
            if (MessageWindow_IsOpen()) {
                u16 id2 = elem->item->id;

                int x = ok;
                if (id2 != BUTTON_YES && id2 != BUTTON_NO)
                    x = sub;
                if (x)
                    sub = 1;
            }
            if (!sub)
                ok = 0;
        }
        if (ok)
            sel = 1;
    }
    return sel;
}

static inline int IsFreshTap(Ov007Touch *tp) {
    int armed = 0;
    int fresh = 0;
    if (tp->cur.touch != 0) {
        if (tp->prev.touch == 0)
            fresh = 1;
    }
    if (fresh) {
        if (tp->releasedFrames >= 1U)
            armed = 1;
    }
    return armed;
}

void Ov007ItemView::ItemView_HandleTouch(void *touch) {
    void *self = this;
    Ov007ItemView *elem = (Ov007ItemView *)self;
    Ov007Touch *tp = (Ov007Touch *)touch;
    int held = 0;

    if (elem_selectable(elem) && InputLock_IsSet(0) == 0 && IsFreshTap(tp)) {
        int touching = tp->cur.touch;
        int pos_y = elem->sprite->screenY >> 12;
        int pos_x = elem->sprite->screenX >> 12;
        int max_y = elem->item->hitBox->maxY + pos_y;
        int min_y = elem->item->hitBox->minY + pos_y;
        int max_x = elem->item->hitBox->maxX + pos_x;
        int min_x = elem->item->hitBox->minX + pos_x;
        if (touching != 0 && tp->cur.x >= min_x && tp->cur.x <= max_x && tp->cur.y >= min_y &&
            tp->cur.y <= max_y) {
            ItemView_Choose((Ov007ItemView *)self);
        } else {
            u16 t = elem->item->id;
            if ((t == BUTTON_BACKLIGHT_ON && gMenuWork->settings->bootArgs->backlightOn == 0) ||
                (t == BUTTON_BACKLIGHT_OFF && gMenuWork->settings->bootArgs->backlightOn != 0)) {
                if (touching != 0) {
                    s32 x = tp->cur.x;
                    if (x >= ITEMVIEW_BACKLIGHT_X_MIN && x <= ITEMVIEW_BACKLIGHT_X_MAX) {
                        s32 y = tp->cur.y;
                        if (y >= ITEMVIEW_BACKLIGHT_Y_MIN && y <= ITEMVIEW_BACKLIGHT_Y_MAX)
                            ItemView_Choose((Ov007ItemView *)self);
                    }
                }
            } else if (t == BUTTON_SOUND_MODE) {
                if (touching != 0) {
                    s32 x = tp->cur.x;
                    if (x >= ITEMVIEW_SOUND_X_MIN && x <= ITEMVIEW_SOUND_X_MAX) {
                        s32 y = tp->cur.y;
                        if (y >= ITEMVIEW_SOUND_Y_MIN && y <= ITEMVIEW_SOUND_Y_MAX)
                            ItemView_Choose((Ov007ItemView *)self);
                    }
                }
            }
        }
    } else if (gMenuWork->states[STATES_SCREEN]->currentState == SCREEN_PICKER_DRAW) {
        u16 t0 = ((Ov007ItemView *)self)->item->id;
        if (t0 == BUTTON_PICKER_SHOW || t0 == BUTTON_PICKER_EXIT) {
            if (elem_selectable(elem) && InputLock_IsSet(0) == 0 && tp->cur.touch != 0 &&
                PickerScene_GetDisplayState()->currentState == ITEMVIEW_PICKER_DISPLAY_SHOW &&
                PickerScene_IsAwaitingTap() == 0) {
                int pos_y = elem->sprite->screenY >> 12;
                int pos_x = elem->sprite->screenX >> 12;
                int max_y = elem->item->hitBox->maxY + pos_y;
                int min_y = elem->item->hitBox->minY + pos_y;
                int max_x = elem->item->hitBox->maxX + pos_x;
                int min_x = elem->item->hitBox->minX + pos_x;
                if (tp->cur.touch != 0 && tp->cur.x >= min_x && tp->cur.x <= max_x &&
                    tp->cur.y >= min_y && tp->cur.y <= max_y) {
                    Ov007MenuState *state = elem->item->state;
                    held = 1;
                    state->stateWork += 1;

                    if (elem->item->state->stateWork > ITEMVIEW_HOLD_CHOOSE_FRAMES)
                        ItemView_Choose((Ov007ItemView *)self);
                }
            }
        }
    }

    if (held == 0)
        elem->item->state->stateWork = 0;
    {
        Ov007MenuState *st = elem->item->state;
        if (st->currentState != ITEM_PRESSED)
            return;
        if (st->requestedState == -1)
            return;
    }
    InputLock_Clear(0);
}

void ItemView_TryChoose(Ov007ItemView *view) {
    Ov007Item *p = view->item;
    int call_it = 0;
    int t0 = 0;
    int b6 = 0;

    if (p->state->currentState == 0) {
        if (p->fade >= FX32_CONST(1.0) || (gItemRows[view->item->id].flags & ITEMROW_SELECTABLE_EARLY))
            b6 = 1;
    }
    if (b6) {
        if (!(gItemRows[view->item->id].flags & ITEMROW_NEVER_SELECTABLE))
            t0 = 1;
    }
    if (t0) {
        int ok = 1;
        if (MessageWindow_IsOpen()) {
            int special = 0;
            if (MessageWindow_IsOpen()) {
                unsigned short id2 = view->item->id;
                int x = ok;
                if (id2 != BUTTON_YES && id2 != BUTTON_NO)
                    x = special;
                if (x)
                    special = 1;
            }
            if (!special)
                ok = 0;
        }
        if (ok)
            call_it = 1;
    }
    if (!call_it)
        return;
    ItemView_Choose(view);
}

void ItemView_Update(Ov007ItemView *view) {
    Ov007Item *o = view->item;
    Ov007ItemLayout *p24 = o->layout;
    if (p24->kind == ITEM_VIEW_KIND_NONE)
        return;
    Ov007MenuState *menu = o->state;
    if (menu->stateWork == ITEMVIEW_STATE_WORK_LOCKED)
        return;
    short r = (short)ItemView_PickItemState(view);
    menu = o->state;
    menu->requestedState = r;
    Item_UpdateState(o);
    menu = o->state;
    switch (menu->currentState) {
    case ITEM_SHOWN:
        ItemView_UpdateIdle(view);
        break;
    case ITEM_PRESSED:
        ItemView_UpdateChosen(view);
        break;
    case ITEM_HIDDEN:
    case ITEM_SLIDE_IN:
    case ITEM_SLIDE_OUT:
    case ITEM_FADE_IN:
    case ITEM_FADE_OUT:
    case ITEM_SLIDE_OUT_AND_BACK:
        break;
    }
    if (o->visible == 0)
        return;
    ItemView_UpdateLook(view);
}

void ItemView_Draw(Ov007ItemView *view, Ov007Camera *camera) {
    int changed;
    if (view->item->visible == 0) {
        return;
    }
    changed = 0;
    if (view->sprite->screenX != view->item->posX || view->sprite->screenY != view->item->posY) {
        changed = 1;
    }
    view->sprite->screenX = view->item->posX;
    view->sprite->screenY = view->item->posY;
    if (changed) {
        Sprite_PlaceInWorld(view->sprite, camera);
    }
    Sprite_Draw(view->sprite);
}

extern "C" int Choice_GetResult(void) {
    if (MessageWindow_IsOpen())
        return 0;
    return gChoiceState;
}

extern "C" void Choice_Open(int kind) {
    gChoiceState = CHOICE_OPEN;
    gMenuWork->itemViews[BUTTON_YES]->item->state->requestedState = ITEM_SLIDE_IN;
    gMenuWork->itemViews[BUTTON_NO]->item->state->requestedState = ITEM_SLIDE_IN;
    MessageWindow_Open(kind);
}

Ov007Sprite *NumberSprite_Create(int index) {
    Ov007Sprite *parent = gMenuWork->itemViews[BUTTON_FILE_A]->sprite;
    Ov007Sprite *obj;
    gMenuWork->numberSprites[index] = Sprite_Create(1);
    obj = gMenuWork->numberSprites[index];
    obj->screenX = gNumberSpritePositions[index][0] << 12;
    obj->screenY = gNumberSpritePositions[index][1] << 12;
    obj->depth = ITEMVIEW_NUMBER_DEPTH;
    obj->width = gNumberSpriteSizes[index][0];
    obj->height = gNumberSpriteSizes[index][1];
    obj->frames[0] = gMenuWork->textures[ITEM_TEXTURE_FILE_SELECT];
    obj->texRepeat = GX_TEXREPEAT_ST;
    obj->texFlip = 0;
    obj->texColor0 = 1;
    obj->texS = gNumberSpriteTexS[index];
    obj->texT = gNumberSpriteTexT[index];
    Sprite_SizeRelative(parent, obj, gMenuWork->cameras[1]);
    return obj;
}

void ItemView_DrawNumber(Ov007ItemView *view, int number) {
    Ov007Sprite *lead;
    Ov007Sprite *digit;
    s16 baseS;
    int width;
    int i;
    int x;
    char digits[ITEMVIEW_NUM_DIGITS + 1];

    G3_PushMtx();
    Sprite_LoadTransform(view->sprite);
    if (number >= 0) {
        char *d;
        int j;
        int leadX;
        unsigned char *widths;
        lead = gMenuWork->numberSprites[0];
        digit = gMenuWork->numberSprites[2];
        x = lead->screenX;
        baseS = digit->texS;
        width = 0;
        Math_SplitDigits(number, ITEMVIEW_NUM_DIGITS, digits, ITEMVIEW_DIGIT_BASE);
        for (i = 0; i < ITEMVIEW_NUM_DIGITS; i++) {
            if (digits[i] >= 0)
                width += gDigitWidths[digits[i]];
        }

        widths = (unsigned char *)gDigitWidths;
        x = x + ((-width / 2) << 12);
        digit->screenX = x + FX32_CONST(10);
        d = &digits[ITEMVIEW_NUM_DIGITS - 1];
        for (j = ITEMVIEW_NUM_DIGITS - 1; j >= 0; j--) {
            if (*d >= 0) {
                digit->screenX += ((unsigned)widths[*d] >> 1) << 12;
                digit->texS = (s16)(*d * digit->width + baseS);
                Sprite_DrawRelative(view->sprite, digit, gMenuWork->cameras[1]);
                digit->screenX += (widths[*d] - ((unsigned)widths[*d] >> 1)) << 12;
            }
            d--;
        }
        digit->texS = baseS;
        leadX = lead->screenX;
        lead->screenX = x;
        Sprite_DrawRelative(view->sprite, lead, gMenuWork->cameras[1]);
        lead->screenX = leadX;
    } else {
        Sprite_DrawRelative(view->sprite, gMenuWork->numberSprites[1], gMenuWork->cameras[1]);
    }
    G3_PopMtx(1);
}

extern const u8 gNumberSpriteTexS[4] = {
    0x0,
    0x0,
    0x10,
    0x0,
};
extern const u8 gNumberSpriteTexT[4] = {
    0xe8,
    0xd0,
    0xb8,
    0x0,
};
extern const u16 gItemTexSFiles[4] = {
    0x0,
    0x0,
    0x0,
    0x0,
};
extern const u8 gNumberSpriteSizes[4][2] = {
    24, 24, 72, 24, 16, 24, 0, 0,
};
extern const u16 gItemTexTFiles[4] = {
    0x28,
    0x0,
    0x50,
    0x0,
};
extern const u16 gItemTexTModes[4] = {
    0x28,
    0x28,
    0x70,
    0x0,
};
extern const u16 gItemTexSModes[4] = {
    0x28,
    0x0,
    0x0,
    0x0,
};
extern const unsigned char gDigitWidths[12] = {
    15, 10, 15, 15, 15, 15, 15, 15, 15, 15, 0, 0,
};
extern const s16 gNumberSpritePositions[3][2] = {
    0x0, 0x8, 0x0, 0x8, 0x0, 0x8,
};
extern const u16 gItemTexSPanel[8] = {
    0x0, 0x48, 0x90, 0x0, 0x48, 0x90, 0x80, 0x0,
};
extern const u16 gItemTexTPanel[8] = {
    0x0, 0x0, 0x0, 0x30, 0x30, 0x30, 0x58, 0x58,
};
extern const s32 gItemDepths[4] = {
    -0x11fe,
    -0x20ff,
    -0x21fe,
    -0x22fd,
};
extern const Ov007HitBox gItem8HitBoxDe = {{0, 0, 0, 0}, -0x28, -0x10, 0x28, 0x10};
extern const Ov007HitBox gItem8HitBoxIt = {{0, 0, 0, 0}, -0x30, -0x10, 0x30, 0x10};
extern const Ov007ItemLayout gItemLayoutsEs[3] = {
    0x0, 0x80, 0xa8, 0x0, 0x30, 0x0, 0x26, 0xa8, -0x50, 0x0, 0x0, 0xdb, 0xa8, 0x50, 0x0,
};
extern const u8 gItemSpriteSizes[16][2] = {
    0,  0,  128, 40, 64,  40, 40, 40, 80, 16, 40,  40, 32, 32, 64, 32,
    16, 16, 56,  32, 120, 32, 72, 48, 72, 40, 128, 40, 72, 40, 0,  0,
};
extern const Ov007HitBox gItemHitBoxesEs[2] = {
    {{0, 0, 0, 0}, -0x34, -0x14, 0x34, 0x14},
    {{0, 0, 0, 0}, -0x24, -0x14, 0x24, 0x14},
};
extern const Ov007ItemLayout gItemLayouts[24] = {
    0x0, 0x80, 0xa8, 0x0, 0x30,   0x0, 0x22, 0xa8, -0x48, 0x0,    0x0, 0xde, 0xa8, 0x48, 0x0,
    0x2, 0xe8, 0xa8, 0x0, 0x30,   0x2, 0xe8, 0xa8, 0x0,   0x30,   0x2, 0x80, 0xb4, 0x0,  0x30,
    0x2, 0x18, 0xa8, 0x0, 0x30,   0x6, 0xec, 0x14, 0x0,   -0x28,  0x7, 0x80, 0xa4, 0x0,  -0x100,
    0x7, 0xac, 0x29, 0x0, -0x100, 0x7, 0x66, 0x29, 0x0,   -0x100, 0x7, 0xf0, 0x29, 0x0,  -0x100,
    0x7, 0x8c, 0x59, 0x0, -0x100, 0x7, 0xcc, 0x59, 0x0,   -0x100, 0x3, 0x2c, 0x44, 0x0,  0x0,
    0x3, 0x80, 0x5c, 0x0, 0x0,    0x3, 0xd4, 0x44, 0x0,   0x0,    0x4, 0x32, 0x72, 0x0,  0x12,
    0x4, 0x80, 0x72, 0x0, 0x12,   0x4, 0xce, 0x72, 0x0,   0x12,   0x3, 0xd8, 0x9e, 0x0,  0x0,
    0x3, 0x5c, 0x9e, 0x0, -0x12,  0x8, 0x5a, 0x80, 0x0,   0x20,   0x8, 0xa6, 0x80, 0x0,  0x20,
};
extern const Ov007ItemRow gItemRows[24] = {
    {0x1, 0x0, 0x1, 0x1, {0, 0}}, {0x2, 0x0, 0x1, 0x1, {0, 0}}, {0x2, 0x0, 0x1, 0x1, {0, 0}},
    {0x3, 0x0, 0x1, 0x1, {0, 0}}, {0x3, 0x0, 0x1, 0x1, {0, 0}}, {0x4, 0x1, 0x1, 0x1, {0, 0}},
    {0x3, 0x0, 0x1, 0x1, {0, 0}}, {0x6, 0x0, 0x1, 0x1, {0, 0}}, {0x7, 0x0, 0x1, 0x1, {0, 0}},
    {0xa, 0x0, 0x1, 0x1, {0, 0}}, {0x8, 0x0, 0x1, 0x1, {0, 0}}, {0x8, 0x0, 0x1, 0x1, {0, 0}},
    {0x9, 0x0, 0x1, 0x1, {0, 0}}, {0x9, 0x0, 0x1, 0x1, {0, 0}}, {0xb, 0x2, 0x1, 0x1, {0, 0}},
    {0xb, 0x2, 0x1, 0x1, {0, 0}}, {0xb, 0x2, 0x1, 0x1, {0, 0}}, {0xc, 0x0, 0x1, 0x0, {0, 0}},
    {0xc, 0x0, 0x1, 0x0, {0, 0}}, {0xc, 0x0, 0x1, 0x0, {0, 0}}, {0xc, 0x0, 0x1, 0x1, {0, 0}},
    {0xd, 0x0, 0x1, 0x1, {0, 0}}, {0xe, 0x0, 0x1, 0x0, {0, 0}}, {0xe, 0x0, 0x1, 0x0, {0, 0}},
};
extern const Ov007HitBox gItemHitBoxes[15] = {
    {{0, 0, 0, 0}, 0x0, 0x0, 0x0, 0x0},       {{0, 0, 0, 0}, -0x38, -0x14, 0x38, 0x14},
    {{0, 0, 0, 0}, -0x20, -0x14, 0x20, 0x14}, {{0, 0, 0, 0}, -0x14, -0x14, 0x14, 0x14},
    {{0, 0, 0, 0}, -0x28, -0x8, 0x28, 0x8},   {{0, 0, 0, 0}, -0x14, -0x14, 0x14, 0x14},
    {{0, 0, 0, 0}, -0x14, -0x14, 0x14, 0x14}, {{0, 0, 0, 0}, -0x20, -0x10, 0x20, 0x10},
    {{0, 0, 0, 0}, -0x10, -0x10, 0x10, 0x10}, {{0, 0, 0, 0}, -0x1c, -0x10, 0x1c, 0x10},
    {{0, 0, 0, 0}, -0x3c, -0x10, 0x3c, 0x10}, {{0, 0, 0, 0}, -0x24, -0x18, 0x24, 0x18},
    {{0, 0, 0, 0}, -0x24, -0x12, 0x24, 0x12}, {{0, 0, 0, 0}, -0x40, -0x12, 0x40, 0x12},
    {{0, 0, 0, 0}, -0x24, -0x14, 0x24, 0x14},
};
