#ifndef OV007_MENU_STATE_H
#define OV007_MENU_STATE_H

#include "types.h"

/* Reconstructed layout and name, not recovered class identity. The four
 * controller helpers and their menu callers agree on this 16-byte record. */
typedef struct Ov007MenuState {
    s16 currentState;
    s16 requestedState; /* -1: no pending request */
    s32 stateWork;      /* caller-owned phase/flags, cleared on state entry */
    s16 lastTickState;
    s16 previousState; /* reset seeds initialState - 1 */
    u32 stateTicks;    /* saturates; some effect callers also seed this */
} Ov007MenuState;

/* stateTicks saturates here (MenuState_Update). */
#define STATE_TICKS_MAX 0xffffffffU

/* requestedState when no change is pending. */
#define STATE_NONE (-1)

/* The work block's three state machines (Ov007Work::states). */
enum MenuStateMachine {
    STATES_SCREEN = 0,  /* which screen runs (MenuScreen) */
    STATES_STEP = 1,    /* the current screen's own step (TitleStep, FileSelectStep) */
    STATES_BUTTONS = 2 /* which set of buttons is on screen (ButtonLayout) */
};

/* The screens of states[STATES_SCREEN]: Menu_UpdateScreens runs the enter
 * handler on a screen's first tick, then its update every frame. */
enum MenuScreen {
    SCREEN_TITLE = 0,         /* Title_Enter / Title_Update */
    SCREEN_PICKER_ENTRY = 1,  /* PickerEntry_Update: zooming in on the face */
    SCREEN_PICKER_SHOW = 2,   /* PickerShow_Enter / PickerShow_Update */
    SCREEN_PICKER_DRAW = 3,   /* PickerDraw_Enter / PickerDraw_Update */
    SCREEN_PICKER_EXIT = 4,   /* PickerExit_Enter / PickerExit_Update */
    SCREEN_FILE_SELECT = 5,   /* FileSelect_Enter / FileSelect_Update */
    SCREEN_TITLE_RESTART = 6 /* TitleRestart_Enter / TitleRestart_Update */
};

/* The title screen's steps (states[STATES_STEP] while SCREEN_TITLE runs),
 * one handler each in Title_Update. */
enum TitleStep {
    TITLE_IDLE = 0,          /* Title_UpdateIdle: the buttons wait for a choice */
    TITLE_GROW = 1,          /* Title_UpdateGrow: the figure pops in */
    TITLE_WAIT = 2,          /* Title_UpdateWait: nothing */
    TITLE_GROWTH_EASE = 3,   /* Title_UpdateGrowthEase */
    TITLE_ZOOM = 4,          /* Title_UpdateZoom: leaving for the face screens */
    TITLE_RETURN = 5,        /* Title_UpdateReturn: fading back in */
    TITLE_LEAVE = 6,         /* Title_UpdateLeave: fading out on a choice */
    TITLE_CHOICE_READY = 7,  /* the choice goes back to the scene */
    TITLE_SETTINGS = 8,      /* Title_UpdateSettings: the settings panel */
    TITLE_DIALOG = 9,        /* Title_UpdateDialog: the save-error dialog */
    TITLE_SHORT_OPENING = 10, /* Title_UpdateShortOpening: the title call, after the opening or a soft reset */
    TITLE_OPENING = 11      /* Title_UpdateOpening: the boot opening */
};

/* The picker entry's steps (states[STATES_STEP] while SCREEN_PICKER_ENTRY runs). */
enum PickerEntryStep {
    PICKER_ENTRY_CAPTURE = 0, /* captures the title's frame */
    PICKER_ENTRY_LOAD = 1,    /* loads the picker's screen set */
    PICKER_ENTRY_RUN = 2      /* builds the picker scene and waits for its display */
};

/* The file select's steps (states[STATES_STEP] while SCREEN_FILE_SELECT
 * runs), dispatched by FileSelect_Update. */
enum FileSelectStep {
    FILE_ACTION_BUTTONS = 0, /* FileSelect_ShowActionButtons */
    FILE_SLOTS = 1,          /* FileSelect_ShowFileSlots */
    FILE_RECORDS_WAIT = 2,   /* the record board waits for another slot */
    FILE_RECORDS_PICK = 3,   /* waits for the first slot to show */
    FILE_RECORDS_SHOW = 4,   /* draws the picked file's board and slides it in */
    FILE_RECORDS_SWITCH = 5, /* slides over to another file's board */
    FILE_RECORDS_HIDE = 6,   /* slides the board out */
    FILE_COPY_PICK = 7,      /* FileSelect_UpdateCopy: source, then target */
    FILE_COPY_RUN = 8,       /* copies and shows the outcome */
    FILE_ERASE_PICK = 9,     /* FileSelect_UpdateErase: the slot to erase */
    FILE_ERASE_RUN = 10,     /* erases and shows the outcome */
    FILE_LEAVE = 11,         /* FileSelect_UpdateLeave */
    FILE_CHOICE_READY = 12  /* the choice goes back to the scene */
};

/* Which buttons are on screen (states[STATES_BUTTONS]): every item view
 * picks its own state from it (ItemView_PickItemState). Gaps are values no
 * ov007 code requests by name. */
enum ButtonLayout {
    BUTTONS_HIDDEN = 0,        /* Title_Enter */
    BUTTONS_INITIAL = 1,       /* the machine's initial state (MenuState_Create) */
    BUTTONS_TITLE_LEAVE = 2,   /* Title_UpdateZoom */
    BUTTONS_TITLE = 3,         /* the title's buttons */
    BUTTONS_PICKER_DRAW = 4,   /* PickerDraw_Enter */
    BUTTONS_PICKER_SHOW = 5,   /* PickerShow_Enter */
    BUTTONS_PICKER_6 = 6,      /* no code requests it; its handlers slide the picker buttons and the banner out */
    BUTTONS_PICKER_ENTRY = 7,  /* PickerEntry_Update */
    BUTTONS_FILE_ACTIONS = 8,  /* FileSelect_ShowActionButtons, Menu_OpenFileSelect */
    BUTTONS_FILE_SLOTS = 9,    /* FileSelect_ShowFileSlots */
    BUTTONS_RECORDS_PICK = 10, /* FILE_RECORDS_PICK */
    BUTTONS_RECORDS = 11,      /* FILE_RECORDS_SHOW */
    BUTTONS_COPY = 12,         /* FILE_COPY_PICK */
    BUTTONS_ERASE = 13,        /* FILE_ERASE_PICK */
    BUTTONS_SETTINGS = 14     /* Title_UpdateSettings */
};

typedef char Ov007MenuState_size_must_be_16[sizeof(Ov007MenuState) == 16 ? 1 : -1];

#endif
