#ifndef DSMT_MENU_SOUND_H
#define DSMT_MENU_SOUND_H

#include "base_types.h"
#include "menu/core/menu_sound_ids.h"

#ifdef __cplusplus
extern "C" {
#endif

extern char g_menu_sound_heap_name[];
extern char g_menu_sound_request_heap_name[];
extern int g_menu_sound_seq_ids[MENU_SOUND_COUNT];

int menu_sound_play(int idx);
void menu_sound_stop_all(int arg);

#ifdef __cplusplus
}
#endif

int *menu_sound_update_loops(void);
int menu_sound_start_seq(int idx);
void menu_sound_create(void);
void menu_sound_destroy(void);
void menu_sound_keep_loop(int idx);
void menu_sound_stop(int idx, int arg);
void menu_sound_update_modulation_loop(int frames, int fading_out);
void menu_sound_update_speed_loop(int dx, int dy);
void menu_sound_update_tempo_loop(int v);

#endif
