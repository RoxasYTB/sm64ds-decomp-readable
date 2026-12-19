#include "game/game_common.h"
#include "game/actors/boss/bowser_sky_arena.h"
#include "game/actor/spawn_params.h"
#include "game/actors/boss/bowser.h"
#include "engine/file/shared_file_ref.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"

#define KPA3_BG_VARIANT_PARAM_MASK 15

#define KPA3_BG_KOOPA_STATE_PLAY_ANIM_0F 3
#define KPA3_BG_KOOPA_STATE_JUMP 0xd
#define KPA3_BG_KOOPA_COND_RECOVERING 0x10000
#define KPA3_BG_STAGGER_FRAMES 20
#define KPA3_BG_POS_SHIFT 3
#define KPA3_BG_CRUMBLE_PHASE_B 22
#define KPA3_BG_DUST_LAST_PHASE 14
#define KPA3_BG_DUST_RINGS 6
#define KPA3_BG_DUST_RING_STEP 290
#define KPA3_BG_SOUND_RADIUS 870
#define KPA3_BG_DESTROY_PHASE 300

#define STATE_START 0
#define STATE_CHECK 1
#define STATE_FALL 2

#define ACTOR_KOOPA 279

struct BMD_File;
struct KCL_File;
struct CLPS_Block;

void PlayBank3SoundAtPosition(unsigned int, const Vector3 *);
extern "C" int CopyTexPalFromLevelModel(void *);

typedef struct Kpa3BgPieceSpot {
    int x;
    int z;
    s16 angle;
} Kpa3BgPieceSpot;

extern const Kpa3BgPieceSpot sFallPieceRows[10];
extern Matrix4x3 gViewMtx;

extern SharedFilePtr *const sKpa3BgModelFiles[];
extern SharedFilePtr *const sKpa3BgCollisionFiles[];
extern CLPS_Block *sKpa3BgClpsBlocks[];
extern CLPS_Block sKb3AClpsBlock;
extern CLPS_Block sKb3BClpsBlock;
extern CLPS_Block sKb3CClpsBlock;
extern CLPS_Block sKb3DClpsBlock;
extern CLPS_Block sKb3EClpsBlock;
extern CLPS_Block sKb3FClpsBlock;
extern CLPS_Block sKb3GClpsBlock;
extern CLPS_Block sKb3HClpsBlock;
extern CLPS_Block sKb3IClpsBlock;
extern CLPS_Block sKb3JClpsBlock;
extern int gLoadTexturesOnRegister;

typedef void (daKpa3Bg_c::*Handler)();
struct HandlerEntry { Handler pmf; };
extern HandlerEntry sKpa3BgStates[];

#pragma defer_codegen off
daKpa3Bg_c::~daKpa3Bg_c() {}
#pragma defer_codegen on

daKpa3Bg_c *daKpa3Bg_c_classInit(void) {
    return new daKpa3Bg_c;
}

extern "C" SpawnInfo<daKpa3Bg_c> g_profile_KOOPA3BG = {
    daKpa3Bg_c_classInit, 0x00a7, 0x0092, 0, 0x00190000, 0x00190000, 0x01000000, 0x01900000};

void daKpa3Bg_c::StoodOnCallback(dBgW *collider, dActor_c *owner, dActor_c *other) {
    static_cast<daKpa3Bg_c *>(owner)->OnStoodOn(other);
}

void daKpa3Bg_c::OnStoodOn(dActor_c *other) {
    int isKoopa = other->actorID == ACTOR_KOOPA;
    if (isKoopa != 0)
        mTouchedKoopa = 1;
}

s32 daKpa3Bg_c::InitResources()
{
    mVariant = (param1 & KPA3_BG_VARIANT_PARAM_MASK);
    gLoadTexturesOnRegister = 0;
    mModel.SetFile(dExtSimpleModel_c::LoadFile(*sKpa3BgModelFiles[mVariant]), 1, -1);
    CopyTexPalFromLevelModel(&mModel.data);
    gLoadTexturesOnRegister = 1;
    UpdateClsnPosAndRot();
    mMeshCollider.SetFile(dBgW_Kc::LoadFile(*sKpa3BgCollisionFiles[mVariant]), mClsnMat, FX32_ONE,
                          mAngle.y, *sKpa3BgClpsBlocks[mVariant]);
    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosWithTransform);
    mMeshCollider.SetStoodOnCallback(&StoodOnCallback);
    mMeshCollider.Enable(this);
    mKoopaUniqueId = 0;
    mTouchedKoopa = 0;
    mState = STATE_START;
    mActive = 0;
    mPhase = 0;
    mTimer = mPhase;
    mVertAccel = 0;
    mTerminalVelocity = -FX32_CONST(30);
    return 1;
}

s32 daKpa3Bg_c::Behavior()
{
    (this->*(sKpa3BgStates[mState].pmf))();
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();
    mTouchedKoopa = 0;
    return 1;
}

s32 daKpa3Bg_c::Render()
{
    mModel.Render(0);
    return 1;
}

s32 daKpa3Bg_c::CleanupResources()
{
    mMeshCollider.Disable();
    sKpa3BgModelFiles[mVariant]->Release();
    sKpa3BgCollisionFiles[mVariant]->Release();
    return 1;
}

void daKpa3Bg_c::StateStart() {
    dActor_c *koopa = dActor_c::FindWithActorID(ACTOR_KOOPA, 0);
    if (koopa) {
        mKoopaUniqueId = koopa->uniqueID;
        mState = STATE_CHECK;
    }
}

void daKpa3Bg_c::StateCheck() {
    daKpa_c *koopa = (daKpa_c *)dActor_c::FindWithID(mKoopaUniqueId);
    if (koopa == 0) {
        MarkForDestruction();
        return;
    }
    if (mTouchedKoopa != 0 && koopa->mState == KPA3_BG_KOOPA_STATE_JUMP) {
        if ((koopa->mCondFlags & KPA3_BG_KOOPA_COND_RECOVERING) != 0)
            mState = STATE_FALL;
    }
    if (koopa->mHealth == 1) {
        if (koopa->mState == KPA3_BG_KOOPA_STATE_PLAY_ANIM_0F || koopa->mHoldState != 0)
            mActive = 1;
    }
    if (mActive == 0) {
        mTimer = 0;
        return;
    }
    if (mVariant * KPA3_BG_STAGGER_FRAMES < mTimer)
        mState = STATE_FALL;
    mTimer++;
}

void daKpa3Bg_c::StateFall() {
    u16 phase = mPhase;
    if (phase == 0 || phase == KPA3_BG_CRUMBLE_PHASE_B) {
        Vector3 saved = mCamSpacePos;
        Vector3 pos = mPos;
        int row = mVariant;
        u16 ang = sFallPieceRows[row].angle;
        pos.x = FX_SinIdx(ang >> 4) * KPA3_BG_SOUND_RADIUS + (sFallPieceRows[row].x << 12);
        pos.y = FX32_CONST(300);
        pos.z = FX_CosIdx(ang >> 4) * KPA3_BG_SOUND_RADIUS + (sFallPieceRows[mVariant].z << 12);
        Vec3_AsrInPlace(&pos, KPA3_BG_POS_SHIFT);
        MTX_MultVec43(&pos, &gViewMtx, &mCamSpacePos);
        PlayBank3SoundAtPosition(NCS_SE_SCT_STAGE_CRUMBLE, &mCamSpacePos);
        mCamSpacePos = saved;
    }

    if (mPhase >= KPA3_BG_CRUMBLE_PHASE_B) {
        mVertAccel = -FX32_CONST(4);
    } else {
        Earthquake(Vector3(mPos), FX32_CONST(2000));
        mSpeed.y = FX32_CONST(8);
        mVertAccel = 0;
    }

    phase = mPhase;
    if (phase % 2 == 0 && phase < KPA3_BG_DUST_LAST_PHASE) {
        int row = mVariant;
        s16 ang = sFallPieceRows[row].angle;
        int dist = (KPA3_BG_DUST_RINGS - (phase >> 1)) * KPA3_BG_DUST_RING_STEP;
        int baseX = sFallPieceRows[row].x << 12;
        int baseZ = sFallPieceRows[row].z << 12;
        Vector3 dustPos;

        dustPos.x = dist * FX_SinIdx((u16)(s16)(ang + DEG(29.09)) >> 4) + baseX;
        dustPos.y = FX32_CONST(307);
        dustPos.z = dist * FX_CosIdx((u16)(s16)(ang + DEG(29.09)) >> 4) + baseZ;
        PoofDustAt(Vector3(dustPos));

        dustPos.x = dist * FX_SinIdx((u16)(s16)(ang - DEG(29.09)) >> 4) + baseX;
        dustPos.y = FX32_CONST(307);
        dustPos.z = dist * FX_CosIdx((u16)(s16)(ang - DEG(29.09)) >> 4) + baseZ;
        PoofDustAt(Vector3(dustPos));
    }

    mSpeed.y += mVertAccel;
    if (mSpeed.y <= mTerminalVelocity)
        mSpeed.y = mTerminalVelocity;
    mPos.y += mSpeed.y;
    if (mPhase > KPA3_BG_DESTROY_PHASE)
        MarkForDestruction();
    mPhase++;
}

enum daKpa3Bg_c_AssetId {
    ASSET_KB3_A_BMD = 0x0625,
    ASSET_KB3_A_KCL = 0x0626,
    ASSET_KB3_B_BMD = 0x0627,
    ASSET_KB3_B_KCL = 0x0628,
    ASSET_KB3_C_BMD = 0x0629,
    ASSET_KB3_C_KCL = 0x062a,
    ASSET_KB3_D_BMD = 0x062b,
    ASSET_KB3_D_KCL = 0x062c,
    ASSET_KB3_E_BMD = 0x062d,
    ASSET_KB3_E_KCL = 0x062e,
    ASSET_KB3_F_BMD = 0x062f,
    ASSET_KB3_F_KCL = 0x0630,
    ASSET_KB3_G_BMD = 0x0631,
    ASSET_KB3_G_KCL = 0x0632,
    ASSET_KB3_H_BMD = 0x0633,
    ASSET_KB3_H_KCL = 0x0634,
    ASSET_KB3_I_BMD = 0x0635,
    ASSET_KB3_I_KCL = 0x0636,
    ASSET_KB3_J_BMD = 0x0637,
    ASSET_KB3_J_KCL = 0x0638
};

ModelFile gKb3AModelFile(ASSET_KB3_A_BMD);
ModelFile gKb3BModelFile(ASSET_KB3_B_BMD);
ModelFile gKb3CModelFile(ASSET_KB3_C_BMD);
ModelFile gKb3DModelFile(ASSET_KB3_D_BMD);
ModelFile gKb3EModelFile(ASSET_KB3_E_BMD);
ModelFile gKb3FModelFile(ASSET_KB3_F_BMD);
ModelFile gKb3GModelFile(ASSET_KB3_G_BMD);
ModelFile gKb3HModelFile(ASSET_KB3_H_BMD);
ModelFile gKb3IModelFile(ASSET_KB3_I_BMD);
ModelFile gKb3JModelFile(ASSET_KB3_J_BMD);
ClsnFile gKb3ACollisionFile(ASSET_KB3_A_KCL);
ClsnFile gKb3BCollisionFile(ASSET_KB3_B_KCL);
ClsnFile gKb3CCollisionFile(ASSET_KB3_C_KCL);
ClsnFile gKb3DCollisionFile(ASSET_KB3_D_KCL);
ClsnFile gKb3ECollisionFile(ASSET_KB3_E_KCL);
ClsnFile gKb3FCollisionFile(ASSET_KB3_F_KCL);
ClsnFile gKb3GCollisionFile(ASSET_KB3_G_KCL);
ClsnFile gKb3HCollisionFile(ASSET_KB3_H_KCL);
ClsnFile gKb3ICollisionFile(ASSET_KB3_I_KCL);
ClsnFile gKb3JCollisionFile(ASSET_KB3_J_KCL);

extern SharedFilePtr *const sKpa3BgModelFiles[] = {
    &gKb3AModelFile, &gKb3BModelFile, &gKb3CModelFile, &gKb3DModelFile,
    &gKb3EModelFile, &gKb3FModelFile, &gKb3GModelFile, &gKb3HModelFile,
    &gKb3IModelFile, &gKb3JModelFile};
extern SharedFilePtr *const sKpa3BgCollisionFiles[] = {
    &gKb3ACollisionFile, &gKb3BCollisionFile, &gKb3CCollisionFile, &gKb3DCollisionFile,
    &gKb3ECollisionFile, &gKb3FCollisionFile, &gKb3GCollisionFile, &gKb3HCollisionFile,
    &gKb3ICollisionFile, &gKb3JCollisionFile};
extern const Kpa3BgPieceSpot sFallPieceRows[10] = {
    {-770, -1000, -0x5200}, {-1155, 385, -0x4800}, {-1155, 385, -0x1e00}, {0, 1232, -0x1800},
    {0, 1232, 0x1800},      {1155, 385, 0x1e00},   {1155, 385, 0x4800},   {770, -1000, 0x5200},
    {770, -1000, -0x7c00},  {-770, -1000, 0x7c00},
};

HandlerEntry sKpa3BgStates[3] = {
    {&daKpa3Bg_c::StateStart},
    {&daKpa3Bg_c::StateCheck},
    {&daKpa3Bg_c::StateFall},
};

CLPS_Block *sKpa3BgClpsBlocks[10] = {
    &sKb3AClpsBlock, &sKb3BClpsBlock, &sKb3CClpsBlock, &sKb3DClpsBlock,
    &sKb3EClpsBlock, &sKb3FClpsBlock, &sKb3GClpsBlock, &sKb3HClpsBlock,
    &sKb3IClpsBlock, &sKb3JClpsBlock,
};
