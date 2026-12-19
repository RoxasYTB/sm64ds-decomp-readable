//cpp
/* dScDSMT_c -- the main menu scene, ov007. It brings the engines up,
 * registers a graphCallback_c with the graph, starts the touch-screen menu
 * module (Menu_*) and pumps it every frame, answers its command codes (sound
 * mode, backlight, erase/copy save files, music, minigame records) and leaves
 * when the menu returns: save file A, B or C, the VS scene (overlays 100 and
 * 102), the minigame menu, or back to scene 1.
 *
 * 20 functions, one TU: the seven dScene_c
 * slots it overrides (0, 3, 6, 9, 12, 16, 17 -- the class adds no new
 * virtual), two slots of the nested dScDSMT_c::graphCallback_c, four small
 * free helpers (DSMT_GetFileBuffer, DSMT_SetFileBuffers, DSMT_SetPendingMusic
 * and DSMT_UpdateBootArgs), the menu's command callback DSMT_MenuCallback,
 * five allocator/file hooks for the menu, and the factory
 * dScDSMT_c_classInit.
 *
 * The destructor is inline in the class body and the key function is
 * InitResources, so this TU emits D1 then D0 -- the cartridge's order --
 * and both vtables. Source order is the reverse of the ROM's: mwccarm
 * emits one .text section per function in reverse source order. Do not
 * reorder.
 *
 * classInit is `return new dScDSMT_c`: the implicit constructor inlines the
 * fBase_c/dBase_c/dScene_c chain and mGraphCallback's vptr pair, and calls
 * the out-of-line arm9 dFdDummy_c::dFdDummy_c() on the fader member.
 */

// leftovers: the DSMT_* helper and hook names are coined from their bodies
// and from the Ov007MenuHooks fields (src/ui/menus/dsmt_menu_main.cpp); the
// ROM keeps no names for them. They keep C linkage because the menu reaches
// the six hooks through a function-pointer table. gDsmtBootArgs is the
// Ov007BootArgs table (Ov007Settings.h); this TU is its only reader. The
// dispatcher reads the save block's active-file byte
// (SaveBlock::activeFile). The overlay operands
// pool-load the absolute linker constants ((int)&OVERLAY_100_ID/102_ID);
// plain literals would compile to mov, and decl_common.h's overlay_N names
// do not link.

#include "dScDSMT_c.h"
#include "ProfileId.h"
#include "Sublevel.h"
#include "SpawnInfo.h"
#include "types.h"
#include "Sound.h"
#include "SaveData.h"
#include "Heap.h"
#include "decl_common.h"
#include "LinkSettings.h"
#include "nitro/spi/tp.h"
#include "Memory.h"
#include "nitro/gx/gx.h"
#include "GX.h"
#include "nitro/hw/registers.h"
#include "math/CalcLib.h"
#include "Ov007Settings.h"
#include "Ov007Item.h"
#include "sound_data.h"
#include "ArchiveIds.h"

/* The commands the menu passes DSMT_MenuCallback. A sound item is the menu's
   order (DSMT_UpdateBootArgs): item 0 is sound mode 2, item 1 mode 0, item 2
   mode 1. */
#define DSMT_FILE_2                 2 /* the third save file */
#define DSMT_SOUND_GROUP            2
#define DSMT_STATUS_SOFT_RESET      1 /* gDsmtBootArgs.status: set after a soft reset */
#define DSMT_STATUS_EXITED          2 /* set when the scene is torn down */
#define DSMT_NUM_CHARACTERS         3 /* Mario, Luigi and Wario */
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
#define DSMT_CMD_ERASE_UNUSED_FILES 22 /* the files whose flags1 bit 0 is clear */
#define DSMT_CMD_SAVE_MINIGAMES     23

/* What Menu_Update returns: the scene to go to. */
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
/* The scene's graph callback: the scene registers its own object here and
   clears it on the way out. The frame calls its four slots: GraphCallback0 at
   the frame start (BeginFrame), GraphCallback1 before the frame wait
   (RunGraphCallback1), GraphCallback2 and GraphCallback3 in the VBlank IRQ
   (CommitDisplayState, RunGraphCallback3). dGraph_c::callback_c is the ROM-proven base
   of every scene's nested graphCallback_c (include/dGraph_c.h). */
extern dGraph_c::callback_c *gGraphCallback;
extern int gFrameStep;
/* Linker-defined overlay IDs: the address is the overlay number. */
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

/* The download-play table, and the menu hooks InitResources hands it with. */
extern Ov007BootArgs gDsmtBootArgs;
extern Ov007MenuHooks sDsmtMenuHooks;

/* Factory: the registry's spawn entry point. */
dScDSMT_c *dScDSMT_c_classInit(void) {
    return new dScDSMT_c;
}

/* The menu hooks. InitResources hands StartMenu the table at
 * sDsmtMenuHooks, which holds them in Ov007MenuHooks order: alloc,
 * free, query, fileLoad, fileRelease, callback.
 *
 * Heap thunks onto the game heap; `bx ip` sibcalls. */
void *DSMT_MenuAlloc(u32 size) {
    return Memory::defaultHeapPtr->Allocate(size);
}

/* The menu's free hook. */
void DSMT_MenuFree(void *ptr) {
    Memory::defaultHeapPtr->_Deallocate(ptr);
}

/* The menu's largest-allocation hook. */
void DSMT_MenuMaxAllocSize(void) {
    Memory::defaultHeapPtr->MaxAllocationUnitSize();
}

/* File-op veneers: `#pragma long_calls` emits the pooled absolute tail call. */
#pragma long_calls on
extern "C" void *LoadFile(int);
/* The menu's file loading hook. */
void *DSMT_MenuLoadFile(int fileId) {
    return LoadFile(fileId);
}
/* The menu's file release hook. */
void DSMT_MenuReleaseFile(void *file) {
    Deallocate(file);
}
#pragma long_calls off

/* The menu's command callback: sound/backlight/save-file/minigame codes. */
u8 DSMT_MenuCallback(s32 command) {
    u8 failed = 0;

    if (command == DSMT_CMD_SOUND_ITEM_0) {
        SetSoundMode(2); // item 0 is sound mode 2: the items are ordered differently from the modes
    } else if (command == DSMT_CMD_SOUND_ITEM_1) {
        SetSoundMode(0); // item 1 is mode 0
    } else if (command == DSMT_CMD_SOUND_ITEM_2) {
        SetSoundMode(1); // item 2 is mode 1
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

/* InitResources (key function): engines on, graph callback registered, session seeded. */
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

/* CleanupResources: unregister callback, record exit reason, release voice group. */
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

/* Behavior: pump the session state machine and dispatch its return code. */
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

/* Render: forward to the overlay's draw routine. */
s32 dScDSMT_c::Render() {
    Menu_Draw();
    return 1;
}

/* OnPendingDestroy: no unwind; the slot exists for dScene_c's teardown. */
void dScDSMT_c::OnPendingDestroy() {}

/* Refresh the boot-args table: the sound mode and backlight, then save file
 * `saveSlot`'s summary (in use, characters, stars and coin records). */
void DSMT_UpdateBootArgs(u32 saveSlot) {
    int highestUnlockedPlusOne;
    int character;
    int course;

    if (GetSoundMode() == 0) {
        gDsmtBootArgs.soundModeItem = 1;
    } else if (GetSoundMode() == 1) {
        gDsmtBootArgs.soundModeItem = 2; // mode 1 is item 2
    } else if (GetSoundMode() == 2) { // mode 2 is item 0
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

    gDsmtBootArgsLevel1dStars[saveSlot] = CountStarsCollectedInLevelToDisplay(0x1d); // the stars of level 0x1d, kept apart from the main courses
}

/* Arm the deferred music change Behavior commits. Declines if one is pending. */
int DSMT_SetPendingMusic(int musicId, unsigned int delayFrames) {
    if (sPendingMusicId >= 0) {
        return 0;
    }
    sPendingMusicId = musicId;
    gPendingMusicDelay = delayFrames;
    Sound::StopLoadedMusic_Layer1(delayFrames);
    return 1;
}

/* graphCallback_c slot 0: decline (`mov r0,#0`), against dGraph_c's default 1. */
int dScDSMT_c::graphCallback_c::GraphCallback0() {
    return 0;
}

/* graphCallback_c slot 2: hand the callback object to the ov007 routine. */
int dScDSMT_c::graphCallback_c::GraphCallback2() {
    Menu_UpdateDisplay();
    return 0;
}

/* Install the three save-file buffers the callback reads and writes. */
void DSMT_SetFileBuffers(FileSaveData *files) {
    gDsmtSaveFiles = files;
}

/* Address of save file `slot`'s buffer (0x44 stride is in the ROM's mla). */
FileSaveData *DSMT_GetFileBuffer(int slot) {
    return &gDsmtSaveFiles[slot];
}

extern "C" {
/* Behavior consumes a nonnegative pending music ID after the delay; -1 is idle.
 * Keep the configured identity while its shared declaration is reserved. */
int sPendingMusicId = -1;
BaseSpawnInfo<dScDSMT_c> g_profile_DSMT = {dScDSMT_c_classInit, 1, 3};

/* The menu's memory and file hooks plus its command callback, in
 * Ov007MenuHooks order. InitResources hands the record to
 * StartMenu, which installs the six entries. */
Ov007MenuHooks sDsmtMenuHooks = {
    (int)DSMT_MenuAlloc,    (int)DSMT_MenuFree,        (int)DSMT_MenuMaxAllocSize,
    (int)DSMT_MenuLoadFile, (int)DSMT_MenuReleaseFile, (int (*)(int))DSMT_MenuCallback,
};

/* Pending-music delay, counted down by Behavior before it applies the ID. */
extern unsigned short gPendingMusicDelay;
}

/* Animation-index bytes, ROM order, one array that runs up to
 * sItemNodeSprites. ItemNode_Create reaches a row only through that
 * table's animIndices word. */
extern "C" const u8 sItemNodeAnimIndices[40] = {
    0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    4, 0, 0, 0, 2, 0, 0, 0, 0, 1, 2, 3, 0, 1, 2, 3, 4, 5, 0, 0,
};

/* One row per menu item: the sprite bank, the node's animation count and the
 * index bytes above that select entries in that bank. */
extern "C" const Ov007NodeSprites sItemNodeSprites[9] = {
    {5, 1, {0}, sItemNodeAnimIndices},      {0, 10, {0}, &sItemNodeAnimIndices[28]},
    {0, 1, {0}, &sItemNodeAnimIndices[20]}, {3, 1, {0}, &sItemNodeAnimIndices[16]},
    {3, 1, {0}, &sItemNodeAnimIndices[8]},  {3, 1, {0}, &sItemNodeAnimIndices[24]},
    {3, 1, {0}, &sItemNodeAnimIndices[16]}, {4, 1, {0}, &sItemNodeAnimIndices[4]},
    {0, 1, {0}, &sItemNodeAnimIndices[12]},
};

/* The nine item placement rows ItemNode_Create hands
 * Item_Create: kind, home position and slide distance. */
extern "C" const Ov007ItemLayout sItemNodeLayouts[9] = {
    {1, 12, 176, 0, 64}, {1, 128, 164, 0, 64}, {1, 232, 11, 0, -32},
    {5, 33, 93, 0, 0},   {5, 162, 61, 0, 0},   {5, 230, 78, 0, 0},
    {5, 213, 67, 0, 0},  {7, 14, 40, 0, -256}, {9, 128, 136, 0, 100},
};

/* Menu selection table: [selected slot * 3 + target slot] -> item id. */
extern "C" const int sCopyTargetItemIds[9] = {
    0, 11, 12, 13, 0, 14, 15, 16, 0,
};

/* BG map palette index for the unselected (0) and selected (1) mode. */
extern "C" const u8 sSettingsRowPalettes[4] = {3, 4, 0, 0};
