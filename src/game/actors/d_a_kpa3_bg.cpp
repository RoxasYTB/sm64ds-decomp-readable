//cpp
/* daKpa3Bg_c -- Bowser's sky platform (KOOPA3BG, ov060).
 *
 * Behavior runs sKpa3BgStates[mState]: 0 finds Bowser, 1 watches
 * him, 2 drops the platform. The three handlers (StateStart, StateCheck,
 * StateFall) are members declared in the header, so the table's
 * pointer-to-member constants are real.
 *
 * __sinit at the end of this file emits compiler-numbered statics, which
 * the manifest maps to the ROM's @456..@479 and @506.
 *
 * leftovers:
 * - StateStart, StateCheck and StateFall take N64's names for the same
 *   actions (falling_bowser_plat_act_start/check/fall), in the State*
 *   spelling this tree's single-handler state tables use.
 * - dBgW::SetBeforeClsnCallback stores dBgW::UpdatePosWithTransform.
 *   dBgW::SetStoodOnCallback stores the touch veneer StoodOnCallback.
 * - sFallPieceRows is the ten-row (x, z, angle) table. Its pool
 *   words point at row 0's x, z and angle; the delinker named each of
 *   those (sFallPieceRows and two interior labels), and the struct fields' base
 *   plus addend resolve to the same three words.
 */

#include "common.h"
#include "daKpa3Bg_c.h"
#include "SpawnInfo.h"
#include "daKpa_c.h"
#include "SharedFilePtr.h"
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_trig.h"
#include "math/CalcLib.h"
#include "math/MtxStack.h"
#include "sound_data.h"

/* Fields of the spawn parameters (param1 etc.), named after the member each one fills. */
#define KPA3_BG_VARIANT_PARAM_MASK 15

/* Bowser (daKpa_c) values it watches; see BOWSER_STATE_* and BOWSER_COND_* in d_a_kpa.cpp. */
#define KPA3_BG_KOOPA_STATE_PLAY_ANIM_0F 3
#define KPA3_BG_KOOPA_STATE_JUMP 0xd
#define KPA3_BG_KOOPA_COND_RECOVERING 0x10000
#define KPA3_BG_STAGGER_FRAMES 20 /* frames between the drops of consecutive variants once the fight turns */
#define KPA3_BG_POS_SHIFT 3 /* positions are shifted right by this to give the model/sound position */
#define KPA3_BG_CRUMBLE_PHASE_B 22 /* mPhase of the second crumble sound; from here gravity is stronger */
#define KPA3_BG_DUST_LAST_PHASE 14 /* dust rings are puffed on the even phases below this */
#define KPA3_BG_DUST_RINGS 6 /* number of dust rings; the first ring is the farthest out */
#define KPA3_BG_DUST_RING_STEP 290 /* units between dust rings */
#define KPA3_BG_SOUND_RADIUS 870 /* units from the piece centre at which the crumble sound is placed */
#define KPA3_BG_DESTROY_PHASE 300 /* mPhase after which the piece destroys itself */

/* sKpa3BgStates indices: the state mState holds. */
#define STATE_START 0
#define STATE_CHECK 1
#define STATE_FALL 2

/* Actor ids, from symbols/actor_debug_names.tsv. */
#define ACTOR_KOOPA 279

struct BMD_File;
struct KCL_File;
struct CLPS_Block;

void PlayBank3SoundAtPosition(unsigned int, const Vector3 *);
extern "C" int CopyTexPalFromLevelModel(void *);

/* One row per mVariant: where that platform piece sits (whole units,
 * shifted to fix12 on use) and the angle it faces. */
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

/* dBgW callback veneer, armed by dBgW::SetStoodOnCallback in InitResources. Drops the
   collider and forwards the touching actor to the platform's OnStoodOn. */
void daKpa3Bg_c::StoodOnCallback(dBgW *collider, dActor_c *owner, dActor_c *other) {
    static_cast<daKpa3Bg_c *>(owner)->OnStoodOn(other);
}

/* Flags the platform when the actor that touched it is Bowser
   (actor ID 0x117); Behavior clears the flag every frame. The comparison
   is materialised into an int before the test, as the ROM does. */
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

/* mState 0: finds the daKpa actor (id 0x117), remembers its uniqueID and
   moves to mState 1. Retries every frame until Bowser exists. */
void daKpa3Bg_c::StateStart() {
    dActor_c *koopa = dActor_c::FindWithActorID(ACTOR_KOOPA, 0);
    if (koopa) {
        mKoopaUniqueId = koopa->uniqueID;
        mState = STATE_CHECK;
    }
}

/* mState 1. Destroys the platform once Bowser is gone. Drops it at once
   (mState 2) if Bowser touched it this frame in state 0xd with condition
   bit 0x10000 set (BOWSER_STATE_JUMP and BOWSER_COND_RECOVERING in
   d_a_kpa.cpp). On his last hit point, in state 3 or while held or being released
   (mHoldState != 0), mActive latches; from then on mTimer counts each frame and the
   platform drops once it passes mVariant * 20. */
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

/* mState 2, N64's falling_bowser_plat_act_fall: the platform lifts, then
 * falls away. On mPhase 0 and 22 it plays sound 0xbc at a point computed
 * from this variant's (x, z, angle) row: PlayBank3SoundAtPosition takes its position
 * from mCamSpacePos, so the point is written there and the old value put
 * back afterwards. Before mPhase 22 it calls Earthquake and moves up at
 * mSpeed.y 0x8000 (8.0) with no gravity; from 22 mVertAccel is -0x4000.
 * Every even mPhase below 14 puffs dust at two points either side of the
 * row's angle, closing in as mPhase grows. Past mPhase 300 the platform
 * destroys itself.
 *
 * Earthquake and PoofDustAt are handed a Vector3 copy, as the cartridge
 * does: it stores each vector into a stack temporary of its own before the
 * call. */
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

/* The static-init globals -- mwcc emits __sinit_d_a_kpa3_bg.cpp from these:
 * one ctor veneer plus destructor registration per file handle, then the
 * three pointer-to-member records copied into the dispatch table. Order
 * matches the retail initializer exactly. */
/* Runtime asset handles resolved through the overlay 0 file table. */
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

/* One row per mVariant: the CLPS block of the course overlay that spawns
 * this platform. The block itself is shared with that course. */
CLPS_Block *sKpa3BgClpsBlocks[10] = {
    &sKb3AClpsBlock, &sKb3BClpsBlock, &sKb3CClpsBlock, &sKb3DClpsBlock,
    &sKb3EClpsBlock, &sKb3FClpsBlock, &sKb3GClpsBlock, &sKb3HClpsBlock,
    &sKb3IClpsBlock, &sKb3JClpsBlock,
};
