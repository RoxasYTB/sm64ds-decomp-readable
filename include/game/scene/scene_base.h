#ifndef DSCENE_C_H
#define DSCENE_C_H

#include "game/framework/process_base.h"

struct dFdBrightness_c;

extern "C" mHeap::Heap_t *GAME_HEAP_PTR;

#define FADE_COLOR_BLACK 0x0000
#define FADE_COLOR_WHITE 0x7fff

#define ENTRY_START_NEW         0
#define ENTRY_START_FROM_COURSE 1
#define ENTRY_START_REMATCH     2

struct dScene_c : dBase_c {
    dScene_c();

    virtual ~dScene_c() {}

    void operator delete(void *ptr) {
        Memory::Deallocate(ptr, GAME_HEAP_PTR);
    }

    virtual bool BeforeInitResources();
    virtual void AfterInitResources(u32 vfSuccess);
    virtual int  BeforeCleanupResources();
    virtual void AfterCleanupResources(u32 vfSuccess);
    virtual int  BeforeBehavior();
    virtual void AfterBehavior(u32 vfSuccess);
    virtual int  BeforeRender();
    virtual void AfterRender(u32 vfSuccess);

    bool ResetFadersAndSound();

    static void SetFaders(dFdBrightness_c *fader);
    static void SetAndStopColorFader();
    static void StartSceneFade(u32 sceneID, u32 param, u16 fadeColor);
    static int  SetSceneToSpawn(u32 sceneID, u32 param);
    static int  SpawnIfNecessary();
    static void PrepareToSpawnBoot();
    static void Initialise3dGraphics();
    static void ResetHardwareRegisters();
};

inline dScene_c::dScene_c()
{
    pauseFlags |= FBASE_PAUSE_CHILDREN;
    pauseFlags |= FBASE_HIDE_CHILDREN;
}

typedef char dScene_c_size_must_be_0x50[sizeof(dScene_c) == 0x50 ? 1 : -1];

#endif
