//cpp
/* leftovers:
 * - CopyFileSaveData stays `extern "C"` under its cartridge name: callers in
 *   other TUs link it unmangled, and its body forwards to the member SaveFile.
 * - ClearSaveBlock likewise: the save-block wipe is a free function, kept C.
 * - MI_CpuFill8 and MI_CpuCopy8 are assembly
 *   primitives. Their local declarations below use the signatures at their
 *   definitions in src/engine/mi/MI_Memory.c.
 */
/* arm9/SaveData -- the save-file manager: coin and star records, cannons,
 * character intros, cap-loss flags, file slots and the minigame block,
 * in one .text run. The run also carries the free
 * functions that
 * share this TU's concern: CopyFileSaveData copies a file block and either
 * records the active file or forwards to SaveFile, ClearSaveBlock zeroes the
 * whole save block, and ClearCapHeldByToad..PlayerRegainCap are the cap-flag
 * helpers (clear/set/test the 0x8000000<<character and 0x1000000<<character
 * bits) around NumGlowingRabbitsFound. The 0x8000000<<character bit says a
 * castle Toad holds that character's lost cap: d_a_ply_methods.cpp sets it
 * (SetCapHeldByToad) when a player comes back to the castle capless, the
 * variant-1 Toad in d_a_kinopio.cpp tests it (IsCapHeldByToad) to wear the cap
 * and hand it back, and picking the cap up (PlayerRegainCap, from
 * d_a_obj_mario_cap.cpp) clears it with the lost-cap bit. mwccarm emits .text in reverse source order, so the
 * definitions below run ROM-descending; the roster reads ROM-ascending.
 *
 *   SetMinigameRecord..IsMinigameUnlocked -- minigame record tables, seen and unlock bits.
 *   SetCoinRecordIfHigher..MarkGlowingRabbitFound -- coin and star records, cannons,
 *     minigame keys, character intros, the rabbit-count bit.
 *   NumGlowingRabbitsFound -- rabbit bits 20..27 of the flags word.
 *   ClearCapHeldByToad..PlayerRegainCap -- cap-flag clear/set/test helpers.
 *   PlayerLoseCap..CanPlayerHaveCap -- cap-loss flags on the live block.
 *   SaveCurrentFile..SetDefaultValuesMg -- file and minigame writes.
 *   CopyFileSaveData -- block copy + active-file record / SaveFile forwarder.
 *   EraseSaveFile..EraseAllSaveData -- slot and whole-block resets.
 *   ClearSaveBlock -- zero the save block.
 *
 * Every method is static: the ROM bodies take no `this` and reach the single
 * save block directly, declared here as a SaveBlock object
 * (include/SaveBlock.h): the current file (FileSaveData, 0x44 bytes), the minigame block
 * (MinigameSaveData, 0x2e4 bytes, cart slot 3) and the active-file byte at
 * 0x328. The declaration form matters to the bytes: on an `int[]` view
 * mwccarm keeps the block address in one register across MarkMinigameSeen's
 * branch, while the ROM reloads it per arm, which is what member access on a
 * struct object compiles to. The star bits (0x14), coin records (0x32) and
 * record tables (0x54) are reached through their own data_ symbols, as the
 * ROM's relocations name them.
 */

#include "SaveData.h"
#include "nitro/mi/memory.h"

#define SAVE_FILE_CAP_LOST_FIRST   0x1000000u /* flags1 bits 24 to 27, one per character: the cap is lost */
#define SAVE_FILE_CAP_TOAD_FIRST   0x8000000u /* flags1 bits 27 to 30, one per character: Toad holds the cap */
#define SAVE_FILE_ALL_RABBITS      0x80u      /* flags1 bit 7: seven glowing rabbits found */
#define SAVE_NUM_RABBITS_FOR_FLAG  7
#define SAVE_RABBIT_ALL_BITS       0xf        /* the four character bits of one rabbit */
#define SAVE_CHARACTER_BITS        4          /* a rabbit's caught bits: one per character, a nibble each */
#define SAVE_STARS_PER_COURSE      8          /* bits of gCourseStarBits per course */
#define SAVE_MINIGAMES_IN_LO_WORD  28         /* minigames 0 to 27 are in mg.seenLo, the rest in seenHi */
#define SAVE_READ_RESULT_FRESH     2          /* ReadDataFromCart: no valid data, defaults were set up */

extern "C" {
extern int gMinigameRecords[][5];        /* the minigame record tables, at block + 0x54 */
extern u8 gGameMode;                  /* gate byte read by CanPlayerHaveCap */
extern u8 gCourseCoinRecords[];            /* coin records; local extern: no field on the byte array */
extern unsigned char gCourseStarBits[]; /* star bits per course */
extern unsigned char gLastCollectedStarId;   /* last collected star id */
/* local extern: no header declares it */
extern int SublevelToLevel(int levelID);
}
extern void ClearCapHeldByToad(void); /* forward: called by PlayerRegainCap above its definition */
extern void UnlockMinigame(int minigame); /* forward: defined at the end of this file */

void ClearSaveBlock(void) {
    MI_CpuClear8(&gSaveBlock, sizeof(gSaveBlock));
}

u32 SaveData::EraseAllSaveData() {
    u32 rc;
    rc = SaveData::EraseSaveFile(0, (char *)&gSaveBlock.file);
    rc |= SaveData::EraseSaveFile(1, (char *)&gSaveBlock.file);
    rc |= SaveData::EraseSaveFile(2, (char *)&gSaveBlock.file); // the third save file slot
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

/* Sets flags2 bit (0x100000 << rabbit count). At 7 rabbits, also sets flags1 bit 0x80. */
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

/* A rabbit's minigame key, collected by one character (daObj_Mip_Key_c):
   marks it in the file and unlocks the minigame of the same index. */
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
    return ((1 << starID) & gCourseStarBits[courseID]) & 0xff; // & 0xff: the result is a byte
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

/* The minigame block's helpers, at the bottom of the TU's span. mg.unlocked
 * holds the unlocked-minigame bits: CollectMinigameKey sets bit
 * (rabbit << 2) | character there and in the file's minigameRabbits. mg.seenLo/seenHi are the minigame
 * menu's seen bits (ov005 dScMiniGm_c::IsNew reads "not seen", ClearNew sets
 * one). The record tables at block + 0x54, five words each, are what
 * src/minigames/d_s_mg_base.cpp reads and writes. */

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

/* For minigame < 0x1c the byte store below shifts by a negative count, which
 * on ARM sets no bit; only the word store takes effect. */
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
