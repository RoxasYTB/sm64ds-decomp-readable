#ifndef DSMT_FILE_CACHE_H
#define DSMT_FILE_CACHE_H

#include "base_types.h"
#include "menu/core/menu_file_ids.h"

#ifdef __cplusplus
extern "C" {
#endif

extern const u16 gFileCacheFileIds[FILE_CACHE_SLOT_COUNT];

void *FileCache_Get(int idx);
void FileCache_Release(int idx);

#ifdef __cplusplus
}
#endif

void FileCache_Init(int load, int release);
void FileCache_ReleaseAll(void);

#endif
