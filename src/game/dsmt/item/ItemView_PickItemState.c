#include "types.h"
#include "Ov007MenuState.h"
#include "Ov007Sprite.h"
#include "Ov007Work.h"
#include "Ov007Item.h"

typedef char Ov007Work_transitionMode_must_be_at_0x20[(int)&((Ov007Work *)0)->transitionMode == 0x20
                                                          ? 1
                                                          : -1];

/* Load-bearing: reading view->item in place instead of through this inline
 * costs 19 mismatches at 2004/b56. */
#define PICKER_TEX_S_OFFSET 40 /* the exit button's texture offset on the picker, unless the next figure is 1 */

inline Ov007Item *view_item(Ov007ItemView *view) {
    return view->item;
}

/* The state a button asks for this frame: on the first frame of a new button
 * layout (and the second, for the file buttons), by the button's layout kind
 * and id; otherwise it keeps its request. */
int ItemView_PickItemState(Ov007ItemView *view) {
    Ov007Work *work = gMenuWork;
    Ov007MenuState *buttons = gMenuWork->states[STATES_BUTTONS];
    int buttonTicks = buttons->stateTicks;
    Ov007Item *item = view_item(view);
    int layout = buttons->currentState;
    Ov007ItemLayout *itemLayout = item->layout;
    int entering = buttonTicks == 0;
    Ov007MenuState *itemState = item->state;
    int kind = itemLayout->kind;
    int id = item->id;
    int nextState = itemState->requestedState;
    switch (layout) {
    case BUTTONS_HIDDEN:
        if (entering) {
            nextState = ITEM_HIDDEN;
        }
        break;

    case BUTTONS_INITIAL:
        if (entering) {
            int previous = buttons->previousState;
            if (previous == BUTTONS_SETTINGS) {
                if (kind == ITEM_VIEW_KIND_TITLE) {
                    nextState = ITEM_SLIDE_IN;
                } else if (kind == ITEM_VIEW_KIND_SETTINGS) {
                    nextState = ITEM_SLIDE_OUT;
                } else if (kind == ITEM_VIEW_KIND_TITLE_FADE) {
                    nextState = ITEM_FADE_IN;
                }
            } else if ((kind == ITEM_VIEW_KIND_TITLE) || (kind == ITEM_VIEW_KIND_TITLE_FADE)) {
                nextState = ITEM_SHOWN;
            } else {
                nextState = ITEM_HIDDEN;
            }
        }
        break;

    case BUTTONS_TITLE:
        if (entering) {
            if (kind == ITEM_VIEW_KIND_TITLE) {
                nextState = ITEM_SLIDE_IN;
            } else if (kind == ITEM_VIEW_KIND_TITLE_FADE) {
                item->fade = 0;
                nextState = ITEM_FADE_IN;
            } else if (kind == ITEM_VIEW_KIND_SETTINGS) {
                nextState = ITEM_SLIDE_OUT;
            }
        }
        break;

    case BUTTONS_TITLE_LEAVE:
        if (entering) {
            if ((kind == ITEM_VIEW_KIND_TITLE) || (kind == ITEM_VIEW_KIND_TITLE_FADE)) {
                nextState = ITEM_SLIDE_OUT;
            }
        }
        break;

    case BUTTONS_PICKER_ENTRY:
        if (entering) {
            if (kind == ITEM_VIEW_KIND_PICKER) {
                int mode = gMenuWork->transitionMode;
                if (((mode == 1) && (id == BUTTON_PICKER_DRAW)) || ((mode == 0) && ((id == BUTTON_PICKER_SHOW) || (id == BUTTON_PICKER_5)))) {
                    nextState = ITEM_SLIDE_IN;
                }
                if (id == BUTTON_PICKER_EXIT) {
                    int nextFigure = work->nextFigureIndex;
                    nextState = ITEM_SLIDE_IN;
                    if (nextFigure == 1) {
                        view->sprite->texS = 0;
                    } else {
                        view->sprite->texS = PICKER_TEX_S_OFFSET;
                    }
                }
            }
        }
        break;

    case BUTTONS_PICKER_DRAW:
        if (entering) {
            if (id == BUTTON_PICKER_SHOW) {
                nextState = ITEM_SHOWN;
            } else if (id == BUTTON_PICKER_5) {
                nextState = ITEM_SLIDE_IN;
            }
        }
        break;

    case BUTTONS_PICKER_SHOW:
        if (entering) {
            if (id == BUTTON_PICKER_DRAW) {
                nextState = ITEM_SHOWN;
            } else if (id == BUTTON_PICKER_5) {
                nextState = ITEM_SLIDE_OUT;
            }
        }
        break;

    case BUTTONS_PICKER_6:
        if (entering) {
            if (kind == ITEM_VIEW_KIND_PICKER) {
                nextState = ITEM_SLIDE_OUT;
            }
        }
        break;

    case BUTTONS_SETTINGS:
        if (entering) {
            if (kind == ITEM_VIEW_KIND_TITLE) {
                nextState = ITEM_SLIDE_OUT;
            } else if (kind == ITEM_VIEW_KIND_SETTINGS) {
                nextState = ITEM_SLIDE_IN;
            }
        }
        break;

    case BUTTONS_FILE_ACTIONS:
        if (entering) {
            int previousStep = gMenuWork->states[STATES_STEP]->previousState;
            if (previousStep < 0) {
                if (kind == ITEM_VIEW_KIND_FILE_ACTION) {
                    nextState = ITEM_SHOWN;
                } else {
                    nextState = ITEM_HIDDEN;
                }
            } else if (kind == ITEM_VIEW_KIND_FILE_ACTION) {
                nextState = (id != BUTTON_FILE_MENU) ? (ITEM_FADE_IN) : (ITEM_SLIDE_IN);
            } else if (kind == ITEM_VIEW_KIND_FILE_PAGE) {
                nextState = ITEM_SLIDE_OUT;
            }
        }
        break;

    case BUTTONS_FILE_SLOTS:
        if (entering) {
            if (((u32)(id - BUTTON_FILE_A)) <= BUTTON_FILE_C - BUTTON_FILE_A) {
                nextState = ITEM_FADE_OUT;
            } else if (id == BUTTON_FILE_MENU) {
                nextState = ITEM_SLIDE_OUT;
            }
        } else if (buttonTicks == 1) {
            if (kind == ITEM_VIEW_KIND_FILE_PAGE) {
                int previousButtons = buttons->previousState;
                if (previousButtons == BUTTONS_FILE_ACTIONS) {
                    nextState = ITEM_SLIDE_IN;
                } else {
                    item->fade = 0;
                    nextState = ITEM_FADE_IN;
                }
            }
        }
        break;

    case BUTTONS_RECORDS_PICK:

    case BUTTONS_COPY:

    case BUTTONS_ERASE:
        if (entering) {
            if (kind == ITEM_VIEW_KIND_FILE_PAGE) {
                nextState = ITEM_SLIDE_OUT;
            } else if (((u32)(id - BUTTON_FILE_A)) <= BUTTON_FILE_C - BUTTON_FILE_A) {
                nextState = ITEM_FADE_IN;
            }
        }
        break;

    case BUTTONS_RECORDS:
        if (entering) {
            if (((u32)(id - BUTTON_FILE_A)) <= BUTTON_FILE_C - BUTTON_FILE_A) {
                nextState = ITEM_FADE_OUT;
            }
        }
        break;
    }

    return nextState;
}
