#ifndef FILELOADER_H
#define FILELOADER_H

#include "base_types.h"

#ifdef __cplusplus
extern "C" {
#endif

extern const char *gFailedFileCallName;

int AllocAssetHandleTable(int);
void SetAssetHandleFileID(unsigned int, int);
int ConvertPathToFileID(const char *);
void InitializeAssetHandleTable(void);

void LoadOverlay(int);
void UnloadOverlay(int);
void ResetOverlaySlots(void);

#ifdef __cplusplus
}
#endif

#endif
