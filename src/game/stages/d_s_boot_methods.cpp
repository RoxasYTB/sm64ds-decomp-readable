//cpp
/* leftovers:
 * - Source order stays highest address first.
 * - UpdateButtonPalettes is a coined name. It is a
 *   dScBoot_c method: Behavior is its only caller, and the body reads
 *   mSelectedButton and mButtonFlashTimer.
 * - The destructor pair and dScBoot_c_classInit live in src/game/stages/d_s_boot.cpp.
 *
 * dScBoot_c, the title screen. fBase_c, dBase_c, dScene_c, then this
 * leaf. The file holds the button redraw, Behavior
 * and InitResources.
 */
/* Runtime asset handles resolved through the overlay 0 file table. */
enum dScBoot_c_AssetId { ASSET_D_2D_FRAMEWORK_INITIALIZE_NSC_BIN = 0x022d };

#include "dScBoot_c.h"
#include "ProfileId.h"
#include "nitro/os/ownerInfo.h"
#include "nitro/hw/registers.h"
#include "nitro/gx/gx_bgcnt.h"
#include "nitro/gx/gx.h"
#include "nitro/gx/gx_vramcnt.h"
#include "nitro/gx/gx_load.h"
#include "GX.h"
#include "AsyncJob.h"

#include "dCamera_c.h"
#include "Sound.h"
#include "Message.h"
#include "SaveData.h"
#include "dFdColor_c.h"
#include "decl_common.h"
#include "MessageBank.h"
#include "PlayerInput.h"
#include "private/controller_input.h"
#include "nitro/pad/pad.h"
#include "sound_data.h"
#include "Link.h"

/* The two confirm buttons on the sub screen's BG1 map. */
#define BOOT_NUM_BUTTONS        2
#define BOOT_BUTTONS_ROW        19
#define BOOT_BUTTON_WIDTH_TILES 16
#define BOOT_SCR_ROW_ENTRIES    32 /* entries per row of a screen map */
#define BOOT_SCR_TILE_MASK      0x3ff
#define BOOT_PLTT_NORMAL        0x1000 /* palette bank 1 */
#define BOOT_PLTT_HIGHLIGHT     0x2000 /* bank 2 */

/* The erase prompt's two buttons on the touch screen, and its timings. */
#define BOOT_LEFT_BUTTON_X       40
#define BOOT_RIGHT_BUTTON_X      136
#define BOOT_BUTTON_WIDTH        80
#define BOOT_BUTTON_Y            152
#define BOOT_BUTTON_HEIGHT       32
#define BOOT_BUTTON_FLASH_FRAMES 16
#define BOOT_INPUT_LOCK_FRAMES   32
#define BOOT_ERASE_FRAMES        120 /* erased at the half, "erased" from then */
#define BOOT_FADE_FRAMES         60

/* The archive files this unit loads, named after their ROM file names. An id
 * is the archive (ar0 0x8000, en1 0x8400, c2d 0x9800, ar1 0x9c00, then one archive per
 * language from 0xa000: English, French, German, Italian, Spanish) plus the
 * file index inside it. */
enum BootFileId {
    FILE_D_2D_FRAMEWORK_SAVE_NSC_BIN = 0x9803,
    FILE_D_2D_TOUCH_SELECT_4BIT_NCL_BIN = 0x9807,
    FILE_D_2D_TOUCH_SELECT_4BIT_E_NCG_BIN = 0xa00d,
    FILE_D_2D_TOUCH_SELECT_4BIT_F_NCG_BIN = 0xa40d,
    FILE_D_2D_TOUCH_SELECT_4BIT_G_NCG_BIN = 0xa80d,
    FILE_D_2D_TOUCH_SELECT_4BIT_I_NCG_BIN = 0xac0d,
    FILE_D_2D_TOUCH_SELECT_4BIT_S_NCG_BIN = 0xb00d,
};

extern "C" {
extern dFdBrightness_c *gSceneFader;
/* Whether the boot job InitResources starts has finished. d_s_boot's own
   .bss; only InitResources and Behavior read it. */
extern u8 sBootJobDone;
extern PadData gPadData[];
extern int gFrameStep;
extern u8 gSubScreenLayers;
extern u8 gMainScreenLayers;
extern dFdColor_c gSceneColorFader;

u32 LoadCompressedFileAt(int fileID, void *target);
void *LoadFile(int handle);

void DecompressLZ16(const void *src, void *dst);
}

/* These names describe the observed transitions; original state names are unknown. */
enum BootMenuState {
    STATE_BOOT_WAIT = 0,
    STATE_CONFIRM_ERASE = 1,
    STATE_OPEN_FINAL_CONFIRM = 2,
    STATE_FINAL_CONFIRM = 3,
    STATE_BEGIN_ERASE = 4,
    STATE_ERASING = 5,
    STATE_CANCEL_ERASE = 6,
    STATE_POST_ERASE_WAIT = 7
};

/* dScBoot_c::InitResources -- vtable slot 0.
 *
 * The very first thing the game draws. It hands the four VRAM banks to
 * BG/OBJ on both screens, brings up a text-mode main BG and three sub BGs,
 * decompresses the same tile set into both screens' character
 * memory with the palette, starts the boot countdown at 0x3c
 * frames, and starts the background job AsyncJob_Start(RunBootJob, ...).
 * Its return value, 1 when the job already ran synchronously, seeds
 * sBootJobDone; Behavior polls AsyncJob_IsDone until the job has finished and
 * then loads the message text.
 *
 * The register writes use include/nitro/hw/registers.h's names (DISPCNT,
 * POWCNT1 and the BGnCNT of both engines); the read-modify-write masks are
 * the ROM's own.
 */
s32 dScBoot_c::InitResources() {
    GX::DisableAllBanks();
    GX_SetBankForBG(GX_VRAM_BG_128_A);
    GX_SetBankForOBJ(GX_VRAM_OBJ_128_B);
    GX_SetBankForSubBG(GX_VRAM_SUB_BG_128_C);
    GX_SetBankForSubOBJ(GX_VRAM_SUB_OBJ_128_D);

    GX_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_2D);
    GXS_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_2D);
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BG0_AS_2D);
    GXS_SetGraphicsMode(GX_BGMODE_0);

    GX_SetBGScrOffset(1);
    GX_SetPower(GX_POWER_ALL);
    GX_DispOn();

    GXS_DispOn();
    G2_SetBG0Priority(1);
    G2_SetBG0Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0xb800,
                     GX_BG_CHARBASE_0x10000, GX_BG_EXTPLTT_01);
    G2_BG0Mosaic(0);
    SetBg0Offset(0, 0);

    DecompressLZ16(&sBootBgChars, G2_GetBG0CharPtr());
    GX_LoadBGPltt(&sBootBgPalette, 0x1c0, 0x40); // bytes 0x1c0-0x1ff of the 0x200-byte BG palette
    DecompressLZ16(&sBootMainBgScreen, G2_GetBG0ScrPtr());

    G2_SetBG3Priority(0);
    G2_SetBG3ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x8800,
                         GX_BG_CHARBASE_0x00000);
    G2_BG3Mosaic(0);
    G2S_SetBG0Priority(0);
    G2S_BG0Mosaic(0);
    G2S_SetBG0Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x0000,
                      GX_BG_CHARBASE_0x18000, GX_BG_EXTPLTT_01);
    SetSubBg0Offset(0, 0);

    G2S_SetBG1Priority(0);
    G2S_BG1Mosaic(0);
    G2S_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x0800,
                      GX_BG_CHARBASE_0x18000, GX_BG_EXTPLTT_01);
    SetSubBg1Offset(0, 0);

    G2S_SetBG2Priority(0);
    G2S_BG2Mosaic(0);
    G2S_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x1800,
                          GX_BG_CHARBASE_0x10000);
    SetSubBg2Offset(0, 0);

    DecompressLZ16(&sBootBgChars, G2S_GetBG2CharPtr());
    GXS_LoadBGPltt(&sBootBgPalette, 0, 2); // palette entry 0 only (2 bytes)
    GXS_LoadBGPltt(&sBootBgPalette, 0x1c0, 0x40); // bytes 0x1c0-0x1ff of the 0x200-byte BG palette
    DecompressLZ16(&sBootSubBgScreen, G2S_GetBG2ScrPtr());

    gMainScreenLayers = DISPLAY_LAYER_BG0;
    gSubScreenLayers = DISPLAY_LAYER_BG2;
    GX_SetVisiblePlane(DISPLAY_LAYER_BG0);
    GXS_SetVisiblePlane(DISPLAY_LAYER_BG2);

    mFadeTimer = BOOT_FADE_FRAMES;
    mState = STATE_BOOT_WAIT;
    mButtonFlashTimer = 0;
    mInputLockTimer = 0;
    gFrameStep = 1;
    ClearDebugFontLoaded();

    gSceneColorFader.color = FADE_COLOR_WHITE;
    Sound::Play2D(NCS_SEQARC_NINTENDO, NCS_SE_SYS_NINTENDO);
    sBootJobDone = AsyncJob_Start(RunBootJob, 0, ASYNC_JOB_SCENE_PRIORITY, 0, ASYNC_JOB_SCENE_STACK_SIZE);
    return 1;
}

/* dScBoot_c::Behavior -- vtable slot 6.
 *
 * The boot menu's state machine, in mState: wait out the fade (0/7), watch
 * the touch screen for the two confirmation buttons (1/3), confirm (2/6),
 * and run the "erase all save data" countdown (4/5). gFrameStep is the
 * frame step, so every countdown decrements by it rather than by one.
 */
s32 dScBoot_c::Behavior() {
    u16 keysHeld, keysPressed;
    int frameStep;

    frameStep = gFrameStep;
    keysHeld = gPadData[gActivePlayerSlot].held;
    keysPressed = gPadData[gActivePlayerSlot].pressed;

    if (sBootJobDone == 0) {
        sBootJobDone = AsyncJob_IsDone();
        if (sBootJobDone == 0) {
            if (mFadeTimer > frameStep * 2) {
                mFadeTimer -= frameStep;
            }
            return 1;
        }
        Message::LoadText();
    }

    if (gSceneFader->IsAtStart() != 0) {
        if (mButtonFlashTimer != 0) {
            mButtonFlashTimer -= frameStep;
            if (mButtonFlashTimer == 0) {
                UpdateButtonPalettes();
            }
        }
        if (mInputLockTimer != 0) {
            mInputLockTimer -= frameStep;
            return 1;
        }

        switch (mState) {
        case STATE_BOOT_WAIT:
        case STATE_POST_ERASE_WAIT:
            if (mFadeTimer != 0) {
                mFadeTimer -= frameStep;
                if (mFadeTimer == 0) {
                    StartSceneFade(Link_GetMode() != LINK_MODE_LOCAL ? PROFILE_ENTRY : PROFILE_DSMT, 0,
                                   FADE_COLOR_BLACK);
                } else if (mState == STATE_BOOT_WAIT &&
                           keysHeld == (PAD_BUTTON_A | PAD_BUTTON_B | PAD_BUTTON_X | PAD_BUTTON_Y |
                                        PAD_BUTTON_L | PAD_BUTTON_R)) {
                    u16 langFileID;
                    void *palette;

                    if (GetOwnerLanguage() == OS_LANGUAGE_SPANISH) {
                        langFileID = FILE_D_2D_TOUCH_SELECT_4BIT_S_NCG_BIN;
                    } else if (GetOwnerLanguage() == OS_LANGUAGE_ITALIAN) {
                        langFileID = FILE_D_2D_TOUCH_SELECT_4BIT_I_NCG_BIN;
                    } else if (GetOwnerLanguage() == OS_LANGUAGE_GERMAN) {
                        langFileID = FILE_D_2D_TOUCH_SELECT_4BIT_G_NCG_BIN;
                    } else if (GetOwnerLanguage() == OS_LANGUAGE_FRENCH) {
                        langFileID = FILE_D_2D_TOUCH_SELECT_4BIT_F_NCG_BIN;
                    } else {
                        langFileID = FILE_D_2D_TOUCH_SELECT_4BIT_E_NCG_BIN;
                    }
                    LoadCompressedFileAt(langFileID, G2S_GetBG1CharPtr());
                    palette = LoadFile(FILE_D_2D_TOUCH_SELECT_4BIT_NCL_BIN);
                    GXS_LoadBGPltt(palette, 0, 0x1c0); // bytes 0-0x1bf
                    Deallocate(palette);
                    LoadCompressedFileAt(ASSET_D_2D_FRAMEWORK_INITIALIZE_NSC_BIN,
                                         G2S_GetBG1ScrPtr());
                    LoadCompressedFileAt(FILE_D_2D_FRAMEWORK_SAVE_NSC_BIN,
                                         (char *)G2S_GetBG1ScrPtr() + 0x800); // the second 0x800-byte (32 x 32 entry) screen map
                    Message::DisplayBootConfirmText(MSG_ERASE_ALL_CONFIRM);
                    mSelectedButton = 1;
                    UpdateButtonPalettes();
                    SetSubBg0Offset(0, 0);
                    SetSubBg1Offset(0, 0);
                    gSubScreenLayers |= DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG1;
                    gSubScreenLayers &= ~DISPLAY_LAYER_BG2;
                    mState = STATE_CONFIRM_ERASE;
                }
            }
            break;

        case STATE_CONFIRM_ERASE:
        case STATE_FINAL_CONFIRM: {
            int playerSlot = gActivePlayerSlot;
            int touchStarted = 0;
            if (gTouchInfo[playerSlot].held != 0 && gTouchInfo[playerSlot].edge != 0) {
                touchStarted = 1;
            }
            if (touchStarted != 0 ||
                (keysPressed & (PAD_BUTTON_A | PAD_BUTTON_START | PAD_KEY_LEFT | PAD_KEY_RIGHT))) {
                int leftTouchStarted;

                if (gTouchInfo[playerSlot].held != 0 && gTouchInfo[playerSlot].edge != 0) {
                    leftTouchStarted = 1;
                } else {
                    leftTouchStarted = 0;
                }
                /* left button: touch x 0x28..0x78, y 0x98..0xb8, or Left */
                if ((leftTouchStarted != 0 && (u8)(gTouchInfo[playerSlot].x - BOOT_LEFT_BUTTON_X) < BOOT_BUTTON_WIDTH &&
                     (u8)(gTouchInfo[playerSlot].y - BOOT_BUTTON_Y) < BOOT_BUTTON_HEIGHT) ||
                    (keysPressed & PAD_KEY_LEFT)) {
                    if (mSelectedButton == 0) {
                        mButtonFlashTimer = BOOT_BUTTON_FLASH_FRAMES;
                    }
                    mSelectedButton = 0;
                    UpdateButtonPalettes();
                    Sound_PlayBank2_2D(NCS_SE_SYS_CURSOR);
                    if ((u8)(gTouchInfo[gActivePlayerSlot].x - BOOT_LEFT_BUTTON_X) < BOOT_BUTTON_WIDTH &&
                        (u8)(gTouchInfo[gActivePlayerSlot].y - BOOT_BUTTON_Y) < BOOT_BUTTON_HEIGHT) {
                        mInputLockTimer = BOOT_INPUT_LOCK_FRAMES;
                        if (mState == STATE_CONFIRM_ERASE) {
                            mState = STATE_OPEN_FINAL_CONFIRM;
                        } else {
                            mState = STATE_BEGIN_ERASE;
                        }
                    }
                } else {
                    int rightTouchStarted;

                    if (gTouchInfo[playerSlot].held != 0 && gTouchInfo[playerSlot].edge != 0) {
                        rightTouchStarted = 1;
                    } else {
                        rightTouchStarted = 0;
                    }
                    /* right button: touch x 0x88..0xd8, same rows, or Right */
                    if ((rightTouchStarted != 0 && (u8)(gTouchInfo[playerSlot].x - BOOT_RIGHT_BUTTON_X) < BOOT_BUTTON_WIDTH &&
                         (u8)(gTouchInfo[playerSlot].y - BOOT_BUTTON_Y) < BOOT_BUTTON_HEIGHT) ||
                        (keysPressed & PAD_KEY_RIGHT)) {
                        if (mSelectedButton == 1) {
                            mButtonFlashTimer = BOOT_BUTTON_FLASH_FRAMES;
                        }
                        mSelectedButton = 1;
                        UpdateButtonPalettes();
                        Sound_PlayBank2_2D(NCS_SE_SYS_CURSOR);
                        if ((u8)(gTouchInfo[gActivePlayerSlot].x - BOOT_RIGHT_BUTTON_X) < BOOT_BUTTON_WIDTH) {
                            if ((u8)(gTouchInfo[gActivePlayerSlot].y - BOOT_BUTTON_Y) < BOOT_BUTTON_HEIGHT) {
                                mInputLockTimer = BOOT_INPUT_LOCK_FRAMES;
                                mState = STATE_CANCEL_ERASE;
                            }
                        }
                    } else if (keysPressed & (PAD_BUTTON_A | PAD_BUTTON_START)) {
                        mButtonFlashTimer = BOOT_BUTTON_FLASH_FRAMES;
                        mInputLockTimer = BOOT_INPUT_LOCK_FRAMES;
                        UpdateButtonPalettes();
                        Sound_PlayBank2_2D(NCS_SE_SYS_CURSOR);
                        if (mSelectedButton == 0) {
                            if (mState == STATE_CONFIRM_ERASE) {
                                mState = STATE_OPEN_FINAL_CONFIRM;
                            } else {
                                mState = STATE_BEGIN_ERASE;
                            }
                        } else {
                            mState = STATE_CANCEL_ERASE;
                        }
                    }
                }
            }
            break;
        }

        case STATE_OPEN_FINAL_CONFIRM:
            Message::DisplayBootConfirmText(MSG_ERASE_ALL_FINAL_CONFIRM);
            mSelectedButton = 1;
            UpdateButtonPalettes();
            mState = STATE_FINAL_CONFIRM;
            break;

        case STATE_BEGIN_ERASE:
            G2S_SetBG1Control(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x1000,
                              GX_BG_CHARBASE_0x18000, GX_BG_EXTPLTT_01);
            Message::DisplaySaveStatusText(MSG_ERASING_ALL);
            mEraseEffectTimer = BOOT_ERASE_FRAMES;
            mState = STATE_ERASING;
            break;

        case STATE_ERASING:
            if (mEraseEffectTimer == BOOT_ERASE_FRAMES / 2) {
                SaveData::EraseAllSaveData();
            }
            if (mEraseEffectTimer != 0) {
                u8 eraseFramesLeft;

                mEraseEffectTimer -= frameStep;
                eraseFramesLeft = mEraseEffectTimer;
                if (eraseFramesLeft == BOOT_ERASE_FRAMES / 2) {
                    Message::DisplaySaveStatusText(MSG_ERASED_ALL);
                } else if (eraseFramesLeft == 0) {
                    gSubScreenLayers &= ~(DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG1);
                    gSubScreenLayers |= DISPLAY_LAYER_BG2;
                    mFadeTimer = BOOT_FADE_FRAMES;
                    mState = STATE_POST_ERASE_WAIT;
                }
            }
            break;

        case STATE_CANCEL_ERASE:
            gSubScreenLayers &= ~(DISPLAY_LAYER_BG0 | DISPLAY_LAYER_BG1);
            gSubScreenLayers |= DISPLAY_LAYER_BG2;
            mFadeTimer = BOOT_FADE_FRAMES;
            mState = STATE_BOOT_WAIT;
            break;
        }
    }
    return 1;
}

/* Repaints two 16-by-4-tile buttons on the sub screen's BG1 map, from map
 * row 19 (byte 0x4c0). They sit side by side in the 32-tile-wide map. The
 * selected button uses palette bank 2 when the flash timer is zero; all
 * other tiles use bank 1. */
void dScBoot_c::UpdateButtonPalettes() {
    int button;
    for (button = 0; button < BOOT_NUM_BUTTONS; button++) {
        u16(*rows)[BOOT_SCR_ROW_ENTRIES];
        int column;
        u16 paletteBits = (button == mSelectedButton && mButtonFlashTimer == 0) ? BOOT_PLTT_HIGHLIGHT : BOOT_PLTT_NORMAL;
        rows = (u16(*)[BOOT_SCR_ROW_ENTRIES])((u16 *)G2S_GetBG1ScrPtr() + BOOT_BUTTONS_ROW * BOOT_SCR_ROW_ENTRIES + button * BOOT_BUTTON_WIDTH_TILES);
        for (column = 0; column < BOOT_BUTTON_WIDTH_TILES; column++) {
            rows[0][column] = paletteBits + (rows[0][column] & BOOT_SCR_TILE_MASK);
            rows[1][column] = paletteBits + (rows[1][column] & BOOT_SCR_TILE_MASK);
            rows[2][column] = paletteBits + (rows[2][column] & BOOT_SCR_TILE_MASK);
            rows[3][column] = paletteBits + (rows[3][column] & BOOT_SCR_TILE_MASK);
        }
    }
}

/* Absorbed from the retired arm9 helper PrepareCameraForTalk:
 * pre-talk camera backup plus event-flag
 * setup, returns 1. Defined last because this file emits .text in reverse
 * source order, so the lead body lands at the run's left edge. The camera
 * calls are spelled as the members they are (dCamera_c.h). */
int PrepareCameraForTalk(void *p) {
    ((dCamera_c *)p)->SaveCameraStateBeforeTalk();
    ((dCamera_c *)p)->SetMode(0x19); // the talk camera mode
    return 1;
}
