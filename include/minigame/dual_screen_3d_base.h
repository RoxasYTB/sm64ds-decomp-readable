#ifndef DSCMGD3DBASE_C_H
#define DSCMGD3DBASE_C_H
#include "minigame/minigame_scene_base.h"
#include "game/stage/stage_scene.h"
#include "minigame/minigame_camera.h"

struct dScMgD3DBase_c : dScMgBase_c {
    virtual ~dScMgD3DBase_c() {}

    dScMgD3DBase_c() : mDrawSubScreen(0) {}

    void operator delete(void *ptr) {
        Memory::Deallocate(ptr, GAME_HEAP_PTR);
    }

    virtual bool BeforeInitResources();
    virtual void AfterInitResources(u32 vfSuccess);
    virtual void AfterCleanupResources(u32 vfSuccess);
    virtual int  BeforeBehavior();
    virtual int  BeforeRender();
    virtual void AfterRender(u32 vfSuccess);
    virtual int  OnGraphCallback2();
    virtual int  OnGraphCallback3();
    virtual int  GetDisplayMode();
    virtual void OpenMenu();
    virtual void CloseMenu();
    virtual void SaveScreenForMenu();
    virtual void RestoreScreenFromMenu();
    virtual void InitSubScreenBg();
    virtual void InitEngines();

    s32 mSavedSubObjBank;
    u16 mDrawSubScreen;   

    u8 pad_4666[0x6];

    MgCamera mCameras[2];
    dPa_c mParticle;                  

    s32  mUnusedTailWord;                    
};

typedef char dScMgD3DBase_c_size_must_be_0x5004[sizeof(dScMgD3DBase_c) == 0x5004 ? 1 : -1];

#endif
