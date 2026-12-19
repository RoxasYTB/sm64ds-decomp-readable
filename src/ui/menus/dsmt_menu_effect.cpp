//cpp
/* dsmt_menu_effect -- ov007 unit: 11 functions, .text only.
 *
 * The title menu's particle-effect module. ov007 is the title and
 * file-select menu program that dScDSMT_c hosts; outside dScDSMT_c it has
 * no ROM RTTI or vtable, so no class name is claimed; the file is named
 * after its module.
 *
 * What the code does. MenuEffect_Create (called from the menu's init
 * dispatcher, StartMenu) takes a 0x3c00-byte block from the
 * "Effect" heap, makes a particle manager whose allocator is the bump
 * allocator MenuEffect_Alloc over that block, clears the two system
 * slots gMenuEffectSystems[0..1] and hands the manager menu file 0x17
 * (FileCache_Get). MenuEffect_Destroy (called from
 * Menu_Shutdown, which tears every menu module down) releases file
 * 0x17 and frees the block.
 * MenuEffect_UploadVram seeds the four counters gMenuEffectPaletteVramHigh..
 * gMenuEffectTextureVramLow and installs MenuEffect_AllocTextureVram / MenuEffect_AllocPaletteVram as manager
 * callbacks; each callback returns one counter and moves it by its
 * argument. MenuEffect_Spawn spawns a system into an empty slot,
 * MenuEffect_Remove / MenuEffect_RemoveAll remove one or both, MenuEffect_GetSystem returns a slot and
 * MenuEffect_UpdateAndDraw runs the manager.
 *
 * Edges: every function here touches this module's bss block
 * (gMenuEffectPaletteVramHigh up to gGlyphSheetFirstTile) or calls one that does, and nothing outside the
 * range touches it. The previous function, Display_Create, is a
 * helper of Work_CreateDisplay and touches none of it; the next one,
 * MenuText_ClearMainPlane, belongs to the module whose bss block starts at
 * gGlyphSheetFirstTile.
 *
 * Emission order: mwccarm 2004/b56 emits one .text section per function in
 * the reverse of source order, so the highest-address function is written
 * first here and the functions come out in ROM order.
 *
 */
#include "Particle__Manager.h"
#include "Particle__System.h"
#include "Ov007MenuMem.h"
#include "file_cache_ids.h"

#define MENU_EFFECT_HEAP_SIZE      0x3c00 /* bytes of the "Effect" heap block */
#define MENU_EFFECT_SYSTEMS        2      /* particle systems the manager holds (gMenuEffectSystems) */
#define MENU_EFFECT_PARTICLES      200    /* particles the manager holds */
#define MENU_EFFECT_POLYGON_ID_MIN 0x23   /* polygon IDs the particles draw with */
#define MENU_EFFECT_POLYGON_ID_MAX 0x25

extern "C" void SPLManager_Update(Particle::Manager *);
void ParticleManager_DrawAll(Particle::Manager *, Matrix4x3 *);
void ParticleManager_FreeSystemParticles(Particle::Manager *, Particle::System *);
extern "C" int SPLManager_UploadTexturesEx(Particle::Manager *, u32 (*allocTexVram)(u32, u32));
extern "C" int SPLManager_UploadPalettesEx(Particle::Manager *, u32 (*allocPalVram)(u32, u32));
extern "C" char *SPLManager_New(char *(*alloc)(int), int, int, int, unsigned short);
extern "C" void SPLManager_LoadResources(Particle::Manager *, char *);
int Vram_GetTexEnd(void);
extern "C" int Vram_GetPaletteEnd(void);

extern int Texture_GetNextTextureSlot(void);
extern int Texture_GetNextPaletteSlot(void);
extern "C" void FileCache_Release(int);
extern "C" void *FileCache_Get(int);

extern char gMenuEffectHeapName[];
int gMenuEffectPaletteVramHigh;
int gMenuEffectPaletteVramLow;
int gMenuEffectTextureVramHigh;
int gMenuEffectTextureVramLow;
int gMenuEffectHeapUsed;
char *gMenuEffectHeap;
Particle::Manager *gMenuEffectManager;
Particle::System *gMenuEffectSystems[2];

/* Texture VRAM for the particle manager: 4x4 texels from the low end, others from the high end. */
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

/* Palette VRAM for the particle manager: from the low end when asked, else from the high end. */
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

/* The particle manager's allocator: bumps through the effect block. */
char *MenuEffect_Alloc(int x) {
    char *rv = gMenuEffectHeap + gMenuEffectHeapUsed;
    gMenuEffectHeapUsed += (x << 1) - (x & ~3); /* x doubled, less x rounded down to a multiple of 4 */
    return rv;
}

/* Builds the particle manager over a 0x3c00-byte "Effect" block and loads mdst_kira1_spa.bin (slot 0x17). */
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

/* Seeds the four VRAM bump counters, then uploads the manager's textures and palettes through them. */
extern "C" void MenuEffect_UploadVram(void) {
    gMenuEffectTextureVramLow = Texture_GetNextTextureSlot();
    gMenuEffectTextureVramHigh = Vram_GetTexEnd();
    gMenuEffectPaletteVramLow = Texture_GetNextPaletteSlot();
    gMenuEffectPaletteVramHigh = Vram_GetPaletteEnd();
    SPLManager_UploadTexturesEx(gMenuEffectManager, MenuEffect_AllocTextureVram);
    SPLManager_UploadPalettesEx(gMenuEffectManager, MenuEffect_AllocPaletteVram);
}

/* Releases slot 0x17 and frees the effect block. */
void MenuEffect_Destroy(void) {
    FileCache_Release(FILE_CACHE_MDST_KIRA1_SPA_BIN);
    if (gMenuEffectHeap == 0)
        return;
    MenuMem_Free(gMenuEffectHeap);
    gMenuEffectHeap = 0;
}

/* Spawns a particle system at pos into slot idx if it is empty; it starts with generation stopped. */
void MenuEffect_Spawn(int idx, void *pos) {
    if (gMenuEffectSystems[idx] == 0) {
        Particle::System *system;
        gMenuEffectSystems[idx] = gMenuEffectManager->AddSystem(0, *static_cast<Vector3 *>(pos));
        system = gMenuEffectSystems[idx];
        system->stopGenerate = 1;
    }
}

/* Removes particle system slot c, if any. */
void MenuEffect_Remove(int c) {
    Particle::System *system = gMenuEffectSystems[c];
    if (!system)
        return;
    ParticleManager_FreeSystemParticles(gMenuEffectManager, system);
    gMenuEffectSystems[c] = 0;
}

/* Removes both particle systems. */
extern "C" void MenuEffect_RemoveAll() {
    int i;
    for (i = 0; i < 2; i++) {
        MenuEffect_Remove(i);
    }
}

/* Particle system slot i, or 0. */
void *MenuEffect_GetSystem(int i) {
    return gMenuEffectSystems[i];
}

/* Steps the particle manager when `update` is set, then draws it with the view matrix. */
void MenuEffect_UpdateAndDraw(Matrix4x3 *viewMatrix, int update) {
    if (update) {
        SPLManager_Update(gMenuEffectManager);
    }
    ParticleManager_DrawAll(gMenuEffectManager, viewMatrix);
}

char gMenuEffectHeapName[] = {'E', 'f', 'f', 'e', 'c', 't', 0, 0};
