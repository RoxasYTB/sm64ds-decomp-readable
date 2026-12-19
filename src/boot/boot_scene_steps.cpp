enum dScBoot_c_AssetId { ASSET_D_2D_FRAMEWORK_INITIALIZE_NSC_BIN = 0x022d };

#include "boot/boot_scene.h"
#include "game/actor/profile_ids.h"
#include "nitro/os/os_user_info.h"
#include "nitro/hw/io_registers.h"
#include "nitro/gx/gx_background_control.h"
#include "nitro/gx/gx_display.h"
#include "nitro/gx/gx_vram_banks.h"
#include "nitro/gx/gx_vram_load.h"
#include "engine/render/graphics_state.h"
#include "engine/task/background_job.h"

#include "game/camera/camera.h"
#include "audio/sound_player.h"
#include "menu/message/message_screen.h"
#include "engine/save/save_file.h"
#include "engine/display/fader_color.h"
#include "game/game_decls.h"
#include "engine/debug/debug_output.h"
#include "menu/message/message_text_bank.h"
#include "game/player/player_controls.h"
#include "engine/input/controller_state.h"
#include "nitro/pad/pad_input.h"
#include "audio/sound_ids.h"
#include "engine/link/wireless_session.h"

#define BOOT_NUM_BUTTONS        2
#define BOOT_BUTTONS_ROW        19
#define BOOT_BUTTON_WIDTH_TILES 16
#define BOOT_SCR_ROW_ENTRIES    32
#define BOOT_SCR_TILE_MASK      0x3ff
#define BOOT_PLTT_NORMAL        0x1000
#define BOOT_PLTT_HIGHLIGHT     0x2000

#define BOOT_LEFT_BUTTON_X       40
#define BOOT_RIGHT_BUTTON_X      136
#define BOOT_BUTTON_WIDTH        80
#define BOOT_BUTTON_Y            152
#define BOOT_BUTTON_HEIGHT       32
#define BOOT_BUTTON_FLASH_FRAMES 16
#define BOOT_INPUT_LOCK_FRAMES   32
#define BOOT_ERASE_FRAMES        120
#define BOOT_FADE_FRAMES         60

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
    GX_LoadBGPltt(&sBootBgPalette, 0x1c0, 0x40);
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
    GXS_LoadBGPltt(&sBootBgPalette, 0, 2);
    GXS_LoadBGPltt(&sBootBgPalette, 0x1c0, 0x40);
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
                    GXS_LoadBGPltt(palette, 0, 0x1c0);
                    Deallocate(palette);
                    LoadCompressedFileAt(ASSET_D_2D_FRAMEWORK_INITIALIZE_NSC_BIN,
                                         G2S_GetBG1ScrPtr());
                    LoadCompressedFileAt(FILE_D_2D_FRAMEWORK_SAVE_NSC_BIN,
                                         (char *)G2S_GetBG1ScrPtr() + 0x800);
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

int PrepareCameraForTalk(void *p) {
    ((dCamera_c *)p)->SaveCameraStateBeforeTalk();
    ((dCamera_c *)p)->SetMode(0x19);
    return 1;
}
