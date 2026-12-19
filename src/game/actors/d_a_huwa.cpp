//cpp
/* daHuwa_c, the Spindrift (HUWAHUWA). ov081, thirteen functions.
 *
 * #pragma defer_codegen off emits .text in source order. One out-of-line
 * destructor is the key function, so this TU emits _ZTV/_ZTI/_ZTS and a D2
 * the cartridge has no home for (manifest: deadstrip).
 *
 * The registry factory daHuwa_c_classInit (daHuwa_c_classInit) abuts the run and is
 * written last; g_profile_HUWAHUWA stays in another file. The two file
 * handles are constructed by __sinit_ov081_021280e8 (file ids 813 and
 * 814); this TU only loads and releases them.
 *
 * Notes (measured spellings that do not match):
 * - The 0/1 the ROM materializes in HandleCylinderHit, UpdateModelTransform
 *   and Render comes from the int-returning IsPlayerActor / IsInYoshiMouth
 *   inlines. A direct `!=` or bit test is 16 / 12 / 12 bytes short.
 * - Behavior copying player->mPos.x/.y/.z instead of int* at player+0x5c: 0x264 -> 0x260
 *   (-4).
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum daHuwa_c_AssetId { ASSET_HUWAHUWA_MODEL_BMD = 0x032d, ASSET_HUWAHUWA_MOVE_BCA = 0x032e };

#pragma defer_codegen off

#define HUWA_COIN_COUNT 3
#define HUWA_POS_SHIFT 3
#define HUWA_SHADOW_ALPHA 15
#define HUWA_KILL_MODE 3 /* last argument of UpdateKillByInvincibleChar */
#define HUWA_KILL_WITH_COINS 2 /* its result that makes her drop coins */
#define HUWA_TURN_STEP 0x200
#define HUWA_CLIFF_ARG 0x2888 /* IsGoingOffCliff's fourth argument */
#define HUWA_HIT_FLAGS 0xa6efe0

#include "common.h"
#include "decl_Enemy.h"
#include "daHuwa_c.h"
#include "daPly_c.h"
#include "SharedFilePtr.h"
#include "Sound.h"
#include "math/Approach.h"
#include "math/MtxStack.h"
#include "Particle__System.h"
#include "ParticleIds.h"
#include "math/CalcLib.h"
#include "sound_data.h"

/* dExtSimpleModel_c file (sinit id 813) and animation (sinit id 814). */
extern ModelFile gHuwahuwaModelModelFile;
extern AnimFile gHuwahuwaMoveAnimationFile;

/* dCc_c hitFlags bits this actor tests. 0x10 / 0x2000 / 0x4000 / 0x40000 /
 * 0x400000 are the names in dCc_c.h. 0x20000 is not in that table; this
 * function ORs it with the egg and explosion bits. 0x26fe0 is the attack
 * mask below the bounce check: spin, punch, kick, 0x100, slide, dive,
 * 0x800, egg, explosion and 0x20000. */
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

/* int-returning predicates: they are what make the ROM materialize 0/1
 * before testing it. A direct test of the bit or the ID does not. */
static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == kPlayerActorId;
}

static inline int IsInYoshiMouth(dActor_c *actor) {
    return (actor->mFlags & kFlagYoshiMouth) != 0;
}

daHuwa_c::~daHuwa_c() {}

/* Vtable slot 29. 0x3c000 is 60.0; KillByInvincibleChar receives it and
 * does not read it. */
s32 daHuwa_c::OnAimedAtWithEgg() {
    return FX32_CONST(60);
}

/* Poof, three coins, bone-1 particle, sound 0xd5, then the death table.
 * PlayBank3SoundAt is Sound::Play(bank 3, id, pos). */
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

/* Cylinder hits. Slot 29 is OnAimedAtWithEgg; called through dActor_c so it
 * stays a virtual call. IsSpinning is daPly_c::IsState of the state
 * SpinBounce enters. */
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
    player->Hurt(pos, 2, FX32_CONST(12), 1, 0, 1); /* second argument: hurt strength, above 1 plays the damage voice */
}

/* Yaw the model, plant its translation at pos>>3, then the drop shadow.
 * In Yoshi's mouth (mFlags 0x40000) neither the shadow nor Render runs. */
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

/* The two file-scope resource handles, in retail initializer order: the
   model file, then the animation file. */
ModelFile gHuwahuwaModelModelFile(ASSET_HUWAHUWA_MODEL_BMD);
AnimFile gHuwahuwaMoveAnimationFile(ASSET_HUWAHUWA_MOVE_BCA);
