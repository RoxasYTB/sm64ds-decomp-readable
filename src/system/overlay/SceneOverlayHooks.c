#include "types.h"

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
    if (id >= 0x169 && id <= 0x186)
        return 1;
    return 0;
}

int GetSceneOverlayID(int id) {
    if (IsMinigameActorID(id))
        return (int)&OVERLAY_6_ID;

    switch (id) {
    case 3:
    case 6:
    case 7:
        return (int)&OVERLAY_2_ID;
    case 5:
        return (int)&OVERLAY_5_ID;
    case 1:
        return (int)&OVERLAY_7_ID;
    case 2:
    case 4:
    case 8:
        return (int)&OVERLAY_3_ID;
    case 0x168:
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

    if ((id == 6) && (gOverlay75Loaded == 0)) {
        LoadOverlayGroup((int)&OVERLAY_75_ID);
        if (Link_HasFileReadFailed()) {
            return 3;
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
                return 3;
            }
        }
    }
    return 2;
}

/* The delete hook InstallSceneOverlayHooks installs (RunAfterDeleteHook, after a process
   is cleaned up): keep the process's scene overlay loaded in gKeptSceneOverlay
   for the next create hook, unloading the one kept before. Deleting id 1
   also unloads overlay 75. */
void KeepSceneOverlayAfterDelete(int id) {
    if (id == 1 && gOverlay75Loaded != 0) {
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
