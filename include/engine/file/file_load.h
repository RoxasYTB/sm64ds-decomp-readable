#ifndef FILELOADER_H
#define FILELOADER_H

#include "base_types.h"

#ifdef __cplusplus
extern "C" {
#endif

extern const char *g_failed_file_call_name;

int alloc_asset_handle_table(int);
void set_asset_handle_file_id(unsigned int, int);
int convert_path_to_file_id(const char *);
void initialize_asset_handle_table(void);

void load_overlay(int);
void unload_overlay(int);
void reset_overlay_slots(void);

#ifdef __cplusplus
}
#endif

#endif
