#include "game/actors/enemy/bully_base.h"
#include "game/game_common.h"
#include "engine/collision/terrain_query_ground.h"
#include "engine/file/shared_file_ref.h"
#include "game/player/player_actor.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_player.h"
#include "engine/particle/particle_engine.h"
#include "engine/math/calc.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/matrix_stack.h"

#define OTS_ACT_BACK_UP_STATE_TIMER_FRAMES_LIMIT 15
#define OTS_UPDATE_DEATH_SINK_STATE_TIMER_FRAMES_LIMIT 30

#define OTS_SHADOW_ALPHA 15

#define MFLAG_CLIP_BEHAVIOR 0x1

namespace cstd {
s16 atan2(s32, s32);
}

enum {
    kPlayerActorId = 0xbf,
    kBigBullyActorId = 0xd8,
    kChillBullyActorId = 0xd9
};

enum {
    kSfxStep = 0xcc,
    kSfxHit = 0xcd,
    kSfxDeath = 0xce
};

enum { kParticleHit = 0xf6 };
#define OTS_HOME_TURN_STEP 0x140
#define OTS_CLIFF_MAX_SLOPE 0x2888
#define OTS_RECOVER_FRAMES_BIG 20
#define OTS_RECOVER_FRAMES 10
#define OTS_KNOCKBACK_HOPS 2
#define OTS_STEP_FRAME_A 4
#define OTS_STEP_FRAME_B 7
#define OTS_FLOOR_PROBE_HEIGHT FX32_CONST(150)
#define OTS_AIM_HEIGHT FX32_CONST(70)

enum {
    kFileModel = 0,
    kAnimDeath = 1,
    kAnimHit = 2,
    kAnimLedgeTurn = 3,
    kAnimWalk = 4
};

enum { kAnimSpeedNormal = 0x1000, kAnimSpeedDouble = 0x2000 };

enum {
    kHitAttackMask = 0x7c0,
    kHitMegaChar = 0x10,
    kHitEgg = 0x2000,
    kHitBit40000 = 0x40000
};

enum {
    kFarFromPlayer = 0x5dc000,
    kStartChaseRange = 0x320,
    kKeepChaseRange = 0x3e8
};

enum {
    kWalkSpeed = 0x5000,
    kHitSpeedLight = 0x28000,
    kHitSpeedHeavy = 0x32000,
    kHitSpeedBit40000 = 0x39800,
    kHurtRecoilSpeed = 0x14000,
    kHurtRecoilSpeedBigBully = 0xa000,
    kHopSpeed = 0xf000
};

static inline int IsActorID(dActor_c *actor, int id) {
    return actor->actorID == id;
}

int daOts_c::InitResourcesCommon()
{
    BMD_File *bmd;

    dExtFrameCtrl_c::LoadFile(*mFileTable->files[kAnimDeath]);
    dExtFrameCtrl_c::LoadFile(*mFileTable->files[kAnimHit]);
    dExtFrameCtrl_c::LoadFile(*mFileTable->files[kAnimLedgeTurn]);
    dExtFrameCtrl_c::LoadFile(*mFileTable->files[kAnimWalk]);
    bmd = dExtSimpleModel_c::LoadFile(*mFileTable->files[kFileModel]);
    if (mAnmModel.SetFile(bmd, 1, 1) == 0)
        return 0;
    if (mShadowModel.InitCylinder() == 0)
        return 0;
    mAnmModel.SetAnim((BCA_File *)mFileTable->files[kAnimWalk]->filePtr, ANIM_LOOP, kAnimSpeedNormal, 0);
    mdCcAc_c.Init(this, mFileTable->cylinderRadius, mFileTable->cylinderHeight, DCC_ENEMY,
                  kHitAttackMask | kHitEgg);
    {
        if (IsActorID(this, kChillBullyActorId)) {
            mdCcAc_c.vulnFlags |= kHitBit40000;
        }
    }
    tail().mHomePos.x = mPos.x;
    tail().mHomePos.y = mPos.y;
    tail().mHomePos.z = mPos.z;
    tail().mPosBeforeMove.x = mPos.x;
    tail().mPosBeforeMove.y = mPos.y;
    tail().mPosBeforeMove.z = mPos.z;
    mVertAccel = -FX32_CONST(4);
    mTerminalVelocity = -FX32_CONST(50);
    tail().mHorzDecel = mFileTable->horzDecel;
    tail().mModelYOffset = mFileTable->modelYOffset;
    mStateTimer = 0;
    mWithMeshClsn.Init(this, mFileTable->eggAimHeight, mFileTable->eggAimHeight, 0, 0);
    tail().mShadowRadius = mFileTable->shadowRadius;
    mParticle1 = 0;
    mParticle0 = mParticle1;
    return 1;
}

int daOts_c::BehaviorCommon()
{
    if (mWithMeshClsn.IsOnGround() != 0) {
        if (IsTooFarAwayFromPlayer(kFarFromPlayer) != 0)
            return 1;
    }

    int four = tail().mState;
    tail().mPosBeforeMove.x = mPos.x;
    tail().mPosBeforeMove.y = mPos.y;
    tail().mPosBeforeMove.z = mPos.z;
    MakeVanishLuigiWork(mdCcAc_c);
    CheckMarioCollision();

    switch (tail().mState) {
    case STATE_RETURN_HOME:
        mHorzSpeed = kWalkSpeed;
        if (ReturnHomeIfSafe() != 0) {
            tail().mState = STATE_CHASE;
            mAnmModel.SetAnim((BCA_File *)mFileTable->files[kAnimWalk]->filePtr, ANIM_LOOP,
                              kAnimSpeedDouble, 0);
        }
        Step();
        mAngle.y = mPrevAngle.y;
        break;
    case STATE_CHASE:
        ActChaseMario();
        Step();
        mAngle.y = mPrevAngle.y;
        mAnmModel.speed = kAnimSpeedDouble;
        break;
    case STATE_KNOCKED_BACK:
        ActKnockback();
        Step();
        break;
    case STATE_LEDGE_TURN:
        ActBackUp();
        Step();
        break;
    case STATE_DYING:
        UpdateDeathState();
        break;
    case STATE_REMOVE:
        MarkForDestruction();
        break;
    default:
        break;
    }

    mAnmModel.Advance();
    mStateTimer++;
    if (four != tail().mState)
        mStateTimer = 0;
    UpdateModelAndShadow();
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    return 1;
}

int daOts_c::Render()
{
    mAnmModel.Render(0);
    return 1;
}

int daOts_c::CleanupResources()
{
    mFileTable->files[kFileModel]->Release();
    mFileTable->files[kAnimDeath]->Release();
    mFileTable->files[kAnimHit]->Release();
    mFileTable->files[kAnimLedgeTurn]->Release();
    mFileTable->files[kAnimWalk]->Release();
    return 1;
}

void daOts_c::UpdateModelAndShadow() {
    Matrix4x3_FromRotationY(&this->mAnmModel.mat4x3, this->mAngle.y);
    this->mAnmModel.mat4x3.t.x = this->mPos.x >> 3;
    this->mAnmModel.mat4x3.t.y = (this->mPos.y + tail().mModelYOffset) >> 3;
    this->mAnmModel.mat4x3.t.z = this->mPos.z >> 3;
    int d = this->mPos.y - tail().mFloorY;
    if (d <= FX32_CONST(1))
        d = FX32_CONST(1);
    int rad = FX_MUL(d, 0x180);
    int h = tail().mShadowRadius - rad;
    if (h < FX32_CONST(10))
        h = 0xa000;
    Matrix4x3_FromRotationY(&tail().mShadowMtx, this->mAngle.y);
    tail().mShadowMtx.t.x = this->mPos.x >> 3;
    tail().mShadowMtx.t.y = this->mPos.y >> 3;
    tail().mShadowMtx.t.z = this->mPos.z >> 3;
    DropShadowRadHeight(this->mShadowModel, tail().mShadowMtx, h, d + FX32_CONST(40), OTS_SHADOW_ALPHA);
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == kPlayerActorId;
}

void daOts_c::CheckMarioCollision() {
    daPly_c *hitPlayer;
    s32 hitFlags;
    u32 id;

    if (tail().mState == STATE_KNOCKED_BACK)
        return;
    id = this->mdCcAc_c.otherOwner;
    if (id == 0)
        return;

    hitPlayer = static_cast<daPly_c *>(dActor_c::FindWithID(id));
    if (!hitPlayer)
        return;

    {
        if (!IsPlayerActor(hitPlayer))
            return;
    }

    hitFlags = this->mdCcAc_c.hitFlags;
    if ((hitFlags & kHitAttackMask) || hitPlayer->mIsMetal != 0) {
        this->mPrevAngle.y = hitPlayer->mAngle.y;
        if (hitPlayer->param1 == PLAYER_CHAR_WARIO)
            this->mHorzSpeed = kHitSpeedHeavy;
        else
            this->mHorzSpeed = kHitSpeedLight;
        this->mAnmModel.SetAnim((BCA_File *)mFileTable->files[kAnimHit]->filePtr, ANIM_LOOP,
                                kAnimSpeedNormal, 0);
        SpawnHitParticles((char *)hitPlayer);
        tail().mState = STATE_KNOCKED_BACK;
        tail().mHopCount = 0;
        this->PlayHitSound();
        return;
    }

    if (hitFlags & kHitEgg) {
        this->mPrevAngle.y = hitPlayer->mPrevAngle.y;
        this->mHorzSpeed = kHitSpeedLight;
        this->mAnmModel.SetAnim((BCA_File *)mFileTable->files[kAnimHit]->filePtr, ANIM_LOOP,
                                kAnimSpeedNormal, 0);
        SpawnHitParticles((char *)hitPlayer);
        tail().mState = STATE_KNOCKED_BACK;
        tail().mHopCount = 0;
        this->PlayHitSound();
        return;
    }

    {
        if (!IsActorID(this, kBigBullyActorId) && (hitFlags & kHitMegaChar)) {
            Vector3_16 v;
            v.x = FX32_CONST(2);
            v.y = 0;
            v.z = 0;
            KillByInvincibleChar(v, *hitPlayer, mFileTable->eggAimHeight);
            this->PlayHitSound();
            return;
        }
    }

    if (hitFlags & kHitBit40000) {
        this->mPrevAngle.y = hitPlayer->mAngle.y;
        this->mHorzSpeed = kHitSpeedBit40000;
        this->mAnmModel.SetAnim((BCA_File *)mFileTable->files[kAnimHit]->filePtr, ANIM_LOOP,
                                kAnimSpeedNormal, 0);
        SpawnHitParticles((char *)hitPlayer);
        tail().mState = STATE_KNOCKED_BACK;
        tail().mHopCount = 0;
        this->PlayHitSound();
        return;
    }

    if (this->JumpedOnByPlayer(this->mdCcAc_c, *hitPlayer) != 0) {
        this->mPrevAngle.y = hitPlayer->mAngle.y;
        if (hitPlayer->param1 == PLAYER_CHAR_WARIO)
            this->mHorzSpeed = kHitSpeedHeavy;
        else
            this->mHorzSpeed = kHitSpeedLight;
        this->mAnmModel.SetAnim((BCA_File *)mFileTable->files[kAnimHit]->filePtr, ANIM_LOOP,
                                kAnimSpeedNormal, 0);
        SpawnHitParticles((char *)hitPlayer);
        tail().mState = STATE_KNOCKED_BACK;
        tail().mHopCount = 0;
        this->PlayHitSound();
        return;
    }

    if (hitPlayer->IsOnShell() != 0) {
        hitPlayer->mHorzSpeed = -this->mHorzSpeed;
        this->mPrevAngle.y = (s16)(this->mAngle.y + DEG(180));
        this->mHorzSpeed = kHitSpeedLight;
        this->mAnmModel.SetAnim((BCA_File *)mFileTable->files[kAnimWalk]->filePtr, ANIM_LOOP,
                                kAnimSpeedNormal, 0);
        this->PlayShellHitSound();
        SpawnHitParticles((char *)hitPlayer);
        tail().mState = STATE_KNOCKED_BACK;
        tail().mHopCount = 0;
        this->PlayHitSound();
        return;
    }

    if (hitPlayer->mIsVanish != 0)
        return;

    tail().mState = STATE_KNOCKED_BACK;
    tail().mHopCount = 0;
    this->PlayHitSound();

    {
        Vector3 v;
        v.x = this->mPos.x;
        v.y = this->mPos.y;
        v.z = this->mPos.z;
        if (hitPlayer->Hurt(v, 0, FX32_CONST(20), 1, 0, 1) != 0) {
            SpawnHitParticles((char *)hitPlayer);
        }
    }

    this->mPrevAngle.y = (s16)(this->mAngle.y + DEG(180));
    {
        if (!IsActorID(this, kBigBullyActorId))
            this->mHorzSpeed = kHurtRecoilSpeed;
        else
            this->mHorzSpeed = kHurtRecoilSpeedBigBully;
    }
    this->mAnmModel.SetAnim((BCA_File *)mFileTable->files[kAnimWalk]->filePtr, ANIM_LOOP, kAnimSpeedNormal,
                            0);
    this->PlayShellHitSound();
}

int daOts_c::ReturnHomeIfSafe() {
    Vector3 v;
    tail().mHomeAngle = Vec3_HorzAngle(&this->mPos, &tail().mHomePos);
    ApproachLinear(this->mPrevAngle.y, tail().mHomeAngle, OTS_HOME_TURN_STEP);
    v.x = tail().mHomePos.x;
    v.y = tail().mHomePos.y;
    v.z = tail().mHomePos.z;
    return this->IsPlayerInRange(v, kStartChaseRange);
}

void daOts_c::Step() {
    this->UpdatePos(0);

    if (this->IsGoingOffCliff(this->mWithMeshClsn, mFileTable->cliffDown, OTS_CLIFF_MAX_SLOPE, 0, 1, FX32_CONST(50)) !=
            0 &&
        tail().mState != STATE_KNOCKED_BACK && tail().mState != STATE_LEDGE_TURN) {
        this->mPos.x = tail().mPosBeforeMove.x;
        this->mPos.z = tail().mPosBeforeMove.z;
        tail().mState = STATE_LEDGE_TURN;
        this->mAnmModel.SetAnim((BCA_File *)mFileTable->files[kAnimLedgeTurn]->filePtr, ANIM_LOOP,
                                kAnimSpeedNormal, 0);
    }

    this->UpdateWMClsn(this->mWithMeshClsn, 0);

    if (this->mWithMeshClsn.IsOnGround() != 0 && IsTooFarAwayFromPlayer(kFarFromPlayer) != 0) {
        this->mFlags |= MFLAG_CLIP_BEHAVIOR;
    } else {
        this->mFlags &= ~MFLAG_CLIP_BEHAVIOR;
    }

    this->PlayStepSound();

    CheckFloorDeath();
}

void daOts_c::UpdateRunState() {}

void daOts_c::ActChaseMario() {
    this->UpdateRunState();
    if (IsPlayerInRange(tail().mHomePos.x, this->mPos.y, tail().mHomePos.z, kKeepChaseRange))
        return;
    tail().mState = STATE_RETURN_HOME;
    mAnmModel.SetAnim((BCA_File *)mFileTable->files[kAnimWalk]->filePtr, ANIM_LOOP, kAnimSpeedNormal, 0);
}

void daOts_c::ActKnockback() {
    if (ApproachLinear(this->mHorzSpeed, 0, tail().mHorzDecel) != 0) {
        u32 lim = IsActorID(this, kBigBullyActorId) ? OTS_RECOVER_FRAMES_BIG : OTS_RECOVER_FRAMES;
        if (tail().mHopCount < OTS_KNOCKBACK_HOPS) {
            if (this->mWithMeshClsn.IsOnGround()) {
                unsigned char *p = &tail().mHopCount;
                this->mSpeed.y = kHopSpeed;
                *p = *p + 1;
            }
            mStateTimer = 0;
            return;
        }
        if (mStateTimer < lim)
            return;
        tail().mState = STATE_CHASE;
        this->mPrevAngle.y = this->mAngle.y;
        {
            BCA_File *anim = (BCA_File *)mFileTable->files[kAnimWalk]->filePtr;
            this->mAnmModel.SetAnim(anim, ANIM_LOOP, kAnimSpeedDouble, 0);
        }
        return;
    }
    mStateTimer = 0;
}

void daOts_c::ActBackUp() {
    if (mStateTimer == 0) {
        if (mWithMeshClsn.IsOnGround()) {
            mPrevAngle.y += DEG(180);
        }
    }
    mHorzSpeed = kWalkSpeed;
    ApproachLinear(mAngle.y, mPrevAngle.y, DEG(2.8125));
    if (mStateTimer < OTS_ACT_BACK_UP_STATE_TIMER_FRAMES_LIMIT)
        return;
    mPrevAngle.y = mAngle.y;
    tail().mState = STATE_RETURN_HOME;
    BCA_File *f = (BCA_File *)mFileTable->files[kAnimWalk]->filePtr;
    mAnmModel.SetAnim(f, ANIM_LOOP, kAnimSpeedNormal, 0);
    return;
}

void daOts_c::UpdateDeathState()
{
}

void daOts_c::PlayStepSound()
{
    if (mAnmModel.WillHitFrame(OTS_STEP_FRAME_A) == 0) {
        if (mAnmModel.WillHitFrame(OTS_STEP_FRAME_B) == 0)
            return;
    }
    PlayBank3SoundAt(kSfxStep, &mCamSpacePos);
}

void daOts_c::PlayHitSound()
{
    PlayBank3SoundAt(kSfxHit, &mCamSpacePos);
}

void daOts_c::PlayShellHitSound()
{
}

void daOts_c::PlayDeathSound()
{
    PlayBank3SoundAt(kSfxDeath, &mCamSpacePos);
}

void daOts_c::CheckFloorDeath() {
    dBgCh_Gnd rg;
    Vector3 v;
    int y = this->mPos.y;
    int yoff = tail().mModelYOffset;
    int z = this->mPos.z;
    int x = this->mPos.x;
    int sum = y + yoff;
    int yv = sum + OTS_FLOOR_PROBE_HEIGHT;
    v.x = x;
    v.y = yv;
    v.z = z;

    rg.SetObjAndPos(v, this);
    if (rg.DetectClsn() != 0) {
        tail().mFloorY = rg.clsnY;
        if (this->mPos.y <= rg.clsnY + FX32_CONST(20)) {
            int r = rg.surface.clps.GetSurfaceType();
            if (r == SURFACE_TYPE_DEATH_PIT || r == SURFACE_TYPE_SAFE_PIT || r == SURFACE_TYPE_WIND) {
                tail().mState = STATE_REMOVE;
            } else if (r == SURFACE_TYPE_LAVA) {
                tail().mState = STATE_DYING;
                this->mAnmModel.SetAnim((BCA_File *)mFileTable->files[kAnimDeath]->filePtr, ANIM_LOOP,
                                        kAnimSpeedNormal, 0);
                this->mFlags &= ~MFLAG_CLIP_BEHAVIOR;
                this->PlayDeathSound();
                tail().mHomePos.x = this->mPos.x;
                tail().mHomePos.y = this->mPos.y;
                tail().mHomePos.z = this->mPos.z;
                tail().mHomePos.y = rg.clsnY + FX32_CONST(5);
            }
        }
    }
}

int daOts_c::UpdateDeathSink() {
    if (mStateTimer > OTS_UPDATE_DEATH_SINK_STATE_TIMER_FRAMES_LIMIT) {
        this->MarkForDestruction();
        return 1;
    }
    this->mPos.y = this->mPos.y - FX32_CONST(5);
    this->mParticle0 =
        Particle::System::New(this->mParticle0, mFileTable->particleId, tail().mHomePos.x,
                              tail().mHomePos.y, tail().mHomePos.z, 0, 0);
    this->mParticle1 =
        Particle::System::New(this->mParticle1, mFileTable->particleId + 1, tail().mHomePos.x,
                              tail().mHomePos.y, tail().mHomePos.z, 0, 0);
    return 0;
}

int daOts_c::TurnTowardPlayer(short step) {
    dActor_c *p = (dActor_c *)this->ClosestPlayer();
    if(p != 0){
        short ang = Vec3_HorzAngle(&this->mPos, &p->mPos);
        if (ApproachLinear(this->mPrevAngle.y, ang, step))
            return 1;
    }
    return 0;
}

void daOts_c::SpawnHitParticles(char *a1) {
    Vector3 scratch;
    Vector3 pos0;
    Vector3 pos1;
    Vector3 diff;
    int scale;
    int angH;
    int angV;
    int idxV, idxH;
    s16 cosV, sinV, cosH, sinH;
    int lenfix, ycomp, t0, t1;
    int y0;
    int* p1;
    int tmpy;

    p1 = &((dActor_c *)a1)->mPos.x;
    pos0.x = this->mPos.x;
    y0 = this->mPos.y;
    pos0.y = y0;
    pos0.z = this->mPos.z;
    pos1.x = *p1;
    tmpy = p1[1];
    pos1.y = tmpy;
    pos1.z = p1[2];
    tmpy = tmpy + OTS_AIM_HEIGHT;

    scale = mFileTable->cylinderRadius;
    pos0.y = y0 + tail().mModelYOffset;
    pos1.y = tmpy;

    Vec3_Sub(&diff, &pos1, &pos0);

    scratch.x = diff.x;
    scratch.y = diff.y;
    scratch.z = diff.z;
    angH = cstd::atan2(scratch.x, scratch.z);
    {
        int hl = Vec3_HorzLen(&scratch);
        angV = cstd::atan2(scratch.y, hl);
    }

    idxV = (u16)angV >> 4;
    idxH = (u16)angH >> 4;

    cosV = FX_CosIdx(idxV);
    sinV = FX_SinIdx(idxV);
    cosH = FX_CosIdx(idxH);
    sinH = FX_SinIdx(idxH);

    lenfix = FX_MUL(scale, cosV);
    ycomp = FX_MUL(scale, sinV);
    t0 = FX_MUL(lenfix, sinH);
    t1 = FX_MUL(lenfix, cosH);

    pos0.x = pos0.x + t0;
    pos0.y = pos0.y + ycomp;
    pos0.z = pos0.z + t1;

    Particle::System::NewSimple(kParticleHit, pos0.x, pos0.y, pos0.z);
}

int daOts_c::OnAimedAtWithEgg()
{
    BullyResourceConfig *config = mFileTable;
    fx32 aimHeight = FX32_CONST(20);
    if (config != 0)
        aimHeight = config->eggAimHeight;

    return aimHeight;
}
