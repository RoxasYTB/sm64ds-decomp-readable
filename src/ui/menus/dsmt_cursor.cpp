#include "types.h"
#include "Ov007MenuState.h"
#include "Ov007Sprite.h"
#include "Ov007Work.h"
#include "Ov007Settings.h"
#include "Ov007Item.h"
#include "Ov007Pad.h"
#include "Ov007Touch.h"
#include "nitro/fx/fx_cp.h"
#include "math/ProgressRatio.h"
#include "Ov007MenuMem.h"
#include "menu_sound_ids.h"
#include "nitro/pad/pad.h"
#include "menu_pad_ids.h"

#define CURSOR_TO_BACKLIGHT  0xfd
#define CURSOR_TO_STEP_ITEM  0xfe
#define CURSOR_PARKED        0xff
#define MENU_REPEAT_DELAY    20
#define MENU_REPEAT_INTERVAL 10

#define CURSOR_MODE_TITLE           0
#define CURSOR_MODE_SETTINGS_BUTTON 1
#define CURSOR_MODE_SETTINGS        2
#define CURSOR_MODE_FILE_SLOT       3
#define CURSOR_MODE_FILE_MENU       4
#define CURSOR_MODE_CONFIRM         5

#define CURSOR_OFFSET_TALL  22
#define CURSOR_OFFSET_SHORT 16
#define CURSOR_OFFSET_RIGHT 32
#define CURSOR_OFFSET_LEFT  25

#define CURSOR_DEPTH_SETTINGS_BUTTON (-0x10c0)
#define CURSOR_DEPTH_DEFAULT         (-0x10c8)
#define CURSOR_DEPTH_INIT            (-0x10ff)

#define CURSOR_POLYGON_ID          0x21
#define CURSOR_SHADOW_ALPHA_DROP   0x14
#define CURSOR_NUDGE_FRAMES        4
#define CURSOR_NUDGE_PIXELS        6

typedef struct Ov007Cursor {
    Ov007MenuState *state;
    Ov007Sprite *sprite;

    int mode;

    s16 nudgeX;
    s16 nudgeY;

    int confirm;

    int dirPressed;

    int returnState;
} Ov007Cursor;

typedef char Ov007Cursor_size_must_be_0x1c[sizeof(Ov007Cursor) == 0x1c ? 1 : -1];

Ov007Cursor *sCursor;
int gCursorConfirmToggle;

extern unsigned char gCursorModeShadowPolygonIds[];
extern unsigned char gCursorModeTextures[];
extern unsigned char gCursorModeTexCoords[];
extern unsigned char gCursorModeTexCoordsT[];
extern unsigned char gCursorModeSizes[];
extern unsigned char gCursorModeSizesHeight[];
extern short gCursorModeShadowOffsets[];
extern short gCursorModeShadowOffsetsY[];

extern "C" int MessageWindow_IsOpen(void);
extern "C" int MenuSound_Play(int a);
extern int InputLock_IsSet(int i);
extern "C" void Pad_ClearFrameCounts(Ov007Pad *pad);
extern "C" void MenuState_Update(Ov007MenuState *state);
extern "C" void MenuState_Free(void *state);
extern "C" void *MenuState_Create(int initialState);

void Cursor_TouchItem(TPData *sample) {
    Ov007Item *item = gMenuWork->itemViews[sCursor->state->currentState]->item;
    int x = item->posX;
    int y = item->posY;
    sample->x = x >> 0xc;
    sample->y = y >> 0xc;
    sample->touch = 1;
    sample->validity = 0;
}

void Cursor_GetModeOffset(int mode, s16 *dx, s16 *dy) {
    *dy = 0;
    *dx = *dy;
    switch (mode) {
    case CURSOR_MODE_TITLE:
        *dy = *dy - CURSOR_OFFSET_TALL;
        break;
    case CURSOR_MODE_SETTINGS_BUTTON:
        *dy = CURSOR_OFFSET_SHORT;
        break;
    case CURSOR_MODE_SETTINGS:
        *dx = CURSOR_OFFSET_RIGHT;
        break;
    case CURSOR_MODE_FILE_SLOT:
        *dy = -CURSOR_OFFSET_TALL;
        break;
    case CURSOR_MODE_FILE_MENU:
        *dy = -CURSOR_OFFSET_SHORT;
        break;
    case CURSOR_MODE_CONFIRM:
        *dx = -CURSOR_OFFSET_LEFT;
        break;
    }
}

void Cursor_SetSpriteMode(Ov007Sprite *sprite, int idx) {
    sprite->frames[0] = gMenuWork->textures[gCursorModeTextures[idx]];
    sprite->texS = gCursorModeTexCoords[idx * 2];
    sprite->texT = gCursorModeTexCoordsT[idx * 2];
    sprite->width = gCursorModeSizes[idx * 2];
    sprite->height = gCursorModeSizesHeight[idx * 2];
    sprite->shadowPolygonId = gCursorModeShadowPolygonIds[idx];
    sprite->shadowOffset.x = gCursorModeShadowOffsets[idx * 2];
    sprite->shadowOffset.y = gCursorModeShadowOffsetsY[idx * 2];
    if (idx == CURSOR_MODE_SETTINGS_BUTTON)
        sprite->depth = CURSOR_DEPTH_SETTINGS_BUTTON;
    else
        sprite->depth = CURSOR_DEPTH_DEFAULT;
    Sprite_SizeForCamera(sprite, gMenuWork->cameras[1]);
}

void Cursor_UpdateMode(void) {
    int mode;
    short st = sCursor->state->currentState;
    switch (st) {
    case BUTTON_FILE_SELECT:
    case BUTTON_VS:
    case BUTTON_MINIGAMES:
        mode = CURSOR_MODE_TITLE;
        break;
    case BUTTON_SETTINGS:
        mode = CURSOR_MODE_SETTINGS_BUTTON;
        break;
    case BUTTON_SETTINGS_OK:
    case BUTTON_SOUND_MODE:
    case BUTTON_SOUND_PREVIOUS:
    case BUTTON_SOUND_NEXT:
    case BUTTON_BACKLIGHT_ON:
    case BUTTON_BACKLIGHT_OFF:
        mode = CURSOR_MODE_SETTINGS;
        gMenuWork->chosenItemId = st;
        break;
    case BUTTON_FILE_A:
    case BUTTON_FILE_B:
    case BUTTON_FILE_C:
        mode = CURSOR_MODE_FILE_SLOT;
        break;
    case BUTTON_RECORDS:
    case BUTTON_COPY:
    case BUTTON_ERASE:
    case BUTTON_BACK:
    case BUTTON_FILE_MENU:
        mode = CURSOR_MODE_FILE_MENU;
        break;
    case BUTTON_YES:
    case BUTTON_NO:
        mode = CURSOR_MODE_CONFIRM;
        break;
    default:
        break;
    }
    sCursor->mode = mode;
    Cursor_SetSpriteMode(sCursor->sprite, mode);
}

int Cursor_NextState(void) {
    int cur;
    int playSound = 1;
    int dir;
    Ov007MenuState *p;
    int next;

    p = sCursor->state;
    dir = sCursor->dirPressed;
    cur = p->currentState;
    next = p->requestedState;

    switch (cur) {
    case CURSOR_PARKED:
        playSound = 0;
        break;
    case BUTTON_FILE_SELECT:
        if (dir == MENU_PAD_RIGHT)
            next = BUTTON_MINIGAMES;
        else if (dir == MENU_PAD_LEFT)
            next = BUTTON_VS;
        else if (dir == MENU_PAD_UP)
            next = BUTTON_SETTINGS;
        break;
    case BUTTON_VS:
        if (dir == MENU_PAD_RIGHT)
            next = BUTTON_FILE_SELECT;
        else if (dir == MENU_PAD_LEFT)
            next = BUTTON_MINIGAMES;
        else if (dir == MENU_PAD_UP)
            next = BUTTON_SETTINGS;
        break;
    case BUTTON_MINIGAMES:
        if (dir == MENU_PAD_RIGHT)
            next = BUTTON_VS;
        else if (dir == MENU_PAD_LEFT)
            next = BUTTON_FILE_SELECT;
        else if (dir == MENU_PAD_UP)
            next = BUTTON_SETTINGS;
        break;
    case BUTTON_SETTINGS:
        if (dir == MENU_PAD_DOWN) {
            next = p->previousState;
        }
        break;
    case BUTTON_SETTINGS_OK:
        if (dir == MENU_PAD_UP) {
            next = CURSOR_TO_BACKLIGHT;
        }
        break;
    case BUTTON_SOUND_MODE:
        if (dir == MENU_PAD_DOWN) {
            next = CURSOR_TO_BACKLIGHT;
        } else if (dir == MENU_PAD_RIGHT || sCursor->confirm != 0) {
            playSound = 0;
            sCursor->confirm = 0;
            next = BUTTON_SOUND_NEXT;
        } else if (dir == MENU_PAD_LEFT) {
            playSound = 0;
            sCursor->confirm = 0;
            next = BUTTON_SOUND_PREVIOUS;
        }
        break;
    case BUTTON_SOUND_PREVIOUS:
    case BUTTON_SOUND_NEXT:
        if (p->stateTicks == 0) {
            sCursor->confirm = 1;
            next = BUTTON_SOUND_MODE;
        }
        break;
    case BUTTON_BACKLIGHT_ON:
    case BUTTON_BACKLIGHT_OFF:
        if (dir == MENU_PAD_UP) {
            next = BUTTON_SOUND_MODE;
        } else if (dir == MENU_PAD_DOWN) {
            next = BUTTON_SETTINGS_OK;
        } else if (p->stateTicks == 0 && (u16)(s16)(p->previousState - BUTTON_BACKLIGHT_ON) <= BUTTON_BACKLIGHT_OFF - BUTTON_BACKLIGHT_ON) {
            sCursor->confirm = 1;
        } else {
            int t;
            if (dir == MENU_PAD_RIGHT || ((t = sCursor->confirm) != 0 && cur == BUTTON_BACKLIGHT_ON)) {
                p->currentState = BUTTON_BACKLIGHT_ON;
                playSound = 0;
                sCursor->confirm = 0;
                next = BUTTON_BACKLIGHT_OFF;
            } else if (dir == MENU_PAD_LEFT || (t != 0 && cur == BUTTON_BACKLIGHT_OFF)) {
                p->currentState = BUTTON_BACKLIGHT_OFF;
                playSound = 0;
                sCursor->confirm = 0;
                next = BUTTON_BACKLIGHT_ON;
            }
        }
        break;
    case BUTTON_FILE_A:
        if (dir == MENU_PAD_RIGHT)
            next = BUTTON_FILE_B;
        else if (dir == MENU_PAD_LEFT)
            next = BUTTON_FILE_C;
        else if (dir == MENU_PAD_DOWN)
            next = CURSOR_TO_STEP_ITEM;
        break;
    case BUTTON_FILE_B:
        if (dir == MENU_PAD_RIGHT)
            next = BUTTON_FILE_C;
        else if (dir == MENU_PAD_LEFT)
            next = BUTTON_FILE_A;
        else if (dir == MENU_PAD_DOWN)
            next = CURSOR_TO_STEP_ITEM;
        break;
    case BUTTON_FILE_C:
        if (dir == MENU_PAD_RIGHT)
            next = BUTTON_FILE_A;
        else if (dir == MENU_PAD_LEFT)
            next = BUTTON_FILE_B;
        else if (dir == MENU_PAD_DOWN)
            next = CURSOR_TO_STEP_ITEM;
        break;
    case BUTTON_RECORDS:
        if (dir == MENU_PAD_RIGHT)
            next = BUTTON_COPY;
        else if (dir == MENU_PAD_LEFT)
            next = BUTTON_ERASE;
        else if (dir == MENU_PAD_UP)
            next = BUTTON_FILE_A;
        else if (dir == MENU_PAD_DOWN)
            next = BUTTON_BACK;
        break;
    case BUTTON_COPY:
        if (dir == MENU_PAD_RIGHT)
            next = BUTTON_ERASE;
        else if (dir == MENU_PAD_LEFT)
            next = BUTTON_RECORDS;
        else if (dir == MENU_PAD_UP)
            next = BUTTON_FILE_B;
        else if (dir == MENU_PAD_DOWN)
            next = BUTTON_BACK;
        break;
    case BUTTON_ERASE:
        if (dir == MENU_PAD_RIGHT)
            next = BUTTON_RECORDS;
        else if (dir == MENU_PAD_LEFT)
            next = BUTTON_COPY;
        else if (dir == MENU_PAD_UP)
            next = BUTTON_FILE_C;
        else if (dir == MENU_PAD_DOWN)
            next = BUTTON_BACK;
        break;
    case BUTTON_BACK:
        if (dir == MENU_PAD_LEFT &&
            gMenuWork->states[STATES_STEP]->currentState == FILE_ACTION_BUTTONS) {
            next = BUTTON_FILE_MENU;
        } else if (dir == MENU_PAD_UP) {
            if (gMenuWork->states[STATES_STEP]->currentState == FILE_SLOTS) {
                next = BUTTON_ERASE;
            } else {
                next = p->previousState;
                if ((u16)(s16)(next - BUTTON_FILE_A) > BUTTON_FILE_C - BUTTON_FILE_A) {
                    next = BUTTON_FILE_C;
                }
            }
        }
        break;
    case BUTTON_FILE_MENU:
        if (dir == MENU_PAD_UP) {
            next = p->previousState;
            if ((u16)(s16)(next - BUTTON_FILE_A) > BUTTON_FILE_C - BUTTON_FILE_A) {
                next = BUTTON_FILE_B;
            }
        } else if (dir == MENU_PAD_RIGHT) {
            next = BUTTON_BACK;
        }
        break;
    case BUTTON_YES:
        if (dir == MENU_PAD_RIGHT) {
            next = BUTTON_NO;
        }
        break;
    case BUTTON_NO:
        if (dir == MENU_PAD_LEFT) {
            next = BUTTON_YES;
        }
        break;
    }

    if (next != CURSOR_TO_BACKLIGHT) {
        if (next == CURSOR_TO_STEP_ITEM) {
            int st = gMenuWork->states[STATES_STEP]->currentState;
            switch (st) {
            case FILE_ACTION_BUTTONS:
                next = (cur == BUTTON_FILE_C) ? BUTTON_BACK : BUTTON_FILE_MENU;
                break;
            case FILE_SLOTS:
                switch (cur) {
                case BUTTON_FILE_A:
                    next = BUTTON_RECORDS;
                    break;
                case BUTTON_FILE_B:
                    next = BUTTON_COPY;
                    break;
                case BUTTON_FILE_C:
                    next = BUTTON_ERASE;
                    break;
                }
                break;
            default:
                next = BUTTON_BACK;
                break;
            }
        }
    } else {
        u8 b = gMenuWork->settings->bootArgs->backlightOn;
        next = (b != 0) ? BUTTON_BACKLIGHT_ON : BUTTON_BACKLIGHT_OFF;
    }

    if (sCursor->state->requestedState != next) {
        if (dir == MENU_PAD_RIGHT) {
            sCursor->nudgeX = 1;
            sCursor->nudgeY = 0;
        } else if (dir == MENU_PAD_LEFT) {
            sCursor->nudgeX = -1;
            sCursor->nudgeY = 0;
        } else if (dir == MENU_PAD_UP) {
            sCursor->nudgeX = 0;
            sCursor->nudgeY = -1;
        } else if (dir == MENU_PAD_DOWN) {
            sCursor->nudgeX = 0;
            sCursor->nudgeY = 1;
        }
        if (playSound != 0) {
            MenuSound_Play((sCursor->mode != CURSOR_MODE_SETTINGS) ? MENU_SOUND_TITLE_CUR_MOVE
                                                  : MENU_SOUND_TITLE_CONFIG_BUT);
        }
    }
    return next;
}

void Cursor_UpdateState(void) {
    Ov007MenuState *p0 = sCursor->state;

    if (p0->stateTicks == 0) {
        if (p0->previousState == CURSOR_PARKED) {
            sCursor->nudgeX = 0;
            sCursor->nudgeY = 1;
        }
        Cursor_UpdateMode();
    }

    {
        int state1 = gMenuWork->states[STATES_SCREEN]->currentState;

        switch (state1) {
        case SCREEN_TITLE: {
            Ov007MenuState *s2 = gMenuWork->states[STATES_STEP];
            int state2 = s2->currentState;
            switch (state2) {
            case TITLE_IDLE:
                if (s2->requestedState == -1)
                    sCursor->state->requestedState = Cursor_NextState();
                else
                    sCursor->state->requestedState = CURSOR_PARKED;
                break;
            case TITLE_SETTINGS:
                if (s2->stateTicks <= 1) {
                    {
                        Ov007Pad *o = gMenuWork->pad;
                        o->inputLock = Pad_GetInputLock(o) | 1;
                    }
                    Pad_ClearFrameCounts(gMenuWork->pad);
                }
                if (gMenuWork->states[STATES_STEP]->requestedState == -1)
                    sCursor->state->requestedState = Cursor_NextState();
                else
                    sCursor->state->requestedState = CURSOR_PARKED;
                break;
            default:
                sCursor->state->requestedState = CURSOR_PARKED;
                break;
            }
            break;
        }
        case SCREEN_FILE_SELECT: {
            Ov007MenuState *s2 = gMenuWork->states[STATES_STEP];
            if (s2->stateTicks == 0) {
                int state3 = s2->currentState;
                switch (state3) {
                case FILE_ACTION_BUTTONS: {
                    Ov007MenuState *p = sCursor->state;
                    int cur = p->currentState;
                    if ((u16)(s16)(cur - BUTTON_RECORDS) <= BUTTON_ERASE - BUTTON_RECORDS)
                        p->requestedState = BUTTON_FILE_MENU;
                    break;
                }
                case FILE_SLOTS: {
                    Ov007MenuState *p = sCursor->state;
                    if (p->currentState == BUTTON_FILE_MENU)
                        p->requestedState = BUTTON_RECORDS;
                    break;
                }
                case FILE_RECORDS_PICK:
                case FILE_COPY_PICK:
                case FILE_ERASE_PICK: {
                    Ov007MenuState *p = sCursor->state;
                    int cur = p->currentState;
                    if ((u16)(s16)(cur - BUTTON_RECORDS) <= BUTTON_ERASE - BUTTON_RECORDS)
                        p->requestedState = BUTTON_FILE_A;
                    break;
                }
                case FILE_LEAVE:
                case FILE_CHOICE_READY:
                    sCursor->state->requestedState = CURSOR_PARKED;
                    return;
                default:
                    break;
                }
            }

            {
                int a;
                int b;
                Ov007MenuState *p;
                int cur;
                sCursor->state->requestedState = Cursor_NextState();
                p = sCursor->state;
                cur = p->currentState;
                a = 1;
                if (cur != BUTTON_YES && cur != BUTTON_NO)
                    a = 0;
                b = (gMenuWork->itemViews[BUTTON_YES]->item->state->currentState == 0);
                if (a == 0 && b != 0) {
                    p->requestedState = BUTTON_NO;
                    if (sCursor->state->currentState == CURSOR_PARKED)
                        MenuSound_Play(MENU_SOUND_TITLE_CUR_APPER);
                    sCursor->returnState = sCursor->state->currentState;
                    sCursor->nudgeX = 1;
                    sCursor->nudgeY = 0;
                } else if (a != 0 && b == 0) {
                    int old = sCursor->returnState;
                    sCursor->returnState = -1;
                    sCursor->state->requestedState = old;
                    sCursor->nudgeX = 0;
                    sCursor->nudgeY = 1;
                }
            }
            break;
        }
        default:
            sCursor->state->requestedState = CURSOR_PARKED;
            break;
        }
    }

    {
        Ov007MenuState *p = sCursor->state;
        int cur = p->currentState;
        if ((u16)(s16)(cur - BUTTON_FILE_A) <= BUTTON_FILE_C - BUTTON_FILE_A)
            sCursor->returnState = cur;
    }
}

void Cursor_UpdateParked(void) {
    Ov007Work *g = gMenuWork;
    int state1 = g->states[STATES_SCREEN]->currentState;

    switch (state1) {
    case SCREEN_TITLE: {
        int state2 = g->states[STATES_STEP]->currentState;
        switch (state2) {
        case TITLE_IDLE: {
            int accept = 0;
            int pressed = 0;
            if (InputLock_IsSet(0) == 0) {
                Ov007Pad *p = gMenuWork->pad;
                if (p->keys & ~p->prevKeys)
                    pressed = 1;
            }
            if (pressed) {
                Ov007Pad *p2 = gMenuWork->pad;
                if ((p2->keys & PAD_BUTTON_B) == 0)
                    accept = 1;
            }
            if (accept == 0)
                return;
            sCursor->state->requestedState = BUTTON_FILE_SELECT;
            MenuSound_Play(MENU_SOUND_TITLE_CUR_APPER);
            return;
        }
        case TITLE_SETTINGS:
            sCursor->state->requestedState = BUTTON_SOUND_MODE;
            return;
        }
        return;
    }
    case SCREEN_FILE_SELECT: {
        int accept = 0;
        int pressed = 0;
        int st;
        if (InputLock_IsSet(0) == 0) {
            Ov007Pad *p = gMenuWork->pad;
            if (p->keys & ~p->prevKeys)
                pressed = 1;
        }
        if (pressed) {
            Ov007Pad *p2 = gMenuWork->pad;
            if ((p2->keys & PAD_BUTTON_B) == 0)
                accept = 1;
        }
        if (accept == 0)
            return;
        st = gMenuWork->states[STATES_STEP]->currentState;
        if (st == FILE_CHOICE_READY)
            return;
        if (st == FILE_LEAVE)
            return;
        sCursor->state->requestedState = BUTTON_FILE_A;
        MenuSound_Play(MENU_SOUND_TITLE_CUR_APPER);
        return;
    }
    }
}

void Cursor_Create(void) {
    Ov007Sprite *sprite;
    if (sCursor != 0)
        return;
    sCursor = (Ov007Cursor *)MenuMem_Alloc(0, sizeof(Ov007Cursor));
    sCursor->state = (Ov007MenuState *)MenuState_Create(CURSOR_PARKED);
    sCursor->sprite = Sprite_Create(1);
    sCursor->mode = 1;
    sCursor->dirPressed = -1;
    sCursor->confirm = 0;
    sCursor->returnState = -1;
    sCursor->nudgeY = 0;
    sCursor->nudgeX = sCursor->nudgeY;
    sprite = sCursor->sprite;
    sprite->polygonId = CURSOR_POLYGON_ID;
    sprite->texColor0 = 1;
    sprite->drawFlags |= SPRITE_DRAW_SHADOW;
    sprite->shadowAlphaDrop = CURSOR_SHADOW_ALPHA_DROP;
    sprite->depth = CURSOR_DEPTH_INIT;
}

void Cursor_Destroy(void) {
    if (sCursor == 0)
        return;
    MenuState_Free(sCursor->state);
    Sprite_Destroy(sCursor->sprite);
    MenuMem_Free(sCursor);
    sCursor = 0;
}

void Cursor_Update(TPData *sample) {
    unsigned int *held;
    int dir;
    int accept;

    sCursor->confirm = 0;
    held = gMenuWork->pad->heldFrames;

    if (InputLock_IsSet(0) != 0) {
        dir = -1;
    } else if (held[MENU_PAD_UP] == 1 ||
               (held[MENU_PAD_UP] >= MENU_REPEAT_DELAY &&
                FX_ModS32(held[MENU_PAD_UP] - MENU_REPEAT_DELAY, MENU_REPEAT_INTERVAL) == 0)) {
        dir = MENU_PAD_UP;
    } else if (held[MENU_PAD_DOWN] == 1 ||
               (held[MENU_PAD_DOWN] >= MENU_REPEAT_DELAY &&
                FX_ModS32(held[MENU_PAD_DOWN] - MENU_REPEAT_DELAY, MENU_REPEAT_INTERVAL) == 0)) {
        dir = MENU_PAD_DOWN;
    } else if (held[MENU_PAD_RIGHT] == 1 ||
               (held[MENU_PAD_RIGHT] >= MENU_REPEAT_DELAY &&
                FX_ModS32(held[MENU_PAD_RIGHT] - MENU_REPEAT_DELAY, MENU_REPEAT_INTERVAL) == 0)) {
        dir = MENU_PAD_RIGHT;
    } else if (held[MENU_PAD_LEFT] == 1 ||
               (held[MENU_PAD_LEFT] >= MENU_REPEAT_DELAY &&
                FX_ModS32(held[MENU_PAD_LEFT] - MENU_REPEAT_DELAY, MENU_REPEAT_INTERVAL) == 0)) {
        dir = MENU_PAD_LEFT;
    } else {
        dir = -1;
    }

    sCursor->dirPressed = dir;

    accept = 0;
    if (InputLock_IsSet(0) == 0) {
        Ov007Pad *p = gMenuWork->pad;
        int flag = 1;
        if (p->heldFrames[MENU_PAD_A] != 1) {
            if (p->heldFrames[MENU_PAD_START] != 1)
                flag = accept;
        }
        if (flag != 0)
            accept = 1;
    }
    sCursor->confirm = accept;
    MenuState_Update(sCursor->state);

    if (sCursor->state->currentState != CURSOR_PARKED) {
        Cursor_UpdateState();
        if (sCursor->confirm == 0) {
            return;
        }
        gCursorConfirmToggle = gCursorConfirmToggle == 0;
        Cursor_TouchItem(sample);
        return;
    }

    Cursor_UpdateParked();
}

void Cursor_Draw(void) {
    int ticks;
    int factor;
    int easeX;
    int easeY;
    int x;
    int y;
    s16 dx;
    s16 dy;

    if (sCursor->state->currentState == CURSOR_PARKED)
        return;
    if (sCursor->mode == CURSOR_MODE_SETTINGS)
        return;
    if (sCursor->mode != CURSOR_MODE_CONFIRM) {
        if (MessageWindow_IsOpen() != 0)
            return;
    }
    easeX = 0;
    easeY = 0;
    ticks = sCursor->state->stateTicks;
    Cursor_GetModeOffset(sCursor->mode, &dx, &dy);

    {
        Ov007Sprite *q = gMenuWork->itemViews[sCursor->state->currentState]->sprite;
        x = dx + (q->screenX >> 12);
        y = dy + (q->screenY >> 12);
    }
    if (ticks <= CURSOR_NUDGE_FRAMES) {
        factor = ProgressRatio(ticks, CURSOR_NUDGE_FRAMES);
        factor = FX32_CONST(1.0) - factor;
        easeX = -sCursor->nudgeX * factor * CURSOR_NUDGE_PIXELS;
        easeY = -sCursor->nudgeY * factor * CURSOR_NUDGE_PIXELS;
    }
    sCursor->sprite->screenX = easeX + (x << 12);
    sCursor->sprite->screenY = easeY + (y << 12);
    Sprite_PlaceInWorld(sCursor->sprite, gMenuWork->cameras[1]);
    Sprite_Draw(sCursor->sprite);
}

extern "C" Ov007MenuState *Cursor_GetState(void) {
    return sCursor->state;
}

unsigned char gCursorModeShadowPolygonIds[8] = {
    22, 22, 20, 32, 32, 29, 0, 0,
};
unsigned char gCursorModeTextures[8] = {
    6, 6, 6, 2, 2, 2, 0, 0,
};
unsigned char gCursorModeTexCoords[12] = {
    0x50, 0x70, 0x68, 0x70, 0x0, 0x0, 0xd8, 0x0, 0xd8, 0x0, 0xf0, 0x0,
};
unsigned char gCursorModeSizes[12] = {
    24, 16, 24, 16, 24, 16, 24, 16, 24, 16, 16, 16,
};
short gCursorModeShadowOffsets[12] = {
    6, -20, 20, -8, 100, 100, 6, -20, 6, -20, 6, -18,
};
