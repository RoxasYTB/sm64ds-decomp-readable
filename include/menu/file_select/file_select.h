#ifndef DSMT_FILE_SELECT_H
#define DSMT_FILE_SELECT_H

#include "base_types.h"

#ifdef __cplusplus
extern "C" {
#endif

extern int sCopyTargetItemIds[];

void FileSelect_CountStars(void);
void FileSelect_Enter(void);
void FileSelect_OnLeaveFaded(void);
void FileSelect_ResetSlotChoice(void);
void FileSelect_ShowActionButtons(void);
void FileSelect_ShowFileSlots(void);
void FileSelect_Update(void);
void FileSelect_UpdateCopy(void);
void FileSelect_UpdateErase(void);
void FileSelect_UpdateLeave(void);
void FileSelect_UpdateRecordBoard(void);

#ifdef __cplusplus
}
#endif

void FileSelect_OnSlotTapped(int slot);

#endif
