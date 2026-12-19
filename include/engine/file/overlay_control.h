#ifndef SYSTEM_OVERLAY_H
#define SYSTEM_OVERLAY_H

#include "base_types.h"

#ifdef __cplusplus
extern "C" {
#endif

extern int OVERLAY_0_ID;
extern int OVERLAY_1_ID;
extern int OVERLAY_2_ID;
extern int OVERLAY_3_ID;
extern int OVERLAY_4_ID;
extern int OVERLAY_5_ID;
extern int OVERLAY_6_ID;
extern int OVERLAY_7_ID;
extern int OVERLAY_60_ID;
extern int OVERLAY_75_ID;
extern int OVERLAY_98_ID;
extern int OVERLAY_100_ID;
extern int OVERLAY_102_ID;

extern u8 g_overlay75_loaded;
extern int g_kept_scene_overlay;

int is_minigame_actor_id(unsigned int);
int get_scene_overlay_id(int);
void load_overlay_group(int);
void unload_overlay_group(int);
int load_scene_overlay_before_create(int);
void keep_scene_overlay_after_delete(int);
void run_scene_overlay_hooks(int);
void install_scene_overlay_hooks(void);

#ifdef __cplusplus
}
#endif

#endif
