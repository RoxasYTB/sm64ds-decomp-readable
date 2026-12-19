#ifndef OV007_WORK_H
#define OV007_WORK_H

#include "base_types.h"

#define MENU_ITEM_VIEW_COUNT 24
#define MENU_ITEM_NODE_COUNT 9
#define MENU_LAYER_SLOT_COUNT 8
#define MENU_TEXTURE_COUNT 11

#define MENU_TEXTURE_PICKER_BUTTONS   1
#define MENU_TEXTURE_FILE_SELECT      2
#define MENU_TEXTURE_PICKER_BOARD     3
#define MENU_TEXTURE_PICKER_TRACE     4
#define MENU_TEXTURE_TITLE_BUTTONS    6
#define MENU_TEXTURE_OK_LOCALIZED     7
#define MENU_TEXTURE_SETTINGS_BUTTONS 8
#define MENU_TEXTURE_MESSAGE_WINDOW   10
#define MENU_NUM_SCREEN_SPRITES 3
#define MENU_NUM_FIGURES 2
#define MENU_PALETTE_BUF_COUNT 3
#define MENU_CHAR_COUNT 4
#define MENU_PALETTE_COUNT 6
#define MENU_SPRITE_BANK_COUNT 6

#define THEME_A_BG_PALETTE 2
#define THEME_B_BG_PALETTE 3
#define THEME_C_BG_PALETTE 4
#define THEME_D_BG_PALETTE 5
#define THEME_A_OBJ_ROW 0xc
#define THEME_B_OBJ_ROW 0xd
#define THEME_C_OBJ_ROW 0xe
#define THEME_D_OBJ_ROW 0xf
#define THEME_PALETTE_COLORS 208

#define CAMERA_PRESET_FIGURE        1
#define CAMERA_PRESET_PICKER        2
#define CAMERA_PRESET_MESH_BACKDROP 3

#define DEGREES_PER_TURN 360

#define TOON_PALETTE_THEME_A 4
#define TOON_PALETTE_THEME_B 5
#define TOON_PALETTE_THEME_C 6
#define TOON_PALETTE_THEME_D 7

#define MENU_SET_TITLE       1
#define MENU_SET_PICKER      2
#define MENU_SET_FILE_SELECT 3

#define MENU_BGSET_TITLE          0
#define MENU_BGSET_HIDE_LAYER_1   1
#define MENU_BGSET_SHOW_LAYER_0   2
#define MENU_BGSET_FILE_SELECT    3

#define FILE_SLOT_MENU_TEXTURES 0x16
#define FILE_SLOT_FRENCH_TEXTURES 0x20

#define FILE_SLOT_LANGUAGE_OBJ_CHARS 0x17

#define MENU_OBJ_CHARS_TITLE       1
#define MENU_OBJ_CHARS_FILE_SELECT 2

enum MenuScene3D {
    SCENE3D_TITLE_FACE = 0,
    SCENE3D_PICKER = 1,
    SCENE3D_MESH_BACKDROP = 2
};

enum MenuLanguage {
    MENU_LANGUAGE_DEFAULT = 0,
    MENU_LANGUAGE_ENGLISH = 1,
    MENU_LANGUAGE_FRENCH = 2,
    MENU_LANGUAGE_GERMAN = 3,
    MENU_LANGUAGE_SPANISH = 4,
    MENU_LANGUAGE_ITALIAN = 5
};

typedef struct Ov007Work {
    int frameCount;
    struct Ov007MenuState *states[3];

    int pending_choice;

    int choice_ready;

    int pending_capture;
    int pending_bg_mode;
    int transition_mode;
    int camera_preset;
    struct Ov007Settings *settings;

    int (*callback)(int id);

    struct Ov007Camera *cameras[2];

    struct Ov007Light *lights[2];
    struct Ov007MenuState *palette_state;

    struct Ov007PaletteBuf *palette_bufs[MENU_PALETTE_BUF_COUNT];

    struct Ov007Touch *touch;
    struct Ov007Pad *pad;

    int selected_slot;
    int target_slot;

    int record_board_alt;
    int tween_out[2];
    struct Ov007Tween *tweens[2];
    struct Ov007Display *display;
    struct Ov007Texture *textures[MENU_TEXTURE_COUNT];
    struct Ov007ItemNode *item_nodes[MENU_ITEM_NODE_COUNT];
    struct Ov007LayerSlot *layer_slots[MENU_LAYER_SLOT_COUNT];

    int model_ready;

    int figure_index;

    int next_figure_index;
    struct Ov007Model *model;

    int model_growth;

    u8 strokeStage[MENU_NUM_FIGURES];
    u8 pad_0fe[2];
    struct Ov007Figure *figure;
    struct Ov007Figure *alt_figure;

    struct Ov007Sprite *screen_sprites[MENU_NUM_SCREEN_SPRITES];
    struct Ov007ItemView *item_views[MENU_ITEM_VIEW_COUNT];

    struct Ov007Sprite *number_sprites[3];
    int chosen_item_id;

    int pad_184;
} Ov007Work;

enum ChoiceResult {
    CHOICE_OPEN = 1,
    CHOICE_YES = 2,
    CHOICE_NO = 3
};

#define MSGWIN_NONE                0
#define MSGWIN_FILES_FAILED        1
#define MSGWIN_MINIGAMES_FAILED    2
#define MSGWIN_EMPTY_FILE          3
#define MSGWIN_COPYING             4
#define MSGWIN_COPY_DONE           5
#define MSGWIN_COPY_FAILED_FILE_A  6
#define MSGWIN_COPY_FAILED_FILE_B  7
#define MSGWIN_COPY_FAILED_FILE_C  8
#define MSGWIN_COPY_CONFIRM        9
#define MSGWIN_ERASING             10
#define MSGWIN_ERASE_DONE          11
#define MSGWIN_ERASE_CONFIRM       12

enum SaveResult {
    SAVE_OK = 0,
    SAVE_FAILED = 1,
    SAVE_CARD_ERROR = 2
};

enum BootStatus {
    BOOT_STATUS_POWER_ON = 0,
    BOOT_STATUS_SOFT_RESET = 1,
    BOOT_STATUS_RETURNED = 2
};

enum MenuButton {
    BUTTON_FILE_SELECT = 0,
    BUTTON_VS = 1,
    BUTTON_MINIGAMES = 2,
    BUTTON_PICKER_SHOW = 3,
    BUTTON_PICKER_DRAW = 4,
    BUTTON_PICKER_5 = 5,
    BUTTON_PICKER_EXIT = 6,
    BUTTON_SETTINGS = 7,
    BUTTON_SETTINGS_OK = 8,
    BUTTON_SOUND_MODE = 9,
    BUTTON_SOUND_PREVIOUS = 10,
    BUTTON_SOUND_NEXT = 11,
    BUTTON_BACKLIGHT_ON = 12,
    BUTTON_BACKLIGHT_OFF = 13,
    BUTTON_FILE_A = 14,
    BUTTON_FILE_B = 15,
    BUTTON_FILE_C = 16,
    BUTTON_RECORDS = 17,
    BUTTON_COPY = 18,
    BUTTON_ERASE = 19,
    BUTTON_BACK = 20,
    BUTTON_FILE_MENU = 21,
    BUTTON_YES = 22,
    BUTTON_NO = 23
};

#define MENU_BGMODE_TITLE           1
#define MENU_BGMODE_PICKER_ENTRY    2
#define MENU_BGMODE_PICKER_CAPTURE  3
#define MENU_BGMODE_PICKER_BG0_TOP  4
#define MENU_BGMODE_PICKER_LEAVE    5
#define MENU_BGMODE_FILE_SELECT     6

#define CAMERA_PRESET_OPENING 4

#define MENU_MODEL_ANIM_IDLE   0
#define MENU_MODEL_ANIM_TAP    1
#define MENU_MODEL_ANIM_DIALOG 2
#define MENU_MODEL_ANIM_FADE_FRAMES 8

enum MenuChoice {
    MENU_CHOICE_NONE = 0,
    MENU_CHOICE_FILE_A = 3,
    MENU_CHOICE_FILE_B = 4,
    MENU_CHOICE_FILE_C = 5,
    MENU_CHOICE_VS = 6,
    MENU_CHOICE_MINIGAMES = 7,
    MENU_CHOICE_REPLAY_OPENING = 8,
    MENU_CHOICE_FILE_SELECT = 9,
    MENU_CHOICE_UNUSED_A = 10,
    MENU_CHOICE_UNUSED_B = 11
};

enum MenuCommand {
    MENU_CMD_SOUND_OPTION_1 = 1,
    MENU_CMD_SOUND_OPTION_2 = 2,
    MENU_CMD_SOUND_OPTION_3 = 3,
    MENU_CMD_BACKLIGHT_ON = 4,
    MENU_CMD_BACKLIGHT_OFF = 5,
    MENU_CMD_ERASE_FILE_A = 8,
    MENU_CMD_COPY_A_TO_B = 11,
    MENU_CMD_PLAY_TITLE_MUSIC = 17,
    MENU_CMD_PLAY_FILE_SELECT_MUSIC = 18,
    MENU_CMD_STOP_MUSIC = 19,
    MENU_CMD_READ_FILES = 20,
    MENU_CMD_READ_MINIGAME_DATA = 21,
    MENU_CMD_ERASE_UNUSED_FILES = 22,
    MENU_CMD_SAVE_MINIGAME_DATA = 23
};

typedef char Ov007WorkSizeMustBe0x188[sizeof(Ov007Work) == 0x188 ? 1 : -1];

extern Ov007Work *g_menu_work;

#endif
