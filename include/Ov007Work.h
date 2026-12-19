#ifndef OV007_WORK_H
#define OV007_WORK_H

#include "types.h"

/* Reconstructed names and layout, not an original class identity.
 *
 * ov007's work block: Work_Create allocates it,
 * MenuMem_Alloc(gWorkHeapName, 0x188), gWorkHeapName being
 * the heap-name string "global data", and stores it in
 * gMenuWork; Work_Destroy frees it with MenuMem_Free.
 * Each field below was named by the files that use it; where they agreed on
 * a name but not a type, the typed pointer is the one kept. Words no file
 * names stay padding. */
/* How many of each the menu builds (Work_CreateDisplay, Work_CreateItemViews,
 * Work_CreateTextures). */
#define MENU_ITEM_VIEW_COUNT 24  /* the touchable buttons */
#define MENU_ITEM_NODE_COUNT 9   /* the OAM-drawn items */
#define MENU_LAYER_SLOT_COUNT 8  /* one per BG layer */
#define MENU_TEXTURE_COUNT 11
/* Ov007Work::textures, the entries whose users name them (ItemView_Create,
 * the picker scene, MessageWindow_Create). */
#define MENU_TEXTURE_PICKER_BUTTONS   1
#define MENU_TEXTURE_FILE_SELECT      2 /* replaced by the language's own file */
#define MENU_TEXTURE_PICKER_BOARD     3
#define MENU_TEXTURE_PICKER_TRACE     4
#define MENU_TEXTURE_TITLE_BUTTONS    6 /* replaced by the language's own file */
#define MENU_TEXTURE_OK_LOCALIZED     7
#define MENU_TEXTURE_SETTINGS_BUTTONS 8
#define MENU_TEXTURE_MESSAGE_WINDOW   10 /* the last */
#define MENU_NUM_SCREEN_SPRITES 3 /* full-screen quads of the figure scene */
#define MENU_NUM_FIGURES 2        /* the two figures (Ov007Work::figure, altFigure) */
#define MENU_PALETTE_BUF_COUNT 3  /* Ov007Work::paletteBufs */
#define MENU_CHAR_COUNT 4         /* Work_CreateDisplay's character, palette and sprite bank records */
#define MENU_PALETTE_COUNT 6
#define MENU_SPRITE_BANK_COUNT 6

/* The display palettes that hold the file select's four backdrop themes, and the
 * OBJ palette row each theme uses (LayerSlot_LoadThemePalette). */
#define THEME_A_BG_PALETTE 2
#define THEME_B_BG_PALETTE 3
#define THEME_C_BG_PALETTE 4
#define THEME_D_BG_PALETTE 5
#define THEME_A_OBJ_ROW 0xc
#define THEME_B_OBJ_ROW 0xd
#define THEME_C_OBJ_ROW 0xe
#define THEME_D_OBJ_ROW 0xf
#define THEME_PALETTE_COLORS 208 /* colours Palette_Load copies for a theme palette: 13 rows of 16 */

/* The camera framings Camera_ApplyPreset applies (CAMERA_PRESET_OPENING is the
 * fourth): one per 3D scene, and the figure's own framing. */
#define CAMERA_PRESET_FIGURE        1 /* the title face, and the short opening */
#define CAMERA_PRESET_PICKER        2
#define CAMERA_PRESET_MESH_BACKDROP 3

/* The menu converts degrees to its 16-bit angles as FX_DivS32(degrees << 16,
 * DEGREES_PER_TURN), which truncates where DEG() rounds. */
#define DEGREES_PER_TURN 360

/* The toon palettes (Menu_FadeToonPalette, Ov007Work::paletteState): the file
 * select's four backdrop themes, which LayerSlot_LoadThemePalette follows. */
#define TOON_PALETTE_THEME_A 4
#define TOON_PALETTE_THEME_B 5
#define TOON_PALETTE_THEME_C 6
#define TOON_PALETTE_THEME_D 7

/* The screen sets Menu_LoadScreenSet loads (0 loads nothing). */
#define MENU_SET_TITLE       1
#define MENU_SET_PICKER      2
#define MENU_SET_FILE_SELECT 3

/* The BG layer sets Menu_ShowBgLayerSet shows or hides. */
#define MENU_BGSET_TITLE          0 /* the full layout */
#define MENU_BGSET_HIDE_LAYER_1   1
#define MENU_BGSET_SHOW_LAYER_0   2 /* the picker's */
#define MENU_BGSET_FILE_SELECT    3

/* File-cache slots (FileCache_Get): the BMD holding the menu's textures, and
 * the first of the per-language BMDs (French, then German, Spanish, Italian)
 * that replace textures 2 and 6. */
#define FILE_SLOT_MENU_TEXTURES 0x16
#define FILE_SLOT_FRENCH_TEXTURES 0x20
/* The first of the per-language OBJ character files (Menu_LoadSubObjChars): two
 * per language from French on, one for each of the OBJ character sets. */
#define FILE_SLOT_LANGUAGE_OBJ_CHARS 0x17

/* The OBJ character sets Menu_LoadSubObjChars loads (Ov007Display::characters). */
#define MENU_OBJ_CHARS_TITLE       1
#define MENU_OBJ_CHARS_FILE_SELECT 2

/* The menu's 3D scenes (Menu_SetupScene3D). */
enum MenuScene3D {
    SCENE3D_TITLE_FACE = 0,
    SCENE3D_PICKER = 1,
    SCENE3D_MESH_BACKDROP = 2
};

/* The menu's own language numbering (Ov007Settings::language). */
enum MenuLanguage {
    MENU_LANGUAGE_DEFAULT = 0,
    MENU_LANGUAGE_ENGLISH = 1,
    MENU_LANGUAGE_FRENCH = 2,
    MENU_LANGUAGE_GERMAN = 3,
    MENU_LANGUAGE_SPANISH = 4,
    MENU_LANGUAGE_ITALIAN = 5
};

typedef struct Ov007Work {
    /* Menu_Draw adds one per drawn frame */
    int frameCount; /* 0x000 */
    /* MenuState_Create; Work_Destroy frees them with MenuState_Free */
    struct Ov007MenuState *states[3]; /* 0x004 */
    /* the choice Menu_Choose was last given; Title_UpdateDialog
     * replays it once the state-9 window closes */
    int pendingChoice; /* 0x010 */
    /* Title_Update sets it in main state 7, Title_OnLeaveFaded and
     * Menu_ResetVisit clear it; while it is set Menu_Update
     * returns pendingChoice and Menu_Shutdown fades out to white */
    int choiceReady; /* 0x014 */
    /* Menu_UpdateDisplay starts a display capture (MenuGfx_StartCapture
     * writes DISPCAPCNT) while it is set, and clears it */
    int pendingCapture; /* 0x018 */
    /* Menu_UpdateDisplay hands it to MenuGfx_SetBgMode and clears it */
    int pendingBgMode; /* 0x01c */
    /* Title_UpdateZoom runs mode 1 after a stylus tap, mode 0 after a button */
    int transitionMode; /* 0x020 */
    /* medium confidence: the preset Camera_ApplyPreset last applied */
    int cameraPreset; /* 0x024 */
    /* the 0x3c-byte record Work_CreateSystems allocates */
    struct Ov007Settings *settings; /* 0x028 */
    /* StartMenu takes it from its caller's argument record:
     * dScDSMT_c's command dispatcher DSMT_MenuCallback. Commands 1-3 set
     * the sound mode, 4/5 the backlight, 8-10 erase a save file, 11-16 copy
     * one, 17-19 change or stop the music, 0x14/0x15 read the save files /
     * minigame data, 0x16 erases the files not in use, 0x17 saves the
     * minigame data; it returns 1 when a save read or copy failed */
    int (*callback)(int id); /* 0x02c */
    /* both built by Camera_Create; Camera_Load loads [0] into
     * the hardware projection and computes [1] into its own matrices */
    struct Ov007Camera *cameras[2]; /* 0x030 */
    /* Light_Create(0/1); Light_Load writes them to
     * LIGHT_VECTOR / LIGHT_COLOR */
    struct Ov007Light *lights[2]; /* 0x038 */
    /* Menu_FadeToonPalette requests palette n on it and blends over its stateTicks */
    struct Ov007MenuState *paletteState; /* 0x040 */
    /* Work_CreatePalettes allocates them with PaletteBuf_Create and chains
     * them; Menu_FadeToonPalette blends palettes through them;
     * Work_Destroy releases them with PaletteBuf_Free */
    struct Ov007PaletteBuf *paletteBufs[MENU_PALETTE_BUF_COUNT]; /* 0x044 */
    /* Touch_Create's 0x44-byte touch-panel record, updated by
     * Touch_Update */
    struct Ov007Touch *touch; /* 0x050 */
    struct Ov007Pad *pad;     /* 0x054 */
    /* medium confidence: the tapped slot and its target, -1 = none;
     * FileSelect_UpdateCopy indexes sCopyTargetItemIds[selectedSlot][targetSlot] */
    int selectedSlot; /* 0x058 */
    int targetSlot;   /* 0x05c */
    /* FileSelect_UpdateRecordBoard passes it as MenuText_DrawRecordBoard's `alt`: the
     * record board's second heading is 0x1f62 when it is set, else 0x1f58.
     * FileSelect_ResetSlotChoice zeroes it; no ov007 writer sets it. */
    int recordBoardAlt; /* 0x060 */
    /* bound as tweens[i]->out (Work_CreateSystems) */
    int tweenOut[2];              /* 0x064 */
    struct Ov007Tween *tweens[2]; /* 0x06c: Tween_Create */
    struct Ov007Display *display; /* 0x074: Display_Create's record */
    /* Work_CreateTextures builds them from the BMD textures */
    void *textures[MENU_TEXTURE_COUNT]; /* 0x078 */
    /* Work_CreateDisplay, one per ItemNode_Create */
    struct Ov007ItemNode *itemNodes[MENU_ITEM_NODE_COUNT]; /* 0x0a4 */
    /* Work_CreateDisplay stores LayerSlot_Create(i, ...) for i = 0..7 */
    struct Ov007LayerSlot *layerSlots[MENU_LAYER_SLOT_COUNT]; /* 0x0c8 */
    /* Work_CreateSystems clears it and FigureScene_Create sets it once the
     * model and screen sprites are built; Figure_GetShown picks no
     * figure while it is 0 */
    int modelReady; /* 0x0e8 */
    /* 0 or 1: which of figure / altFigure is shown (Figure_GetShown
     * returns altFigure when it is 1); copied from nextFigureIndex */
    int figureIndex; /* 0x0ec */
    /* seeded by StartMenu from its flags' bit 0, toggled by
     * Title_Enter */
    int nextFigureIndex;      /* 0x0f0 */
    struct Ov007Model *model; /* 0x0f4: FigureScene_Create stores FigureScene_LoadModel's */
    /* Q12; Title_DrawModels scales the model from 1/16 at 0 to 1 at
     * 0x1000; Title_UpdateGrow drives it past 0x1000 */
    int modelGrowth; /* 0x0f8 */
    /* per figureIndex: which of three portrait drawings Portrait_LoadNextDrawing
     * strokes next (it steps 0, 1, 2, 0); seeded by StartMenu */
    u8 strokeStage[MENU_NUM_FIGURES]; /* 0x0fc */
    u8 pad_0fe[2];
    struct Ov007Figure *figure;    /* 0x100: Figure_Create */
    struct Ov007Figure *altFigure; /* 0x104 */
    /* the three full-screen quads FigureScene_Create builds: [0] a
     * corner-colour fill, [1] textured, [2] plain white */
    struct Ov007Sprite *screenSprites[MENU_NUM_SCREEN_SPRITES]; /* 0x108 */
    /* Work_CreateItemViews, one per ItemView_Create */
    struct Ov007ItemView *itemViews[MENU_ITEM_VIEW_COUNT]; /* 0x114 */
    /* medium confidence: NumberSprite_Create builds them; ItemView_DrawNumber
     * draws a number with them */
    struct Ov007Sprite *numberSprites[3]; /* 0x174 */
    /* the id of the item chosen this frame, -1 = none */
    int chosenItemId; /* 0x180 */
    /* Work_Create clears this word after allocating; nothing in
     * ov007 reads it, so it stays unnamed */
    int pad_184; /* 0x184 */
} Ov007Work;

/* The answers of the yes/no window (Choice_Open, Choice_GetResult). */
enum ChoiceResult {
    CHOICE_OPEN = 1, /* the window is open and unanswered */
    CHOICE_YES = 2,
    CHOICE_NO = 3
};

/* MessageWindow_Open's kinds, by the callers that open them. */
#define MSGWIN_NONE                0
#define MSGWIN_FILES_FAILED        1  /* the save-error dialog: a file read failed */
#define MSGWIN_MINIGAMES_FAILED    2  /* ... or the minigame read failed */
#define MSGWIN_EMPTY_FILE          3  /* the picked file is empty */
#define MSGWIN_COPYING             4
#define MSGWIN_COPY_DONE           5
#define MSGWIN_COPY_FAILED_FILE_A  6  /* + target slot */
#define MSGWIN_COPY_FAILED_FILE_B  7
#define MSGWIN_COPY_FAILED_FILE_C  8
#define MSGWIN_COPY_CONFIRM        9  /* yes/no: overwrite the target file */
#define MSGWIN_ERASING             10
#define MSGWIN_ERASE_DONE          11
#define MSGWIN_ERASE_CONFIRM       12 /* yes/no: erase the file */

/* A save-command answer (Ov007Work::callback, FileSelect_UpdateCopy and
 * FileSelect_UpdateErase): 2 means the card failed, and the menu halts. */
enum SaveResult {
    SAVE_OK = 0,
    SAVE_FAILED = 1,
    SAVE_CARD_ERROR = 2
};

/* Ov007BootArgs::status: how the menu scene was entered. */
enum BootStatus {
    BOOT_STATUS_POWER_ON = 0,   /* first run since power-on */
    BOOT_STATUS_SOFT_RESET = 1, /* dScDSMT_c::InitResources after a soft reset */
    BOOT_STATUS_RETURNED = 2    /* the menu ran and was left (CleanupResources) */
};

/* The ids of the touchable buttons (Ov007Item::id of the item views), by
 * what tapping them does (ItemView_HandleTouch). Ids left out have no
 * clear role yet. */
enum MenuButton {
    BUTTON_FILE_SELECT = 0,    /* the title's main button */
    BUTTON_VS = 1,
    BUTTON_MINIGAMES = 2,
    BUTTON_PICKER_SHOW = 3,    /* the title's face buttons */
    BUTTON_PICKER_DRAW = 4,
    BUTTON_PICKER_5 = 5,       /* slides in with the draw buttons, out with the show ones; role unnamed */
    BUTTON_PICKER_EXIT = 6,
    BUTTON_SETTINGS = 7,
    BUTTON_SETTINGS_OK = 8,     /* plays MENU_SOUND_OPTION_DECIDE */
    BUTTON_SOUND_MODE = 9,      /* plays the sound mode sound, as the arrows do */
    BUTTON_SOUND_PREVIOUS = 10, /* the settings' sound option arrows */
    BUTTON_SOUND_NEXT = 11,
    BUTTON_BACKLIGHT_ON = 12,
    BUTTON_BACKLIGHT_OFF = 13,
    BUTTON_FILE_A = 14,        /* B and C follow */
    BUTTON_FILE_B = 15,
    BUTTON_FILE_C = 16,
    BUTTON_RECORDS = 17,
    BUTTON_COPY = 18,
    BUTTON_ERASE = 19,
    BUTTON_BACK = 20,
    BUTTON_FILE_MENU = 21,      /* plays MENU_SOUND_FILEMENU */
    BUTTON_YES = 22,            /* the copy and erase confirmations; sounds as OW_YES / DEL_YES */
    BUTTON_NO = 23
};

/* MenuGfx_SetBgMode values (Ov007Work::pendingBgMode). */
#define MENU_BGMODE_TITLE           1 /* BG0 3D scene, BG1/BG3 menu layers; set at boot and on return to the title */
#define MENU_BGMODE_PICKER_ENTRY    2 /* the picker's background; Title_UpdateZoom sets it */
#define MENU_BGMODE_PICKER_CAPTURE  3 /* BG3 shows the captured frame as a direct-colour bitmap, alpha-blended */
#define MENU_BGMODE_PICKER_BG0_TOP  4 /* BG0 raised to priority 1, BG0/BG3/OBJ shown */
#define MENU_BGMODE_PICKER_LEAVE    5 /* only the visible planes change: BG0, BG3, OBJ */
#define MENU_BGMODE_FILE_SELECT     6 /* Menu_OpenFileSelect: the file select's layers on both screens */

/* Ov007Work::cameraPreset 4: Camera_ApplyPreset's framing for the boot opening
 * (Title_UpdateOpening). */
#define CAMERA_PRESET_OPENING 4

/* The menu model's bone animations (Title_StartModelAnim). */
#define MENU_MODEL_ANIM_IDLE   0
#define MENU_MODEL_ANIM_TAP    1 /* Title_UpdateIdle: the title was left by a stylus tap */
#define MENU_MODEL_ANIM_DIALOG 2
#define MENU_MODEL_ANIM_FADE_FRAMES 8 /* Title_StartModelAnim's cross-fade length for the dialog, settings and tap animations */ /* the save-error dialog and the settings panel */

/* What the menu hands back to its scene (Ov007Work::pendingChoice, returned
 * by Menu_Update once choiceReady is set). dScDSMT_c::Behavior starts the
 * picked save file, the VS entry scene or the minigame menu. */
enum MenuChoice {
    MENU_CHOICE_NONE = 0,
    MENU_CHOICE_FILE_A = 3,         /* start save file A; B and C follow */
    MENU_CHOICE_FILE_B = 4,
    MENU_CHOICE_FILE_C = 5,
    MENU_CHOICE_VS = 6,             /* the scene loads the VS entry scene */
    MENU_CHOICE_MINIGAMES = 7,      /* the scene opens the minigame menu */
    MENU_CHOICE_REPLAY_OPENING = 8, /* the title idled out: replay the opening */
    MENU_CHOICE_FILE_SELECT = 9,    /* the title's main button: open the file select */
    MENU_CHOICE_UNUSED_A = 10,      /* no caller issues 10 or 11; Menu_Shutdown fades them to black */
    MENU_CHOICE_UNUSED_B = 11
};

/* The commands the menu sends its scene through Ov007Work::callback
 * (dScDSMT_c's DSMT_MenuCallback); the answer is 1 when a save access
 * failed. */
enum MenuCommand {
    MENU_CMD_SOUND_OPTION_1 = 1, /* the settings' three sound options */
    MENU_CMD_SOUND_OPTION_2 = 2,
    MENU_CMD_SOUND_OPTION_3 = 3,
    MENU_CMD_BACKLIGHT_ON = 4,
    MENU_CMD_BACKLIGHT_OFF = 5,
    MENU_CMD_ERASE_FILE_A = 8,   /* + slot: erase file A, B or C */
    MENU_CMD_COPY_A_TO_B = 11,   /* 11..16: copy one file over another */
    MENU_CMD_PLAY_TITLE_MUSIC = 17,
    MENU_CMD_PLAY_FILE_SELECT_MUSIC = 18,
    MENU_CMD_STOP_MUSIC = 19,
    MENU_CMD_READ_FILES = 20,
    MENU_CMD_READ_MINIGAME_DATA = 21,
    MENU_CMD_ERASE_UNUSED_FILES = 22,
    MENU_CMD_SAVE_MINIGAME_DATA = 23
};

typedef char Ov007Work_size_must_be_0x188[sizeof(Ov007Work) == 0x188 ? 1 : -1];

/* The work block itself (Work_Create stores it, Work_Destroy
 * frees and clears it). The ROM gives the global no name. */
extern Ov007Work *gMenuWork;

#endif
