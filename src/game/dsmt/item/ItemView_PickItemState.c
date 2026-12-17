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
                if (kind == 0) {
                    nextState = ITEM_SLIDE_IN;
                } else if (kind == 7) {
                    nextState = ITEM_SLIDE_OUT;
                } else if (kind == 6) {
                    nextState = ITEM_FADE_IN;
                }
            } else if ((kind == 0) || (kind == 6)) {
                nextState = ITEM_SHOWN;
            } else {
                nextState = ITEM_HIDDEN;
            }
        }
        break;

    case BUTTONS_TITLE:
        if (entering) {
            if (kind == 0) {
                nextState = ITEM_SLIDE_IN;
            } else if (kind == 6) {
                item->fade = 0;
                nextState = ITEM_FADE_IN;
            } else if (kind == 7) {
                nextState = ITEM_SLIDE_OUT;
            }
        }
        break;

    case BUTTONS_TITLE_LEAVE:
        if (entering) {
            if ((kind == 0) || (kind == 6)) {
                nextState = ITEM_SLIDE_OUT;
            }
        }
        break;

    case BUTTONS_PICKER_ENTRY:
        if (entering) {
            if (kind == 2) {
                int mode = gMenuWork->transitionMode;
                if (((mode == 1) && (id == BUTTON_PICKER_DRAW)) || ((mode == 0) && ((id == BUTTON_PICKER_SHOW) || (id == 5)))) {
                    nextState = ITEM_SLIDE_IN;
                }
                if (id == BUTTON_PICKER_EXIT) {
                    int nextFigure = work->nextFigureIndex;
                    nextState = ITEM_SLIDE_IN;
                    if (nextFigure == 1) {
                        view->sprite->texS = 0;
                    } else {
                        view->sprite->texS = 40;
                    }
                }
            }
        }
        break;

    case 4:
        if (entering) {
            if (id == BUTTON_PICKER_SHOW) {
                nextState = ITEM_SHOWN;
            } else if (id == 5) {
                nextState = ITEM_SLIDE_IN;
            }
        }
        break;

    case BUTTONS_PICKER_SHOW:
        if (entering) {
            if (id == BUTTON_PICKER_DRAW) {
                nextState = ITEM_SHOWN;
            } else if (id == 5) {
                nextState = ITEM_SLIDE_OUT;
            }
        }
        break;

    case 6:
        if (entering) {
            if (kind == 2) {
                nextState = ITEM_SLIDE_OUT;
            }
        }
        break;

    case BUTTONS_SETTINGS:
        if (entering) {
            if (kind == 0) {
                nextState = ITEM_SLIDE_OUT;
            } else if (kind == 7) {
                nextState = ITEM_SLIDE_IN;
            }
        }
        break;

    case BUTTONS_FILE_ACTIONS:
        if (entering) {
            int previousStep = gMenuWork->states[STATES_STEP]->previousState;
            if (previousStep < 0) {
                if (kind == 3) {
                    nextState = ITEM_SHOWN;
                } else {
                    nextState = ITEM_HIDDEN;
                }
            } else if (kind == 3) {
                nextState = (id != 0x15) ? (5) : (3);
            } else if (kind == 4) {
                nextState = ITEM_SLIDE_OUT;
            }
        }
        break;

    case BUTTONS_FILE_SLOTS:
        if (entering) {
            if (((u32)(id - BUTTON_FILE_A)) <= 2) {
                nextState = ITEM_FADE_OUT;
            } else if (id == 0x15) {
                nextState = ITEM_SLIDE_OUT;
            }
        } else if (buttonTicks == 1) {
            if (kind == 4) {
                int previousButtons = buttons->previousState;
                if (previousButtons == 8) {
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
            if (kind == 4) {
                nextState = ITEM_SLIDE_OUT;
            } else if (((u32)(id - BUTTON_FILE_A)) <= 2) {
                nextState = ITEM_FADE_IN;
            }
        }
        break;

    case BUTTONS_RECORDS:
        if (entering) {
            if (((u32)(id - BUTTON_FILE_A)) <= 2) {
                nextState = ITEM_FADE_OUT;
            }
        }
        break;
    }

    return nextState;
}
