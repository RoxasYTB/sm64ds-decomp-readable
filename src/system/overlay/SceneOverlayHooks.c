#include "types.h"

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

extern void LoadOverlay(int id);
extern void UnloadOverlay(int id);
extern int OVERLAY_2_ID;
extern int OVERLAY_3_ID;
extern int OVERLAY_4_ID;
extern int OVERLAY_5_ID;
extern int OVERLAY_6_ID;
extern int OVERLAY_7_ID;
extern int OVERLAY_75_ID;
extern unsigned char gOverlay75Loaded;
extern int gKeptSceneOverlay;
extern int Link_HasFileReadFailed(void);

int LoadSceneOverlayBeforeCreate(int actorID);
void KeepSceneOverlayAfterDelete(int actorID);
void UnloadOverlayGroup(int id);
void LoadOverlayGroup(int id);
int GetSceneOverlayID(int id);
int IsMinigameActorID(unsigned int id);

int IsMinigameActorID(unsigned int id) {
    if (id >= MG_PROFILE_FIRST && id <= MG_PROFILE_LAST)
        return 1;
    return 0;
}

int GetSceneOverlayID(int id) {
    if (IsMinigameActorID(id))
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

void LoadOverlayGroup(int id) {
    if (id == -1)
        return;
    if (id == (int)&OVERLAY_6_ID)
        LoadOverlay((int)&OVERLAY_4_ID);
    LoadOverlay(id);
}

void UnloadOverlayGroup(int id) {
    if (id == -1)
        return;
    UnloadOverlay(id);
    if (id != (int)&OVERLAY_6_ID)
        return;
    UnloadOverlay((int)&OVERLAY_4_ID);
}

int LoadSceneOverlayBeforeCreate(int id) {
    int ov;
    int old;

    if ((id == SCENE_PROFILE_ENTRY) && (gOverlay75Loaded == 0)) {
        LoadOverlayGroup((int)&OVERLAY_75_ID);
        if (Link_HasFileReadFailed()) {
            return SCENE_HOOK_STOP;
        }
        gOverlay75Loaded = 1;
    }
    ov = GetSceneOverlayID(id);
    if (ov != (-1)) {
        old = gKeptSceneOverlay;
        if (ov == old) {
            gKeptSceneOverlay = -1;
        } else {
            if (old != (-1)) {
                UnloadOverlayGroup(old);
                gKeptSceneOverlay = -1;
            }
            LoadOverlayGroup(ov);
            if (Link_HasFileReadFailed()) {
                return SCENE_HOOK_STOP;
            }
        }
    }
    return SCENE_HOOK_CONTINUE;
}

void KeepSceneOverlayAfterDelete(int id) {
    if (id == SCENE_PROFILE_DSMT && gOverlay75Loaded != 0) {
        UnloadOverlayGroup((int)&OVERLAY_75_ID);
        gOverlay75Loaded = 0;
    }
    id = GetSceneOverlayID(id);
    if (id == -1) {
        return;
    }
    if (gKeptSceneOverlay != -1) {
        UnloadOverlayGroup(gKeptSceneOverlay);
    }
    gKeptSceneOverlay = id;
}

void RunSceneOverlayHooks(int actorID) {
    LoadSceneOverlayBeforeCreate(actorID);
    KeepSceneOverlayAfterDelete(actorID);
}

void InstallSceneOverlayHooks(void) {
    extern int (*gBeforeCreateHook)(int actorID);
    extern void (*gAfterDeleteHook)(int actorID);
    gBeforeCreateHook = LoadSceneOverlayBeforeCreate;
    gAfterDeleteHook = KeepSceneOverlayAfterDelete;
}
