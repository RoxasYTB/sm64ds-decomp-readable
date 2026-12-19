#ifndef SYSTEM_FILE_H
#define SYSTEM_FILE_H

#include "base_types.h"
#include "nitro/fs/fs_file_handle.h"
#include "nitro/fs/fs_overlays.h"

#ifdef __cplusplus
extern "C" {
#endif

extern char sMyFSOpenFileName[];
extern char sMyFSOpenFileFastName[];
extern char sMyFSOpenFileDirectName[];
extern char sMyFSReadFileName[];
extern char sMyFSConvertPathToFileIDName[];

void InitFileSystem(void);
unsigned GetLZDecompressedSize(const void *);

void myFS_ReportFailure(const char *);
int myFS_ConvertPathToFileID(FSFileID *, const char *);
int myFS_OpenFileDirect(FSFile *, FSArchive *, u32, u32, u32);
int myFS_OpenFileFast(FSFile *, FSFileID);
int myFS_OpenFile(FSFile *, const char *);
int myFS_ReadFile(FSFile *, void *, int);

int myFS_LoadOverlayInfoFromCard(FSOverlayInfo *, int, int, FSArchive *, u32, u32, u32, u32);
int myFS_LoadOverlayInfo(FSOverlayInfo *, int, int);
int myFS_LoadOverlayImage(FSOverlayInfo *);

#ifdef __cplusplus
}
#endif

#endif
