#ifndef SYSTEM_DEBUG_H
#define SYSTEM_DEBUG_H

#include "base_types.h"

#define ACTOR_DEBUG_NAME_COUNT 0x188
#define STAGE_DEBUG_NAME_COUNT 0x34

#define DEBUG_FONT_LOADED_OFFSET 0x345

#ifdef __cplusplus
extern "C" {
#endif

extern char g_debug_settings[];

extern char* g_actor_debug_names[ACTOR_DEBUG_NAME_COUNT];
extern char* g_stage_debug_names[STAGE_DEBUG_NAME_COUNT];
extern char s_actor_debug_name_error[8];
extern char s_stage_debug_name_not_stage[12];

void set_debug_font_loaded(void);
void clear_debug_font_loaded(void);
void debug_font_boot_stub(void);

char* get_actor_debug_name(unsigned int);
char* get_stage_debug_name(void);

#ifdef __cplusplus
}
#endif

#endif
