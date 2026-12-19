//cpp
/* dsmt_cursor -- ov007 unit: 12 functions, .text only.
 *
 * The title menu's cursor. ov007 is the title and file-select menu program
 * that dScDSMT_c hosts; outside dScDSMT_c it has no ROM RTTI or vtable, so
 * no class name is claimed and the file is named after its module.
 *
 * What the code does. The cursor is one 0x1c-byte record,
 * sCursor, that Cursor_Create (called from the init
 * dispatcher, StartMenu) allocates with its own state machine and
 * sprite, and Cursor_Destroy (called from Menu_Shutdown, which
 * tears every menu module down) frees. Cursor_Update (called from
 * Menu_Update) runs it: it reads the d-pad with key repeat into dirPressed and a fresh A or
 * START into confirm, ticks the cursor state, and runs Cursor_UpdateState,
 * which picks the next cursor state from the menu's own states[0] /
 * states[1] and the cursor's Cursor_NextState (the per-state move
 * table), or Cursor_UpdateParked while the cursor is parked in state 0xff.
 * Cursor_UpdateMode maps the cursor state to one of six sprite modes and
 * re-dresses the sprite through Cursor_SetSpriteMode;
 * Cursor_Draw places the sprite over the current item with the
 * per-mode offset Cursor_GetModeOffset and eases it back from the last
 * move's nudge; Cursor_TouchItem turns a confirm into a stylus touch on
 * the current item.
 *
 * Edges: the bss words (the cursor, sCursor) and gCursorConfirmToggle are
 * referenced only by these functions, and every function here
 * touches the cursor or is called only from one that does
 * (Cursor_GetModeOffset, Cursor_SetSpriteMode). The previous function,
 * FigureScene_LoadModel (gFaceDemoBcaFiles / gFaceDemoBtpFiles), and the
 * next one, FileCache_Release (the file loader's release,
 * gFileCacheReleaseHook / gFileCacheSlots), touch none of it.
 *
 * Emission order: mwccarm 2004/b56 emits one .text section per function in
 * the reverse of source order, so the highest-address function is written
 * first here and the functions come out in ROM order.
 *
 * The Cursor_ names are coined from the
 * bodies, after this file's Ov007Cursor.
 */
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

/* Cursor states past the item ids: parked (hidden), and the two targets
 * Cursor_NextState resolves (the backlight item by the boot args, a
 * file-select item by states[STATES_STEP]); then the menu's key repeat. */
#define CURSOR_TO_BACKLIGHT  0xfd
#define CURSOR_TO_STEP_ITEM  0xfe
#define CURSOR_PARKED        0xff
#define MENU_REPEAT_DELAY    20
#define MENU_REPEAT_INTERVAL 10

/* Cursor_UpdateMode's sprite modes: the cursor state (a MenuButton) picks one. */
#define CURSOR_MODE_TITLE           0 /* the title's three main buttons */
#define CURSOR_MODE_SETTINGS_BUTTON 1 /* the settings button */
#define CURSOR_MODE_SETTINGS        2 /* the settings panel's buttons: no cursor sprite is drawn */
#define CURSOR_MODE_FILE_SLOT       3 /* the three file slots */
#define CURSOR_MODE_FILE_MENU       4 /* the file select's records, copy, erase, back and menu buttons */
#define CURSOR_MODE_CONFIRM         5 /* the yes and no buttons */

/* Cursor_GetModeOffset: the sprite's offset from the item, px. */
#define CURSOR_OFFSET_TALL  22 /* above the item: title buttons and file slots */
#define CURSOR_OFFSET_SHORT 16 /* below the settings button, above the file menu buttons */
#define CURSOR_OFFSET_RIGHT 32 /* right of the settings panel's buttons */
#define CURSOR_OFFSET_LEFT  25 /* left of the yes and no buttons */

/* Sprite depths, Q12 (negative: in front of the camera). */
#define CURSOR_DEPTH_SETTINGS_BUTTON (-0x10c0)
#define CURSOR_DEPTH_DEFAULT         (-0x10c8)
#define CURSOR_DEPTH_INIT            (-0x10ff) /* before the first mode sets it */

#define CURSOR_POLYGON_ID          0x21
#define CURSOR_SHADOW_ALPHA_DROP   0x14
#define CURSOR_NUDGE_FRAMES        4 /* frames the sprite eases back from the last move's nudge */
#define CURSOR_NUDGE_PIXELS        6 /* the nudge's size at its start, px */

/* sCursor: the 0x1c-byte cursor Cursor_Create allocates. */
typedef struct Ov007Cursor {
    Ov007MenuState *state; /* 0x00: MenuState_Create(CURSOR_PARKED); Cursor_Update ticks it */
    Ov007Sprite *sprite;   /* 0x04: Sprite_Create(1) */
    /* 0x08: Cursor_UpdateMode's sprite mode, 0..5; 2 picks the second
     * move sound in Cursor_NextState */
    int mode;
    /* 0x0c/0x0e: the last move's direction, -1/0/1 per axis;
     * Cursor_Draw eases the sprite back from it */
    s16 nudgeX;
    s16 nudgeY;
    /* 0x10, medium confidence: Cursor_Update sets it on a fresh A or
     * START press; states BUTTON_SOUND_MODE and BUTTON_BACKLIGHT_ON/OFF in Cursor_NextState take it as a
     * step and clear it */
    int confirm;
    /* 0x14: Cursor_Update's key-repeat direction this frame: -1 none,
     * 0 up, 1 down, 2 right, 3 left */
    int dirPressed;
    /* 0x18: the state Cursor_UpdateState returns to when the cursor leaves
     * states 0x16/0x17; -1 none */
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

/* Writes a stylus touch at the current item's position, in pixels: touch
 * down, both axes valid. */
void Cursor_TouchItem(TPData *sample) {
    Ov007Item *item = gMenuWork->itemViews[sCursor->state->currentState]->item;
    int x = item->posX;
    int y = item->posY;
    sample->x = x >> 0xc;
    sample->y = y >> 0xc;
    sample->touch = 1;
    sample->validity = 0;
}

/* The sprite offset, in pixels, for each of Cursor_UpdateMode's modes. */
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

/* Sets up `sprite` as entry idx of the gCursorModeShadowPolygonIds..
 * gCursorModeShadowOffsetsY tables: its texture, texel origin, pixel size, shadow
 * polygon id and shadow offset, and its depth; then sizes it in world space
 * through camera 1 (Sprite_SizeForCamera). */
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

/* Maps the cursor state to a sprite mode (0..5) and re-dresses the sprite;
 * states 8..0xd also record the state as the chosen item. */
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

/* The per-state move table: returns the state dirPressed (or a confirm, in
 * states BUTTON_SOUND_MODE and BUTTON_BACKLIGHT_ON/OFF) moves the cursor to. 0xfd resolves by the boot
 * args' backlight flag (0xc on, 0xd off) and 0xfe by states[1]. A move
 * records its nudge and plays sound 4 (5 in mode 2) unless it came from a
 * confirm. */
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

/* Runs the cursor outside state 0xff: re-dresses the sprite on entering a
 * state, then requests Cursor_NextState while the menu (states[0] 0 or 5)
 * lets the cursor move and parks it in 0xff otherwise. Under states[0] 5
 * it also jumps to state 0x17 while item view 0x16 is in state 0 and back
 * to returnState after; it keeps the last of states 0xe..0x10 as
 * returnState. */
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

/* On a fresh key press with B not held (and no touch, InputLock_IsSet):
 * from states[0] 0 / states[1] 0 it requests cursor state 0 and plays sound
 * 3; from states[0] 5 (unless states[1] is 0xb or 0xc) cursor state 0xe and
 * sound 3. states[1] 8 requests cursor state 9 at once. */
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

/* Allocates the cursor: state machine in state 0xff, a one-frame sprite
 * with a drop shadow, mode 1, no direction and no return state. */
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

/* Frees the cursor's state machine, its sprite and the cursor. */
void Cursor_Destroy(void) {
    if (sCursor == 0)
        return;
    MenuState_Free(sCursor->state);
    Sprite_Destroy(sCursor->sprite);
    MenuMem_Free(sCursor);
    sCursor = 0;
}

/* Reads the d-pad into dirPressed with key repeat (the press frame, then
 * every 10 frames from frame 20) and a fresh A or START press into confirm,
 * ticks the cursor state, and runs the cursor (Cursor_UpdateState) unless
 * it is in state 0xff; a confirm also flips gCursorConfirmToggle and
 * replaces this frame's touch sample with a touch on the current item
 * (Cursor_TouchItem). */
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

/* Places the cursor sprite over the current item at the mode's offset
 * (Cursor_GetModeOffset), easing it back from the last move's nudge over the
 * first four frames of the state. Not in state 0xff or mode 2, and outside
 * mode 5 only while MessageWindow_IsOpen allows it. */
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

/* The cursor's state machine. */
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
