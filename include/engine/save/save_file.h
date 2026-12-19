#ifndef SAVEDATA_H
#define SAVEDATA_H
#include "base_types.h"
#include "engine/save/save_section.h"

#ifdef __cplusplus
struct SaveData {
    static void SetDefaultValues(FileSaveData * fsd_);
    static void SetDefaultValuesMg(MinigameSaveData * mg_);

    static int CanPlayerHaveCap();
    static void PlayerLoseCap();
    static int HasPlayerLostCap();
    static u8 GetCoinRecord(u32 courseID);
    static s32 IsCharacterUnlocked(u32 character);
    static void SetCharacterIntro(s32 character);
    static void SetCoinRecordIfHigher(int courseID, u8 coins);
    static u8 CountStarsCollectedInLevel(u32 courseID);
    static int NumGlowingRabbitsFound();

    static int ReadDataFromCart(char* buf, u32 len, u32 slot);
    static int SaveDataToCart(char* data, u32 size, u32 fileID);
    static int ReadFileData(u32 fileID, FileSaveData* dest);
    static int SaveFile(u32 fileID, FileSaveData* data);
    static int EraseSaveFile(u32 fileID, char* saveArea);
    static int SaveCurrentFile();
    static u32 EraseAllSaveData();
    static int SaveMinigames(MinigameSaveData* data);
    static int ReadMinigameData(MinigameSaveData* dest);
};
#endif

#endif
