enum daHuwa_c_AssetId { ASSET_HUWAHUWA_MODEL_BMD = 0x032d, ASSET_HUWAHUWA_MOVE_BCA = 0x032e };

#pragma defer_codegen off

#define HUWA_COIN_COUNT 3
#define HUWA_POS_SHIFT 3
#define HUWA_SHADOW_ALPHA 15
#define HUWA_KILL_MODE 3
#define HUWA_KILL_WITH_COINS 2
#define HUWA_TURN_STEP 0x200
#define HUWA_CLIFF_ARG 0x2888
#define HUWA_HIT_FLAGS 0xa6efe0

#include "game/game_common.h"
#include "game/actor/enemy_decls.h"
#include "game/actors/enemy/spindrift.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_player.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/matrix_stack.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"

extern ModelFile gHuwahuwaModelModelFile;
extern AnimFile gHuwahuwaMoveAnimationFile;

enum {
    kHitMega = 0x10,
    kHitEggOrBlast = 0x26000,
    kHitFire = 0x40000,
    kHitAttack = 0x26fe0,
    kHitPlayer = 0x400000,
    kFlagYoshiMouth = 0x40000,
    kPlayerActorId = 0xbf,
    kStateChase = 0,
    kStateRecoil = 1,
    kRecoilFrames = 20
};

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == kPlayerActorId;
}

static inline int IsInYoshiMouth(dActor_c *actor) {
    return (actor->mFlags & kFlagYoshiMouth) != 0;
}

daHuwa_c::~daHuwa_c() {}

s32 daHuwa_c::OnAimedAtWithEgg() {
    return FX32_CONST(60);
}

void daHuwa_c::KillWithCoins() {
    Vector3 dust;
    Vector3 dustCopy;
    Vector3 coins;

    dust.x = mPos.x;
    dust.y = mPos.y;
    dust.z = mPos.z;
    dust.y += mdCcAc_c.height - FX32_CONST(80);
    dustCopy = dust;
    PoofDustAt(dustCopy);

    coins.x = mPos.x;
    coins.y = mPos.y;
    coins.z = mPos.z;
    SpawnCoins(coins, HUWA_COIN_COUNT, FX32_CONST(10), 0);

    Matrix4x3_FromTranslation(&gScratchMtx, mPos.x, mPos.y, mPos.z);
    MTX_Concat43(&mAnmModel.data.transforms[1], &gScratchMtx, &gScratchMtx);

    dust.x = gScratchMtx.t.x;
    dust.y = gScratchMtx.t.y;
    dust.z = gScratchMtx.t.z;
    VEC_Subtract(&dust, &mPos, &dust);
    Vec3_LslInPlace(&dust, HUWA_POS_SHIFT);
    VEC_Add(&dust, &mPos, &dust);

    Particle::System::NewSimple(kPtclHuwahuwaDefeat, dust.x, dust.y, dust.z);
    PlayBank3SoundAt(NCS_SE_SCT_CHO_DOWN, &mCamSpacePos);
    KillAndTrackInDeathTable();
}

void daHuwa_c::HandleCylinderHit() {
    dActor_c *other;
    unsigned int id;
    int flags;
    daPly_c *player;
    Vector3_16 knock;
    Vector3 pos;

    id = mdCcAc_c.otherOwner;
    if (id == 0)
        return;
    other = dActor_c::FindWithID(id);
    if (other == 0)
        return;

    flags = mdCcAc_c.hitFlags;
    if ((flags & kHitMega) != 0) {
        int height;
        knock.x = DEG(-45);
        knock.y = 0;
        knock.z = 0;
        height = OnAimedAtWithEgg();
        KillByInvincibleChar(knock, *(daPly_c *)other, height);
        return;
    }

    if ((flags & kHitEggOrBlast) != 0) {
        KillWithCoins();
        return;
    }

    if (!IsPlayerActor(other))
        return;

    player = (daPly_c *)other;
    if (player->mIsMetal != 0 || player->IsOnShell() != 0 || (mdCcAc_c.hitFlags & kHitFire) != 0) {
        KillWithCoins();
        return;
    }

    if ((mdCcAc_c.hitFlags & kHitAttack) != 0) {
        if ((player)->IsSpinning() == 0) {
            KillWithCoins();
            return;
        }
    }

    if (JumpedOnByPlayer(mdCcAc_c, *player) != 0) {
        player->SpinBounce(FX32_CONST(40));
        KillWithCoins();
        return;
    }

    if (player->mIsVanish != 0)
        return;
    if ((mdCcAc_c.hitFlags & kHitPlayer) == 0)
        return;

    {
        unsigned char recoil = 1;
        int speed;
        mState = recoil;
        speed = FX32_CONST(10);
        mStateTimer = 0;
        mHorzSpeed = -speed;
    }
    mPrevAngle.y = Vec3_HorzAngle(&mPos, &player->mPos);

    pos.x = mPos.x;
    pos.y = mPos.y;
    pos.z = mPos.z;
    player->Hurt(pos, 2, FX32_CONST(12), 1, 0, 1);
}

void daHuwa_c::UpdateModelTransform() {
    Matrix4x3_FromRotationY(&mAnmModel.mat4x3, mAngle.y);
    mAnmModel.mat4x3.t.x = mPos.x >> 3;
    mAnmModel.mat4x3.t.y = mPos.y >> 3;
    mAnmModel.mat4x3.t.z = mPos.z >> 3;
    if (IsInYoshiMouth(this))
        return;
    if (mWithMeshClsn.IsOnGround() != 0) {
        DropShadowRadHeight(mShadowModel, mAnmModel.mat4x3, FX32_CONST(80), FX32_CONST(30), HUWA_SHADOW_ALPHA);
    } else {
        DropShadowRadHeight(mShadowModel, mAnmModel.mat4x3, FX32_CONST(80), FX32_CONST(150), HUWA_SHADOW_ALPHA);
    }
}

int daHuwa_c::CleanupResources() {
    gHuwahuwaModelModelFile.Release();
    gHuwahuwaMoveAnimationFile.Release();
    return 1;
}

int daHuwa_c::Render() {
    if (IsInYoshiMouth(this))
        return 1;
    mAnmModel.Render(0);
    return 1;
}

int daHuwa_c::Behavior() {
    int killed = UpdateKillByInvincibleChar(mWithMeshClsn, mAnmModel, HUWA_KILL_MODE);
    if (killed != 0) {
        if (killed == HUWA_KILL_WITH_COINS)
            KillWithCoins();
        return 1;
    }

    if (UpdateYoshiEat(mWithMeshClsn) != 0) {
        if (SpawnParticlesIfHitOtherObj(mdCcAc_c) != 0)
            KillWithCoins();
        UpdateModelTransform();
        mdCcAc_c.Clear();
        if (mEatenByYoshi != 0 && mSpitOutTimer == 0)
            mdCcAc_c.Update();
        return 1;
    }

    MakeVanishLuigiWork(mdCcAc_c);
    HandleCylinderHit();

    switch (mState) {
    case kStateChase: {
        daPly_c *player;
        ApproachLinear(mHorzSpeed, FX32_CONST(4), FX32_ONE);
        player = ClosestPlayer();
        if (player != 0) {
            Vector3 *src = &player->mPos;
            Vector3 playerPos;
            playerPos.x = src->x;
            playerPos.y = src->y;
            playerPos.z = src->z;
            if (Vec3_HorzDist(&mHomePos, &playerPos) > FX32_CONST(1000))
                mTargetAngY = Vec3_HorzAngle(&mPos, &mHomePos);
            else if (Vec3_HorzDist(&mPos, &playerPos) > FX32_CONST(300))
                mTargetAngY = Vec3_HorzAngle(&mPos, &playerPos);
        } else {
            mTargetAngY = Vec3_HorzAngle(&mPos, &mHomePos);
        }
        ApproachLinear(mAngle.y, mTargetAngY, HUWA_TURN_STEP);
        mPrevAngle.y = mAngle.y;
        break;
    }
    case kStateRecoil:
        mStateTimer += 1;
        if (mStateTimer >= kRecoilFrames)
            mState = kStateChase;
        break;
    }

    mAnmModel.Advance();
    UpdatePos(0);
    UpdateWMClsn(mWithMeshClsn, 0);

    if (IsGoingOffCliff(mWithMeshClsn, FX32_CONST(60), HUWA_CLIFF_ARG, 1, 1, FX32_CONST(50)) != 0) {
        mPos.x = mPrevPos.x;
        mPos.y = mPrevPos.y;
        mPos.z = mPrevPos.z;
    }
    UpdateModelTransform();
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    return 1;
}

int daHuwa_c::InitResources() {
    BMD_File *modelFile = dExtSimpleModel_c::LoadFile(gHuwahuwaModelModelFile);
    mAnmModel.dExtModel_c::SetFile(modelFile, 1, -1);
    dExtFrameCtrl_c::LoadFile(gHuwahuwaMoveAnimationFile);
    mAnmModel.SetAnim((BCA_File *)gHuwahuwaMoveAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    if (mShadowModel.InitCylinder() == 0)
        return 0;
    mdCcAc_c.Init(this, FX32_CONST(60), FX32_CONST(120), DCC_ENEMY, HUWA_HIT_FLAGS);
    mWithMeshClsn.Init(this, FX32_CONST(60), FX32_CONST(60), 0, 0);
    mWithMeshClsn.StartDetectingWater();
    mHomePos.x = mPos.x;
    mHomePos.y = mPos.y;
    mHomePos.z = mPos.z;
    mState = 0;
    mVertAccel = -FX32_CONST(2);
    mTerminalVelocity = -FX32_CONST(60);
    return 1;
}

void daHuwa_c::OnTurnIntoEgg(daPly_c &player) {
    if (!player.IsCollectingCap())
        player.RegisterEggCoinCount(HUWA_COIN_COUNT, 0, 0);
    else
        GivePlayerCoins(player, HUWA_COIN_COUNT, 0);
    KillAndTrackInDeathTable();
}

s32 daHuwa_c::OnYoshiTryEat() {
    return YOSHI_EAT_HOLD;
}

daHuwa_c *daHuwa_c_classInit() {
    return new daHuwa_c();
}

ModelFile gHuwahuwaModelModelFile(ASSET_HUWAHUWA_MODEL_BMD);
AnimFile gHuwahuwaMoveAnimationFile(ASSET_HUWAHUWA_MOVE_BCA);
