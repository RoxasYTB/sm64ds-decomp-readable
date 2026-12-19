#ifndef OV007_MENU_STATE_H
#define OV007_MENU_STATE_H

#include "base_types.h"

typedef struct Ov007MenuState {
    s16 current_state;
    s16 requested_state;
    s32 state_work;
    s16 last_tick_state;
    s16 previous_state;
    u32 state_ticks;
#ifdef __cplusplus
    static Ov007MenuState* create(int initial_state);
    void init(int initial_state);
#endif
} Ov007MenuState;

#define STATE_TICKS_MAX 0xffffffffU

#define STATE_NONE (-1)

enum MenuStateMachine {
    STATES_SCREEN = 0,
    STATES_STEP = 1,
    STATES_BUTTONS = 2
};

enum MenuScreen {
    SCREEN_TITLE = 0,
    SCREEN_PICKER_ENTRY = 1,
    SCREEN_PICKER_SHOW = 2,
    SCREEN_PICKER_DRAW = 3,
    SCREEN_PICKER_EXIT = 4,
    SCREEN_FILE_SELECT = 5,
    SCREEN_TITLE_RESTART = 6
};

enum TitleStep {
    TITLE_IDLE = 0,
    TITLE_GROW = 1,
    TITLE_WAIT = 2,
    TITLE_GROWTH_EASE = 3,
    TITLE_ZOOM = 4,
    TITLE_RETURN = 5,
    TITLE_LEAVE = 6,
    TITLE_CHOICE_READY = 7,
    TITLE_SETTINGS = 8,
    TITLE_DIALOG = 9,
    TITLE_SHORT_OPENING = 10,
    TITLE_OPENING = 11
};

enum PickerEntryStep {
    PICKER_ENTRY_CAPTURE = 0,
    PICKER_ENTRY_LOAD = 1,
    PICKER_ENTRY_RUN = 2
};

enum FileSelectStep {
    FILE_ACTION_BUTTONS = 0,
    FILE_SLOTS = 1,
    FILE_RECORDS_WAIT = 2,
    FILE_RECORDS_PICK = 3,
    FILE_RECORDS_SHOW = 4,
    FILE_RECORDS_SWITCH = 5,
    FILE_RECORDS_HIDE = 6,
    FILE_COPY_PICK = 7,
    FILE_COPY_RUN = 8,
    FILE_ERASE_PICK = 9,
    FILE_ERASE_RUN = 10,
    FILE_LEAVE = 11,
    FILE_CHOICE_READY = 12
};

enum ButtonLayout {
    BUTTONS_HIDDEN = 0,
    BUTTONS_INITIAL = 1,
    BUTTONS_TITLE_LEAVE = 2,
    BUTTONS_TITLE = 3,
    BUTTONS_PICKER_DRAW = 4,
    BUTTONS_PICKER_SHOW = 5,
    BUTTONS_PICKER_6 = 6,
    BUTTONS_PICKER_ENTRY = 7,
    BUTTONS_FILE_ACTIONS = 8,
    BUTTONS_FILE_SLOTS = 9,
    BUTTONS_RECORDS_PICK = 10,
    BUTTONS_RECORDS = 11,
    BUTTONS_COPY = 12,
    BUTTONS_ERASE = 13,
    BUTTONS_SETTINGS = 14
};

typedef char Ov007MenuStateSizeMustBe16[sizeof(Ov007MenuState) == 16 ? 1 : -1];

#endif
