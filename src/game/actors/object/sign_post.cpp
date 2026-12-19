enum daObjTatefuda_c_AssetId {
    ASSET_OBJ_TATEFUDA_BMD = 0x0491,
    ASSET_OBJ_TATEFUDA_KCL = 0x0492
};

#include "game/actors/object/sign_post.h"
#include "game/game_common.h"
#include "game/actor/game_actor.h"
#include "audio/sound_player.h"
#include "game/actor/terrain_actor.h"
#include "game/player/player_actor.h"
#include "base_types.h"
#include "nitro/fx/fx_types.h"
#include "game/game_decls.h"
#include "engine/collision/terrain_world.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_query_ground.h"
#include "engine/model/model_simple.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/collision/hitbox.h"
#include "engine/math/approach_helpers.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"

#define OBJ_TATEFUDA_POUNDS_LEFT 2
#define OBJ_TATEFUDA_MEGA_KILL_ANGLE DEG(45)
#define OBJ_TATEFUDA_BRAKE FX32_CONST(1.0 / 3)
#define OBJ_TATEFUDA_NO_MSG_PARAM 0xffff
#define OBJ_TATEFUDA_TALK_STEP_READ 2
#define OBJ_TATEFUDA_MSG_TOUCH_HINT 0x74a
#define OBJ_TATEFUDA_MSG_STATE_SCROLL 3
#define OBJ_TATEFUDA_MSG_STATE_CLOSED 9
#define OBJ_TATEFUDA_PTCL_POUND 0xe
#define OBJ_TATEFUDA_SINK_PER_POUND 45
#define OBJ_TATEFUDA_LOST_FRAME 0xe
#define OBJ_TATEFUDA_HAND_BONE 14

#define OBJ_TATEFUDA_CHECK_GRAB_OR_BREAK_BREAK_TIMER_FRAMES 60
#define OBJ_TATEFUDA_ON_GROUND_POUNDED_RESPAWN_DELAY_FRAMES 30
#define OBJ_TATEFUDA_ON_GROUND_POUNDED_POUND_COOLDOWN_FRAMES 15
#define OBJ_TATEFUDA_RESET_RESPAWN_DELAY_FRAMES 30

#define OBJ_TATEFUDA_CLSN_SCALE 0x199

#define OBJ_TATEFUDA_POS_SHIFT 3

#define OBJ_TATEFUDA_SHADOW_ALPHA 15

#define MFLAG_OFF_SCREEN 0x8

typedef int s32;

enum Bool { FALSE, TRUE };

struct BMD_File;
struct KCL_File;
struct dActor_c;
struct Vector3;
union Matrix4x3;

struct CLPS_Block; struct Vector3_16;

extern "C" ModelFile SignPost_ModelFile;
extern "C" ClsnFile SignPost_ClsnFile;

enum {
    ACTOR_PLAYER  = 191,
    ACTOR_BOMBHEI = 206
};

extern "C" {
extern const short sTatefudaHeldPoseAnglesX[];
extern const VecFx32 sTatefudaHeldPoseOffsets[];

extern u8 gMsgBoxOpen;
extern u8 gMsgState;
extern u8 gShowTouchScreenArrows;
extern unsigned int gNextActorUpdateMask;
extern CLPS_Block gTatefudaClps;
}
extern void PlayBank3SoundAtPosition(unsigned int a, const Vector3 *b);

daObjTatefuda_c *daObjTatefuda_c_classInit(void) {
    return new daObjTatefuda_c;
}

int daObjTatefuda_c::InitResources()
{
    BMD_File *mf = dExtSimpleModel_c::LoadFile(SignPost_ModelFile);
    mModel.SetFile(mf, 1, -1);
    mShadowModel.InitCuboid();

    int py = mPos.y;
    int pz = mPos.z;
    int px = mPos.x;
    int py2 = py + FX32_CONST(100);
    Vector3 v(px, py2, pz);
    dBgCh_Gnd rg;
    rg.SetObjAndPos(v, 0);
    if (rg.DetectClsn() != 0)
        mPos.y = rg.clsnY;

    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();
    UpdateShadowMatrix();

    KCL_File *kf = dBgW_Kc::LoadFile(SignPost_ClsnFile);
    mMeshCollider.SetFile(kf, mClsnMat, OBJ_TATEFUDA_CLSN_SCALE, mAngle.y, gTatefudaClps);

    mdCcAc_c.Init(this, FX32_CONST(100), FX32_CONST(100), DCC_TOUCH | DCC_PLAYER_INTERACT | DCC_CHAR_MOVEMENT, DCC_GRAB | DCC_FIRE);

    mPoundsLeft = OBJ_TATEFUDA_POUNDS_LEFT;
    mHomePos.x = mPos.x;
    mHomePos.y = mPos.y;
    mHomePos.z = mPos.z;
    mHomeAngleX = mAngle.x;
    mHomeAngleY = mAngle.y;
    mHomeAngleZ = mAngle.z;
    mVertAccel = -FX32_CONST(2);
    mTerminalVelocity = -FX32_CONST(60);

    mWithMeshClsn.Init(this, FX32_CONST(40), FX32_CONST(40), 0, 0);
    mWithMeshClsn.StartDetectingWater();

    return 1;
}

int daObjTatefuda_c::Behavior()
{
    struct Vector3 v;
    struct Vector3 vec, vec2;

    {
        enum Bool b = (enum Bool)((mFlags & ACTOR_UPDATE_MASK_STAR_CUTSCENE) != 0);

        if (b != FALSE && (gNextActorUpdateMask & ACTOR_UPDATE_MASK_STAR_CUTSCENE) && mHoldingPlayer != 0)
            mHoldingPlayer->DropActor();
    }

    {
        void *p = mHoldingPlayer;
        if (p != 0 && (enum Bool)((mFlags & ACTOR_FLAG_CARRIED) != 0) != FALSE &&
            ((dActor_c *)p)->mCarryMatrix != 0) {
            u32 *fp;
            AttachToHolder();
            mClipRadius = FX32_CONST(32);
            fp = &mFlags;
            *fp = *fp | ACTOR_UPDATE_MASK_STAR_CUTSCENE;
        } else {
            u32 *fp;
            mClipRadius = FX32_CONST(16);
            fp = &mFlags;
            *fp = *fp & ~ACTOR_UPDATE_MASK_STAR_CUTSCENE;
        }
    }

    if (mHidden != 0) {
        enum Bool b = (enum Bool)((mFlags & MFLAG_OFF_SCREEN) != 0);
        if (b != FALSE && DecIfAbove0_Byte(&mRespawnDelay) == 0 && DistToCPlayer() > FX32_CONST(2000))
            mHidden = 0;
        return 1;
    }

    if (mPoundsLeft == 0) {
        enum Bool b = (enum Bool)((mFlags & MFLAG_OFF_SCREEN) != 0);
        if (b != FALSE && DecIfAbove0_Byte(&mRespawnDelay) == 0 && DistToCPlayer() > FX32_CONST(2000)) {
            mPoundsLeft = OBJ_TATEFUDA_POUNDS_LEFT;
            mPos.y = mHomePos.y;
            UpdateModelPosAndRotY();
            UpdateClsnPosAndRot();
            UpdateShadowMatrix();
        }
    }

    if (UpdateKillByMegaChar(-OBJ_TATEFUDA_MEGA_KILL_ANGLE, 0, 0, FX32_CONST(70)))
        return 1;

    if (mBreakTimer != 0) {
        int x, y, z;
        if (mMeshCollider.IsEnabled())
            mMeshCollider.Disable();
        x = mPos.x;
        z = mPos.z;
        y = mPos.y + FX32_CONST(80);
        v.x = x;
        v.y = y;
        v.z = z;
        if (DecIfAbove0_Byte(&mBreakTimer) != 0) {
            mParticleHandle1 =
                Particle::System::New(mParticleHandle1, kPtclDeathA, v.x, v.y, v.z, 0, 0);
            mParticleHandle2 =
                Particle::System::NewCleanParticle(mParticleHandle2, kPtclDeathB, v.x, v.y, v.z, 0);
        } else {
            int x2, y2, z2;
            x2 = mPos.x;
            z2 = mPos.z;
            y2 = mPos.y + FX32_CONST(40);
            vec.x = x2;
            vec.y = y2;
            vec.z = z2;
            vec2 = vec;
            DisappearPoofDustAt(vec2);
            Reset();
            return 1;
        }
        DropShadowScaleXYZ(mShadowModel, mShadowMat, FX32_CONST(80), FX32_CONST(40), FX32_CONST(40), OBJ_TATEFUDA_SHADOW_ALPHA);
        return 1;
    }

    DecIfAbove0_Byte(&mPoundCooldown);
    if (mHidden == 0)
        IsClsnInRange(0, 0);
    UpdateState();
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    {
        int s = mState;
        if (s == STATE_THROWN) {
            RebuildModelMatrix();
        } else if (mPoundsLeft == 2 && (u32)s <= 1) {
            DropShadowScaleXYZ(mShadowModel, mShadowMat, FX32_CONST(80), FX32_CONST(40), FX32_CONST(40), OBJ_TATEFUDA_SHADOW_ALPHA);
        }
    }
    return 1;
}

int daObjTatefuda_c::Render() {
    if (mHidden != 0)
        return 1;
    void *r = mHoldingPlayer;
    if (r != 0) {
        int b = (mFlags & ACTOR_FLAG_CARRIED) != 0;
        if (b && ((dActor_c *)r)->mCarryMatrix != 0) {
            AttachToHolder();
        }
    }
    mModel.Render(0);
    return 1;
}

int daObjTatefuda_c::CleanupResources()
{
    if (mMeshCollider.IsEnabled()) {
        mMeshCollider.Disable();
    }
    SignPost_ModelFile.Release();
    SignPost_ClsnFile.Release();
    return 1;
}

typedef void (daObjTatefuda_c::*PMF)();
struct Entry { PMF pmf[2]; };
extern Entry sTatefudaStates[];
void daObjTatefuda_c::UpdateState() { int j = mState; (this->*sTatefudaStates[j].pmf[1])(); }

void daObjTatefuda_c::SetState(int state) { mState = state; int j = mState; (this->*sTatefudaStates[j].pmf[0])(); }

void daObjTatefuda_c::InitCarried()
{
    mHorzSpeed = 0;
}

void daObjTatefuda_c::Carried()
{
    int flags = mFlags;
    bool t;

    t = flags & ACTOR_FLAG_THROWN;
    if (t != false) {
        SetState(STATE_THROWN);
    } else {
        t = flags & ACTOR_FLAG_DROPPED;
        if (t != false) {
            SetState(STATE_DROPPED);
        } else {
            t = flags & ACTOR_FLAG_HELD;
            if (t == false) {
                SetState(STATE_DROPPED);
            }
        }
    }

    if (mMeshCollider.IsEnabled()) {
        mMeshCollider.Disable();
    }
}

void daObjTatefuda_c::InitThrown()
{
    mHorzSpeed = FX32_CONST(80);
    mSpeed.y = FX32_CONST(10);
    mLastHolder = mHoldingPlayer;
    mHoldingPlayer = 0;
    {
        u32 *p = &mdCcAc_c.flags;
        *p |= DCC_EGG;
        *p &= ~ACTOR_UPDATE_MASK_STAR_CUTSCENE;
    }
}

void daObjTatefuda_c::Thrown()
{
    int b;
    struct Vector3 vec;
    daPly_c *found;
    unsigned id;

    mAngle.x += DEG(45);
    UpdatePos(0);
    dBgCh_Actr_UpdateContinuous_Veneer(&mWithMeshClsn);

    if (mWithMeshClsn.IsOnGround() != 0 || mWithMeshClsn.IsOnWall() != 0 ||
        mWithMeshClsn.TouchesWater() != 0) {
        Kill();
        return;
    }

    id = mdCcAc_c.otherOwner;
    if (id != 0) {
        found = static_cast<daPly_c *>(dActor_c::FindWithID(id));
        if (found != 0) {
            if (found != mLastHolder) {
                b = (found)->actorID;
                b = b == ACTOR_PLAYER;
                if (b) {
                    vec.x = mPos.x;
                    vec.y = mPos.y;
                    vec.z = mPos.z;
                    found->Hurt(vec, 1, FX32_CONST(12), 1, 0, 1);
                }
            }
        }
    }

    ApproachLinear(mHorzSpeed, 0, OBJ_TATEFUDA_BRAKE);

    if (mMeshCollider.IsEnabled() != 0) {
        mMeshCollider.Disable();
    }

    b = mFlags & MFLAG_OFF_SCREEN;
    b = b != 0;
    if (b) {
        if (DistToCPlayer() > FX32_CONST(2000)) {
            Reset();
        }
    }
}

void daObjTatefuda_c::InitDropped()
{
    daPly_c *other;
    int* py;
    Vector3 *src;
    mHorzSpeed = 0;
    mSpeed.y = 0;
    other = mHoldingPlayer;
    py = &mPos.y;
    src = &other->mPos;
    mPos.x = src->x;
    mPos.y = src->y;
    mPos.z = src->z;
    *py += FX32_CONST(100);
    mLastHolder = mHoldingPlayer;
    mHoldingPlayer = 0;
}

void daObjTatefuda_c::Dropped(){
    ApproachLinear(mAngle.x, DEG(90), DEG(22.5));
    UpdatePos(0);
    dBgCh_Actr_UpdateContinuous_Veneer(&mWithMeshClsn);
    if (mWithMeshClsn.IsOnGround() || mWithMeshClsn.IsOnWall() || mWithMeshClsn.TouchesWater()) {
        Kill();
    } else {
        RebuildModelMatrix();
        if (mMeshCollider.IsEnabled())
            mMeshCollider.Disable();
    }
}

void daObjTatefuda_c::InitIdle()
{
}

void daObjTatefuda_c::Idle(){
  if(TryStartTalk()!=0) return;
  CheckGrabOrBreak();
}

void daObjTatefuda_c::InitTalk()
{
    mTalkStep = 0;
}

void daObjTatefuda_c::Talk()
{
    struct Vector3 msgPos;
    struct Vector3 tgt;
    struct Vector3 plPos;
    daPly_c *player;
    u16 msgId;
    u8 *talkStep;
    s32 scale;
    s32 talk;
    u8 st;
    s32 tx, ty, tz;
    s32 my, mz, mx;
    s32 ang;
    s16 sinV, cosV;
    s32 param;

    msgId = 0;
    param = param1;
    player = mTalkingPlayer;
    if (param != OBJ_TATEFUDA_NO_MSG_PARAM) {
        msgId = param;
    }

    mx = mPos.x;
    mz = mPos.z;
    my = mPos.y + FX32_CONST(80);
    msgPos.x = mx;
    msgPos.y = my;
    msgPos.z = mz;

    scale = FX32_CONST(90.0);
    if (mPoundsLeft == 1) {
        scale = FX32_CONST(120.0);
    }
    tx = mPos.x;
    tgt.x = tx;
    ty = mPos.y;
    tgt.y = ty;
    tz = mPos.z;
    tgt.z = tz;

    ang = (unsigned short)mAngle.y;
    sinV = FX_SinIdx(ang >> 4);
    tx = tx + FX_MUL(scale, sinV);
    tgt.x = tx;

    ang = (unsigned short)mAngle.y;
    cosV = FX_CosIdx(ang >> 4);
    tz = tz + FX_MUL(scale, cosV);
    tgt.z = tz;

    {
        s32 *pPos = &player->mPos.x;
        plPos.x = pPos[0];
        plPos.y = pPos[1];
        plPos.z = pPos[2];
    }

    talk = player->GetTalkState();
    switch (talk) {
    case 0:
        st = mTalkStep;
        switch (st) {
        case 0:
            if (Vec3_HorzDist(&plPos, &tgt) < FX32_CONST(50)) {
                talkStep = &mTalkStep;
                *talkStep = (*talkStep + 1);
            } else if (ApproachLinear(player->mAngle.y, Vec3_HorzAngle(&plPos, &tgt), DEG(11.25)) != 0) {
                talkStep = &mTalkStep;
                *talkStep = (*talkStep + 1);
                player->SetSignAnim(SIGN_ANIM_WALK, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
            }
            break;
        case 1:
            if (Vec3_ApproachHorz(&player->mPos, &tgt, FX32_CONST(10)) != 0) {
                talkStep = &mTalkStep;
                *talkStep = (*talkStep + 1);
            }
            break;
        case OBJ_TATEFUDA_TALK_STEP_READ:
            if (ApproachLinear(player->mAngle.y, (mAngle.y + DEG(180)), DEG(11.25)) != 0) {
                if (mPoundsLeft == 1) {
                    if ((player)->IsSignAnim(SIGN_ANIM_WALK) != 0 || (player)->IsSignAnim(SIGN_ANIM_WAIT) != 0) {
                        player->SetSignAnim(SIGN_ANIM_SQUAT_START, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
                    } else if ((player)->IsSignAnim(SIGN_ANIM_SQUAT_START) != 0 && player->FinishedAnim() != 0) {
                        player->SetSignAnim(SIGN_ANIM_CRAWL_START, PLAYER_ANIM_FLAG_ONCE, FX32_ONE, 0);
                    } else if ((player)->IsSignAnim(SIGN_ANIM_CRAWL_START) != 0 && player->FinishedAnim() != 0) {
                        player->ShowMessage2(*this, (s16)msgId, &msgPos, 0, 1);
                    }
                } else {
                    player->SetSignAnim(SIGN_ANIM_WAIT, PLAYER_ANIM_FLAG_LOOP, FX32_ONE, 0);
                    player->ShowMessage2(*this, (s16)msgId, &msgPos, 0, 1);
                }
            }
            break;
        }
        break;
    case 1:
        break;
    default:
        SetState(STATE_IDLE);
        break;
    }

    if (gMsgBoxOpen != 0 && msgId == OBJ_TATEFUDA_MSG_TOUCH_HINT) {
        switch (gMsgState) {
        case OBJ_TATEFUDA_MSG_STATE_SCROLL:
            gShowTouchScreenArrows = 1;
            break;
        case OBJ_TATEFUDA_MSG_STATE_CLOSED:
            gShowTouchScreenArrows = 0;
            break;
        }
    }

    if (mFlagSeen != gShowTouchScreenArrows && gShowTouchScreenArrows != 0) {
        Sound_PlayBank2_2D(NCS_SE_SYS_WATCH_LOWER);
    }
    mFlagSeen = gShowTouchScreenArrows;
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

int daObjTatefuda_c::TryStartTalk() {
    unsigned int id = mdCcAc_c.otherOwner;
    if (id == 0)
        return 0;
    if ((mdCcAc_c.hitFlags & DCC_TOUCHED) == 0)
        return 0;
    if (mPoundsLeft == 0)
        return 0;
    daPly_c *other = static_cast<daPly_c *>(dActor_c::FindWithID(id));
    if (other == 0 || !IsPlayerActor(other))
        return 0;
    int ang = Vec3_HorzAngle(&mPos, &other->mPos);
    if (AngleDiff(ang, mAngle.y) > DEG(90))
        return 0;
    mTalkingPlayer = other;
    if (other->StartTalk(*this, false) == 0)
        return 0;
    SetState(STATE_TALK);
    return 1;
}

void daObjTatefuda_c::CheckGrabOrBreak() {
    daPly_c *other;
    unsigned int id = mdCcAc_c.otherOwner;
    if (id == 0)
        return;
    other = static_cast<daPly_c *>(dActor_c::FindWithID(id));
    if (other == 0)
        return;
    {
        if (!IsPlayerActor(other))
            return;
    }
    if ((mdCcAc_c.hitFlags & DCC_FIRE) != 0) {
        mBreakTimer = OBJ_TATEFUDA_CHECK_GRAB_OR_BREAK_BREAK_TIMER_FRAMES;
        return;
    }
    {
        int ang = Vec3_HorzAngle(&mPos, &other->mPos);
        if (other->param1 != PLAYER_CHAR_WARIO)
            return;
        if (AngleDiff(ang, mAngle.y) <= DEG(90))
            return;
    }
    if ((mdCcAc_c.hitFlags & DCC_GRAB) == 0)
        return;
    if (other->TryGrab(*this) == 0)
        return;
    mHoldingPlayer = other;
    SetState(STATE_CARRIED);
}

void daObjTatefuda_c::Kill()
{
    Vector3 pos;
    Vector3 dustPos;
    fx32 x = mPos.x;
    fx32 y = mPos.y + FX32_CONST(40);
    fx32 z = mPos.z;
    pos.x = x;
    pos.y = y;
    pos.z = z;
    Particle::System::NewSimple(OBJ_TATEFUDA_PTCL_POUND, pos.x, pos.y, pos.z);
    dustPos.x = pos.x;
    dustPos.y = pos.y;
    dustPos.z = pos.z;
    DisappearPoofDustAt(dustPos);
    Sound::PlayBank3(NCS_SE_SCT_BLOCK_BURST, mCamSpacePos);
    Reset();
}

void daObjTatefuda_c::OnHitByMegaChar(daPly_c &player) {
    player.IncMegaKillCount();
    PlayBank3SoundAtPosition(NCS_SE_SCT_HIT_SMALL, &mCamSpacePos);
    KillByMegaChar(player);
    mAngle.y = mPrevAngle.y;
}

void daObjTatefuda_c::OnGroundPounded(dActor_c &other)
{
    if (mPoundsLeft == 0) return;
    if (mPoundCooldown != 0) return;
    Sound::PlayBank3(NCS_SE_SCT_PILE_HIT, mCamSpacePos);
    if (other.param1 == PLAYER_CHAR_WARIO || ((daPly_c &)other).mIsMega != 0) {
        mPos.y -= (mPoundsLeft * OBJ_TATEFUDA_SINK_PER_POUND) << 12;
        mPoundsLeft = 0;
        UpdateModelPosAndRotY();
        UpdateClsnPosAndRot();
        mRespawnDelay = OBJ_TATEFUDA_ON_GROUND_POUNDED_RESPAWN_DELAY_FRAMES;
    } else {
        mPos.y -= FX32_CONST(45);
        mPoundsLeft -= 1;
        UpdateModelPosAndRotY();
        UpdateClsnPosAndRot();
        mPoundCooldown = OBJ_TATEFUDA_ON_GROUND_POUNDED_POUND_COOLDOWN_FRAMES;
        mRespawnDelay = OBJ_TATEFUDA_ON_GROUND_POUNDED_RESPAWN_DELAY_FRAMES;
    }
}

static inline int IsActorID(dActor_c *actor, int id) {
    return actor->actorID == id;
}

void daObjTatefuda_c::OnAttacked1(dActor_c &other) {
    if (IsActorID(&other, ACTOR_BOMBHEI)) {
        Kill();
    }
}

void daObjTatefuda_c::AttachToHolder() {
    Vector3 v;
    Vector3 lo;
    dExtAnmModel_c *body = (dExtAnmModel_c *)mHoldingPlayer->GetBodyModel();
    Matrix4x3 *bones = body->data.transforms;
    int r4 = 0;

    if (mHoldingPlayer->IsFrontSliding())
        r4 = 1;
    if (mHoldingPlayer->LostGrabbedObject()) {
        if ((unsigned int)(body->currFrame << 4) >> 0x10 < OBJ_TATEFUDA_LOST_FRAME)
            r4 = 1;
    }

    ApproachLinear(mAngle.x, sTatefudaHeldPoseAnglesX[r4], DEG(22.5));

    v.x = 0;
    v.y = 0;
    v.z = 0;
    gScratchMtx = body->mat4x3;
    MTX_Concat43(&bones[OBJ_TATEFUDA_HAND_BONE], &gScratchMtx, &gScratchMtx);
    v.x = gScratchMtx.t.x;
    v.y = gScratchMtx.t.y;
    v.z = gScratchMtx.t.z;

    mPrevAngle.y = mHoldingPlayer->mAngle.y;
    mAngle.y = mPrevAngle.y;

    Matrix4x3_FromTranslation(&gScratchMtx, v.x, v.y, v.z);
    Matrix4x3_ApplyInPlaceToTranslation(&gScratchMtx, 0, FX32_CONST(8.75), 0);
    Matrix4x3_ApplyInPlaceToRotationXYZExt(&gScratchMtx, mAngle.x, mAngle.y, mAngle.z);
    Matrix4x3_ApplyInPlaceToTranslation(&gScratchMtx, 0, -FX32_CONST(8.75), 0);
    Matrix4x3_ApplyInPlaceToTranslation(&gScratchMtx, sTatefudaHeldPoseOffsets[r4].x,
                                        sTatefudaHeldPoseOffsets[r4].y, sTatefudaHeldPoseOffsets[r4].z);

    mPos.x = gScratchMtx.t.x;
    mPos.y = gScratchMtx.t.y;
    mPos.z = gScratchMtx.t.z;
    Vec3_Lsl(&lo, &mPos, OBJ_TATEFUDA_POS_SHIFT);
    mPos.x = lo.x;
    mPos.y = lo.y;
    mPos.z = lo.z;
    mModel.mat4x3 = gScratchMtx;
}

void daObjTatefuda_c::RebuildModelMatrix() {
    struct Vector3 v;
    Vec3_Asr(&v, &mPos, OBJ_TATEFUDA_POS_SHIFT);
    Matrix4x3_FromTranslation(&gScratchMtx, v.x, v.y, v.z);
    Matrix4x3_ApplyInPlaceToTranslation(&gScratchMtx, 0, FX32_CONST(8.75), 0);
    Matrix4x3_ApplyInPlaceToRotationZXYExt(&gScratchMtx, mAngle.x, mAngle.y, mAngle.z);
    Matrix4x3_ApplyInPlaceToTranslation(&gScratchMtx, 0, -FX32_CONST(8.75), 0);
    mModel.mat4x3 = gScratchMtx;
}

void daObjTatefuda_c::UpdateShadowMatrix()
{
    Matrix4x3_FromRotationY(&mShadowMat, mAngle.y);
    mShadowMat.t.x = mPos.x >> 3;
    mShadowMat.t.y = mPos.y >> 3;
    mShadowMat.t.z = mPos.z >> 3;
}

void daObjTatefuda_c::Reset()
{
  mHidden = 1;
  mRespawnDelay = OBJ_TATEFUDA_RESET_RESPAWN_DELAY_FRAMES;
  mBreakTimer = 0;
  mParticleHandle1 = 0;
  mParticleHandle2 = 0;
  mPos.x = mHomePos.x;
  mPos.y = mHomePos.y;
  mPos.z = mHomePos.z;
  mAngle.x = mHomeAngleX;
  mAngle.y = mHomeAngleY;
  mAngle.z = mHomeAngleZ;
  mPoundsLeft = OBJ_TATEFUDA_POUNDS_LEFT;
  UpdateModelPosAndRotY();
  UpdateClsnPosAndRot();
  UpdateShadowMatrix();
  SetState(STATE_IDLE);
  mMegaKnockback = 0;
  mdCcAc_c.Init(this, FX32_CONST(100), FX32_CONST(100), DCC_TOUCH | DCC_PLAYER_INTERACT | DCC_CHAR_MOVEMENT, DCC_GRAB | DCC_FIRE);
  if (mMeshCollider.IsEnabled()) {
      mMeshCollider.Disable();
  }
  mdCcAc_c.Clear();
}

ModelFile SignPost_ModelFile(ASSET_OBJ_TATEFUDA_BMD);
ClsnFile SignPost_ClsnFile(ASSET_OBJ_TATEFUDA_KCL);
Entry sTatefudaStates[5] = {
    { &daObjTatefuda_c::InitIdle,    &daObjTatefuda_c::Idle    },
    { &daObjTatefuda_c::InitTalk,    &daObjTatefuda_c::Talk    },
    { &daObjTatefuda_c::InitCarried, &daObjTatefuda_c::Carried },
    { &daObjTatefuda_c::InitThrown,  &daObjTatefuda_c::Thrown  },
    { &daObjTatefuda_c::InitDropped, &daObjTatefuda_c::Dropped },
};

const short sTatefudaHeldPoseAnglesX[2] = {(short)0x8000, (short)0xc000};

const VecFx32 sTatefudaHeldPoseOffsets[2] = {
    {0x6000, 0xa00, 0x0},
    {0x6000, -0xa000, -0xa000},
};
