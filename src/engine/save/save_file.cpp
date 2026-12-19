#include "engine/save/save_file.h"
#include "nitro/mi/mi_memory_ops.h"

#define SAVE_FILE_CAP_LOST_FIRST   0x1000000u
#define SAVE_FILE_CAP_TOAD_FIRST   0x8000000u
#define SAVE_FILE_ALL_RABBITS      0x80u
#define SAVE_NUM_RABBITS_FOR_FLAG  7
#define SAVE_RABBIT_ALL_BITS       0xf
#define SAVE_CHARACTER_BITS        4
#define SAVE_STARS_PER_COURSE      8
#define SAVE_MINIGAMES_IN_LO_WORD  28
#define SAVE_READ_RESULT_FRESH     2

extern "C" {
extern int gMinigameRecords[][5];
extern u8 gGameMode;
extern u8 gCourseCoinRecords[];
extern unsigned char gCourseStarBits[];
extern unsigned char gLastCollectedStarId;
extern int SublevelToLevel(int levelID);
}
extern void ClearCapHeldByToad(void);
extern void UnlockMinigame(int minigame);

void ClearSaveBlock(void) {
    MI_CpuClear8(&gSaveBlock, sizeof(gSaveBlock));
}

u32 SaveData::EraseAllSaveData() {
    u32 rc;
    rc = SaveData::EraseSaveFile(0, (char *)&gSaveBlock.file);
    rc |= SaveData::EraseSaveFile(1, (char *)&gSaveBlock.file);
    rc |= SaveData::EraseSaveFile(2, (char *)&gSaveBlock.file);
    SaveData::SetDefaultValuesMg(&gSaveBlock.mg);
    return rc | SaveData::SaveMinigames(&gSaveBlock.mg);
}

void SaveData::SetDefaultValues(FileSaveData *fsd_) {
    MI_CpuClear8(fsd_, FILE_SAVE_DATA_SIZE);
    fsd_->magic8000 = SAVE_MAGIC_FILE;
    fsd_->mCharacter = SAVE_CHAR_YOSHI;
    fsd_->flags2 |= FILE_FLAGS2_YOSHI;
    fsd_->controllerMode = 0;
}

int SaveData::ReadFileData(u32 fileID, FileSaveData *dest) {
    s32 result = SaveData::ReadDataFromCart((char *)dest, FILE_SAVE_DATA_SIZE, fileID);
    if (result) {
        SaveData::SetDefaultValues(dest);
        if (result == SAVE_READ_RESULT_FRESH)
            return 1;
        return 0;
    }
    dest->minigameRabbits &= gSaveBlock.mg.unlocked;
    return 1;
}

int SaveData::SaveFile(u32 fileID, FileSaveData *data) {
    data->flags1 |= FILE_FLAGS1_SAVED;
    if (SaveData::SaveDataToCart((char *)data, FILE_SAVE_DATA_SIZE, fileID) == 0)
        return 1;
    return 0;
}

int SaveData::EraseSaveFile(u32 fileID, char *saveArea) {
    SaveData::SetDefaultValues((FileSaveData *)saveArea);
    if (SaveData::SaveDataToCart(saveArea, FILE_SAVE_DATA_SIZE, fileID) == 0)
        return 1;
    return 0;
}

extern "C" int CopyFileSaveData(int fileID, FileSaveData *src, s32 fileIndex, FileSaveData *dest) {
    MI_CpuCopy8(src, dest, FILE_SAVE_DATA_SIZE);
    if (fileIndex < 0) {
        gSaveBlock.activeFile = fileID;
        return 1;
    }
    return SaveData::SaveFile(fileIndex, dest);
}

void SaveData::SetDefaultValuesMg(MinigameSaveData *mg_) {
    MI_CpuClear8(mg_, MINIGAME_SAVE_DATA_SIZE);
    mg_->magic5000 = SAVE_MAGIC_MINIGAMES;
}

int SaveData::ReadMinigameData(MinigameSaveData *dest) {
    s32 result = SaveData::ReadDataFromCart((char *)dest, MINIGAME_SAVE_DATA_SIZE, SAVE_SLOT_MINIGAMES);
    if (result) {
        SaveData::SetDefaultValuesMg(dest);
        if (result == SAVE_READ_RESULT_FRESH)
            return 1;
        return 0;
    }
    return 1;
}

int SaveData::SaveMinigames(MinigameSaveData *data) {
    if (SaveData::SaveDataToCart((char *)data, MINIGAME_SAVE_DATA_SIZE, SAVE_SLOT_MINIGAMES) == 0)
        return 1;
    return 0;
}

int SaveData::SaveCurrentFile() {
    if (!SaveData::SaveFile(gSaveBlock.activeFile, &gSaveBlock.file))
        return 0;
    return SaveData::SaveMinigames(&gSaveBlock.mg);
}

static inline int IsVsMode(void) {
    return gGameMode == 1;
}

int SaveData::CanPlayerHaveCap() {
    if (gSaveBlock.file.mCharacter != SAVE_CHAR_YOSHI) {
        if (!IsVsMode())
            return 1;
    }
    return 0;
}

int SaveData::HasPlayerLostCap() {
    if (!SaveData::CanPlayerHaveCap())
        return 0;
    return gSaveBlock.file.flags1 & (SAVE_FILE_CAP_LOST_FIRST << gSaveBlock.file.mCharacter);
}

void SaveData::PlayerLoseCap() {
    if (!SaveData::CanPlayerHaveCap())
        return;
    gSaveBlock.file.flags1 |= (SAVE_FILE_CAP_LOST_FIRST << gSaveBlock.file.mCharacter);
}

void PlayerRegainCap(void) {
    if (!SaveData::CanPlayerHaveCap())
        return;
    gSaveBlock.file.flags1 &= ~(SAVE_FILE_CAP_LOST_FIRST << gSaveBlock.file.mCharacter);
    ClearCapHeldByToad();
}

extern "C" int IsCapHeldByToad(void) {
    if (!SaveData::CanPlayerHaveCap())
        return 0;
    return gSaveBlock.file.flags1 & (0x8000000u << gSaveBlock.file.mCharacter);
}

void SetCapHeldByToad(void) {
    if (!SaveData::CanPlayerHaveCap())
        return;
    gSaveBlock.file.flags1 |= (SAVE_FILE_CAP_TOAD_FIRST << gSaveBlock.file.mCharacter);
}

void ClearCapHeldByToad(void) {
    if (!SaveData::CanPlayerHaveCap())
        return;
    gSaveBlock.file.flags1 &= ~(SAVE_FILE_CAP_TOAD_FIRST << gSaveBlock.file.mCharacter);
}

int SaveData::NumGlowingRabbitsFound() {
    int count = 0;
    int f = gSaveBlock.file.flags2;
    unsigned int mask = FILE_FLAGS2_GLOWING_RABBIT_0;
    int i = 0;
    do {
        i++;
        if (f & mask)
            count++;
        mask <<= 1;
    } while (i < NUM_GLOWING_RABBITS);
    return count;
}

void MarkGlowingRabbitFound(void) {
    int count = SaveData::NumGlowingRabbitsFound();
    gSaveBlock.file.flags2 |= (FILE_FLAGS2_GLOWING_RABBIT_0 << count);
    if (count >= SAVE_NUM_RABBITS_FOR_FLAG)
        gSaveBlock.file.flags1 |= SAVE_FILE_ALL_RABBITS;
}

s32 SaveData::IsCharacterUnlocked(u32 character) {
    return gSaveBlock.file.flags2 & (1 << character);
}

void SaveData::SetCharacterIntro(s32 character) {
    gSaveBlock.file.flags2 |= 1 << character;
}

int NumRabbitsCaught(void) {
    int count = 0;
    int i;
    int f = gSaveBlock.file.minigameRabbits;
    for (i = 0; i < NUM_MINIGAME_RABBITS; i++) {
        if (f & (1 << i))
            count++;
    }
    return count;
}

extern "C" int IsRabbitCaught(int rabbit, int character) {
    if (character < 0) {
        int f = gSaveBlock.file.minigameRabbits;
        int m = SAVE_RABBIT_ALL_BITS << (rabbit * SAVE_CHARACTER_BITS);
        return (f & m) == m;
    } else {
        int f = gSaveBlock.file.minigameRabbits;
        return f & (1 << (character | (rabbit << 2)));
    }
}

void CollectMinigameKey(int rabbit, int character) {
    int minigame = (rabbit << 2) | character;
    gSaveBlock.file.minigameRabbits |= 1 << minigame;
    UnlockMinigame(minigame);
}

int IsCannonOpen(int n) {
    return gSaveBlock.file.cannonFlags & (1 << n);
}

void OpenCannon(int n) {
    gSaveBlock.file.cannonFlags |= 1 << n;
}

int IsCannonOpenInLevel(s8 levelID) {
    return IsCannonOpen(SublevelToLevel(levelID));
}

void OpenCannonInLevel(s8 levelID) {
    OpenCannon(SublevelToLevel(levelID));
}

int IsStarCollected(s32 courseID, s32 starID) {
    return ((1 << starID) & gCourseStarBits[courseID]) & 0xff;
}

void CollectStar(int courseID, int starID) {
    gCourseStarBits[courseID] |= 1 << starID;
    gLastCollectedStarId = starID;
}

u8 SaveData::CountStarsCollectedInLevel(u32 courseID) {
    u8 count = 0;
    s32 star;
    for (star = 0; star < SAVE_STARS_PER_COURSE; star++) {
        if (IsStarCollected(courseID, star))
            count++;
    }
    return count;
}

extern "C" u8 CountStarsCollectedInLevelToDisplay(s32 courseID) {
    u8 total;
    s32 course;
    if (courseID <= 0xe)
        return SaveData::CountStarsCollectedInLevel(courseID);
    total = 0;
    course = 0xf;
    do {
        total = (total + SaveData::CountStarsCollectedInLevel(course)) & 0xff;
        course++;
    } while (course <= 0x1d);
    return total;
}

int IsStarCollectedInLevel(s8 levelID, s32 starID) {
    return IsStarCollected(SublevelToLevel(levelID), starID);
}

void CollectStarInLevel(s8 levelID, s32 starID) {
    CollectStar(SublevelToLevel(levelID), starID);
}

u8 NumStars(void) {
    u8 count = 0;
    s8 level = 0;
    s32 star;
    for (level = 0; level < SAVE_NUM_COURSES; level++) {
        for (star = 0; star < SAVE_STAR_BITS; star++) {
            if (IsStarCollected(level, star))
                count++;
        }
    }
    return count;
}

u8 SaveData::GetCoinRecord(u32 courseID) {
    return gCourseCoinRecords[courseID];
}

void SaveData::SetCoinRecordIfHigher(int courseID, u8 coins) {
    if (coins > gCourseCoinRecords[courseID])
        gCourseCoinRecords[courseID] = coins;
}

int IsMinigameUnlocked(int minigame) {
    return gSaveBlock.mg.unlocked & (1 << minigame);
}

void UnlockMinigame(int minigame) {
    gSaveBlock.mg.unlocked |= 1 << minigame;
}

int IsMinigameUnseen(int minigame) {
    int res;
    if (minigame < SAVE_MINIGAMES_IN_LO_WORD) {
        res = !(gSaveBlock.mg.seenLo & (1 << minigame));
    } else {
        res = !(gSaveBlock.mg.seenHi & (1 << (minigame - SAVE_MINIGAMES_IN_LO_WORD)));
    }
    return res;
}

void MarkMinigameSeen(int minigame) {
    if (minigame < SAVE_MINIGAMES_IN_LO_WORD)
        gSaveBlock.mg.seenLo |= 1 << minigame;
    gSaveBlock.mg.seenHi |= 1 << (minigame - SAVE_MINIGAMES_IN_LO_WORD);
}

int GetMinigameRecord(int table, int index) {
    return gMinigameRecords[table][index];
}

void SetMinigameRecord(int table, int index, int value) {
    gMinigameRecords[table][index] = value;
}
