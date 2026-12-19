#include "game/actor/spawn_params.h"
#include "game/game_common.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "game/actors/enemy/flying_book.h"
#include "game/actors/enemy/flying_book_spawner.h"
#include "game/actors/object/mansion_trap_door.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/surface_attributes.h"
#include "engine/collision/hitbox.h"
#include "audio/sound_player.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/course_random.h"
#include "engine/math/calc.h"

#define MFLAG_YOSHI_MOUTH_B 0x40000

namespace cstd {
s16 atan2(s32, s32);
}

enum {
    kPlayerActorId = 0xbf,
    kBookSwitchActorId = 0xd5,
    kBlueCoinActorId = 0x122,
    kShootBookActorId = 0x145,
    kKillerBookActorId = 0x147
};

enum {
    kSfxSwitchPush = 0xb5,
    kSfxImpact = 0xc5,
    kSfxTakeOff = 0x166
};

enum {
    HIT_NONE = 0,
    HIT_ATTACKED = 1,
    HIT_METAL_PLAYER = 2,
    HIT_TOUCHED_PLAYER = -1,
    HIT_STOMPED = -2
};

enum { kFlightSpeed = 0x32000 };

#define BOOK_PARTNER_X_STEP 0x1f4
#define BOOK_PARTNER_X_HALF_STEP 0xfa
#define BOOK_VULN_FLAGS 0x26fe0
#define BOOK_VULN_FLAGS_KILLER 0x2efe0
#define BOOK_SWITCH_RETRACT_FRAMES 10
#define BOOK_TILT_FRAMES 3
#define BOOK_AIM_START 5
#define BOOK_AIM_ROLL_START 9
#define BOOK_AIM_END 19
#define BOOK_AIM_STEP 0x7d0
#define BOOK_RADIUS_SCALE 0x32
#define BOOK_HEIGHT_SCALE 0x64
#define BOOK_PITCH_STEP 0x200
#define BOOK_BLUE_COIN_PARAM 2
#define BOOK_SHADOW_SCALE 0x64
#define BOOK_SHADOW_ALPHA 0xf
#define BOOK_SPIT_OUT_FRAME 5
#define BOOK_GEN_INTERVAL 40

u8 sBookPushOrder[4] = {0, 1, 3, 0};

extern "C" ModelFile gBookModelFile;
extern "C" ModelFile gNomBookModelFile;
extern "C" AnimFile gBookAttackAnimationFile;
extern "C" AnimFile gBookAttackLoopAnimationFile;

#pragma defer_codegen off

daBook_c::~daBook_c() {}

daBookGen_c::~daBookGen_c() {}

void daBook_c::AimAtPlayer() {
    daPly_c *player = ClosestPlayer();
    if (!player)
        return;
    Vector3 *playerPos = &player->mPos;
    Vector3 target;
    target.x = playerPos->x;
    target.y = playerPos->y;
    target.z = playerPos->z;
    Vector3 toPlayer;
    Vec3_Sub(&toPlayer, &target, &mPos);
    mAimYaw = cstd::atan2(toPlayer.x, toPlayer.z);
    mAimPitch = cstd::atan2(toPlayer.y, Vec3_HorzLen(&toPlayer));
    mAimRoll = DEG(90);
}

void daBook_c::SpawnShootBook() {
    int bit = ((unsigned int)RandomIntInternal(&gActorRng.value) >> 16) & 1;
    if (mTouchedPlayer == 0)
        return;
    {
        dActor_c *partner = dActor_c::FindWithID(mLinkedActorID);
        if (partner == 0)
            return;
        {
            struct Vector3 pos;
            struct Vector3_16 rot;
            int *fp = &partner->mPos.x;
            int mul = BOOK_PARTNER_X_STEP * bit;
            int x = fp[0];
            int dx = mul - BOOK_PARTNER_X_HALF_STEP;
            pos.x = x;
            {
                int y = fp[1];
                int nx = x + (dx << 12);
                pos.y = y;
                {
                    int z = fp[2];
                    int ny = y + FX32_CONST(65);
                    pos.z = z;
                    pos.x = nx;
                    pos.y = ny;
                }
            }
            pos.z = mTouchedPlayer->mPos.z;
            rot.y = (short)((bit << 15) + DEG(90));
            rot.x = 0;
            rot.z = 0;
            dActor_c::Spawn(kShootBookActorId, 0, pos, &rot, mAreaId, -1);
        }
    }
}

static inline int IsActorID(dActor_c *actor, int id) {
    return actor->actorID == id;
}

int daBook_c::CheckAttacks() {
    int r = GetHitType();
    if (r == HIT_ATTACKED) {
        Die();
        return 1;
    }
    if (r == HIT_METAL_PLAYER) {
        Vector3 v;
        v.x = mPos.x;
        v.y = mPos.y;
        v.z = mPos.z;
        mTouchedPlayer->Hurt(v, 0, FX32_CONST(12), 1, 0, 1);
        Die();
        return 1;
    }
    if (r == HIT_TOUCHED_PLAYER) {
        if (IsActorID(this, kKillerBookActorId)) {
            Vector3 v;
            v.x = mPos.x;
            v.y = mPos.y;
            v.z = mPos.z;
            mTouchedPlayer->Hurt(v, 2, FX32_CONST(12), 1, 0, 1);
        } else {
            Vector3 v;
            v.x = mPos.x;
            v.y = mPos.y;
            v.z = mPos.z;
            mTouchedPlayer->Hurt(v, 1, FX32_CONST(12), 1, 0, 1);
        }
        mCoinType = ENEMY_COIN_NONE;
        Die();
        return 1;
    }
    if (r != HIT_STOMPED)
        return 0;
    mTouchedPlayer->Bounce(FX32_CONST(40));
    Die();
    return 1;
}

int daBook_c::GetHitType() {
    u32 id;
    daPly_c *found;
    int t;

    id = mdCcAcPos_c.otherOwner;
    if (id == 0)
        return HIT_NONE;
    found = static_cast<daPly_c *>(dActor_c::FindWithID(id));
    if (found == 0)
        return HIT_NONE;

    t = (found->actorID == kPlayerActorId);
    if (t == 0)
        return HIT_NONE;

    if ((mdCcAcPos_c.hitFlags & DCC_YOSHI_TONGUE) != 0)
        return HIT_NONE;

    if (found->mIsVanish != 0) {
        t = (actorID == kShootBookActorId);
        if (t != 0)
            return HIT_NONE;
    }

    mTouchedPlayer = found;

    if ((mdCcAcPos_c.hitFlags & BOOK_VULN_FLAGS) != 0)
        return HIT_ATTACKED;

    if (BumpedUnderneathByPlayer(*found) != 0) {
        Vector3 *p = &found->mSpeed;
        Vector3 v(p->x, 0, p->z);
        found->mSpeed = v;
        mTouchedPlayer = found;
        return HIT_ATTACKED;
    }

    if (JumpedOnByPlayer(mdCcAcPos_c, *found) != 0) {
        mTouchedPlayer = found;
        return HIT_STOMPED;
    }

    if (found->mIsMetal != 0)
        return HIT_METAL_PLAYER;

    if (found->mIsVanish != 0) {
        t = (actorID == kKillerBookActorId);
        if (t != 0)
            return HIT_NONE;
    }
    return HIT_TOUCHED_PLAYER;
}

void daBook_c::UpdateSwitchBook() {
    daTrsTrap_c *partner;

    dActor_c::FindWithID(mLinkedActorID);
    partner = (daTrsTrap_c *)dActor_c::FindWithID(mLinkedActorID);
    if (partner == 0)
        return;

    switch (mState) {
    case STATE_SWITCH_WAIT:
        if ((partner->mBookFlags & BOOKSHELF_FLAG_PLAYER_NEAR) == 0)
            return;
        mState = STATE_SWITCH_RETRACT;
        mStateTimer = 0;
        return;
    case STATE_SWITCH_RETRACT: {
        if (mStateTimer != 0) {
            mStateTimer -= 1;
            return;
        }
        mPos.z -= FX32_CONST(4);
        if (mHomePosZ - mPos.z < FX32_CONST(40))
            return;
        mPos.z = mHomePosZ - FX32_CONST(40);
        mState = STATE_SWITCH_READY;
        mdCcAcPos_c.flags &= ~HIT_ATTACKED;
        return;
    }
    case STATE_SWITCH_READY: {
        if (GetHitType() <= 0)
            return;
        mState = STATE_SWITCH_PUSH;
        mdCcAcPos_c.flags |= HIT_ATTACKED;
        Sound::PlayBank0(kSfxSwitchPush, mCamSpacePos);
        return;
    }
    case STATE_SWITCH_PUSH: {
        mPos.z += FX32_CONST(10);
        if (mPos.z < mHomePosZ)
            return;
        {
            int idx = param1;
            if ((partner->mBookFlags & BOOKSHELF_BOOKS_MASK) != sBookPushOrder[idx])
                SpawnShootBook();
        }
        mTouchedPlayer = 0;
        partner->OnBookSwitch((1u << param1) & 0xff);
        mPos.z = mHomePosZ;
        mState = STATE_SWITCH_DONE;
        return;
    }
    case STATE_SWITCH_DONE: {
        if ((partner->mBookFlags & (1 << param1)) == 0) {
            mState = STATE_SWITCH_RETRACT;
            mStateTimer = BOOK_SWITCH_RETRACT_FRAMES;
            return;
        }
        if (partner->mState == BOOKSHELF_STATE_SLIDE) {
            mPos.x += FX32_CONST(5);
            if (mPos.x < -FX32_CONST(1500))
                return;
            MarkForDestruction();
            return;
        }
        if (partner->mState != BOOKSHELF_STATE_WAIT_CHIME_END)
            return;
        MarkForDestruction();
        return;
    }
    default:
        return;
    }
}

void daBook_c::StateYoshiSkid() {
    mWithMeshClsn.SetRadius(FX32_CONST(100));
    if (mSpitOutTimer != 0) {
        mSpitOutTimer--;
        if (mSpitOutTimer != 0)
            mdCcAcPos_c.flags |= HIT_ATTACKED;
        else
            mdCcAcPos_c.flags &= ~HIT_ATTACKED;
    }
    ApproachLinear(mSpeed.y, 0, FX32_CONST(0.5));
    ApproachLinear(mHorzSpeed, 0, FX32_CONST(0.5));
    if (mSpeed.y == 0 && mHorzSpeed == 0) {
        mWithMeshClsn.SetRadius(FX32_CONST(50));
        mState = mSavedState;
        if (mState == STATE_FLY)
            mState = STATE_WIND_UP;
    }
    UpdatePos(0);
}

void daBook_c::StateSpawned() {
    mCoinType = ENEMY_COIN_NONE;
    mStateTimer++;
    if (mStateTimer >= BOOK_TILT_FRAMES) {
        mState = STATE_FLY;
        mHorzSpeed = kFlightSpeed;
        mdCcAcPos_c.flags &= ~HIT_ATTACKED;
        PlayBank3SoundAt(kSfxTakeOff, &mCamSpacePos);
    }
    ApproachLinear(mHorzSpeed, kFlightSpeed, FX32_ONE);
    UpdatePos(0);
}

void daBook_c::StateFly() {
    if (mUsesAnmModel != 0) {
        mAnmModel.Advance();
    }
    VEC_Add(&mPos, &mSpeed, &mPos);
    if (CheckAttacks() != 0)
        return;
    dBgCh_Actr_UpdateContinuous_Veneer(&mWithMeshClsn);
    if (mWithMeshClsn.IsOnGround() != 0) {
        mCoinType = ENEMY_COIN_NONE;
        Die();
        PlayBank3SoundAt(kSfxImpact, &mCamSpacePos);
        return;
    }
    if (mWithMeshClsn.IsOnWall() == 0)
        return;
    {
        Vector3 normal;
        dBgPi *w = mWithMeshClsn.GetWallResult();
        w->surface.CopyNormalTo(normal);
        short angle = cstd::atan2(normal.x, normal.z);
        if (GetSubtraction(mPrevAngle.y, angle) <= DEG(90))
            return;
    }
    mCoinType = ENEMY_COIN_NONE;
    Die();
    PlayBank3SoundAt(kSfxImpact, &mCamSpacePos);
}

void daBook_c::StateWindUp() {
    if (CheckAttacks())
        return;

    mAnmModel.Advance();

    {
        if (ApproachLinear(mHorzSpeed, FX32_CONST(10), FX32_CONST(0.625)) == 0)
            return;
    }

    if (mAnmModel.Finished()) {
        mAnmModel.SetAnim((BCA_File *)gBookAttackLoopAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
        mState = STATE_FLY;
        mHorzSpeed = 0;
        AimAtPlayer();

        mPrevAngle.x = -mAimPitch;
        mAngle.x = mPrevAngle.x;
        mPrevAngle.y = mAimYaw;
        mAngle.y = mPrevAngle.y;

        {
            s32 r = FX_MUL(FX_CosIdx((u16)mAngle.x >> 4), kFlightSpeed);
            mSpeed.x = FX_MUL(r, FX_SinIdx((u16)mAngle.y >> 4));
            mSpeed.y = FX_MUL(FX_SinIdx((u16)mAngle.x >> 4), -kFlightSpeed);
            mSpeed.z = FX_MUL(r, FX_CosIdx((u16)mAngle.y >> 4));
        }
        return;
    }

    mStateTimer++;
    if (mStateTimer < BOOK_AIM_START)
        return;

    AimAtPlayer();
    ApproachLinear(mAngle.y, mAimYaw, BOOK_AIM_STEP);
    ApproachLinear(mAngle.x, -mAimPitch, BOOK_AIM_STEP);

    if (mStateTimer < BOOK_AIM_ROLL_START)
        return;

    ApproachLinear(mAngle.z, mAimRoll, BOOK_AIM_STEP);

    if (mStateTimer < BOOK_AIM_END)
        return;

    ApproachLinear(mUniformScale, FX32_CONST(1.5), FX32_CONST(0.1));
    mdCcAcPos_c.radius = mUniformScale * BOOK_RADIUS_SCALE;
    mdCcAcPos_c.height = mUniformScale * BOOK_HEIGHT_SCALE;
    mClsnOffset.y = mUniformScale * -BOOK_RADIUS_SCALE;
    {
        s32 v = mUniformScale;
        mScale.x = v;
        mScale.y = v;
        mScale.z = v;
    }
}

void daBook_c::StateTiltBack() {
    int r = CheckAttacks();
    if (r)
        return;
    if (ApproachLinear(mAngle.x, DEG(-45), BOOK_PITCH_STEP)) {
        int s;
        mHorzSpeed = 0;
        s = mAnmModel.SetFile((BMD_File *)gBookModelFile.filePtr, 1, -1);
        if (s == 0)
            return;
        mState = STATE_WIND_UP;
        mAnmModel.SetAnim((BCA_File *)gBookAttackAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
        mUsesAnmModel = 1;
        mStateTimer = 0;
        mPos.y += FX32_CONST(50);
        mClsnOffset.y = -FX32_CONST(25);
    }
    UpdatePos(0);
}

void daBook_c::StateWait() {
    Vector3 v;
    daPly_c *p = ClosestPlayer();
    {
        int *s = &p->mPos.x;
        v.x = s[0];
        v.y = s[1];
        v.z = s[2];
    }
    if (Vec3_Dist(&mPos, &v) >= FX32_CONST(400))
        return;
    {
        short ang = Vec3_HorzAngle(&mPos, &v);
        if (GetSubtraction(mPrevAngle.y, ang) >= DEG(67.5))
            return;
    }
    mState = STATE_TILT_BACK;
    mHorzSpeed = FX32_CONST(5);
    mStateTimer = 0;
    {
        u32 *p234 = &mdCcAcPos_c.flags;
        *p234 = *p234 & ~1;
    }
    PlayBank3SoundAt(kSfxTakeOff, &mCamSpacePos);
}

void daBook_c::UpdateFlyingBook() {
    switch (mState) {
    case STATE_WAIT:
        StateWait();
        break;
    case STATE_TILT_BACK:
        StateTiltBack();
        break;
    case STATE_WIND_UP:
        StateWindUp();
        break;
    case STATE_FLY:
        StateFly();
        break;
    case STATE_SPAWNED:
        StateSpawned();
        break;
    case STATE_YOSHI_SKID:
        StateYoshiSkid();
        break;
    }
}

void daBook_c::Die() {
    if (mCoinType) {
        int param = mAreaId;
        dActor_c::Spawn(kBlueCoinActorId, BOOK_BLUE_COIN_PARAM, mPos, 0, param, -1);
    }
    PoofDust();
    MarkForDestruction();
}

void daBook_c::UpdateModelMatrix() {
    Matrix4x3 *m = (mUsesAnmModel != 0) ? &mAnmModel.mat4x3 : &mModel.mat4x3;
    Matrix4x3_FromRotationZXYExt(m, mAngle.x, mAngle.y, mAngle.z);
    m->t.x = mPos.x >> 3;
    m->t.y = mPos.y >> 3;
    m->t.z = mPos.z >> 3;
    if (!IsActorID(this, kKillerBookActorId))
        return;
    mShadowMat.t.x = mPos.x >> 3;
    mShadowMat.t.y = mHomePosY >> 3;
    mShadowMat.t.z = mPos.z >> 3;
    DropShadowRadHeight(mShadowModel, mShadowMat, mScale.x * BOOK_SHADOW_SCALE, FX32_CONST(300), BOOK_SHADOW_ALPHA);
}

int daBook_c::CleanupResources() {
    gBookModelFile.Release();
    gNomBookModelFile.Release();
    gBookAttackAnimationFile.Release();
    gBookAttackLoopAnimationFile.Release();
    UnloadBlueCoinModel();
    return 1;
}

int daBookGen_c::CleanupResources() {
    gBookModelFile.Release();
    gNomBookModelFile.Release();
    UnloadBlueCoinModel();
    return 1;
}

int daBook_c::Render() {
    bool isHidden = mFlags & MFLAG_YOSHI_MOUTH_B;
    if (isHidden != 0)
        return 1;

    if (mUsesAnmModel != 0)
        mAnmModel.Render(&mScale);
    else
        mModel.Render(&mScale);

    return 1;
}

int daBook_c::Behavior() {
    MakeVanishLuigiWorkByPtr(&mdCcAcPos_c);
    if (UpdateYoshiEat(mWithMeshClsn) != 0) {
        if (mEatenByYoshi != 0 && mSpitOutTimer == BOOK_SPIT_OUT_FRAME) {
            mSavedState = mState;
            mState = STATE_YOSHI_SKID;
            mEatenByYoshi = 0;
            mSpeed.y = 0;
            mHorzSpeed = FX32_CONST(8);
        }
        UpdateModelMatrix();
        return 1;
    }
    switch (mKind) {
    case KIND_FLYING_BOOK:
        UpdateFlyingBook();
        break;
    case KIND_SWITCH_BOOK:
        UpdateSwitchBook();
        break;
    }
    UpdateModelMatrix();
    mdCcAcPos_c.Clear();
    mdCcAcPos_c.SetPosRelativeToActor(mClsnOffset);
    mdCcAcPos_c.Update();
    return 1;
}

int daBookGen_c::Behavior() {
    if (mSpawnTimer > BOOK_GEN_INTERVAL) {
        daPly_c *player = ClosestPlayer();
        if (player != 0) {
            Vector3 target;
            Vector3 *ps = &player->mPos;
            target = *ps;

            if (Vec3_HorzDist(&mPos, &target) < FX32_CONST(600)) {
                short angle = Vec3_HorzAngle(&mPos, &target);
                if (GetSubtraction(mAngle.y, angle) < DEG(45)) {
                    signed char sc = mAreaId;
                    dActor_c::Spawn(kShootBookActorId, 0, mPos, &mPrevAngle, sc, -1);
                    mSpawnTimer = 0;
                }
            }
        }
    } else {
        mSpawnTimer++;
    }
    return 1;
}

int daBook_c::InitResources() {
    dExtSimpleModel_c::LoadFile(gBookModelFile);
    dExtSimpleModel_c::LoadFile(gNomBookModelFile);
    dExtFrameCtrl_c::LoadFile(gBookAttackAnimationFile);
    dExtFrameCtrl_c::LoadFile(gBookAttackLoopAnimationFile);
    LoadBlueCoinModel();

    if (mShadowModel.InitCylinder() == 0)
        return 0;

    mWithMeshClsn.Init(this, FX32_CONST(50), FX32_CONST(50), 0, 0);

    mClsnOffset.x = 0;
    mClsnOffset.y = 0;
    mClsnOffset.z = 0;
    mdCcAcPos_c.Init(this, mClsnOffset, FX32_CONST(25), FX32_CONST(50), HIT_ATTACKED | DCC_ENEMY, 0);

    mLinkedActorID = 0;
    mTouchedPlayer = 0;
    mScale.x = FX32_CONST(0.5);
    mScale.y = FX32_CONST(0.5);
    mScale.z = FX32_CONST(0.5);
    mHomePosX = mPos.x;
    mHomePosY = mPos.y;
    mHomePosZ = mPos.z;

    if (mModel.SetFile((BMD_File *)gNomBookModelFile.filePtr, 1, -1) == 0)
        return 0;

    mShadowMat = IDENTITY_MATRIX4X3;
    mUsesAnmModel = 0;
    mAngle.y += DEG(180);
    mUniformScale = FX32_CONST(0.5);

    if (IsActorID(this, kShootBookActorId)) {
        mKind = KIND_FLYING_BOOK;
        mState = STATE_SPAWNED;
        mCoinType = ENEMY_COIN_NONE;
        mdCcAcPos_c.vulnFlags |= BOOK_VULN_FLAGS;
    } else if (IsActorID(this, kKillerBookActorId)) {
        mKind = KIND_FLYING_BOOK;
        mState = STATE_WAIT;
        mCoinType = ENEMY_COIN_BLUE;
        mdCcAcPos_c.vulnFlags |= BOOK_VULN_FLAGS_KILLER;
    } else if (IsActorID(this, kBookSwitchActorId)) {
        mKind = KIND_SWITCH_BOOK;
        mState = STATE_SWITCH_WAIT;
        mCoinType = ENEMY_COIN_NONE;
        mdCcAcPos_c.flags |= DCC_CHAR_PROJECTILE;
        mdCcAcPos_c.vulnFlags |= DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK;
        mScale.x = FX32_ONE;
        mScale.y = FX32_CONST(0.5);
        mScale.z = FX32_CONST(0.5);
    } else {
        return 0;
    }
    return 1;
}

int daBookGen_c::InitResources() {
    mSpawnTimer = 0;
    dExtSimpleModel_c::LoadFile(gBookModelFile);
    dExtSimpleModel_c::LoadFile(gNomBookModelFile);
    LoadBlueCoinModel();
    return 1;
}

s32 daBook_c::OnAimedAtWithEgg() {
    if (IsActorID(this, kKillerBookActorId))
        return 0;
    return FX32_CONST(25);
}

s32 daBook_c::OnYoshiTryEat() {
    return IsActorID(this, kKillerBookActorId) ? YOSHI_EAT_HURTS : YOSHI_EAT_NONE;
}

daBook_c *daBook_c_classInit_BOOK_SWITCH() {
    return new daBook_c;
}

daBookGen_c *daBookGen_c_classInit() {
    return new daBookGen_c;
}

daBook_c *daBook_c_classInit_KILLER_BOOK() {
    return new daBook_c;
}

daBook_c *daBook_c_classInit_SHOOT_BOOK() {
    return new daBook_c;
}

enum daBook_c_AssetId {
    ASSET_BOOK_BMD = 0x02c8,
    ASSET_BOOK_ATTACK_BCA = 0x02c9,
    ASSET_BOOK_ATTACK_LOOP_BCA = 0x02ca,
    ASSET_NOM_BOOK_BMD = 0x02cb
};

ModelFile gBookModelFile(ASSET_BOOK_BMD);
ModelFile gNomBookModelFile(ASSET_NOM_BOOK_BMD);
AnimFile gBookAttackAnimationFile(ASSET_BOOK_ATTACK_BCA);
AnimFile gBookAttackLoopAnimationFile(ASSET_BOOK_ATTACK_LOOP_BCA);

extern "C" SpawnInfo<daBook_c> g_profile_KILLER_BOOK = {daBook_c_classInit_KILLER_BOOK,
                                                        327,
                                                        328,
                                                        0x10000002,
                                                        0x00064000,
                                                        0x00064000,
                                                        0x01000000,
                                                        0x01000000};

extern "C" SpawnInfo<daBookGen_c> g_profile_BOOK_GENERATOR = {
    daBookGen_c_classInit, 328, 329, 0x00000001, 0x00064000, 0x00064000, 0x01000000, 0x01000000};

extern "C" SpawnInfo<daBook_c> g_profile_BOOK_SWITCH = {daBook_c_classInit_BOOK_SWITCH,
                                                        213,
                                                        54,
                                                        0x00000002,
                                                        0x00064000,
                                                        0x00064000,
                                                        0x01000000,
                                                        0x01000000};

extern "C" SpawnInfo<daBook_c> g_profile_SHOOT_BOOK = {daBook_c_classInit_SHOOT_BOOK,
                                                       325,
                                                       327,
                                                       0x00000002,
                                                       0x00064000,
                                                       0x00064000,
                                                       0x01000000,
                                                       0x01000000};
