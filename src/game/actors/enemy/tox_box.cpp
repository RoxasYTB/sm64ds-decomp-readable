enum daOnms_c_AssetId {
    ASSET_ONIMASU_BMD = 0x03c9,
    ASSET_ONIMASU_KCL = 0x03ca
};

#pragma defer_codegen off

#include "game/actors/enemy/tox_box.h"
#include "game/player/player_actor.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "audio/sound_player.h"
#include "engine/math/calc.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"

#define ONMS_STATE_SIT_STILL_STATE_TIMER_FRAMES_LIMIT 20
#define ONMS_ROLL_STATE_TIMER_FRAMES_LIMIT 7

#define ONMS_MOVE_KIND_PARAM_MASK 3

#define ONMS_POS_SHIFT 3
#define ONMS_BOUNCE_SOUND_TYPE 8
#define ONMS_ORIENT_X_MASK 3
#define ONMS_ORIENT_Y_MASK 0xc
#define ONMS_ORIENT_Z_MASK 0x30
#define ONMS_ORIENT_Z_ODD 0x10
#define ONMS_ORIENT_Z_HIGH 0x20
#define ONMS_ORIENT_FLAT_SUM_MASK 0xf
#define ONMS_QUARTER_MASK 3
#define ONMS_BOB_AMPLITUDE 0x6793a
#define ONMS_HOW_PUNCH 0
#define ONMS_HOW_KICK 1
#define ONMS_HOW_BUMP 2
#define ONMS_PLAYER_CHAR_MASK 3
#define ONMS_PROFILE_FLAG_BIT25 0x2000000
#define ONMS_PARAM_PATH_ID_MASK 0xf

#define ONMS_VULN_FLAGS (DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_ENEMY | DCC_PLAYER)

#define ACTOR_PLAYER 191

enum {
    kDirLand = 0,
    kDirWait = 1,
    kDirRollPosZ = 2,
    kDirRollNegZ = 3,
    kDirRollNegX = 4,
    kDirRollPosX = 5,
    kDirKnocked = 6,
    kDirBounce = 7,
    kDirSink = 8
};

enum { kMoveAlongPath = 3 };

const s32 daOnms_c::sLaunchHorzSpeed[3] = {0x3c000, 0x3c000, 0xc000};
const s32 daOnms_c::sLaunchVertSpeed[3] = {0x7c000, 0x7c000, 0x8c000};

const s8 daOnms_c::sBankAxis[64] = {
    2, 1,  -3, -2, 0,  1,  0,  -2, 2, 1, -3, -2, 0,  1,  0,  -2, 2, 1,  -3, -2, 0,  1,
    0, -2, 2,  1,  -3, -2, 0,  1,  0, 0, 2,  1,  -3, -2, 0,  1,  0, -2, 2,  1,  -3, -2,
    0, 1,  0,  -2, 2,  1,  -3, -2, 0, 1, 0,  -2, 2,  1,  -3, -2, 0, 0,  0,  -2,
};

typedef void (daOnms_c::*daOnms_cState)();
struct daOnms_cStateEntry { daOnms_cState state; };

#define ActorPos(actor) (&(actor)->mPos)
#define CamPos(actor)   (&(actor)->mCamSpacePos)

extern ModelFile gOnimasuModelFile;
extern ClsnFile gOnimasuCollisionFile;
extern daOnms_cStateEntry sOnmsStates[9];

void PlayBank3SoundAtPosition(unsigned int id, const Vector3 *v);
extern "C" void hold_d_a_onms(dBgW_KcMbg *self, KCL_File *file, const Matrix4x3 *mat, int scale,
                              short angY, void *clps);
char sOnimasuClpsBlock[16] = {
    0x43, 0x4c, 0x50, 0x53, 0x08, 0x00, 0x01, 0x00, 0xc4, 0x0f, 0x00, 0x01, 0xff, 0x00, 0x00, 0x00,
};

s32 sMoveSequence1[35] = {
    2, 0, 2, 0, 5, 0, 5, 0, 5, 0, 1, 4, 0, 4, 0, 4, 0,  3,
    0, 3, 0, 4, 0, 3, 0, 3, 0, 1, 2, 0, 2, 0, 5, 0, -1,
};
s32 sMoveSequence2[36] = {
    2, 0, 2, 0, 2, 0, 2, 0, 2, 0, 1, 3, 0, 3, 0, 3, 0, 3,
    0, 3, 0, 5, 0, 1, 4, 0, 4, 0, 3, 0, 1, 2, 0, 5, 0, -1,
};
s32 sMoveSequence0[52] = {
    2, 0, 2, 0, 4, 0, 4, 0, 3, 0, 3, 0, 4, 0, 4, 0, 3, 0, 1, 2, 0, 2, 0, 2, 0, 1,
    3, 0, 3, 0, 5, 0, 5, 0, 2, 0, 2, 0, 5, 0, 5, 0, 3, 0, 3, 0, 3, 0, 1, 2, 0, -1,
};
s32 *sMoveSequences[3] = {
    sMoveSequence0,
    sMoveSequence1,
    sMoveSequence2,
};
extern union Matrix4x3 gScratchMtx;

daOnms_c::~daOnms_c()
{
}

void daOnms_c::StateSink()
{
    mPos.y -= FX32_CONST(5);
    if (mPos.y < mRestPos.y - FX32_CONST(1000))
        MarkForDestruction();
}

int daOnms_c::StateBounce()
{
    Vector3 dustPos;
    Vector3 eq;
    Vector3 dust;

    daPly_c *player = ClosestPlayer();
    if (player != 0) {
        if ((player)->IsTornadoSpinning() != 0) {
            mdCcAcPos_c.vulnFlags |= DCC_PLAYER;
            mdCcAcPos_c.flags |= DCC_CHAR_PROJECTILE;
        } else {
            mdCcAcPos_c.vulnFlags &= ~DCC_PLAYER;
            mdCcAcPos_c.flags &= ~DCC_CHAR_PROJECTILE;
        }
    }

    mAngle.x += mTumbleVelX;
    mAngle.y += mTumbleVelY;
    mAngle.z += mTumbleVelZ;

    int v = mVertAccel;
    if (v == 0)
        return v;

    UpdatePos(0);
    dBgCh_Actr_UpdateContinuous_Veneer(&mWithMeshClsn);
    int g = mWithMeshClsn.IsOnGround();
    if (g == 0)
        return g;

    mTumbleVelX = mTumbleVelY = mTumbleVelZ = 0;
    mHorzSpeed = 0;
    mSpeed.y = 0;

    eq.x = mPos.x;
    eq.y = mPos.y;
    eq.z = mPos.z;
    Earthquake(eq, FX32_CONST(1500));
    PlayBank3SoundAtPosition(NCS_SE_SCT_METALBOX_ROLL, CamPos(this));

    dustPos.x = mPos.x;
    dustPos.y = mPos.y;
    dustPos.z = mPos.z;
    dustPos.y -= FX32_CONST(120);
    dust = dustPos;
    LandingDustAt(dust, 1);

    mVertAccel = 0;
    return 0;
}

void daOnms_c::StateKnocked()
{
    Vector3 saved;
    Vector3 v1;
    Vector3 v2;

    mAngle.x += mTumbleVelX;
    mAngle.y += mTumbleVelY;
    mAngle.z += mTumbleVelZ;

    UpdatePos(0);

    saved.x = mPos.x;
    saved.y = mPos.y;
    saved.z = mPos.z;
    dBgCh_Actr_UpdateContinuous_Veneer(&mWithMeshClsn);

    if (mWithMeshClsn.IsOnWall() != 0) {
        TriplePoofDust();
        MarkForDestruction();
        Sound::PlayBank3(NCS_SE_SCT_BLOCK_BURST, *CamPos(this));
        return;
    }

    if (mWithMeshClsn.IsOnGround() == 0)
        return;

    mRestPos.y = mPos.y;

    dBgPi *floor = mWithMeshClsn.GetFloorResult();

    if (floor->surface.clps.GetSurfaceType() == SURFACE_TYPE_QUICKSAND_SINK) {
        mMoveDir = kDirSink;
        mHorzSpeed = 0;
        mSpeed.y = 0;
        PlayBank3SoundAtPosition(NCS_SE_SCT_ONM_LAND, CamPos(this));
    } else if (floor->surface.clps.GetSoundType() == ONMS_BOUNCE_SOUND_TYPE) {
        dActor_c *o;
        int *p;
        mMoveDir = kDirBounce;
        mWithMeshClsn.SetRadius(FX32_CONST(120));
        o = mPlayerActor;
        p = &o->mPos.x;
        v1.x = p[0];
        v1.y = p[1];
        v1.z = p[2];
        Earthquake(v1, FX32_CONST(4088));
        mPos.x = saved.x;
        mPos.y = saved.y;
        mPos.z = saved.z;
        PlayBank3SoundAtPosition(NCS_SE_SCT_ONM_LAND, CamPos(this));
    } else {
        dActor_c *o;
        int *p;
        TriplePoofDust();
        Particle::System::NewSimple(kPtclTumbleBoxBreak, mPos.x, mPos.y, mPos.z);
        MarkForDestruction();
        o = mPlayerActor;
        p = &o->mPos.x;
        v2.x = p[0];
        v2.y = p[1];
        v2.z = p[2];
        Earthquake(v2, FX32_CONST(4088));
        Sound::PlayBank3(NCS_SE_SCT_BLOCK_BURST, *CamPos(this));
    }
    mPlayerActor = 0;
}

void daOnms_c::NextPathNode() {
    Vector3 old;

    old = mPathNode;
    mPathNodeIndex++;
    if (mPathNodeIndex >= mPathNodeCount)
        mPathNodeIndex = 0;
    mPathPtr.GetNode(mPathNode, mPathNodeIndex);
    if (mPathNode.x == old.x && mPathNode.z == old.z) {
        mMoveDir = kDirWait;
        return;
    }
    u16 a = Vec3_HorzAngle(&old, &mPathNode);
    if (a >= DEG(45) && a < DEG(135))
        mMoveDir = kDirRollPosX;
    else if (a >= DEG(135) && a < DEG(225))
        mMoveDir = kDirRollNegZ;
    else if (a >= DEG(225) && a < DEG(315))
        mMoveDir = kDirRollNegX;
    else
        mMoveDir = kDirRollPosZ;
}

void daOnms_c::NextMove()
{
    if (mMoveKind == kMoveAlongPath) {
        NextPathNode();
    } else {
        mMoveSeqIndex++;
        s32 *seq = mMoveSeq;
        int v = seq[mMoveSeqIndex];
        if (v != -1) {
            mMoveDir = v;
        } else {
            mMoveDir = seq[0];
            mMoveSeqIndex = 0;
        }
    }
    mOrientBits = (mPrevAngle.x >> 0xe) & ONMS_ORIENT_X_MASK;
    mOrientBits |= (mPrevAngle.y >> 0xc) & ONMS_ORIENT_Y_MASK;
    mOrientBits |= (mPrevAngle.z >> 0xa) & ONMS_ORIENT_Z_MASK;
}

void daOnms_c::StateSitStill()
{
    mTumbling = 0;
    if (mStateTimer == ONMS_STATE_SIT_STILL_STATE_TIMER_FRAMES_LIMIT)
        NextMove();
    CheckPlayerHit();
}

void daOnms_c::StateLand()
{
    mHorzSpeed = 0;
    if (!mStateTimer) {
        Vector3 v;
        v.x = mPos.x;
        v.y = mPos.y;
        v.z = mPos.z;
        Earthquake(v, FX32_CONST(2144));
        PlayBank3SoundAtPosition(NCS_SE_SCT_METALBOX_ROLL, CamPos(this));
    }
    mPos.y = mRestPos.y + FX32_CONST(3);
    StateSitStill();
}

void daOnms_c::StateRollPosX()
{
    Roll(0, FX32_CONST(62.5), 0, -DEG(11.25));
}

void daOnms_c::StateRollNegX()
{
    Roll(0, -FX32_CONST(62.5), 0, DEG(11.25));
}

void daOnms_c::StateRollNegZ()
{
    Roll(-FX32_CONST(62.5), 0, -DEG(11.25), 0);
}

void daOnms_c::StateRollPosZ()
{
    Roll(FX32_CONST(62.5), 0, DEG(11.25), 0);
}

void daOnms_c::Roll(s32 stepZ, s32 stepX, s32 pitch, s16 bank)
{
    int idx;
    int y;
    s16 mv;
    s16 *ang;

    {
        s16 t = ((mStateTimer + 1) << 12);
        idx = (u16)t >> 4;
    }
    y = mRestPos.y + FX32_CONST(3);
    mv = FX_SinIdx(idx);
    mPos.y = y + ((mv * ONMS_BOB_AMPLITUDE) >> 12);

    mPos.x += stepX;
    ang = &mAngle.x;
    mPos.z += stepZ;

    if (pitch) {
        u8 f = mOrientBits;
        if ((f & ONMS_ORIENT_Z_ODD) != 0) {
            if ((f & ONMS_ORIENT_Z_HIGH) != 0)
                mAngle.y += pitch;
            else
                mAngle.y -= pitch;
        } else {
            if ((f & ONMS_ORIENT_Z_HIGH) != 0)
                mAngle.x -= pitch;
            else
                mAngle.x += pitch;
        }
    } else {
        u8 f = mOrientBits;
        s8 k = sBankAxis[f];
        if (k < 0) {
            s16 *p = ang - (k + 1);
            *p = (*p - bank);
        } else {
            s16 t = ang[k];
            ang[k] = (t + bank);
        }
    }

    if (mStateTimer != ONMS_ROLL_STATE_TIMER_FRAMES_LIMIT)
        return;

    mPrevAngle.x += mAngle.x;
    mPrevAngle.y += mAngle.y;
    mPrevAngle.z += mAngle.z;

    if (mMoveKind == kMoveAlongPath)
        mMoveDir = kDirLand;
    else
        NextMove();
    mRollDone = 1;
}

void daOnms_c::Launch(dActor_c *player, u32 how)
{
    u8 f = mOrientBits;
    int t = (f & ONMS_ORIENT_FLAT_SUM_MASK) + ((f >> 4) & ONMS_QUARTER_MASK);
    if ((t & ONMS_QUARTER_MASK) != 0) return;
    if ((player->param1 & ONMS_PLAYER_CHAR_MASK) != PLAYER_CHAR_WARIO) return;
    if (Vec3_HorzDist(ActorPos(this), ActorPos(player)) >= FX32_CONST(210)) return;
    PlayBank3SoundAtPosition(NCS_SE_SCT_ONM_JUMP, CamPos(this));
    mMoveDir = kDirKnocked;
    mVertAccel = -FX32_CONST(12);
    mTerminalVelocity = -FX32_CONST(72);
    mSpeed.y = sLaunchVertSpeed[how];
    mHorzSpeed = sLaunchHorzSpeed[how];
    if (how < ONMS_HOW_BUMP)
        mPrevAngle.y = player->mAngle.y;
    else
        mPrevAngle.y = Vec3_HorzAngle(ActorPos(player), ActorPos(this));

    unsigned n = ((u16)mPrevAngle.y) >> 4;
    mTumbleVelX = (FX_CosIdx(n) >> 2);
    mTumbleVelY = 0;
    mTumbleVelZ = ((-FX_SinIdx(n)) >> 2);
    mFlags &= ~ONMS_PROFILE_FLAG_BIT25;
    mdCcAcPos_c.radius = FX32_CONST(425);
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

void daOnms_c::CheckPlayerHit()
{
    unsigned int id = mdCcAcPos_c.otherOwner;
    if (id == 0) return;
    dActor_c *o = dActor_c::FindWithID(id);
    if (o == 0) return;

    if (!IsPlayerActor(o))
        return;
    int f = mdCcAcPos_c.hitFlags;
    daPly_c *player = (daPly_c *)o;
    if (f & DCC_PUNCH) {
        Launch(o, ONMS_HOW_PUNCH);
    } else if (f & (DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK)) {
        Launch(o, ONMS_HOW_KICK);
    } else if (BumpedUnderneathByPlayer(*player) != 0) {
        if (o->mPos.y > mPos.y - FX32_CONST(100))
            Launch(o, ONMS_HOW_BUMP);
    }
    mPlayerActor = o;
}

void daOnms_c::SyncColliderToModel() {
    mClsnMat = mModel.mat4x3;
    mClsnMat.t.x = mPos.x;
    mClsnMat.t.y = mPos.y;
    mClsnMat.t.z = mPos.z;
    mMeshCollider.Transform(mClsnMat, mAngle.y);
}

void daOnms_c::UpdateModelMtx()
{
    if (mTumbling != 0) {
        gScratchMtx = mBaseMtx;
        Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, mAngle.x);
        Matrix4x3_ApplyInPlaceToRotationZ(&gScratchMtx, mAngle.z);
        Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, mAngle.y);
        mModel.mat4x3 = gScratchMtx;
        mModel.mat4x3.t.x = mPos.x >> 3;
        mModel.mat4x3.t.y = mPos.y >> 3;
        mModel.mat4x3.t.z = mPos.z >> 3;
    } else {
        mModel.mat4x3 = mBaseMtx;
    }
}

int daOnms_c::CleanupResources()
{
    gOnimasuModelFile.Release();
    gOnimasuCollisionFile.Release();
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
    return 1;
}

int daOnms_c::Render()
{
    mModel.Render(0);
    return 1;
}

int daOnms_c::Behavior()
{
    mTumbling = 1;
    mRollDone = 0;

    s32 oldState = mMoveDir;
    (this->*sOnmsStates[oldState].state)();
    mStateTimer++;
    if (oldState != mMoveDir)
        mStateTimer = 0;

    UpdateModelMtx();
    if (IsClsnInRange(0, 0) != 0)
        SyncColliderToModel();

    if (mRollDone == 1) {
        if (mAngle.x != 0 || mAngle.y != 0 || mAngle.z != 0) {
            mBaseMtx = mModel.mat4x3;
            mAngle.x = 0;
            mAngle.y = 0;
            mAngle.z = 0;
        }
    }

    mdCcAcPos_c.Clear();
    Vector3 offset;
    offset.x = 0;
    offset.y = -FX32_CONST(250);
    offset.z = 0;
    mdCcAcPos_c.SetPosRelativeToActor(offset);
    mdCcAcPos_c.Update();
    return 1;
}

int daOnms_c::InitResources()
{
    void *f;
    Vector3 scaledPos;

    f = dExtSimpleModel_c::LoadFile(gOnimasuModelFile);
    mModel.SetFile((BMD_File *)f, 1, -1);

    mWithMeshClsn.Init(this, FX32_CONST(250), 0, 0, 0);
    mWithMeshClsn.SetLimMovFlag();

    mMoveKind = param1 & ONMS_MOVE_KIND_PARAM_MASK;
    if (mMoveKind != kMoveAlongPath) {
        mMoveSeq = sMoveSequences[mMoveKind];
        mMoveSeqIndex = 0;
        mMoveDir = *mMoveSeq;
    } else {
        mPathPtr.FromID((param1 >> 8) & ONMS_PARAM_PATH_ID_MASK);
        mPathNodeCount = mPathPtr.NumNodes();
        mPathNodeIndex = 0;
        mPathPtr.GetNode(mPathNode, mPathNodeIndex);
        NextPathNode();
    }

    mPos.y += FX32_CONST(250);
    mRestPos.x = mPos.x;
    mRestPos.y = mPos.y;
    mRestPos.z = mPos.z;
    Vec3_Asr(&scaledPos, ActorPos(this), ONMS_POS_SHIFT);

    Matrix4x3_FromTranslation(&gScratchMtx, scaledPos.x, scaledPos.y, scaledPos.z);
    mModel.mat4x3 = gScratchMtx;
    mBaseMtx = mModel.mat4x3;

    SyncColliderToModel();

    f = dBgW_Kc::LoadFile(gOnimasuCollisionFile);
    mMeshCollider.SetFile((KCL_File *)f, mClsnMat, FX32_CONST(1.0), mAngle.y,
                          *(CLPS_Block *)(&sOnimasuClpsBlock));
    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosWithTransform);

    mOrientBits = ((mAngle.x >> 0xe) & ONMS_ORIENT_X_MASK);
    mOrientBits |= (mAngle.y >> 0xc) & ONMS_ORIENT_Y_MASK;
    mOrientBits |= (mAngle.z >> 0xa) & ONMS_ORIENT_Z_MASK;

    {
        Vector3 offset;
        offset.x = 0;
        offset.y = -FX32_CONST(250);
        offset.z = 0;
        mdCcAcPos_c.Init(this, offset, FX32_CONST(200), FX32_CONST(400), DCC_CHAR_MOVEMENT, ONMS_VULN_FLAGS);
    }

    mPlayerActor = 0;
    return 1;
}

daOnms_c *daOnms_c_classInit() {
    return new daOnms_c();
}

ModelFile gOnimasuModelFile(ASSET_ONIMASU_BMD);
ClsnFile gOnimasuCollisionFile(ASSET_ONIMASU_KCL);
daOnms_cStateEntry sOnmsStates[9] = {
    &daOnms_c::StateLand,
    &daOnms_c::StateSitStill,
    &daOnms_c::StateRollPosZ,
    &daOnms_c::StateRollNegZ,
    &daOnms_c::StateRollNegX,
    &daOnms_c::StateRollPosX,
    &daOnms_c::StateKnocked,
    reinterpret_cast<daOnms_cState>(&daOnms_c::StateBounce),
    &daOnms_c::StateSink,
};
