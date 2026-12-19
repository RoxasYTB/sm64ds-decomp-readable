#ifndef DSMT_FILE_CACHE_H
#define DSMT_FILE_CACHE_H

#include "base_types.h"
#include "menu/core/menu_file_ids.h"

#ifdef __cplusplus
extern "C" {
#endif

extern const u16 g_file_cache_file_ids[FILE_CACHE_SLOT_COUNT];

void* file_cache_get(int idx);
void file_cache_release(int idx);

#ifdef __cplusplus
}
#endif

void file_cache_init(int load_value, int release_value);
void file_cache_release_all(void);

#endif
