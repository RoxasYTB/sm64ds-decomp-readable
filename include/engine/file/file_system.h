#ifndef SYSTEM_FILE_H
#define SYSTEM_FILE_H

#include "base_types.h"
#include "nitro/fs/fs_file_handle.h"
#include "nitro/fs/fs_overlays.h"

#ifdef __cplusplus
extern "C" {
#endif

extern char s_my_fs_open_file_name[];
extern char s_my_fs_open_file_fast_name[];
extern char s_my_fs_open_file_direct_name[];
extern char s_my_fs_read_file_name[];
extern char s_my_fs_convert_path_to_file_id_name[];

void init_file_system(void);
unsigned get_lz_decompressed_size(const void *);

void my_fs_report_failure(const char *);
int myFS_ConvertPathToFileID(FSFileID *, const char *);
int myFS_OpenFileDirect(FSFile *, FSArchive *, u32, u32, u32);
int myFS_OpenFileFast(FSFile *, FSFileID);
int myFS_OpenFile(FSFile *, const char *);
int myFS_ReadFile(FSFile *, void *, int);

int my_fs_load_overlay_info_from_card(FSOverlayInfo *, int, int, FSArchive *, u32, u32, u32, u32);
int myFS_LoadOverlayInfo(FSOverlayInfo *, int, int);
int myFS_LoadOverlayImage(FSOverlayInfo *);

#ifdef __cplusplus
}
#endif

#endif
