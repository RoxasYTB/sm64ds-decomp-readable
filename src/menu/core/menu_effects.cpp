#include "engine/particle/particle_pool.h"
#include "engine/particle/particle_engine.h"
#include "menu/core/menu_memory.h"
#include "menu/core/menu_file_ids.h"
#include "engine/model/model_simple.h"
#include "game/game_decls.h"
#include "menu/core/menu_file_cache.h"
#include "menu/core/menu_effects.h"
#include "menu/gfx2d/menu_texture_loader.h"

#define MENU_EFFECT_HEAP_SIZE      0x3c00
#define MENU_EFFECT_SYSTEMS        2
#define MENU_EFFECT_PARTICLES      200
#define MENU_EFFECT_POLYGON_ID_MIN 0x23
#define MENU_EFFECT_POLYGON_ID_MAX 0x25

int gMenuEffectPaletteVramHigh;
int gMenuEffectPaletteVramLow;
int gMenuEffectTextureVramHigh;
int gMenuEffectTextureVramLow;
int gMenuEffectHeapUsed;
char *gMenuEffectHeap;
Particle::Manager *gMenuEffectManager;
Particle::System *gMenuEffectSystems[2];

u32 MenuEffect_AllocTextureVram(u32 size, u32 isTexel4x4) {
    int r;
    if (isTexel4x4) {
        r = gMenuEffectTextureVramLow;
        gMenuEffectTextureVramLow = r + size;
    } else {
        r = gMenuEffectTextureVramHigh - size;
        gMenuEffectTextureVramHigh = r;
    }
    return r;
}

u32 MenuEffect_AllocPaletteVram(u32 size, u32 fromLowAddress) {
    int r;
    if (fromLowAddress) {
        r = gMenuEffectPaletteVramLow;
        gMenuEffectPaletteVramLow = r + size;
    } else {
        r = gMenuEffectPaletteVramHigh - size;
        gMenuEffectPaletteVramHigh = r;
    }
    return r;
}

char *MenuEffect_Alloc(int x) {
    char *rv = gMenuEffectHeap + gMenuEffectHeapUsed;
    gMenuEffectHeapUsed += (x << 1) - (x & ~3);
    return rv;
}

void MenuEffect_Create(void) {
    int i;
    Particle::System *empty;
    gMenuEffectHeap = (char *)MenuMem_Alloc(gMenuEffectHeapName, MENU_EFFECT_HEAP_SIZE);
    gMenuEffectHeapUsed = 0;
    gMenuEffectManager =
        (Particle::Manager *)SPLManager_New(MenuEffect_Alloc, MENU_EFFECT_SYSTEMS, MENU_EFFECT_PARTICLES,
                       MENU_EFFECT_POLYGON_ID_MIN, MENU_EFFECT_POLYGON_ID_MAX);
    i = 0;
    empty = 0;
    do {
        gMenuEffectSystems[i] = empty;
        i++;
    } while (i < MENU_EFFECT_SYSTEMS);
    SPLManager_LoadResources(gMenuEffectManager, static_cast<char *>(FileCache_Get(FILE_CACHE_MDST_KIRA1_SPA_BIN)));
}

void MenuEffect_UploadVram(void) {
    gMenuEffectTextureVramLow = Texture_GetNextTextureSlot();
    gMenuEffectTextureVramHigh = Vram_GetTexEnd();
    gMenuEffectPaletteVramLow = Texture_GetNextPaletteSlot();
    gMenuEffectPaletteVramHigh = Vram_GetPaletteEnd();
    SPLManager_UploadTexturesEx(gMenuEffectManager, MenuEffect_AllocTextureVram);
    SPLManager_UploadPalettesEx(gMenuEffectManager, MenuEffect_AllocPaletteVram);
}

void MenuEffect_Destroy(void) {
    FileCache_Release(FILE_CACHE_MDST_KIRA1_SPA_BIN);
    if (gMenuEffectHeap == 0)
        return;
    MenuMem_Free(gMenuEffectHeap);
    gMenuEffectHeap = 0;
}

void MenuEffect_Spawn(int idx, void *pos) {
    if (gMenuEffectSystems[idx] == 0) {
        Particle::System *system;
        gMenuEffectSystems[idx] = gMenuEffectManager->AddSystem(0, *static_cast<Vector3 *>(pos));
        system = gMenuEffectSystems[idx];
        system->stopGenerate = 1;
    }
}

void MenuEffect_Remove(int c) {
    Particle::System *system = gMenuEffectSystems[c];
    if (!system)
        return;
    ParticleManager_FreeSystemParticles(gMenuEffectManager, system);
    gMenuEffectSystems[c] = 0;
}

void MenuEffect_RemoveAll() {
    int i;
    for (i = 0; i < 2; i++) {
        MenuEffect_Remove(i);
    }
}

void *MenuEffect_GetSystem(int i) {
    return gMenuEffectSystems[i];
}

void MenuEffect_UpdateAndDraw(Matrix4x3 *viewMatrix, int update) {
    if (update) {
        SPLManager_Update(gMenuEffectManager);
    }
    ParticleManager_DrawAll(gMenuEffectManager, viewMatrix);
}

char gMenuEffectHeapName[] = {'E', 'f', 'f', 'e', 'c', 't', 0, 0};
