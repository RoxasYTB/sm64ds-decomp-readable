#include "game/game_decls.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/particle/particle_engine.h"
#include "nitro/fx/fx_types.h"
#include "game/actors/enemy/spiny.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_player.h"
#include "engine/collision/terrain_query_ground.h"
#include "engine/particle/particle_decls.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "game/actor/spawn_params.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/course_random.h"
#include "nitro/fx/fx_coprocessor.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_ids.h"
#include "game/stage/area_ids.h"

#define TGZ_HURT_DAMAGE 2

#define TGZ_ST_KNOCKED_AWAY_INIT_ACTION_TIMER_FRAMES 45
#define TGZ_INIT_RESOURCES_DESPAWN_TIMER_FRAMES 44

#define TGZ_POS_SHIFT 3

#define TGZ_VULN_FLAGS (DCC_MEGA_CHARACTER | DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_EGG | DCC_YOSHI_TONGUE | DCC_FIRE)

#define TGZ_SHADOW_ALPHA 15
#define TGZ_GROUND_PROBE_HEIGHT FX32_CONST(200)
#define TGZ_TUMBLE_SPEED 0x4e20
#define TGZ_DROP_BOUNCE_PERCENT 60
#define TGZ_KNOCKBACK_BOUNCE_PERCENT 50
#define TGZ_PERCENT 100
#define TGZ_DROWN_DEPTH FX32_CONST(200)
#define TGZ_TURN_RATE 0x64
#define TGZ_WALK_SPEED 0x1b33
#define TGZ_PROFILE_FLAG_10000000 0x10000000

#pragma defer_codegen off

#define STATE_SPIN 0
#define STATE_WALK 1
#define STATE_KNOCKBACK 2
#define STATE_YOSHI_MOUTH 3
#define STATE_SPIT 4
#define STATE_KNOCKED_AWAY 5

#define MFLAG_YOSHI_MOUTH_A 0x20000
#define MFLAG_YOSHI_MOUTH_B 0x40000

#define ACTOR_PLAYER 191

#define TGZ_BCA (gTgzWalkAnimFile.filePtr)

enum daTgz_c_AssetId { ASSET_TOGEZO_WALK_BCA = 0x042b };

AnimFile gTgzWalkAnimFile(ASSET_TOGEZO_WALK_BCA);

typedef daTgz_c::StateFunc TgzState;
typedef daTgz_c::State TgzStateRecord;

TgzStateRecord gTgzStates[6] = {
    {&daTgz_c::St_Spin_Init, &daTgz_c::St_Spin_Main},
    {(TgzState)&daTgz_c::St_Walk_Init, &daTgz_c::St_Walk_Main},
    {&daTgz_c::St_Knockback_Init, &daTgz_c::St_Knockback_Main},
    {&daTgz_c::St_YoshiMouth_Init, &daTgz_c::St_YoshiMouth_Main},
    {&daTgz_c::St_Spit_Init, &daTgz_c::St_Spit_Main},
    {&daTgz_c::St_KnockedAway_Init, &daTgz_c::St_KnockedAway_Main},
};

extern "C" {
extern ModelFile gPaipoModelFile;
extern ModelFile gTogezoModelFile;

extern int gWaterHeight;
extern signed char gCurrentSublevel;
}
int SurfaceInfo_TestFlag0x20(int *p);
void PlayBank3SoundAtPosition(unsigned int id, const Vector3 *pos);

daTgz_c::~daTgz_c()
{
}

int daTgz_c::OnYoshiTryEat()
{
    return YOSHI_EAT_HOLD;
}

int daTgz_c::OnAimedAtWithEgg()
{
    return FX32_CONST(30);
}

int daTgz_c::GetHeightAboveWater() {
    if (this->mWaterY == 0) {
        dBgCh_Gnd rg;
        Vector3 pos;
        {
            int y = this->mPos.y;
            int z = this->mPos.z;
            int y2 = y + FX32_CONST(200);
            int x = this->mPos.x;
            pos.x = x;
            pos.y = y2;
            pos.z = z;
        }
        rg.SetObjAndPos(pos, this);
        rg.StartDetectingWater();
        if (rg.DetectClsn() != 0 && SurfaceInfo_TestFlag0x20((int *)&rg.surface) != 0)
            this->mWaterY = rg.clsnY;
        else
            return 0;
        rg.StopDetectingWater();
    }
    return this->mPos.y - this->mWaterY;
}

int daTgz_c::IsUnderwater() {
    int waterY = this->mWaterY;
    if (waterY == 0)
        return 0;
    return waterY > this->mPos.y;
}

void daTgz_c::UpdateGroundCollision(dBgCh_Actr *clsn) {
    Vector3 pos;
    Vector3 normal;
    Vector3 wallnormal;

    dBgCh_Actr_UpdateDiscreteNoLava_veneer(clsn);
    if (clsn->IsOnGround()) {
        dBgCh_Gnd rc;
        {
            int actorY = this->mPos.y;
            int pz = this->mPos.z;
            int py = actorY + TGZ_GROUND_PROBE_HEIGHT;
            pos.x = this->mPos.x;
            pos.y = py;
            pos.z = pz;
        }
        rc.StartDetectingToxic();
        rc.SetObjAndPos(pos, this);
        if (rc.DetectClsn()) {
            if (CLPS_IsToxic((int *)&rc.surface) != 0 && this->mPos.y < rc.clsnY) {
                this->PoofDust();
                PlayBank3SoundAtPosition(NCS_SE_SCT_ENEMYDOWN, &this->mCamSpacePos);
                this->MarkForDestruction();
                return;
            }
            {
                dBgPi *fr = clsn->GetFloorResult();
                fr->surface.CopyNormalTo(normal);
            }
            if (normal.y != 0) {
                this->mSpeed.y =
                    -(FX_Div(FX_MUL(normal.x, this->mSpeed.x) + FX_MUL(normal.z, this->mSpeed.z),
                             normal.y) +
                      FX32_CONST(8));
            }
            this->mAngle.x = this->GetPitchAlongHeading(&normal, this->mAngle.y);
            this->mAngle.z = this->GetPitchAlongHeading(&normal, (this->mAngle.y - DEG(90)));
        }
    }
    if (clsn->IsOnWall()) {
        dBgPi *wr = clsn->GetWallResult();
        wr->surface.CopyNormalTo(wallnormal);
    }
}

void daTgz_c::HandlePlayerCollision() {
    daPly_c *player;
    int b;

    if (this->FindEgg(this->mdCcAc_c) != 0) {
        Vector3 v;
        v.x = this->mPos.x;
        v.y = this->mPos.y;
        v.z = this->mPos.z;
        this->SpawnCoins(v, 1, FX32_CONST(2), 0);
        this->PoofDust();
        PlayBank3SoundAtPosition(NCS_SE_SCT_ENEMYDOWN, &this->mCamSpacePos);
        this->MarkForDestruction();
        return;
    }

    {
        unsigned int id = this->mdCcAc_c.otherOwner;
        if (id == 0)
            return;
        player = (daPly_c *)dActor_c::FindWithID(id);
    }
    if (player == 0)
        return;

    b = (player->actorID == ACTOR_PLAYER);
    if (b == 0)
        return;

    b = ((this->mFlags & MFLAG_YOSHI_MOUTH_A) != 0);
    if (b != 0) {
        this->SetState(STATE_YOSHI_MOUTH);
        return;
    }

    if ((this->mdCcAc_c.hitFlags & (DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_FIRE)) || player->IsOnShell() != 0 || player->mIsMetal != 0) {
        if (this->mState != STATE_WALK)
            return;
        Sound::PlayBank0(NCS_SE_PT_ENEMY_HIT, this->mCamSpacePos);
        this->mChasePlayer = player;
        this->SetState(STATE_KNOCKBACK);
        return;
    }

    if (this->mdCcAc_c.hitFlags & DCC_MEGA_CHARACTER) {
        this->mPrevAngle.y = Vec3_HorzAngle(&player->mPos, &this->mPos);
        player->IncMegaKillCount();
        this->SetState(STATE_KNOCKED_AWAY);
        return;
    }

    if (this->mState == STATE_SPIT)
        return;

    {
        Vector3 v;
        v.x = this->mPos.x;
        v.y = this->mPos.y;
        v.z = this->mPos.z;
        player->Hurt(v, TGZ_HURT_DAMAGE, FX32_CONST(12), 1, 0, 1);
    }
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

static inline int IsBeingEaten(dActor_c *actor) {
    return (actor->mFlags & MFLAG_YOSHI_MOUTH_A) != 0;
}

void daTgz_c::HandlePlayerCollisionSpinning() {
    unsigned int id = this->mdCcAc_c.otherOwner;
    if (id == 0)
        return;
    daPly_c *player = (daPly_c *)dActor_c::FindWithID(id);
    if (player == 0)
        return;
    if (!IsPlayerActor(player))
        return;
    if (IsBeingEaten(this)) {
        this->SetState(STATE_YOSHI_MOUTH);
        return;
    }
    int flags = this->mdCcAc_c.hitFlags;
    if ((flags & DCC_MEGA_CHARACTER) != 0) {
        this->mPrevAngle.y = Vec3_HorzAngle(&player->mPos, &this->mPos);
        this->mAngle.y = this->mPrevAngle.y + DEG(180);
        player->IncMegaKillCount();
        this->SetState(STATE_KNOCKED_AWAY);
        return;
    }
    if ((flags & DCC_FIRE) != 0)
        return;
    Vector3 v;
    v.x = this->mPos.x;
    v.y = this->mPos.y;
    v.z = this->mPos.z;
    player->Hurt(v, TGZ_HURT_DAMAGE, FX32_CONST(12), 1, 0, 1);
}

void daTgz_c::UpdateTumbleMatrix() {
    int v[3];
    Vec3_Asr(reinterpret_cast<Vector3 *>(v), &this->mPos, TGZ_POS_SHIFT);
    Matrix4x3_FromTranslation(&gScratchMtx, v[0], v[1], v[2]);
    int aimHeight = this->OnAimedAtWithEgg();
    Matrix4x3_ApplyInPlaceToTranslation(&gScratchMtx, 0, aimHeight >> 3, 0);
    Matrix4x3_ApplyInPlaceToRotationZXYExt(&gScratchMtx, this->mAngle.x, this->mAngle.y,
                                           this->mAngle.z);
    int aimHeightAgain = this->OnAimedAtWithEgg();
    Matrix4x3_ApplyInPlaceToTranslation(&gScratchMtx, 0, (-aimHeightAgain) >> 3, 0);
    this->mAnmModel.mat4x3 = gScratchMtx;
}

void daTgz_c::UpdateModelMatrix() {
    int v = this->mState;
    int b = 1;
    Matrix4x3 *m;
    if (v != 0)
        b = (v == STATE_SPIT);
    if (b)
        m = &this->mModel.mat4x3;
    else
        m = &this->mAnmModel.mat4x3;
    Matrix4x3_FromRotationZXYExt(m, this->mAngle.x, this->mAngle.y, this->mAngle.z);
    m->t.x = this->mPos.x >> 3;
    m->t.y = this->mPos.y >> 3;
    m->t.z = this->mPos.z >> 3;
}

static inline int IsInYoshiMouth(dActor_c *actor) {
    return (actor->mFlags & MFLAG_YOSHI_MOUTH_B) != 0;
}

void daTgz_c::UpdateMatrixAndShadow() {
    if (IsInYoshiMouth(this))
        return;
    if (this->mState == STATE_KNOCKED_AWAY)
        this->UpdateTumbleMatrix();
    else
        this->UpdateModelMatrix();
    this->mShadowMatrix.t.x = this->mPos.x >> 3;
    this->mShadowMatrix.t.y = this->mPos.y >> 3;
    this->mShadowMatrix.t.z = this->mPos.z >> 3;
    this->DropShadowRadHeight(this->mShadowModel, this->mShadowMatrix, FX32_CONST(80), FX32_CONST(800), TGZ_SHADOW_ALPHA);
}

int daTgz_c::St_KnockedAway_Main() {
    mAngle.x = mAngle.x - DEG(22.5);
    mAnmModel.dExtFrameCtrl_c::Advance();
    UpdatePos(&mdCcAc_c);

    if (mHorzSpeed >= mWithMeshClsn.mRadius || mSpeed.y >= mWithMeshClsn.mRadius)
        dBgCh_Actr_UpdateContinuous_Veneer(&mWithMeshClsn);
    else
        dBgCh_Actr_UpdateDiscreteNoLava_veneer(&mWithMeshClsn);

    if (mWithMeshClsn.JustHitGround() || DecIfAbove0_Byte(&mActionTimer) == 0) {
        Vector3 v;
        v.x = mPos.x;
        v.y = mPos.y;
        v.z = mPos.z;
        SpawnCoins(v, 1, FX32_CONST(2), 0);
        PoofDust();
        PlayBank3SoundAtPosition(NCS_SE_SCT_ENEMYDOWN, &mCamSpacePos);
        MarkForDestruction();
    }
    return 1;
}

int daTgz_c::St_KnockedAway_Init() {
    Sound::PlayBank0(NCS_SE_PT_HIT_S, mCamSpacePos);
    mHorzSpeed = FX32_CONST(10);
    mSpeed.y = FX32_CONST(40);
    mAngle.x = 0;
    mAngle.z = 0;
    mActionTimer = TGZ_ST_KNOCKED_AWAY_INIT_ACTION_TIMER_FRAMES;
    mAnmModel.SetAnim((BCA_File *)TGZ_BCA, ANIM_LOOP, FX32_ONE, 0);
    mAnmModel.speed = FX32_CONST(4);
    int aimHeight = OnAimedAtWithEgg();
    Particle::System::NewSimple(kPtclKnockAwayA, mPos.x, mPos.y + aimHeight, mPos.z);
    int aimHeightAgain = OnAimedAtWithEgg();
    Particle::System::NewSimple(kPtclKnockAwayB, mPos.x, mPos.y + aimHeightAgain, mPos.z);
    mState = STATE_KNOCKED_AWAY;
    return 1;
}

int daTgz_c::St_Spit_Main() {
    Vector3 vec;
    int x, y, z;
    int d;

    mAngle.x = mAngle.x + TGZ_TUMBLE_SPEED;

    if (mHorzSpeed >= mWithMeshClsn.mRadius || mSpeed.y >= mWithMeshClsn.mRadius)
        dBgCh_Actr_UpdateContinuous_Veneer(&mWithMeshClsn);
    else
        dBgCh_Actr_UpdateDiscreteNoLava_veneer(&mWithMeshClsn);

    if (mWithMeshClsn.JustHitGround()) {
        mSpeed.y = mSpeed.y * -TGZ_DROP_BOUNCE_PERCENT / TGZ_PERCENT;
        if (mSpeed.y > FX32_CONST(8)) {
            x = mPos.x;
            y = mPos.y + FX32_CONST(40);
            z = mPos.z;
            vec.x = x;
            vec.y = y;
            vec.z = z;
            Particle::System::NewSimple(kPtclLandingDust, vec.x, vec.y, vec.z);
            PlayBank3SoundAt(NCS_SE_SCT_TGZ_BOUND, &mCamSpacePos);
        } else {
            mSpeed.y = 0;
            mAngle.x = 0;
            mWithMeshClsn.ClearLimMovFlag();
            this->SetState(STATE_WALK);
        }
    }

    d = mWaterY ? mPos.y - mWaterY : 0;
    if (d < -FX32_CONST(200)) {
        PoofDust();
        PlayBank3SoundAtPosition(NCS_SE_SCT_DISAPPEAR, &mCamSpacePos);
        MarkForDestruction();
    }

    UpdatePos(&mdCcAc_c);
    this->HandlePlayerCollision();
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    return 1;
}

int daTgz_c::St_Spit_Init() {
    dActor_c *carrier;
    s16 sinv;
    s16 cosv;
    s16 carrierYaw;
    Vector3 v;
    int one;

    mFlags &= ~ACTOR_FLAG_SPAT_OUT;
    mHorzSpeed = FX32_CONST(10);
    mSpeed.y = 0;

    carrier = mEatingPlayer;
    carrierYaw = carrier->mAngle.y;
    mAngle.x = 0;
    mAngle.y = carrierYaw;
    mAngle.z = 0;

    mPrevAngle.y = mAngle.y;

    carrier = mEatingPlayer;
    one = 1;
    int *src = &carrier->mPos.x;
    mPos.x = src[0];
    mPos.y = src[1];
    mPos.z = src[2];

    sinv = FX_SinIdx((u16)mAngle.y >> 4);
    mPos.x = mPos.x + FX_MUL(sinv, FX32_CONST(60));
    mPos.y = mPos.y + FX32_CONST(133);
    cosv = FX_CosIdx((u16)mAngle.y >> 4);
    mPos.z = mPos.z + FX_MUL(cosv, FX32_CONST(60));

    carrier = mEatingPlayer;
    {
        int ty = carrier->mPos.y;
        int tz = carrier->mPos.z;
        int ty2 = ty + FX32_CONST(80);
        int tx = carrier->mPos.x;
        v.x = tx;
        v.y = ty2;
        v.z = tz;
    }

    DetectRaycastClsn(v, mPos, one);

    mEatingPlayer = 0;
    mWithMeshClsn.SetLimMovFlag();

    mState = STATE_SPIT;
    return 1;
}

static inline int IsFlagSet(dActor_c *actor, u32 bit) {
    return (actor->mFlags & bit) != 0;
}

int daTgz_c::St_YoshiMouth_Main() {
    if (IsInYoshiMouth(this)) {
        dActor_c *carrier = mEatingPlayer;

        int *src = &carrier->mPos.x;
        mPos.x = src[0];
        mPos.y = src[1];
        mPos.z = src[2];
    }
    if (IsFlagSet(this, ACTOR_FLAG_SPAT_OUT))
        this->SetState(STATE_SPIT);
    else if (!IsBeingEaten(this) && !IsInYoshiMouth(this)) {
        mEatingPlayer = 0;
        this->SetState(STATE_WALK);
    }
    return 1;
}

int daTgz_c::St_YoshiMouth_Init() {
    mHorzSpeed = 0;
    mdCcAc_c.Clear();
    mState = STATE_YOSHI_MOUTH;
    return 1;
}

int daTgz_c::St_Knockback_Main() {
    int v;

    dBgCh_Actr_UpdateDiscreteNoLava_veneer(&mWithMeshClsn);
    if (mWithMeshClsn.JustHitGround() != 0)
        mSpeed.y = mSpeed.y * -TGZ_KNOCKBACK_BOUNCE_PERCENT / TGZ_PERCENT;
    else if (mWithMeshClsn.IsOnGround() != 0) {
        mSpeed.y = 0;
        mWithMeshClsn.ClearLimMovFlag();
        mChasePlayer = 0;
        mPrevAngle.y = mAngle.y;
        this->SetState(STATE_WALK);
    }

    if (mWaterY != 0)
        v = mPos.y - mWaterY;
    else
        v = 0;

    if (v < -TGZ_DROWN_DEPTH) {
        PoofDust();
        PlayBank3SoundAtPosition(NCS_SE_SCT_DISAPPEAR, &mCamSpacePos);
        MarkForDestruction();
    }

    mAnmModel.dExtFrameCtrl_c::Advance();
    UpdatePos(&mdCcAc_c);
    this->HandlePlayerCollision();
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    return 1;
}

int daTgz_c::St_Knockback_Init() {
    mHorzSpeed = FX32_CONST(5);
    mSpeed.y = FX32_CONST(13);
    short ang = Vec3_HorzAngle(&mChasePlayer->mPos, &mPos);
    mPrevAngle.y = ang;
    mWithMeshClsn.SetLimMovFlag();
    mState = STATE_KNOCKBACK;
    return 1;
}

int daTgz_c::St_Walk_Main() {
    int d;
    ApproachLinear(mAngle.y, mTurnTarget, TGZ_TURN_RATE);
    mPrevAngle.y = mAngle.y;
    mAnmModel.dExtFrameCtrl_c::Advance();
    this->HandlePlayerCollision();
    if (mWaterY)
        d = mPos.y - mWaterY;
    else
        d = 0;
    if (d < -FX32_CONST(200)) {
        PoofDust();
        PlayBank3SoundAtPosition(NCS_SE_SCT_DISAPPEAR, &mCamSpacePos);
        MarkForDestruction();
    }
    UpdatePos(&mdCcAc_c);
    this->UpdateGroundCollision(&mWithMeshClsn);
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    if (DecIfAbove0_Byte(&mActionTimer) == 0)
        this->SetState(STATE_WALK);
    return 1;
}

void daTgz_c::St_Walk_Init() {
    mVertAccel = -FX32_CONST(2);
    mTerminalVelocity = -FX32_CONST(60);
    mAnmModel.SetAnim((BCA_File *)TGZ_BCA, ANIM_LOOP, FX32_ONE, 0);
    mAnmModel.speed = FX32_ONE;
    mWithMeshClsn.SetHeight(FX32_CONST(40));
    mHorzSpeed = TGZ_WALK_SPEED;
    mTurnTarget = RandomIntInternal(&gActorRng.value);
    mActionTimer = RandomIntInternal(&gActorRng.value);
    mState = STATE_WALK;
}

int daTgz_c::St_Spin_Main() {
    int underwater;
    int d;
    int x, y, z;
    Vector3 vec;

    mAngle.x = mAngle.x + TGZ_TUMBLE_SPEED;
    UpdatePos(&mdCcAc_c);
    this->HandlePlayerCollisionSpinning();
    mWithMeshClsn.SetLimMovFlag();
    dBgCh_Actr_UpdateContinuous_Veneer(&mWithMeshClsn);

    underwater = this->IsUnderwater();
    if (underwater) {
        if (mInWater == 0) {
            PlayBank3SoundAtPosition(NCS_SE_SCT_DIVE, &mCamSpacePos);
            Particle::System::NewBigSplash(mPos.x, gWaterHeight, mPos.z);
            mRippleId =
                Particle::System::New(mRippleId, kPtclRipple, mPos.x, gWaterHeight, mPos.z, 0, 0);
        }
        mVertAccel = -FX32_CONST(0.25);
        mTerminalVelocity = -FX32_CONST(5);
        mHorzSpeed = FX32_CONST(2);
    } else {
        mVertAccel = -FX32_CONST(2);
        mTerminalVelocity = -FX32_CONST(60);
        mHorzSpeed = FX32_CONST(4);
    }
    mInWater = underwater;

    if (mWithMeshClsn.JustHitGround()) {
        mSpeed.y = (mSpeed.y * -TGZ_DROP_BOUNCE_PERCENT) / TGZ_PERCENT;
        d = mWaterY ? mPos.y - mWaterY : 0;
        if (d < -FX32_CONST(200)) {
            PoofDust();
            PlayBank3SoundAtPosition(NCS_SE_SCT_DISAPPEAR, &mCamSpacePos);
            MarkForDestruction();
        } else if (mSpeed.y < FX32_CONST(10)) {
            mSpeed.y = 0;
            mAngle.x = mPrevAngle.x;
            mAngle.y = mPrevAngle.y;
            mAngle.z = mPrevAngle.z;
            mWithMeshClsn.ClearLimMovFlag();
            mFlags |= TGZ_PROFILE_FLAG_10000000;
            this->SetState(STATE_WALK);
        } else {
            x = mPos.x;
            y = mPos.y + FX32_CONST(40);
            z = mPos.z;
            vec.x = x;
            vec.y = y;
            vec.z = z;
            Particle::System::NewSimple(kPtclLandingDust, vec.x, vec.y, vec.z);
            PlayBank3SoundAt(NCS_SE_SCT_TGZ_BOUND, &mCamSpacePos);
        }
    }

    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    return 1;
}

int daTgz_c::St_Spin_Init() {
    mVertAccel = -FX32_CONST(2);
    mTerminalVelocity = -FX32_CONST(60);
    mHorzSpeed = FX32_CONST(4);
    mSpeed.y = FX32_CONST(25);
    mWithMeshClsn.SetLimMovFlag();
    mState = STATE_SPIN;
    return 1;
}

void daTgz_c::CallStateUpdate() {
    TgzState *p = &this->mStateDesc->update;
    (this->**p)();
}

void daTgz_c::CallStateEnter() {
    TgzState *p = &this->mStateDesc->enter;
    (this->**p)();
}

void daTgz_c::SetState(int i) {
    this->mStateDesc = &gTgzStates[i];
    this->CallStateEnter();
}

int daTgz_c::CleanupResources()
{
    gPaipoModelFile.Release();
    gTogezoModelFile.Release();
    gTgzWalkAnimFile.Release();
    return 1;
}

void daTgz_c::OnPendingDestroy()
{
}

int daTgz_c::Render()
{
    if (IsInYoshiMouth(this))
        return 1;
    int s = mState;
    if (s == STATE_SPIN || s == STATE_SPIT)
        mModel.Render(0);
    else
        mAnmModel.Render(0);
    return 1;
}

int daTgz_c::Behavior()
{
    if ((mState != STATE_WALK || mWithMeshClsn.IsOnGround()) && mState != STATE_SPIT && mState != STATE_KNOCKED_AWAY &&
        IsTooFarAwayFromPlayer(FX32_CONST(1500))) {
        if (DecIfAbove0_Byte(&mDespawnTimer) == 0) {
            MarkForDestruction();
            return 1;
        }
    } else {
        this->GetHeightAboveWater();
        this->CallStateUpdate();
        MakeVanishLuigiWork(mdCcAc_c);
        this->UpdateMatrixAndShadow();
        if (gCurrentSublevel == SUBLEVEL_RAINBOW_CRUISE && mPos.y <= -FX32_CONST(5632)) {
            PoofDust();
            PlayBank3SoundAtPosition(NCS_SE_SCT_ENEMYDOWN, &mCamSpacePos);
            MarkForDestruction();
        }
    }
    return 1;
}

int daTgz_c::InitResources()
{
    BMD_File *bmd;
    bmd = dExtSimpleModel_c::LoadFile(gPaipoModelFile);
    mModel.SetFile(bmd, 1, -1);
    bmd = dExtSimpleModel_c::LoadFile(gTogezoModelFile);
    mAnmModel.SetFile(bmd, 1, -1);
    dExtFrameCtrl_c::LoadFile(gTgzWalkAnimFile);
    mAnmModel.SetAnim((BCA_File *)TGZ_BCA, ANIM_LOOP, FX32_ONE, 0);
    if (!mShadowModel.InitCylinder())
        return 0;
    mdCcAc_c.Init(this, FX32_CONST(45), FX32_CONST(60), DCC_ENEMY, TGZ_VULN_FLAGS);
    mWithMeshClsn.Init(this, FX32_CONST(45.0), 0, &mPrevAngle, &mAngle);
    mScale.x = FX32_ONE;
    mScale.y = FX32_ONE;
    mScale.z = FX32_ONE;
    mDespawnTimer = TGZ_INIT_RESOURCES_DESPAWN_TIMER_FRAMES;
    this->SetState(STATE_SPIN);
    mShadowMatrix = IDENTITY_MATRIX4X3;
    this->UpdateMatrixAndShadow();
    return 1;
}

void daTgz_c::OnTurnIntoEgg(daPly_c &player) {
    if (player.IsCollectingCap())
        GivePlayerCoins(player, 1, 0);
    else
        player.RegisterEggCoinCount(1, 0, 0);
    MarkForDestruction();
}

daTgz_c *daTgz_c_classInit() {
    return new daTgz_c;
}

SpawnInfo<daTgz_c> g_profile_TOGEZO = {
    daTgz_c_classInit,
    0x0104,
    0x0076,
    0x10000002,
    0,
    0x3c000,
    0x01000000,
    0x007d0000
};
