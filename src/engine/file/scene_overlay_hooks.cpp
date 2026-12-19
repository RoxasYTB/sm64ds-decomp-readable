#include "engine/file/overlay_control.h"
#include "engine/file/file_load.h"
#include "engine/link/wireless_session.h"
#include "game/framework/process_manager.h"

#define SCENE_PROFILE_DSMT       1
#define SCENE_PROFILE_TITLE      2
#define SCENE_PROFILE_STAGE      3
#define SCENE_PROFILE_STAR_SELECT 4
#define SCENE_PROFILE_MINIGAME   5
#define SCENE_PROFILE_ENTRY      6
#define SCENE_PROFILE_RESULT     7
#define SCENE_PROFILE_GAME_OVER  8
#define SCENE_PROFILE_MULTIBOOT  0x168
#define MG_PROFILE_FIRST         0x169
#define MG_PROFILE_LAST          0x186
#define SCENE_HOOK_STOP          3
#define SCENE_HOOK_CONTINUE      2

int is_minigame_actor_id(unsigned int id)
{
    if (id >= MG_PROFILE_FIRST && id <= MG_PROFILE_LAST)
        return 1;
    return 0;
}

int get_scene_overlay_id(int id)
{
    if (is_minigame_actor_id(id))
        return (int)&OVERLAY_6_ID;

    switch (id) {
        case SCENE_PROFILE_STAGE:
        case SCENE_PROFILE_ENTRY:
        case SCENE_PROFILE_RESULT:
            return (int)&OVERLAY_2_ID;
        case SCENE_PROFILE_MINIGAME:
            return (int)&OVERLAY_5_ID;
        case SCENE_PROFILE_DSMT:
            return (int)&OVERLAY_7_ID;
        case SCENE_PROFILE_TITLE:
        case SCENE_PROFILE_STAR_SELECT:
        case SCENE_PROFILE_GAME_OVER:
            return (int)&OVERLAY_3_ID;
        case SCENE_PROFILE_MULTIBOOT:
            break;
    }
    return -1;
}

void load_overlay_group(int id)
{
    if (id == -1)
        return;
    if (id == (int)&OVERLAY_6_ID)
        load_overlay((int)&OVERLAY_4_ID);
    load_overlay(id);
}

void unload_overlay_group(int id)
{
    if (id == -1)
        return;
    unload_overlay(id);
    if (id != (int)&OVERLAY_6_ID)
        return;
    unload_overlay((int)&OVERLAY_4_ID);
}

int load_scene_overlay_before_create(int id)
{
    int ov;
    int old;

    if ((id == SCENE_PROFILE_ENTRY) && (g_overlay75_loaded == 0)) {
        load_overlay_group((int)&OVERLAY_75_ID);
        if (link_has_file_read_failed()) {
            return SCENE_HOOK_STOP;
        }
        g_overlay75_loaded = 1;
    }
    ov = get_scene_overlay_id(id);
    if (ov != (-1)) {
        old = g_kept_scene_overlay;
        if (ov == old) {
            g_kept_scene_overlay = -1;
        } else {
            if (old != (-1)) {
                unload_overlay_group(old);
                g_kept_scene_overlay = -1;
            }
            load_overlay_group(ov);
            if (link_has_file_read_failed()) {
                return SCENE_HOOK_STOP;
            }
        }
    }
    return SCENE_HOOK_CONTINUE;
}

void keep_scene_overlay_after_delete(int id)
{
    if (id == SCENE_PROFILE_DSMT && g_overlay75_loaded != 0) {
        unload_overlay_group((int)&OVERLAY_75_ID);
        g_overlay75_loaded = 0;
    }
    id = get_scene_overlay_id(id);
    if (id == -1) {
        return;
    }
    if (g_kept_scene_overlay != -1) {
        unload_overlay_group(g_kept_scene_overlay);
    }
    g_kept_scene_overlay = id;
}

void run_scene_overlay_hooks(int actor_id_value)
{
    load_scene_overlay_before_create(actor_id_value);
    keep_scene_overlay_after_delete(actor_id_value);
}

void install_scene_overlay_hooks(void)
{
    g_before_create_hook = load_scene_overlay_before_create;
    g_after_delete_hook = keep_scene_overlay_after_delete;
}
