#include "types.h"

/* ProfileId.h values, spelled here so that no enum joins this file: the scenes, then the minigame profiles. */
#define SCENE_PROFILE_DSMT       1
#define SCENE_PROFILE_TITLE      2
#define SCENE_PROFILE_STAGE      3
#define SCENE_PROFILE_STAR_SELECT 4
#define SCENE_PROFILE_MINIGAME   5
#define SCENE_PROFILE_ENTRY      6
#define SCENE_PROFILE_RESULT     7
#define SCENE_PROFILE_GAME_OVER  8
#define SCENE_PROFILE_MULTIBOOT  0x168
#define MG_PROFILE_FIRST         0x169 /* PROFILE_MG_CUP + 1 .. PROFILE_MG_*: the minigame scenes */
#define MG_PROFILE_LAST          0x186
#define SCENE_HOOK_STOP          3 /* the create hook's result that stops the create */
#define SCENE_HOOK_CONTINUE      2 /* the create hook's result that lets it go on */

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

/* Load overlay id, if any (-1 is none); overlay 6 loads overlay 4 first. */
void LoadOverlayGroup(int id) {
    if (id == -1)
        return;
    if (id == (int)&OVERLAY_6_ID)
        LoadOverlay((int)&OVERLAY_4_ID);
    LoadOverlay(id);
}

/* Unload overlay id, if any (-1 is none); overlay 6 takes overlay 4 out
   with it. */
void UnloadOverlayGroup(int id) {
    if (id == -1)
        return;
    UnloadOverlay(id);
    if (id != (int)&OVERLAY_6_ID)
        return;
    UnloadOverlay((int)&OVERLAY_4_ID);
}

/* The create hook InstallSceneOverlayHooks installs: before process id is created
   (RunBeforeCreateHook), load its scene overlay (GetSceneOverlayID), unless it
   is the one the delete hook kept loaded, which is taken over instead.
   The overlay kept before it is unloaded. Id 6 also loads overlay 75
   once. A failed load (Link_HasFileReadFailed) returns 3, which stops the create;
   else 2. */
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

/* The delete hook InstallSceneOverlayHooks installs (RunAfterDeleteHook, after a process
   is cleaned up): keep the process's scene overlay loaded in gKeptSceneOverlay
   for the next create hook, unloading the one kept before. Deleting id 1
   also unloads overlay 75. */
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

/* Run both create hooks for one scene ID. */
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
