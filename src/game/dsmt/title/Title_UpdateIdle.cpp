//cpp
#include "types.h"
#include "Ov007MenuState.h"
#include "Ov007Touch.h"
#include "Ov007Work.h"
#include "Ov007Item.h"
#include "Ov007Model.h"
#include "Ov007Pad.h"
#include "nitro/pad/pad.h"
#include "nitro/fx/fx_cp.h"

extern "C" void Title_StartModelAnim(int anim, int startFrame, int fadeFrames);
extern int InputLock_IsSet(int index);
extern "C" void Menu_Choose(int choice);

/* TITLE_IDLE: the title waits for a choice. Every 70 frames one of the four
 * buttons wiggles in turn; a fresh stylus tap (transitionMode 1, with the
 * figure's tap animation) or B (transitionMode 0) zooms in on the face. If
 * nothing happens before the figure's idle animation runs out, the menu
 * replays its opening. */
#define TITLE_IDLE_WIGGLE_FIRST_TICK 40 /* the buttons start wiggling in turn this many ticks into the idle... */
#define TITLE_IDLE_WIGGLE_CYCLE 340     /* ...and the round repeats every this many */
#define TITLE_IDLE_WIGGLE_VS_PHASE 70   /* ticks into the round at which each wiggles (the banner at 0) */
#define TITLE_IDLE_WIGGLE_FILE_SELECT_PHASE 140
#define TITLE_IDLE_WIGGLE_MINIGAMES_PHASE 210
#define TITLE_WIGGLE_FRAMES 60

extern "C" void Title_UpdateIdle(void) {
    Ov007Model *model = gMenuWork->model;
    Ov007MenuState *step = gMenuWork->states[STATES_STEP];
    int previousStep = step->previousState;
    int ticks = step->stateTicks;
    int leave = 0;

    if (previousStep == TITLE_SETTINGS && ticks == 0) {
        int anim;
        gMenuWork->states[STATES_BUTTONS]->requestedState = BUTTONS_TITLE;
        anim = (gMenuWork->figureIndex == 1) ? 0x3d : 0x14;
        Title_StartModelAnim(MENU_MODEL_ANIM_IDLE, anim, MENU_MODEL_ANIM_FADE_FRAMES);
    }

    if (ticks >= TITLE_IDLE_WIGGLE_FIRST_TICK) {
        int phase = FX_ModS32(ticks - TITLE_IDLE_WIGGLE_FIRST_TICK, TITLE_IDLE_WIGGLE_CYCLE);
        Ov007Item *item;
        switch (phase) {
        case 0:
            item = gMenuWork->itemNodes[ITEM_NODE_BANNER]->item;
            item->wiggleFrames = TITLE_WIGGLE_FRAMES;
            item->wiggleTimer = item->wiggleFrames;
            break;
        case TITLE_IDLE_WIGGLE_VS_PHASE:
            item = gMenuWork->itemViews[BUTTON_VS]->item;
            item->wiggleFrames = TITLE_WIGGLE_FRAMES;
            item->wiggleTimer = item->wiggleFrames;
            break;
        case TITLE_IDLE_WIGGLE_FILE_SELECT_PHASE:
            item = gMenuWork->itemViews[BUTTON_FILE_SELECT]->item;
            item->wiggleFrames = TITLE_WIGGLE_FRAMES;
            item->wiggleTimer = item->wiggleFrames;
            break;
        case TITLE_IDLE_WIGGLE_MINIGAMES_PHASE:
            item = gMenuWork->itemViews[BUTTON_MINIGAMES]->item;
            item->wiggleFrames = TITLE_WIGGLE_FRAMES;
            item->wiggleTimer = item->wiggleFrames;
            break;
        }
    }

    if (gMenuWork->itemViews[BUTTON_SETTINGS]->item->fade == FX32_CONST(1.0) && InputLock_IsSet(0) == 0) {
        Ov007Touch *touch = gMenuWork->touch;
        if (touch->cur.touch != 0 && touch->prev.touch == 0 && touch->releasedFrames >= 1) {
            leave = 1;
            gMenuWork->transitionMode = 1;
            Title_StartModelAnim(MENU_MODEL_ANIM_TAP, 0, MENU_MODEL_ANIM_FADE_FRAMES);
        } else {
            Ov007Pad *pad = gMenuWork->pad;
            if (pad->keys & PAD_BUTTON_B) {
                if (!(pad->prevKeys & PAD_BUTTON_B)) {
                    gMenuWork->transitionMode = 0;
                    leave = 1;
                }
            }
        }
    }

    if (leave != 0) {
        gMenuWork->states[STATES_STEP]->requestedState = TITLE_ZOOM;
        return;
    }

    {
        Ov007AnimPlayer *anim = model->boneAnim;
        if (anim->anim == -1)
            return;
        if (anim->frame != anim->frameCount - 0x22)
            return;
        Menu_Choose(MENU_CHOICE_REPLAY_OPENING);
    }
}
