enum daObjRotateUpdownLift_c_AssetId {
    ASSET_OBJ_UPDNLIFT_BMD = 0x0493,
    ASSET_OBJ_UPDNLIFT_KCL = 0x0494,
    ASSET_HS_UPDOWN_LIFT_BMD = 0x061f,
    ASSET_HS_UPDOWN_LIFT_KCL = 0x0620
};

#pragma defer_codegen off

#include "game/actors/platform/rotating_up_down_platform.h"
#include "game/player/player_actor.h"
#include "audio/sound_player.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "engine/collision/terrain_query_ground.h"
#include "game/actor/platform_decls.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_coprocessor.h"
#include "audio/sound_ids.h"
#include "game/stage/area_ids.h"

#define OBJ_ROTATE_UPDOWN_LIFT_WAYPOINT_INDEX_PARAM_MASK 15

#define OBJ_ROTATE_UPDOWN_LIFT_CLSN_SCALE 0x199

#define OBJ_ROTATE_UPDOWN_LIFT_SHADOW_ALPHA 15
#define OBJ_ROTATE_UPDOWN_LIFT_ANCHOR_PARAM 0xffff
#define OBJ_ROTATE_UPDOWN_LIFT_NUM_WAYPOINTS 10
#define OBJ_ROTATE_UPDOWN_LIFT_PITCH_AFTER 3
#define OBJ_ROTATE_UPDOWN_LIFT_PITCH_BEFORE 8
#define OBJ_ROTATE_UPDOWN_LIFT_ANCHOR_WAYPOINT 2
#define OBJ_ROTATE_UPDOWN_LIFT_ANCHOR_NODE 5
#define OBJ_ROTATE_UPDOWN_LIFT_VARIANT_BATTAN 1
#define OBJ_ROTATE_UPDOWN_LIFT_VARIANT_HS 2
#define OBJ_ROTATE_UPDOWN_LIFT_MEGA_KILL_ANGLE 0x2000
#define OBJ_ROTATE_UPDOWN_LIFT_SHADOW_SHRINK FX32_CONST(0.0078125)
#define OBJ_ROTATE_UPDOWN_LIFT_SHADOW_Z_BASE FX32_CONST(160)

#define MFLAG_CLIP_RENDER 0x2
#define MFLAG_OFF_SCREEN 0x8

enum daObjRotateUpdownLift_c_ActorId {
    ACTOR_UPDOWN_LIFT = 29,
    ACTOR_HS_UPDOWN_LIFT = 30,
};

struct UpdownPath {
    VecFx32 node[10];
};

struct UpdownFileSlot {
    SharedFilePtr *file;
    u32 pad4;
    u32 pad8;
};

struct UpdownClpsSlot {
    CLPS_Block *clps;
    u32 pad4;
    u32 pad8;
};

extern UpdownPath sUpdownPaths[3];
extern const s32 sRotateUpdownLiftStepLengths[3] = {
    0x5000,
    0x5000,
    0x5000,
};

VariantWords sRotateUpdownLiftClipHeights = {{0x200000, 0x200000, 0x500000}};
VariantWords sRotateUpdownLiftShadowBaseY = {{0x3c000, 0x3c000, 0x78000}};
VariantWords sRotateUpdownLiftShadowSizeZ = {{0x32000, 0x32000, 0x78000}};
extern VariantWords sRotateUpdownLiftShadowSizeX;
extern UpdownFileSlot sRotateUpdownLiftCollisionColumn[];
extern UpdownClpsSlot sRotateUpdownLiftClpsColumn[];

struct UpdownFileRow {
    SharedFilePtr *file;
    SharedFilePtr *collision;
    CLPS_Block *clps;
};

extern ModelFile gObjUpdnliftModelFile;
extern ClsnFile gObjUpdnliftCollisionFile;
extern ModelFile gHsUpdownLiftModelFile;
extern ClsnFile gHsUpdownLiftCollisionFile;
extern CLPS_Block gRotateUpdownLiftClps;
extern CLPS_Block sHsUpdownLiftClpsBlock;

UpdownFileRow sRotateUpdownLiftFiles[3] = {
    {&gObjUpdnliftModelFile, &gObjUpdnliftCollisionFile, &gRotateUpdownLiftClps},
    {&gObjUpdnliftModelFile, &gObjUpdnliftCollisionFile, &gRotateUpdownLiftClps},
    {&gHsUpdownLiftModelFile, &gHsUpdownLiftCollisionFile, &sHsUpdownLiftClpsBlock},
};

UpdownPath sUpdownPaths[3] = {
    {{
        {0x0, 0x5a000, 0x0},
        {0x0, 0x86000, -0x6a000},
        {0x0, 0xf0000, -0x96000},
        {0x0, 0x294000, -0x96000},
        {0x0, 0x2f8000, -0x64000},
        {0x0, 0x32a000, 0x0},
        {0x0, 0x2f8000, 0x64000},
        {0x0, 0x294000, 0x96000},
        {0x0, 0xf0000, 0x96000},
        {0x0, 0x86000, 0x6a000},
    }},
    {{
        {0x0, 0x0, 0x0},
        {0x0, 0x2c000, -0x6a000},
        {0x0, 0x96000, -0x96000},
        {0x0, 0x352000, -0x96000},
        {0x0, 0x3b6000, -0x64000},
        {0x0, 0x3e8000, 0x0},
        {0x0, 0x3b6000, 0x64000},
        {0x0, 0x352000, 0x96000},
        {0x0, 0x96000, 0x96000},
        {0x0, 0x2c000, 0x6a000},
    }},
    {{
        {0x0, 0x0, 0x0},
        {0x0, 0x58000, -0xd4000},
        {0x0, 0x12c000, -0x12c000},
        {0x0, 0x514000, -0x12c000},
        {0x0, 0x5dc000, -0xc8000},
        {0x0, 0x640000, 0x0},
        {0x0, 0x5dc000, 0xc8000},
        {0x0, 0x514000, 0x12c000},
        {0x0, 0x12c000, 0x12c000},
        {0x0, 0x58000, 0xd4000},
    }},
};
extern s8 gCurrentSublevel;

extern "C" {
extern void hold_d_a_obj_rotate_updown_lift(dBgW_KcMbg *self, KCL_File *file, const Matrix4x3 *mat,
                                            int scale, s16 angY, CLPS_Block *clps);
}
void PlayBank3SoundAtPosition(unsigned int id, const Vector3 *pos);

daObjRotateUpdownLift_c::~daObjRotateUpdownLift_c()
{
}

static inline int IsOffScreen(dActor_c *actor) {
    return (actor->mFlags & MFLAG_OFF_SCREEN) != 0;
}

void daObjRotateUpdownLift_c::ResetToHome() {
    Vector3 offset;
    Vector3 pos;

    mIsDead = 0;
    mAngle.x = mSpawnAngleX;
    mAngle.y = mSpawnAngleY;
    mAngle.z = mSpawnAngleZ;
    mPos.x = mBasePos.x;
    mPos.y = mBasePos.y;
    mPos.z = mBasePos.z;
    mWaypointIndex = (param1 & OBJ_ROTATE_UPDOWN_LIFT_WAYPOINT_INDEX_PARAM_MASK);
    Matrix4x3_FromRotationY(&gScratchMtx, mAngle.y);
    MTX_MultVec43(&sUpdownPaths[mVariant].node[mWaypointIndex], &gScratchMtx, &offset);
    Vec3_Add(&pos, &mBasePos, &offset);
    mPos.x = pos.x;
    mPos.y = pos.y;
    mPos.z = pos.z;
}

void daObjRotateUpdownLift_c::Kill()
{
    Particle::System::NewSimple(kPtclUpdownLiftBreak, mPos.x, mPos.y, mPos.z);
    Vector3 v;
    v.x = mPos.x;
    v.y = mPos.y;
    v.z = mPos.z;
    PoofDustAt(v);
    Sound::PlayBank3(NCS_SE_SCT_WALLCRASH, mCamSpacePos);
    mIsDead = 1;
    mMegaKnockback = 0;
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
}

static inline int IsActorID(dActor_c *actor, int id) {
    return actor->actorID == id;
}

void daObjRotateUpdownLift_c::OnHitByMegaChar(daPly_c &player) {
    if (IsActorID(this, ACTOR_HS_UPDOWN_LIFT))
        return;
    player.IncMegaKillCount();
    PlayBank3SoundAtPosition(NCS_SE_SCT_HIT_LARGE, &mCamSpacePos);
    KillByMegaChar(player);
    mAngle.y = mPrevAngle.y;
}

void daObjRotateUpdownLift_c::UpdateShadowAndClip() {
    VariantWords shadowBaseY = sRotateUpdownLiftShadowBaseY;
    VariantWords shadowSizeX = sRotateUpdownLiftShadowSizeX;
    VariantWords shadowSizeZ = sRotateUpdownLiftShadowSizeZ;
    VariantWords clipCap = sRotateUpdownLiftClipHeights;

    Matrix4x3_FromRotationY(&mShadowMat, mAngle.y);
    mShadowMat.t.x = mPos.x >> 3;

    int sine = FX_SinIdx((u16)mAngle.x >> 4);
    int sineAbs = sine < 0 ? -sine : sine;
    int scaled = FX_MUL(sineAbs, FX32_CONST(160));
    int variantA = mVariant;
    int base = shadowBaseY.v[variantA];
    int sum = base + scaled;
    int py = mPos.y;
    mShadowMat.t.y = (py - sum) >> 3;
    mShadowMat.t.z = mPos.z >> 3;

    int variantB = mVariant;
    int h = mPos.y - mGroundY;
    if (h <= FX32_CONST(1))
        h = FX32_CONST(1);
    int cap = clipCap.v[variantB];
    if (h + FX32_CONST(256) >= cap)
        cap = h + FX32_CONST(256);
    mClipOffsetY = -((int)(h + ((unsigned)h >> 31)) >> 1);
    mClipRadius = (int)(cap + ((unsigned)cap >> 31)) >> 4;

    int shr = FX_MUL(h, OBJ_ROTATE_UPDOWN_LIFT_SHADOW_SHRINK);
    int variantC = mVariant;
    int sx = shadowSizeX.v[variantC] - shr;
    int cosine = FX_CosIdx((u16)mAngle.x >> 4);
    int fac = OBJ_ROTATE_UPDOWN_LIFT_SHADOW_Z_BASE - shr;
    if (cosine < 0)
        cosine = -cosine;
    DropShadowScaleXYZ(mShadowModel, mShadowMat, sx, h,
                       shadowSizeZ.v[variantC] + FX_MUL(fac, cosine), OBJ_ROTATE_UPDOWN_LIFT_SHADOW_ALPHA);
}

void daObjRotateUpdownLift_c::WriteModelMatrix()
{
    Matrix4x3_FromRotationXYZExt(&mModel.mat4x3, mAngle.x, mAngle.y, mAngle.z);
    mModel.mat4x3.t.x = mPos.x >> 3;
    mModel.mat4x3.t.y = mPos.y >> 3;
    mModel.mat4x3.t.z = mPos.z >> 3;
}

int daObjRotateUpdownLift_c::CleanupResources()
{
    if (param1 == OBJ_ROTATE_UPDOWN_LIFT_ANCHOR_PARAM)
        return 1;
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
    sRotateUpdownLiftFiles[mVariant].file->Release();
    sRotateUpdownLiftCollisionColumn[mVariant].file->Release();
    return 1;
}

int daObjRotateUpdownLift_c::Render()
{
    if (mIsDead)
        return 1;
    if (param1 == OBJ_ROTATE_UPDOWN_LIFT_ANCHOR_PARAM)
        return 1;
    mModel.Render(0);
    return 1;
}

int daObjRotateUpdownLift_c::Behavior()
{
    Vector3 pos;
    Vector3 cur;
    Vector3 prev;
    Vector3 remain;
    Vector3 target;
    Vector3 edge;
    Vector3 snapped;
    Vector3 stepVec;
    int keepSound;
    int arrived;
    int prevIndex;
    int stepLen;
    int dist;
    int span;
    int along;

    if (mIsDead != 0)
        return 1;

    if (param1 == OBJ_ROTATE_UPDOWN_LIFT_ANCHOR_PARAM) {
        int isParent;
        keepSound = 1;
        isParent = actorID;
        isParent = (isParent == ACTOR_UPDOWN_LIFT);
        if (isParent != 0) {
            daObjRotateUpdownLift_c *platform0;
            daObjRotateUpdownLift_c *platform1;
            if (mPlatform0 == 0 || mPlatform1 == 0) {
                daObjRotateUpdownLift_c *nearby;
                nearby = (daObjRotateUpdownLift_c *)FindWithActorID(ACTOR_UPDOWN_LIFT, 0);
                if (nearby != 0) {
                    do {
                        if (nearby != this && Vec3_HorzDist(&mPos, &nearby->mPos) < FX32_CONST(160)) {
                            if (mPlatform0 == 0)
                                mPlatform0 = nearby;
                            else if (mPlatform1 == 0)
                                mPlatform1 = nearby;
                        }
                        nearby = (daObjRotateUpdownLift_c *)FindWithActorID(ACTOR_UPDOWN_LIFT, nearby);
                    } while (nearby != 0);
                }
            }
            platform0 = mPlatform0;
            if (platform0 != 0) {
                platform1 = mPlatform1;
                if (platform1 != 0) {
                    if (platform0->mIsDead != 0 && platform1->mIsDead != 0)
                        keepSound = 0;
                    if (IsOffScreen(this)) {
                        if (DistToCPlayer() > FX32_CONST(2000)) {
                            platform0 = mPlatform0;
                            if (platform0->mIsDead != 0)
                                platform0->ResetToHome();
                            platform1 = mPlatform1;
                            if (platform1->mIsDead != 0)
                                platform1->ResetToHome();
                        }
                    }
                }
            }
        }
        if (keepSound != 0) {
            mSoundHandle = Sound::PlayLong(mSoundHandle, NCS_SEQARC_SCENE, NCS_SE_SCL_WOODLIFT, mCamSpacePos, 0);
        }
        return 1;
    }

    if (UpdateKillByMegaChar(OBJ_ROTATE_UPDOWN_LIFT_MEGA_KILL_ANGLE, 0, 0, 0) != 0)
        return 1;

    {
        int py;
        pos.x = mPos.x;
        py = mPos.y;
        pos.y = py;
        pos.z = mPos.z;
        pos.y = py - FX32_CONST(20);
    }
    dBgCh_Gnd ground;
    ground.SetObjAndPos(pos, 0);
    mGroundY = pos.y;
    if (ground.DetectClsn() != 0)
        mGroundY = ground.clsnY;

    arrived = 0;
    stepLen = sRotateUpdownLiftStepLengths[mVariant];
    prevIndex = mWaypointIndex - 1;
    if (prevIndex < 0)
        prevIndex = OBJ_ROTATE_UPDOWN_LIFT_NUM_WAYPOINTS - 1;
    Matrix4x3_FromRotationY(&gScratchMtx, mAngle.y);
    MTX_MultVec43(&sUpdownPaths[mVariant].node[mWaypointIndex], &gScratchMtx, &cur);
    MTX_MultVec43(&sUpdownPaths[mVariant].node[prevIndex], &gScratchMtx, &prev);
    Vec3_Add(&target, &mBasePos, &cur);
    Vec3_Sub(&remain, &mPos, &target);
    Vec3_Sub(&edge, &cur, &prev);
    span = VEC_Mag(&edge);
    dist = VEC_Mag(&remain);
    along = FX_Div(span - dist, span);
    mAngle.x = (mPitchBase + (s16)FX_MUL(mPitchStep, along));

    if (dist == 0 || dist <= stepLen) {
        Vec3_Add(&snapped, &mBasePos, &cur);
        mPos.x = snapped.x;
        mPos.y = snapped.y;
        mPos.z = snapped.z;
        arrived = 1;
        mPitchBase += mPitchStep;
    } else {
        Vec3_MulScalar(&stepVec, &remain, FX_Div(stepLen, dist));
        VEC_Subtract(&mPos, &stepVec, &mPos);
    }

    if (arrived != 0) {
        mWaypointIndex++;
        if (mWaypointIndex >= OBJ_ROTATE_UPDOWN_LIFT_NUM_WAYPOINTS)
            mWaypointIndex = 0;
        if (mWaypointIndex > OBJ_ROTATE_UPDOWN_LIFT_PITCH_AFTER && mWaypointIndex < OBJ_ROTATE_UPDOWN_LIFT_PITCH_BEFORE)
            mPitchStep = DEG(45);
        else
            mPitchStep = 0;
    }

    WriteModelMatrix();

    {
        int isHs = actorID;
        isHs = (isHs == ACTOR_HS_UPDOWN_LIFT);
        if (isHs == 0) {
            UpdateShadowAndClip();
            mMeshCollider.SetClipRadius(FX32_CONST(336));
            mMeshCollider.SetClipOffsetY(FX32_ONE);
            if (IsClsnInRange(FX32_CONST(336), FX32_ONE) != 0)
                UpdateClsnPosAndRot();
        } else {
            if (IsClsnInRange(0, 0) != 0)
                UpdateClsnPosAndRot();
        }
    }

    return 1;
}

int daObjRotateUpdownLift_c::InitResources()
{
    Vector3 spawnAt;
    Vector3 rotated;
    Vector3 probe;
    Vector3 placed;
    unsigned char variant;
    void *bmd;
    void *kcl;

    if (param1 == OBJ_ROTATE_UPDOWN_LIFT_ANCHOR_PARAM) {
        mFlags &= ~MFLAG_CLIP_RENDER;
        SetRanges(0, FX32_ONE, 0, 0);
        return 1;
    }

    mBasePos.x = mPos.x;
    mBasePos.y = mPos.y;
    mBasePos.z = mPos.z;
    mShadowModel.InitCuboid();

    mVariant = 0;
    {
        if (IsActorID(this, ACTOR_HS_UPDOWN_LIFT))
            mVariant = OBJ_ROTATE_UPDOWN_LIFT_VARIANT_HS;
        else if (gCurrentSublevel == SUBLEVEL_BATTAN_KING_MAP)
            mVariant = OBJ_ROTATE_UPDOWN_LIFT_VARIANT_BATTAN;
    }

    mWaypointIndex = (param1 & OBJ_ROTATE_UPDOWN_LIFT_WAYPOINT_INDEX_PARAM_MASK);

    if (mWaypointIndex == OBJ_ROTATE_UPDOWN_LIFT_ANCHOR_WAYPOINT) {
        Vec3_Add(&spawnAt, &mBasePos, &sUpdownPaths[mVariant].node[0]);
        spawnAt.y += sUpdownPaths[mVariant].node[OBJ_ROTATE_UPDOWN_LIFT_ANCHOR_NODE].y;
        Spawn(ACTOR_UPDOWN_LIFT, OBJ_ROTATE_UPDOWN_LIFT_ANCHOR_PARAM, spawnAt, 0, mAreaId, -1);
    }

    Matrix4x3_FromRotationY(&gScratchMtx, mAngle.y);
    MTX_MultVec43(&sUpdownPaths[mVariant].node[mWaypointIndex], &gScratchMtx, &rotated);
    Vec3_Add(&placed, &mBasePos, &rotated);
    mPos.x = placed.x;
    mPos.y = placed.y;
    mPos.z = placed.z;

    variant = mVariant;
    bmd = dExtSimpleModel_c::LoadFile(*sRotateUpdownLiftFiles[variant].file);
    mModel.SetFile((BMD_File *)bmd, 1, -1);

    WriteModelMatrix();
    UpdateClsnPosAndRot();

    variant = mVariant;
    kcl = dBgW_Kc::LoadFile(*sRotateUpdownLiftCollisionColumn[variant].file);
    mMeshCollider.SetFile((KCL_File *)kcl, mClsnMat, OBJ_ROTATE_UPDOWN_LIFT_CLSN_SCALE, mAngle.y,
                          *(sRotateUpdownLiftClpsColumn[variant].clps));
    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosAndAngs);

    {
        int py;
        probe.x = mPos.x;
        py = mPos.y;
        probe.y = py;
        probe.z = mPos.z;
        probe.y = py - FX32_CONST(20);
    }
    dBgCh_Gnd ground;
    ground.SetObjAndPos(probe, 0);
    mGroundY = probe.y;
    if (ground.DetectClsn())
        mGroundY = ground.clsnY;

    mSpawnAngleX = mAngle.x;
    mSpawnAngleY = mAngle.y;
    mSpawnAngleZ = mAngle.z;
    return 1;
}

daObjRotateUpdownLift_c *daObjRotateUpdownLift_c_classInit_HS_UPDOWN_LIFT() {
    return new daObjRotateUpdownLift_c();
}

daObjRotateUpdownLift_c *daObjRotateUpdownLift_c_classInit_UPDOWN_LIFT() {
    return new daObjRotateUpdownLift_c();
}

ModelFile gObjUpdnliftModelFile(ASSET_OBJ_UPDNLIFT_BMD);
ClsnFile gObjUpdnliftCollisionFile(ASSET_OBJ_UPDNLIFT_KCL);
ModelFile gHsUpdownLiftModelFile(ASSET_HS_UPDOWN_LIFT_BMD);
ClsnFile gHsUpdownLiftCollisionFile(ASSET_HS_UPDOWN_LIFT_KCL);
