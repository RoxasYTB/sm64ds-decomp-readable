//cpp
/* daObjRotateUpdownLift_c -- the rotating up-down lift, ov091.
 *
 * UPDOWN_LIFT (actor 0x1d) and HS_UPDOWN_LIFT (actor 0x1e) share this
 * class. param1's low nibble is the node the lift starts on. A 10-node
 * path in sUpdownPaths (one 0x78-byte path per variant, each node
 * a 12-byte point) is rotated by mAngle.y and added to the spawn position.
 * Variant 0 is the default path, variant 1 when gCurrentSublevel (the level
 * id) is 7, variant 2 when the actor is HS_UPDOWN_LIFT. The step along
 * the path is sRotateUpdownLiftStepLengths[variant] (0x5000 for all three).
 *
 * param1 0xffff is not a riding lift. InitResources spawns one of those
 * at node 2, at the path's first point plus the Y of node 5.
 * Behavior of that watcher finds the two nearby UPDOWN_LIFT actors,
 * holds sound 0x8d until both are dead, and once the player is far
 * (mFlags bit 0x8 and DistToCPlayer > 0x7d0000) puts them back on their
 * spawn node through ResetToHome.
 *
 * Nodes 4..7 set mPitchStep to 0x2000; every other node clears it. The
 * shadow bobs with sin(mAngle.x) and scales with the height above mGroundY.
 *
 * #pragma defer_codegen off lays .text down in source order. The out-of-line
 * destructor emits D1 then D0. The two registry factories abut the rest of
 * the run and come last, HS_UPDOWN_LIFT's first; both profiles stay out of
 * this TU. The "// address (size)" line above each definition is its ROM
 * location.
 *
 * leftovers (member spellings measured and rejected on size):
 * - UpdateShadowAndClip: a Matrix4x3 * local for mShadowMat is +4
 *   (0x1e0 -> 0x1e4); the translation row is stored through `this`.
 * - Behavior: one this+0x3a2 halfword for the arrived pitch is
 *   -0xc (0x488 -> 0x47c); &mPitchBase is a pool add of 0x3a2 and the
 *   step stays this+0x300+0xa4.
 * - InitResources: paths[variant].node[index] swaps the mla registers (3 words, same
 *   size); the char* stride multiply stays.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum daObjRotateUpdownLift_c_AssetId {
    ASSET_OBJ_UPDNLIFT_BMD = 0x0493,
    ASSET_OBJ_UPDNLIFT_KCL = 0x0494,
    ASSET_HS_UPDOWN_LIFT_BMD = 0x061f,
    ASSET_HS_UPDOWN_LIFT_KCL = 0x0620
};

#pragma defer_codegen off

#include "daObjRotateUpdownLift_c.h"
#include "daPly_c.h"
#include "Sound.h"
#include "SharedFilePtr.h"
#include "dBgW.h"
#include "dBgCh_Gnd.h"
#include "decl_Platform.h"
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_trig.h"
#include "Particle__System.h"
#include "ParticleIds.h"
#include "math/CalcLib.h"
#include "math/MtxStack.h"
#include "nitro/fx/fx_cp.h"
#include "sound_data.h"
#include "Sublevel.h"

/* Fields of the spawn parameters (param1 etc.), named after the member each one fills. */
#define OBJ_ROTATE_UPDOWN_LIFT_WAYPOINT_INDEX_PARAM_MASK 15

/* Scale handed to the mesh collider's SetFile: 0x199 / 4096, a little under 0.1. */
#define OBJ_ROTATE_UPDOWN_LIFT_CLSN_SCALE 0x199

/* Opacity (0..31) of the drop shadow. */
#define OBJ_ROTATE_UPDOWN_LIFT_SHADOW_ALPHA 15
#define OBJ_ROTATE_UPDOWN_LIFT_ANCHOR_PARAM 0xffff /* param1 of the invisible anchor that the lift on waypoint 2 spawns */
#define OBJ_ROTATE_UPDOWN_LIFT_NUM_WAYPOINTS 10 /* nodes of an UpdownPath */
#define OBJ_ROTATE_UPDOWN_LIFT_PITCH_AFTER 3 /* the lift pitches while its waypoint index is above this... */
#define OBJ_ROTATE_UPDOWN_LIFT_PITCH_BEFORE 8 /* ...and below this */
#define OBJ_ROTATE_UPDOWN_LIFT_ANCHOR_WAYPOINT 2 /* the waypoint index whose lift spawns the anchor */
#define OBJ_ROTATE_UPDOWN_LIFT_ANCHOR_NODE 5 /* ...above this node's height */
#define OBJ_ROTATE_UPDOWN_LIFT_VARIANT_BATTAN 1 /* mVariant in the Battan King map */
#define OBJ_ROTATE_UPDOWN_LIFT_VARIANT_HS 2 /* mVariant of the ACTOR_HS_UPDOWN_LIFT */
#define OBJ_ROTATE_UPDOWN_LIFT_MEGA_KILL_ANGLE 0x2000 /* UpdateKillByMegaChar's first argument */
#define OBJ_ROTATE_UPDOWN_LIFT_SHADOW_SHRINK FX32_CONST(0.0078125) /* shadow shrinks by this much per unit of height... */
#define OBJ_ROTATE_UPDOWN_LIFT_SHADOW_Z_BASE FX32_CONST(160) /* ...from this z length */

/* dActor_c::mFlags bits, after the bit table in include/dActor_c.h. */
#define MFLAG_CLIP_RENDER 0x2
#define MFLAG_OFF_SCREEN 0x8

/* Actor IDs, named after the ROM debug name of their profile. */
enum daObjRotateUpdownLift_c_ActorId {
    ACTOR_UPDOWN_LIFT = 29,
    ACTOR_HS_UPDOWN_LIFT = 30,
};

/* Ten nodes, 0x78 bytes. Three of these sit at sUpdownPaths. The nodes
   are the SDK's plain VecFx32 words: a Vector3 array would register an
   exit-time destructor the retail .init does not have, and MTX_MultVec43 and
   Vec3_Add take the VecFx32 as it is. */
struct UpdownPath {
    VecFx32 node[10];
};

/* The file table is three records of
   { SharedFilePtr *model, SharedFilePtr *collision, CLPS_Block *clps }.
   Each symbol below is one field of that record, so [variant] on that
   symbol is that field and the stride stays 0xc. */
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
/* Per-variant word triples copied onto the stack. The shadow-width
   triple lives in its own file: it sits between this class's typeinfo
   and its name. */
VariantWords sRotateUpdownLiftClipHeights = {{0x200000, 0x200000, 0x500000}};
VariantWords sRotateUpdownLiftShadowBaseY = {{0x3c000, 0x3c000, 0x78000}};
VariantWords sRotateUpdownLiftShadowSizeZ = {{0x32000, 0x32000, 0x78000}};
extern VariantWords sRotateUpdownLiftShadowSizeX;
extern UpdownFileSlot sRotateUpdownLiftCollisionColumn[];
extern UpdownClpsSlot sRotateUpdownLiftClpsColumn[];

/* The three file rows: the default and level-7 variants share the object
 * files, the HS variant has its own. The CLPS blocks are the course
 * overlays' shared rock properties. */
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

/* Node 5's Y of each path is the watcher's spawn height. */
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

/* Put a killed lift back on its spawn node. The watcher calls this. */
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
    /* memberwise stores: the (x,y,z) ctor form batches the loads */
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

/* HS_UPDOWN_LIFT ignores the hit. The others count it, play 0x1e, and
   snap yaw back to the previous angle. */
void daObjRotateUpdownLift_c::OnHitByMegaChar(daPly_c &player) {
    if (IsActorID(this, ACTOR_HS_UPDOWN_LIFT))
        return;
    player.IncMegaKillCount();
    PlayBank3SoundAtPosition(NCS_SE_SCT_HIT_LARGE, &mCamSpacePos);
    KillByMegaChar(player);
    mAngle.y = mPrevAngle.y;
}

/* Aim the cuboid shadow and the clip volume. Called every frame except
   for HS_UPDOWN_LIFT. */
void daObjRotateUpdownLift_c::UpdateShadowAndClip() {
    /* Holding mShadowMat in a Matrix4x3 * local steals r4 from `this` and
       the function grows. The three translation words are stored from
       `this`, not from that pointer. */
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

/* Write the model matrix: full rotation, translation at 1/8 of position. */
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

/* The four resource handles (model files 0x493/0x61f, collision files
 * 0x494/0x620), in the retail initializer's construction order: mwcc emits
 * __sinit_d_a_obj_rotate_updown_lift.cpp from these definitions. No
 * function uses them directly; the UpdownFileRow table sRotateUpdownLiftFiles
 * points at them. */
ModelFile gObjUpdnliftModelFile(ASSET_OBJ_UPDNLIFT_BMD);
ClsnFile gObjUpdnliftCollisionFile(ASSET_OBJ_UPDNLIFT_KCL);
ModelFile gHsUpdownLiftModelFile(ASSET_HS_UPDOWN_LIFT_BMD);
ClsnFile gHsUpdownLiftCollisionFile(ASSET_HS_UPDOWN_LIFT_KCL);
