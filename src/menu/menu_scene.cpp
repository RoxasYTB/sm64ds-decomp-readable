#include "menu/menu_scene.h"
#include "game/actor/profile_ids.h"
#include "game/stage/area_ids.h"
#include "game/actor/spawn_params.h"
#include "base_types.h"
#include "audio/sound_player.h"
#include "engine/save/save_file.h"
#include "engine/heap/heap_core.h"
#include "game/game_decls.h"
#include "engine/file/file_load.h"
#include "engine/link/wireless_session.h"
#include "engine/link/wireless_settings.h"
#include "nitro/spi/spi_touch_panel.h"
#include "engine/heap/memory_api.h"
#include "nitro/gx/gx_display.h"
#include "engine/render/graphics_state.h"
#include "nitro/hw/io_registers.h"
#include "engine/math/calc.h"
#include "menu/core/settings_screen.h"
#include "menu/item/item_state.h"
#include "audio/sound_ids.h"
#include "engine/file/archive_ids.h"

#define DSMT_FILE_2                 2
#define DSMT_SOUND_GROUP            2
#define DSMT_STATUS_SOFT_RESET      1
#define DSMT_STATUS_EXITED          2
#define DSMT_NUM_CHARACTERS         3
#define DSMT_CMD_SOUND_ITEM_0       1
#define DSMT_CMD_SOUND_ITEM_1       2
#define DSMT_CMD_SOUND_ITEM_2       3
#define DSMT_CMD_BACKLIGHT_ON       4
#define DSMT_CMD_BACKLIGHT_OFF      5
#define DSMT_CMD_ERASE_FILE_0       8
#define DSMT_CMD_ERASE_FILE_1       9
#define DSMT_CMD_ERASE_FILE_2       10
#define DSMT_CMD_COPY_FILE_0_TO_1   11
#define DSMT_CMD_COPY_FILE_0_TO_2   12
#define DSMT_CMD_COPY_FILE_1_TO_0   13
#define DSMT_CMD_COPY_FILE_1_TO_2   14
#define DSMT_CMD_COPY_FILE_2_TO_0   15
#define DSMT_CMD_COPY_FILE_2_TO_1   16
#define DSMT_CMD_TITLE_MUSIC        17
#define DSMT_CMD_SELECT_MUSIC       18
#define DSMT_CMD_STOP_MUSIC         19
#define DSMT_CMD_READ_FILES         20
#define DSMT_CMD_READ_MINIGAMES     21
#define DSMT_CMD_ERASE_UNUSED_FILES 22
#define DSMT_CMD_SAVE_MINIGAMES     23

#define DSMT_RESULT_RESTART      2
#define DSMT_RESULT_START_FILE_0 3
#define DSMT_RESULT_START_FILE_1 4
#define DSMT_RESULT_START_FILE_2 5
#define DSMT_RESULT_VS           6
#define DSMT_RESULT_MINIGAMES    7

#define DSMT_MUSIC_DELAY_FRAMES 8

extern "C" {
extern FileSaveData *gDsmtSaveFiles;
extern u8 gDsmtBootArgsFileUsed[];
extern u8 gDsmtBootArgsHighestUnlockedPlusOne[];
extern u8 gDsmtBootArgsLevel1dStars[];
extern u8 gBacklightEnabled;
extern MinigameSaveData gMinigameSave;
extern u8 gSoftResetPending;

extern dGraph_c::callback_c *gGraphCallback;
extern int gFrameStep;
extern int OVERLAY_100_ID;
extern int OVERLAY_102_ID;

void Enable3dEngines();
int GetSoundMode(void);
void SetSoundMode(int mode);
void TurnBacklightOn(void);
void TurnBacklightOff(void);
}
FileSaveData *DSMT_GetFileBuffer(int slot);
void DSMT_SetFileBuffers(FileSaveData *files);
int DSMT_SetPendingMusic(int musicId, unsigned int delayFrames);
void DSMT_UpdateBootArgs(u32 saveSlot);
int Menu_Update(u16 x, u16 y, u16 touch, u16 validity, int keys);
int Menu_UpdateDisplay(void);
int IsStarCollected(int course, int star);
void StartMinigameMenu(u8 returnToRecRoom);

extern Ov007BootArgs gDsmtBootArgs;
extern Ov007MenuHooks sDsmtMenuHooks;

dScDSMT_c *dScDSMT_c_classInit(void) {
    return new dScDSMT_c;
}

void *DSMT_MenuAlloc(u32 size) {
    return Memory::defaultHeapPtr->Allocate(size);
}

void DSMT_MenuFree(void *ptr) {
    Memory::defaultHeapPtr->_Deallocate(ptr);
}

void DSMT_MenuMaxAllocSize(void) {
    Memory::defaultHeapPtr->MaxAllocationUnitSize();
}

#pragma long_calls on
extern "C" void *LoadFile(int);
void *DSMT_MenuLoadFile(int fileId) {
    return LoadFile(fileId);
}
void DSMT_MenuReleaseFile(void *file) {
    Deallocate(file);
}
#pragma long_calls off

u8 DSMT_MenuCallback(s32 command) {
    u8 failed = 0;

    if (command == DSMT_CMD_SOUND_ITEM_0) {
        SetSoundMode(2);
    } else if (command == DSMT_CMD_SOUND_ITEM_1) {
        SetSoundMode(0);
    } else if (command == DSMT_CMD_SOUND_ITEM_2) {
        SetSoundMode(1);
    } else if (command == DSMT_CMD_BACKLIGHT_ON) {
        TurnBacklightOn();
    } else if (command == DSMT_CMD_BACKLIGHT_OFF) {
        TurnBacklightOff();
    } else if (command == DSMT_CMD_ERASE_FILE_0) {
        SaveData::EraseSaveFile(0, (char *)DSMT_GetFileBuffer(0));
        CopyFileSaveData(0, DSMT_GetFileBuffer(0), -1, &gSaveBlock.file);
    } else if (command == DSMT_CMD_ERASE_FILE_1) {
        SaveData::EraseSaveFile(1, (char *)DSMT_GetFileBuffer(1));
        CopyFileSaveData(1, DSMT_GetFileBuffer(1), -1, &gSaveBlock.file);
    } else if (command == DSMT_CMD_ERASE_FILE_2) {
        SaveData::EraseSaveFile(DSMT_FILE_2, (char *)DSMT_GetFileBuffer(DSMT_FILE_2));
        CopyFileSaveData(DSMT_FILE_2, DSMT_GetFileBuffer(DSMT_FILE_2), -1, &gSaveBlock.file);
    } else if (command == DSMT_CMD_COPY_FILE_0_TO_1) {
        FileSaveData *fileBuffer = DSMT_GetFileBuffer(0);
        if (CopyFileSaveData(0, fileBuffer, 1, DSMT_GetFileBuffer(1)) == 0)
            failed = 1;
        CopyFileSaveData(1, DSMT_GetFileBuffer(1), -1, &gSaveBlock.file);
    } else if (command == DSMT_CMD_COPY_FILE_0_TO_2) {
        FileSaveData *fileBuffer = DSMT_GetFileBuffer(0);
        if (CopyFileSaveData(0, fileBuffer, DSMT_FILE_2, DSMT_GetFileBuffer(DSMT_FILE_2)) == 0)
            failed = 1;
        CopyFileSaveData(DSMT_FILE_2, DSMT_GetFileBuffer(DSMT_FILE_2), -1, &gSaveBlock.file);
    } else if (command == DSMT_CMD_COPY_FILE_1_TO_0) {
        FileSaveData *fileBuffer = DSMT_GetFileBuffer(1);
        if (CopyFileSaveData(1, fileBuffer, 0, DSMT_GetFileBuffer(0)) == 0)
            failed = 1;
        CopyFileSaveData(0, DSMT_GetFileBuffer(0), -1, &gSaveBlock.file);
    } else if (command == DSMT_CMD_COPY_FILE_1_TO_2) {
        FileSaveData *fileBuffer = DSMT_GetFileBuffer(1);
        if (CopyFileSaveData(1, fileBuffer, DSMT_FILE_2, DSMT_GetFileBuffer(DSMT_FILE_2)) == 0)
            failed = 1;
        CopyFileSaveData(DSMT_FILE_2, DSMT_GetFileBuffer(DSMT_FILE_2), -1, &gSaveBlock.file);
    } else if (command == DSMT_CMD_COPY_FILE_2_TO_0) {
        FileSaveData *fileBuffer = DSMT_GetFileBuffer(DSMT_FILE_2);
        if (CopyFileSaveData(DSMT_FILE_2, fileBuffer, 0, DSMT_GetFileBuffer(0)) == 0)
            failed = 1;
        CopyFileSaveData(0, DSMT_GetFileBuffer(0), -1, &gSaveBlock.file);
    } else if (command == DSMT_CMD_COPY_FILE_2_TO_1) {
        FileSaveData *fileBuffer = DSMT_GetFileBuffer(DSMT_FILE_2);
        if (CopyFileSaveData(DSMT_FILE_2, fileBuffer, 1, DSMT_GetFileBuffer(1)) == 0)
            failed = 1;
        CopyFileSaveData(1, DSMT_GetFileBuffer(1), -1, &gSaveBlock.file);
    } else if (command == DSMT_CMD_TITLE_MUSIC) {
        DSMT_SetPendingMusic(NCS_BGM_TITLE, DSMT_MUSIC_DELAY_FRAMES);
    } else if (command == DSMT_CMD_SELECT_MUSIC) {
        DSMT_SetPendingMusic(NCS_BGM_SELECT, DSMT_MUSIC_DELAY_FRAMES);
    } else if (command == DSMT_CMD_READ_FILES) {
        FileSaveData *files = new FileSaveData[NUM_SAVE_FILES];
        u32 saveSlot;
        DSMT_SetFileBuffers(files);
        for (saveSlot = 0; (s32)saveSlot < NUM_SAVE_FILES; saveSlot++, files++) {
            if (SaveData::ReadFileData(saveSlot, files) == 0)
                failed = 1;
            CopyFileSaveData(saveSlot, files, -1, &gSaveBlock.file);
            DSMT_UpdateBootArgs(saveSlot);
        }
    } else if (command == DSMT_CMD_READ_MINIGAMES) {
        if (SaveData::ReadMinigameData(&gMinigameSave) == 0)
            failed = 1;
    } else if (command == DSMT_CMD_ERASE_UNUSED_FILES) {
        s32 saveSlot;
        for (saveSlot = 0; saveSlot < NUM_SAVE_FILES; saveSlot++) {
            FileSaveData *fileBuffer = DSMT_GetFileBuffer(saveSlot);
            if ((fileBuffer->flags1 & FILE_FLAGS1_SAVED) == 0)
                SaveData::EraseSaveFile(saveSlot, (char *)fileBuffer);
        }
    } else if (command == DSMT_CMD_SAVE_MINIGAMES) {
        SaveData::SaveMinigames(&gMinigameSave);
    } else if (command == DSMT_CMD_STOP_MUSIC) {
        Sound::StopLoadedMusic_Layer1(MUSIC_FADE_FRAMES);
    }
    DSMT_UpdateBootArgs(gSaveBlock.activeFile);
    return failed;
}

s32 dScDSMT_c::InitResources() {
    if (gSoftResetPending != 0)
        gDsmtBootArgs.status = DSMT_STATUS_SOFT_RESET;

    ClearSoftReset();
    UnloadArchives();
    UnloadOverlayIfLoaded((int)&OVERLAY_100_ID);
    UnloadOverlayIfLoaded((int)&OVERLAY_102_ID);

    if (gOverlayGapHeap != 0)
        DestroyOverlayGapHeap();

    gDsmtBootArgs.messages = (void *)gMessageBankBase;
    GX_SetPower(GX_POWER_ALL);
    GX_DispOn();
    GXS_DispOn();
    Enable3dEngines();
    ::Initialise3dGraphics(0);
    gGraphCallback = &mGraphCallback;
    dScene_c::SetFaders(&fader);
    gFrameStep = 1;
    GX::DisableAllBanks();
    sPendingMusicId = -1;
    sDsmtMenuHooks.StartMenu(&gDsmtBootArgs);
    Menu_Update(0, 0, 0, 0, 0);
    Sound::LoadInitialGroup(DSMT_SOUND_GROUP);
    return 1;
}

s32 dScDSMT_c::CleanupResources() {
    gGraphCallback = 0;
    dScene_c::SetAndStopColorFader();
    gDsmtBootArgs.bootFlags = Menu_Shutdown();
    gDsmtBootArgs.status = DSMT_STATUS_EXITED;
    Sound::UnsetPlayerVoiceGroup();
    ::operator delete[](gDsmtSaveFiles);
    gDsmtSaveFiles = 0;
    return 1;
}

s32 dScDSMT_c::Behavior() {
    int result;

    if (sPendingMusicId >= 0 && DecIfAbove0_Short(&gPendingMusicDelay) == 0) {
        Sound::LoadAndSetMusic_Layer1(sPendingMusicId);
        sPendingMusicId = -1;
    }

    {
        TPData *tp = Link_GetPlayerTouch(GetLocalPlayerId());
        result = Menu_Update(tp->x, tp->y, tp->touch, tp->validity,
                                     Link_GetPlayerKeys(GetLocalPlayerId()));
    }

    if ((unsigned int)(result - DSMT_RESULT_START_FILE_0) <= DSMT_FILE_2) {
        int saveSlot = 0;
        if (result == DSMT_RESULT_START_FILE_1) {
            saveSlot = 1;
        } else if (result == DSMT_RESULT_START_FILE_2) {
            saveSlot = DSMT_FILE_2;
        }
        CopyFileSaveData(saveSlot, gDsmtSaveFiles + saveSlot, -1, &gSaveBlock.file);
        StartFile(SUBLEVEL_MAIN_CASTLE, 0);
    } else if (result == DSMT_RESULT_VS) {
        if (gOverlayGapHeap == 0) {
            Heap *archiveHeap = (Heap *)CreateOverlayGapHeap();
            Heap *previousHeap = archiveHeap->SetDefault();
            LoadArchive(ARCHIVE_EN1);
            LoadTextNarcs();
            archiveHeap->Rescue();
            previousHeap->SetDefault();
            LoadOverlay((int)&OVERLAY_100_ID);
            LoadOverlay((int)&OVERLAY_102_ID);
        }
        dScene_c::StartSceneFade(PROFILE_ENTRY, ENTRY_START_NEW, FADE_COLOR_WHITE);
    } else if (result == DSMT_RESULT_MINIGAMES) {
        StartMinigameMenu(0);
    } else if (result == DSMT_RESULT_RESTART) {
        dScene_c::StartSceneFade(PROFILE_DSMT, 0, FADE_COLOR_WHITE);
    }

    dScene_c::SetFaders(&fader);
    return 1;
}

s32 dScDSMT_c::Render() {
    Menu_Draw();
    return 1;
}

void dScDSMT_c::OnPendingDestroy() {}

void DSMT_UpdateBootArgs(u32 saveSlot) {
    int highestUnlockedPlusOne;
    int character;
    int course;

    if (GetSoundMode() == 0) {
        gDsmtBootArgs.soundModeItem = 1;
    } else if (GetSoundMode() == 1) {
        gDsmtBootArgs.soundModeItem = 2;
    } else if (GetSoundMode() == 2) {
        gDsmtBootArgs.soundModeItem = 0;
    }

    gDsmtBootArgs.backlightOn = gBacklightEnabled;
    gDsmtBootArgsFileUsed[saveSlot] = (gSaveBlock.file.flags1 & FILE_FLAGS1_SAVED) != 0;

    highestUnlockedPlusOne = DSMT_NUM_CHARACTERS;
    character = DSMT_NUM_CHARACTERS - 1;
    do {
        if (SaveData::IsCharacterUnlocked(character))
            break;
        highestUnlockedPlusOne--;
        character--;
    } while (character >= 0);
    gDsmtBootArgsHighestUnlockedPlusOne[saveSlot] = highestUnlockedPlusOne;
    for (course = 0; course < SAVE_NUM_MAIN_COURSES; course++) {
        gDsmtBootArgs.firstStar[saveSlot][course] = IsStarCollected(course, 0) != 0;
        gDsmtBootArgs.otherStars[saveSlot][course] =
            CountStarsCollectedInLevelToDisplay(course) - gDsmtBootArgs.firstStar[saveSlot][course];
        gDsmtBootArgs.coinRecords[saveSlot][course] = SaveData::GetCoinRecord(course);
    }

    gDsmtBootArgsLevel1dStars[saveSlot] = CountStarsCollectedInLevelToDisplay(0x1d);
}

int DSMT_SetPendingMusic(int musicId, unsigned int delayFrames) {
    if (sPendingMusicId >= 0) {
        return 0;
    }
    sPendingMusicId = musicId;
    gPendingMusicDelay = delayFrames;
    Sound::StopLoadedMusic_Layer1(delayFrames);
    return 1;
}

int dScDSMT_c::graphCallback_c::GraphCallback0() {
    return 0;
}

int dScDSMT_c::graphCallback_c::GraphCallback2() {
    Menu_UpdateDisplay();
    return 0;
}

void DSMT_SetFileBuffers(FileSaveData *files) {
    gDsmtSaveFiles = files;
}

FileSaveData *DSMT_GetFileBuffer(int slot) {
    return &gDsmtSaveFiles[slot];
}

extern "C" {
int sPendingMusicId = -1;
BaseSpawnInfo<dScDSMT_c> g_profile_DSMT = {dScDSMT_c_classInit, 1, 3};

Ov007MenuHooks sDsmtMenuHooks = {
    (int)DSMT_MenuAlloc,    (int)DSMT_MenuFree,        (int)DSMT_MenuMaxAllocSize,
    (int)DSMT_MenuLoadFile, (int)DSMT_MenuReleaseFile, (int (*)(int))DSMT_MenuCallback,
};

extern unsigned short gPendingMusicDelay;
}

extern "C" const u8 sItemNodeAnimIndices[40] = {
    0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    4, 0, 0, 0, 2, 0, 0, 0, 0, 1, 2, 3, 0, 1, 2, 3, 4, 5, 0, 0,
};

extern "C" const Ov007NodeSprites sItemNodeSprites[9] = {
    {5, 1, {0}, sItemNodeAnimIndices},      {0, 10, {0}, &sItemNodeAnimIndices[28]},
    {0, 1, {0}, &sItemNodeAnimIndices[20]}, {3, 1, {0}, &sItemNodeAnimIndices[16]},
    {3, 1, {0}, &sItemNodeAnimIndices[8]},  {3, 1, {0}, &sItemNodeAnimIndices[24]},
    {3, 1, {0}, &sItemNodeAnimIndices[16]}, {4, 1, {0}, &sItemNodeAnimIndices[4]},
    {0, 1, {0}, &sItemNodeAnimIndices[12]},
};

extern "C" const Ov007ItemLayout sItemNodeLayouts[9] = {
    {1, 12, 176, 0, 64}, {1, 128, 164, 0, 64}, {1, 232, 11, 0, -32},
    {5, 33, 93, 0, 0},   {5, 162, 61, 0, 0},   {5, 230, 78, 0, 0},
    {5, 213, 67, 0, 0},  {7, 14, 40, 0, -256}, {9, 128, 136, 0, 100},
};

extern "C" const int sCopyTargetItemIds[9] = {
    0, 11, 12, 13, 0, 14, 15, 16, 0,
};

extern "C" const u8 sSettingsRowPalettes[4] = {3, 4, 0, 0};
