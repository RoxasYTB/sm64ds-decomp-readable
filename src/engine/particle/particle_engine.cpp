#include "base_types.h"
#include "engine/heap/heap_core.h"
#include "game/game_decls.h"
#include "msl/msl_string.h"
#include "engine/model/model_simple.h"
#include "engine/particle/particle_effects.h"
#include "engine/particle/particle_texture_data.h"
#include "engine/particle/particle_pool.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "nitro/os/os_cache_ops.h"
#include "engine/heap/memory_api.h"
#include "engine/particle/particle_resource.h"

#define PAL_LOW_ALIGN      8
#define PAL_HIGH_ALIGN     16
#define PARTICLE_POLYID_MIN 0x1a
#define PARTICLE_POLYID_MAX 0x3e
#define PARTICLE_POLYGON_ATTR 0x8000
#define LZ77_MAGIC_SIZE    4
#define LZ77_SIZE_SHIFT    8
#define SPL_FLAG_SELF_DESTRUCT 0x4000

void ParticleManager_DrawAll(Particle::Manager *manager, Matrix4x3 *renderState);
extern "C" {
void DecompressLZ16(const void* src, void* dst);
}

extern Matrix4x3 gViewMtx;
extern u32 sParticlePalVramLowCursor;
extern u32 sParticlePalVramHighCursor;
extern signed char gCurrentSublevel;

#pragma cplusplus off
unsigned char sLz77Magic[8] = {'L', 'Z', '7', '7'};
#pragma cplusplus on

dPa_c::dPa_c() {
    gParticleControl = this;
    mManager = 0;
    mRunningSlidingDustSystemID = 0;
    mMegaRunningSlidingDustSystemID = 0;
    mBigSplashSystemID = 0;
    mSplashSystemID = 0;
    mBubbleSystemID = 0;
    mRippleSystemID = 0;
    mRedFlameSystemID = 0;
    mBlueFlameSystemID = 0;
    mFlamethrowerRedASystemID = 0;
    mFlamethrowerRedBSystemID = 0;
    mFitWaterRaisedCallback.waterOffset = FX32_CONST(75);
}

dPa_c::~dPa_c() {
    if (sParticleHeapBase != 0) {
        mLevel.cleanup();
        ::operator delete[](sParticleHeapBase);
        sParticleHeapBase = 0;
    }
    if (mResourceFile != (void *)gEmbeddedParticleResource) {
        Memory::Deallocate(mResourceFile);
    }
    gParticleControl = 0;
}

extern "C" char *Particle_AllocFromHeap(int size) {
    char *block = (char *)sParticleHeapCursor;
    sParticleHeapCursor = block + size;
    return block;
}

namespace Particle {
u32 Texture::AllocTexVram(u32 size, bool isTexel4x4)
{
    if (isTexel4x4) {
        u32 address = sParticleTex4x4VramCursor;
        sParticleTex4x4VramCursor = address + size;
        return address;
    }

    return dExtSimpleModel_c::GetVramOffset(size);
}

u32 Texture::AllocPalVram(u32 size, bool fromLowAddress)
{
    if (fromLowAddress) {
        u32 alignedSize = (size + PAL_LOW_ALIGN - 1) & ~(PAL_LOW_ALIGN - 1);
        u32 address = sParticlePalVramLowCursor;
        sParticlePalVramLowCursor = address + alignedSize;
        return address;
    }

    u32 alignedSize = (size + PAL_HIGH_ALIGN - 1) & ~(PAL_HIGH_ALIGN - 1);
    u32 address = sParticlePalVramHighCursor - alignedSize;
    sParticlePalVramHighCursor = address;
    return address;
}
}

#define PARTICLE_HEAP_SIZE          0x8c00
#define PARTICLE_NUM_SYSTEMS        40
#define PARTICLE_NUM_PARTICLES      256
#define PARTICLE_HEAP_SIZE_BOSS     0xa800
#define PARTICLE_NUM_SYSTEMS_BOSS   64
#define PARTICLE_NUM_PARTICLES_BOSS 320
#define PA_SUBLEVEL_KOOPA1_BOSS     0x24
#define PA_SUBLEVEL_KOOPA2_BOSS     0x26
#define PA_SUBLEVEL_KOOPA3_BOSS     0x28

void dPa_c::Initialise() {
    signed char v = gCurrentSublevel;
    unsigned int allocSize = PARTICLE_HEAP_SIZE;
    int countA = PARTICLE_NUM_SYSTEMS;
    int countB = PARTICLE_NUM_PARTICLES;

    if (v == PA_SUBLEVEL_KOOPA1_BOSS || v == PA_SUBLEVEL_KOOPA2_BOSS || v == PA_SUBLEVEL_KOOPA3_BOSS) {
        countA = PARTICLE_NUM_SYSTEMS_BOSS;
        countB = PARTICLE_NUM_PARTICLES_BOSS;
        allocSize = PARTICLE_HEAP_SIZE_BOSS;
    }

    {
        char *base = (char *)::operator new[](allocSize);
        char* end = base + allocSize;
        sParticleHeapBase = base;
        sParticleHeapCursor = base;
        sParticleHeapEnd = end;
    }

    sParticleTex4x4VramCursor = Vram_GetTex4x4TexelDataStart();
    sParticlePalVramLowCursor = Vram_GetPaletteStart();
    sParticlePalVramHighCursor = Vram_GetPaletteEnd();

    mManager = (Particle::Manager *)SPLManager_New(Particle_AllocFromHeap, countA, countB, PARTICLE_POLYID_MIN, PARTICLE_POLYID_MAX);
    mManager->mPolygonAttr = PARTICLE_POLYGON_ATTR;

    if (memcmp((u8 *)gEmbeddedParticleResource, sLz77Magic, LZ77_MAGIC_SIZE) != 0) {
        mResourceFile = (void *)gEmbeddedParticleResource;
    } else {
        char *file = (char *)gEmbeddedParticleResource;
        u32 size = *(u32 *)(file + LZ77_MAGIC_SIZE) >> LZ77_SIZE_SHIFT;
        void *dst = Memory::Allocate(size);
        DecompressLZ16(file + LZ77_MAGIC_SIZE, dst);
        DC_StoreRange(dst, size);
        mResourceFile = dst;
    }

    SPLManager_LoadResources(mManager, (char *)mResourceFile);
    SPLManager_UploadTexturesEx(mManager, (u32(*)(u32, u32))Particle::Texture::AllocTexVram);
    SPLManager_UploadPalettesEx(mManager, (u32(*)(u32, u32))Particle::Texture::AllocPalVram);

    if (mResourceFile != (void *)gEmbeddedParticleResource) {
        Heap *heap = Memory::defaultHeapPtr;
        allocSize = ((ParticleResourceHeader *)mResourceFile)->residentSize;
        heap->_Sizeof(mResourceFile);
        heap->Reallocate(mResourceFile, allocSize);
    }
}

void dPa_c::Update() {
    mLevel.execute();
    SPLManager_Update(mManager);
}

namespace Particle {
void RenderAll()
{
    dPa_c *particle = gParticleControl;
    if (!particle)
        return;

    ParticleManager_DrawAll(particle->mManager, &gViewMtx);
}

void *System::NewSimple(u32 uniqueID, fx32 x, fx32 y, fx32 z) {
    Vector3 pos;
    pos.x = x >> 3;
    pos.y = y >> 3;
    pos.z = z >> 3;
    return gParticleControl->mManager->AddSystem(uniqueID, pos);
}

System *System::FromUniqueID(u32 uniqueID) {
    dPa_c::level_c::emitter_c *emitter = gParticleControl->mLevel.get(uniqueID);
    return emitter->mEmitter;
}

int System::New(u32 uniqueID, u32 definitionID, fx32 x, fx32 y, fx32 z, const Vector3_16f *dir,
                dPa_c::level_c::callback_c *callback) {
    dPa_c::level_c::emitter_c *found;
    dPa_c::level_c *level;
    dPa_c::level_c::emitter_c *emitter;
    Vector3 pos;
    pos.x = x >> 3;
    level = &gParticleControl->mLevel;
    pos.y = y >> 3;
    pos.z = (z >> 1) >> 2;
    found = level->get(uniqueID);
    emitter = found;
    if (emitter) {
        System *system;
        dPa_c::level_c::callback_c *entryCallback;
        emitter->mStatus = 1;
        system = emitter->mEmitter;
        system->position.x = pos.x;
        system->position.y = pos.y;
        system->position.z = pos.z;
        if (dir != 0) {
            system->direction.x = dir->x;
            system->direction.y = dir->y;
            system->direction.z = dir->z;
        }
        entryCallback = emitter->mCallback;
        if (entryCallback != 0) {
            entryCallback->SpawnParticles(*system);
        }
        return emitter->mId;
    }
    return level->entry(definitionID, pos, dir, callback);
}
}

namespace Particle {
u32 System::NewCheckWater(u32 uniqueID, u32 effectID, fx32 x, fx32 y, fx32 z,
                          const Vector3_16f *dir) {
    return New(uniqueID, effectID, x, y, z, dir, &gParticleControl->mCheckWaterCallback);
}

u32 System::NewCheckWaterRipple(u32 uniqueID, u32 effectID, fx32 x, fx32 y, fx32 z,
                                const Vector3_16f *dir) {
    return New(uniqueID, effectID, x, y, z, dir, &gParticleControl->mCheckWaterRippleCallback);
}

u32 System::NewFitWater(u32 uniqueID, u32 effectID, fx32 x, fx32 y, fx32 z,
                        const Vector3_16f *dir) {
    return New(uniqueID, effectID, x, y, z, dir, &gParticleControl->mFitWaterCallback);
}

u32 System::NewFitWaterRaised(u32 uniqueID, u32 effectID, fx32 x, fx32 y, fx32 z,
                              const Vector3_16f *dir) {
    return New(uniqueID, effectID, x, y, z, dir, &gParticleControl->mFitWaterRaisedCallback);
}

u32 System::NewCheckYogan(u32 uniqueID, u32 effectID, fx32 x, fx32 y, fx32 z,
                          const Vector3_16f *dir) {
    return New(uniqueID, effectID, x, y, z, dir, &gParticleControl->mCheckYoganCallback);
}
}

namespace Particle {
u32 System::NewWeather(u32 uniqueID, u32 effectID, fx32 x, fx32 y, fx32 z, const Vector3_16f *dir,
                       u8 numWeatherEffectsNow) {
    dPa_c::level_c::clipCallback_c *callback = &gParticleControl->mWeatherCallback;
    callback->enabled = numWeatherEffectsNow;
    return New(uniqueID, effectID, x, y, z, dir, callback);
}

u32 System::NewCleanParticle(u32 uniqueID, u32 effectID, fx32 x, fx32 y, fx32 z,
                             const Vector3_16f *dir) {
    return New(uniqueID, effectID, x, y, z, dir, &gParticleControl->mCleanParticleCallback);
}

void RunningSlidingDustAt(fx32 x, fx32 y, fx32 z) {
    gParticleControl->mRunningSlidingDustSystemID =
        System::New(gParticleControl->mRunningSlidingDustSystemID, kPtclRunningDust, x, y, z, 0,
                    &gParticleControl->mRunningSlidingDustCallback);
}
}

namespace Particle {
void MegaRunningSlidingDustAt(fx32 x, fx32 y, fx32 z) {
    gParticleControl->mMegaRunningSlidingDustSystemID =
        System::New(gParticleControl->mMegaRunningSlidingDustSystemID, kPtclMegaRunningDust, x, y,
                    z, 0, &gParticleControl->mMegaRunningSlidingDustCallback);
}
}

namespace Particle {
void System::NewBigSplash(fx32 x, fx32 y, fx32 z) {
    gParticleControl->mBigSplashSystemID = New(gParticleControl->mBigSplashSystemID, kPtclBigSplash,
                                               x, y, z, 0, &gParticleControl->mBigSplashCallback);
}
}

namespace Particle {
u32 System::NewSplash(fx32 x, fx32 y, fx32 z) {
    dPa_c *particle = gParticleControl;
    u32 result =
        New(particle->mSplashSystemID, kPtclSplash, x, y, z, 0, &particle->mBigSplashCallback);
    gParticleControl->mSplashSystemID = result;
    return result;
}

u32 System::NewBubble(fx32 x, fx32 y, fx32 z) {
    dPa_c *particle = gParticleControl;
    u32 result =
        New(particle->mBubbleSystemID, kPtclBubble, x, y, z, 0, &particle->mBubbleCallback);
    gParticleControl->mBubbleSystemID = result;
    return result;
}
}

namespace Particle {
u32 System::NewRipple(fx32 x, fx32 y, fx32 z) {
    dPa_c *particle = gParticleControl;
    u32 result =
        New(particle->mRippleSystemID, kPtclRipple, x, y, z, 0, &particle->mRippleCallback);
    gParticleControl->mRippleSystemID = result;
    return result;
}
}

namespace Particle {
u32 System::NewRedFlame(fx32 x, fx32 y, fx32 z) {
    dPa_c *particle = gParticleControl;
    u32 result =
        New(particle->mRedFlameSystemID, kPtclObjRedFire, x, y, z, 0, &particle->mRedFlameCallback);
    gParticleControl->mRedFlameSystemID = result;
    return result;
}

u32 System::NewBlueFlame(fx32 x, fx32 y, fx32 z) {
    dPa_c *particle = gParticleControl;
    u32 result = New(particle->mBlueFlameSystemID, kPtclObjBlueFire, x, y, z, 0,
                     &particle->mBlueFlameCallback);
    gParticleControl->mBlueFlameSystemID = result;
    return result;
}

void System::NewFlamethrowerRedA(fx32 x, fx32 y, fx32 z, s16 scale, s16 velocity) {
    gParticleControl->mFlamethrowerRedACallback.scale = scale;
    gParticleControl->mFlamethrowerRedACallback.velocity = velocity;
    gParticleControl->mFlamethrowerRedASystemID =
        New(gParticleControl->mFlamethrowerRedASystemID, kPtclFlamethrowerRedA, x, y, z, 0,
            &gParticleControl->mFlamethrowerRedACallback);
}

void System::NewFlamethrowerRedB(fx32 x, fx32 y, fx32 z, s16 scale, s16 velocity) {
    gParticleControl->mFlamethrowerRedBCallback.scale = scale;
    gParticleControl->mFlamethrowerRedBCallback.velocity = velocity;
    gParticleControl->mFlamethrowerRedBSystemID =
        New(gParticleControl->mFlamethrowerRedBSystemID, kPtclFlamethrowerRedB, x, y, z, 0,
            &gParticleControl->mFlamethrowerRedBCallback);
}

void System::NewFlamethrowerBlueA(fx32 x, fx32 y, fx32 z, s16 scale, s16 velocity) {
    gParticleControl->mFlamethrowerBlueACallback.scale = scale;
    gParticleControl->mFlamethrowerBlueACallback.velocity = velocity;
    gParticleControl->mFlamethrowerBlueASystemID =
        New(gParticleControl->mFlamethrowerBlueASystemID, kPtclFlamethrowerBlueA, x, y, z, 0,
            &gParticleControl->mFlamethrowerBlueACallback);
}

void System::NewFlamethrowerBlueB(fx32 x, fx32 y, fx32 z, s16 scale, s16 velocity) {
    gParticleControl->mFlamethrowerBlueBCallback.scale = scale;
    gParticleControl->mFlamethrowerBlueBCallback.velocity = velocity;
    gParticleControl->mFlamethrowerBlueBSystemID =
        New(gParticleControl->mFlamethrowerBlueBSystemID, kPtclFlamethrowerBlueB, x, y, z, 0,
            &gParticleControl->mFlamethrowerBlueBCallback);
}
}

namespace Particle {
void SetSelfDestructFlag(u32 definitionID)
{
    gParticleControl->mManager->mDefinitions[definitionID].data->flags |= SPL_FLAG_SELF_DESTRUCT;
}
}
