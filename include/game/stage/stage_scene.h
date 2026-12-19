#ifndef DSCSTAGE_C_H
#define DSCSTAGE_C_H

#define BG_SCR_TILE_MASK    0x3ff
#define BG_SCR_WIDTH_TILES  32
#define MENU_PLTT_NORMAL    0x1000
#define MENU_PLTT_HIGHLIGHT 0x2000

#include "game/scene/scene_base.h"
#include "engine/model/model_simple.h"
#include "engine/collision/terrain_mesh.h"
#include "engine/render/distance_fog.h"

#define WIPE_MARIO  0
#define WIPE_LUIGI  1
#define WIPE_WARIO  2
#define WIPE_YOSHI  3
#define WIPE_KOOPA  4
#define WIPE_STAR   5
#define WIPE_CIRCLE 6
#define WIPE_COUNT  7

#define LEVEL_RETURN_NONE  0
#define LEVEL_RETURN_EXIT  1
#define LEVEL_RETURN_DEATH 2

#define BOSS_FIGHT_BIT(sublevel) (1 << ((sublevel) - SUBLEVEL_KOOPA1_BOSS))
#define BOSS_FIGHT_SUBLEVEL_BITS                                                     \
    (BOSS_FIGHT_BIT(SUBLEVEL_KOOPA1_BOSS) | BOSS_FIGHT_BIT(SUBLEVEL_KOOPA2_BOSS) |   \
     BOSS_FIGHT_BIT(SUBLEVEL_KOOPA3_BOSS) | BOSS_FIGHT_BIT(SUBLEVEL_EX_MARIO) |      \
     BOSS_FIGHT_BIT(SUBLEVEL_EX_LUIGI) | BOSS_FIGHT_BIT(SUBLEVEL_EX_WARIO))

struct SceneRelated;
struct LVL_Overlay;
struct dExtAnmTexSRT_c;

#include "engine/particle/particle_effects.h"
#include "engine/math/matrix_2d.h"
#include "engine/render/graphics_callback.h"

struct StageArea {
    struct dExtAnmTexSRT_c *mTransformer;

    u8 mShowing;
    u8 pad_05[0x3];
    void *mBlockList;
};

typedef char StageArea_size_must_be_0xc[sizeof(struct StageArea) == 0xc ? 1 : -1];

void LoadMinimapChangeObject(int, fx32, s8);

struct dScStage_c : dScene_c {
    class graphCallback_c;

    dPa_c mParticle;
    dExtSimpleModel_c mModel;
    StageArea mAreas[8];               
    dBgW_Kc mMeshCollider;

    Fog mFog[2];
    dExtSimpleModel_c *mSkyboxModel;

    virtual ~dScStage_c();

    virtual s32 InitResources();
    virtual bool BeforeInitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void OnPendingDestroy();

    void LoadFog();
    void LoadSkybox();
    void LoadModel();
    void LoadTextureTransformers();
    void RenderFog();
    void RenderModel();
    void RenderModelTransparent();

    int GetSkyboxID();

    void CheckInput();

    static void LoadClsnAndObjects(LVL_Overlay &ovl, u32 param, dBgW_Kc &mc);
    static void RenderVsModeNewStar();
    static void RenderVsModeCountdown();
    static void RenderBouncingArrows();
    static void VE_Init();
    static void VE_Update();
    static void LC_Render();
    static void LC_Update();
    static void CheckCameraInput();
    static void PS_Init();
    static void PS_Render();
    static void PS_Cleanup();
    static void PS_UpdateSaveMenu(bool held);
    static void PS_UpdateOptionsMenu();
    static void PS_UpdateOkAndBackButtons(bool held);
    static void UpdateMenuButtons(bool held);
    static void SetVramBanks();
    static void ResetMeshColliders();
    static void RenderNumber(u8 h, int i, int i2, bool b, int i3);
    static void LoadGraphics2D(bool e3d, int level);
    static void PS_Update();
    static int IsPauseDisabled();
    static int CanPause();
    static void UpdateMessage();

    u8 pad_9c0[0x4];

    s32 mWaitingForLoad;
};

class dScStage_c::graphCallback_c : public dGraph_c::callback_c {
public:
    Matrix2x2 matrix;
    volatile u32 originX;
    volatile u32 originY;
    volatile u32 targetX;
    volatile u32 targetY;

    virtual int GraphCallback1();
    virtual int GraphCallback2();
};

typedef char Stage_size_must_be_0x9c8[sizeof(struct dScStage_c) == 0x9c8 ? 1 : -1];

#endif
