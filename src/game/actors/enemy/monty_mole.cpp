enum daChoropu_c_AssetId {
    ASSET_CHOROPU_BMD = 0x02d1,
    ASSET_CHOROPU_END_BCA = 0x02d2,
    ASSET_CHOROPU_SEARCH_BCA = 0x02d3,
    ASSET_CHOROPU_START_BCA = 0x02d4,
    ASSET_CHOROPU_THROW_BCA = 0x02d5,
    ASSET_ROCK_BMD = 0x02d6
};

#include "game/game_decls.h"
#include "game/actors/enemy/monty_mole.h"
#include "game/actors/enemy/monty_mole_rock.h"
#include "game/player/player_decls.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/hitbox.h"
#include "game/player/player_actor.h"
#include "audio/sound_player.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/math/course_random.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"

typedef void (daChoropu_c::*ChoropuStateFn)();
struct ChoropuStateRow { ChoropuStateFn fn[1]; };

extern ModelFile gChoropuModelFile;
extern ModelFile gRockModelFile;
extern AnimFile gChoropuEndAnimationFile;
extern AnimFile gChoropuSearchAnimationFile;
extern AnimFile gChoropuStartAnimationFile;
extern AnimFile gChoropuThrowAnimationFile;
extern ChoropuStateRow sChoropuStates[6];

#define LAUND(p) ((void*)(p))

#define CHOROPU_LEAP_LAST_FRAME 15
#define CHOROPU_THROW_FRAME 10
#define CHOROPU_ROCK_OFFSET 80
#define CHOROPU_ROCK_RANGE_DIV 100
#define CHOROPU_ROCK_LIFT 0x4000
#define CHOROPU_EMERGE_FIRST_FRAME 6
#define CHOROPU_EMERGE_END_FRAME 26
#define CHOROPU_ROCK_ODDS 3
#define CHOROPU_MAX_PARTNERS 4
#define CHOROPU_HITS_TO_SPAWN_1UP 7
#define CHOROPU_HITS_AFTER_1UP 8
#define CHOROPU_HIT_FLAGS 0x66fe0
#define CHOROPU_NUM_ANIMS 4
#define CHOROPU_NIBBLE_MASK 15

void PlayBank3SoundAtPosition(unsigned int a, const Vector3 *p);

extern const int sChoropuLeapCylinderHeights[18] = {
    90, 78, 62, 116, 176, 228, 252, 264, 288, 288, 288, 248, 208, 128, 32, 0, 0, 0,
};
extern const int sChoropuEmergeCylinderHeights[20] = {
    24, 32, 40, 48, 56, 68, 76, 80, 88, 94, 100, 100, 100, 100, 100, 100, 100, 100, 90, 80,
};
extern ModelFile gOneUpMushroomModelFile;
extern SharedFilePtr *const sChoropuAnimFiles[4] = {
    &gChoropuEndAnimationFile,
    &gChoropuSearchAnimationFile,
    &gChoropuStartAnimationFile,
    &gChoropuThrowAnimationFile,
};

#pragma defer_codegen off

daChoropu_c::~daChoropu_c()
{
}

daChoro_Rock_c::~daChoro_Rock_c()
{
}

s32 daChoropu_c::OnAimedAtWithEgg()
{
    return FX32_CONST(40);
}

void daChoropu_c::UpdateLeap() {
    unsigned int idx;

    mAnmModel.Advance();
    idx = (unsigned int)(mAnmModel.currFrame << 4) >> 16;
    if (idx >= CHOROPU_LEAP_LAST_FRAME) {
        mdCcAc_c.flags |= daChoropu_CC_DISABLED;
        mFlags &= ~daChoropu_FLAG_EMERGED;
        if (idx == CHOROPU_LEAP_LAST_FRAME) {
            Particle::System::NewSimple(kPtclMontyMoleLeapA, mPos.x, mPos.y, mPos.z);
            Particle::System::NewSimple(kPtclMontyMoleLeapB, mPos.x, mPos.y + FX32_CONST(30), mPos.z);
        }
    }
    {
        int raw = mAnmModel.currFrame;
        int *tbl = (int *)(int)(sChoropuLeapCylinderHeights);
        idx = (unsigned int)(raw << 4) >> 16;
        mdCcAc_c.height = tbl[idx] << 12;
    }
    if (mAnmModel.Finished() == 0)
        return;
    mState = daChoropu_ST_HIDDEN;
    PassTurn();
}

void daChoropu_c::UpdateWait() {
    mAnmModel.Advance();
    if (mAnmModel.Finished()) {
        mState = daChoropu_ST_LEAP;
        mAnmModel.SetAnim((BCA_File *)gChoropuEndAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
        return;
    }
    {
        daPly_c *p = ClosestPlayer();
        Vector3 v;
        fx32 *q;
        if (p == 0) return;
        q = (fx32 *)((int)&p->mPos.x);
        v.x = q[0];
        v.y = q[1];
        v.z = q[2];
        if ((short)AngleDiff(mAngle.y, Vec3_HorzAngle(&mPos, &v)) >= DEG(90))
            return;
        if (Vec3_HorzDist(&mPos, &v) >= FX32_CONST(500))
            return;
        mState = daChoropu_ST_LEAP;
        mAnmModel.SetAnim((BCA_File *)gChoropuEndAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    }
}

void daChoropu_c::UpdateThrowRock() {
    mAnmModel.Advance();
    if (mAnmModel.WillHitFrame(CHOROPU_THROW_FRAME)) {
        Vector3_16 v16;
        Vector3 pos;
        unsigned short ax, ay;
        dActor_c *a;
        int d;
        short s;
        int px, py, pz;
        Vector3_16 *pAng = &v16;

        ax = *(unsigned short *)&mAngle.x;
        ay = *(unsigned short *)&mAngle.y;
        v16.y = ay;
        v16.x = ax;
        {
            unsigned short z = *(unsigned short *)&mAngle.z;
            pAng->z = z;
            short yv = v16.y;
            px = mPos.x;
            pos.x = px;
            yv = (short)(yv + DEG(5.625));
            py = mPos.y;
            pos.y = py;
            pz = mPos.z;
            pAng->y = yv;
            pos.z = pz;
            pos.y = py + FX32_CONST(10);
        }

        s = FX_SinIdx((u16)(s16)(mAngle.y - DEG(90)) >> 4);
        pos.x = s * CHOROPU_ROCK_OFFSET + px;

        s = FX_CosIdx((u16)(s16)(mAngle.y - DEG(90)) >> 4);
        pos.z = s * CHOROPU_ROCK_OFFSET + pz;

        a = dActor_c::Spawn(py ? daChoro_Rock_ACTOR_ID : daChoro_Rock_ACTOR_ID, 0, pos, pAng,
                            mAreaId, -1);
        d = DistToCPlayer();
        if (d >= FX32_CONST(600))
            d = FX32_CONST(600);
        a->mHorzSpeed = FX32_CONST(30);
        a->mSpeed.x = 0;
        a->mSpeed.y = (d << 2) / CHOROPU_ROCK_RANGE_DIV + CHOROPU_ROCK_LIFT;
        a->mSpeed.z = 0;
        PlayBank3SoundAt(NCS_SE_SCT_THROW_S, &mCamSpacePos);
    }

    if (mAnmModel.Finished() == 0)
        return;

    if (DistToCPlayer() < FX32_CONST(1000)) {
        mState = daChoropu_ST_LEAP;
        mAnmModel.SetAnim((BCA_File *)gChoropuEndAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    } else {
        mState = daChoropu_ST_WAIT;
        mAnmModel.SetAnim((BCA_File *)gChoropuSearchAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    }
}

void daChoropu_c::UpdateEmerge() {
    int amt;
    unsigned int state;
    u32 raw;

    mAnmModel.Advance();
    raw = mAnmModel.currFrame;
    amt = 0;
    state = (raw << 4) >> 16;

    if (state == CHOROPU_EMERGE_FIRST_FRAME) {
        u32 *p150 = (u32 *)((int)&mdCcAc_c.flags);
        u32 *pb0 = (u32 *)((int)&mFlags);
        *p150 = *p150 & ~daChoropu_CC_DISABLED;
        *pb0 = *pb0 | daChoropu_FLAG_EMERGED;
    }

    if (state >= CHOROPU_EMERGE_FIRST_FRAME) {
        if (state >= CHOROPU_EMERGE_END_FRAME) {
            amt = FX32_CONST(80);
        } else {
            amt = sChoropuEmergeCylinderHeights[state - CHOROPU_EMERGE_FIRST_FRAME] << 12;
            mEmergeSystemID = Particle::System::New(mEmergeSystemID, kPtclMontyMoleEmerge, mPos.x,
                                                    mPos.y, mPos.z, 0, 0);
        }
    }

    mdCcAc_c.height = amt;

    if (mAnmModel.Finished() == 0)
        return;

    mEmergeSystemID = 0;

    if (mGroupMode == daChoropu_GROUP_RANDOM) {
        unsigned int rv = (unsigned int)RandomIntInternal(&gActorRng.value) >> 8;
        unsigned int rem = (rv % CHOROPU_ROCK_ODDS ) & 0xff;
        if (rem == 0) {
            mState = daChoropu_ST_THROW_ROCK;
            mAnmModel.SetAnim((BCA_File *)gChoropuThrowAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
            return;
        }
        if (rem == 1) {
            mState = daChoropu_ST_WAIT;
            mAnmModel.SetAnim((BCA_File *)gChoropuSearchAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
            return;
        }
        mState = daChoropu_ST_LEAP;
        mAnmModel.SetAnim((BCA_File *)gChoropuEndAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
        return;
    }

    {
        daPly_c *player = ClosestPlayer();
        if (player == 0) {
            mState = daChoropu_ST_THROW_ROCK;
            mAnmModel.SetAnim((BCA_File *)gChoropuThrowAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
            return;
        }
        {
            Vector3 pos;
            short horz;
            int diff;
            Vector3 *pb = &player->mPos;
            pos.x = pb->x;
            pos.y = pb->y;
            pos.z = pb->z;
            horz = Vec3_HorzAngle(&mPos, &pos);
            diff = (short)AngleDiff(mAngle.y, horz);
            if (diff < DEG(90)) {
                mState = daChoropu_ST_THROW_ROCK;
                mAnmModel.SetAnim((BCA_File *)gChoropuThrowAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
            } else {
                mState = daChoropu_ST_WAIT;
                mAnmModel.SetAnim((BCA_File *)gChoropuSearchAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
            }
        }
    }
}

void daChoropu_c::UpdateHidden() {
    daPly_c *p = ClosestPlayer();
    int dist;
    if (p == 0) dist = FX32_CONST(1500);
    else
        dist = Vec3_HorzDist(&mPos, &p->mPos);
    if (dist >= FX32_CONST(1500)) return;
    if (*(signed char *)&mHasTurn != 1) return;
    if (dist >= FX32_CONST(250)) {
        mState = daChoropu_ST_EMERGE;
        mAnmModel.SetAnim((BCA_File *)gChoropuStartAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
        daPly_c *p2 = ClosestPlayer();
        mAngle.y = Vec3_HorzAngle(&mPos, &p2->mPos);
        {
            u32 *a = (u32 *)((int)&mdCcAc_c.flags);
            u32 *b = (u32 *)((int)&mFlags);
            mPrevAngle.y = mAngle.y;
            *a = *a & ~daChoropu_CC_DISABLED;
            *b = *b | daChoropu_FLAG_EMERGED;
            PlayBank3SoundAt(NCS_SE_SCT_CHO_APPEAR, &mCamSpacePos);
        }
        return;
    }
    PassTurn();
}

void daChoropu_c::UpdateSetup() {
    {
        u32 *p150 = (u32 *)((int)&mdCcAc_c.flags);
        u32 *pb0 = (u32 *)((int)&mFlags);
        *p150 = *p150 | daChoropu_CC_DISABLED;
        *pb0 = *pb0 & ~daChoropu_FLAG_EMERGED;
    }
    if (mGroupMode != 0) {
        dActor_c *a = 0;
        while (1) {
            a = dActor_c::FindWithActorID(daChoropu_ACTOR_ID, a);
            if (a == 0) break;
            if (a != this) {
                if (mGroupId == ((daChoropu_c *)a)->mGroupId) {
                    mPartnerIDs[mNumPartners] = ((daChoropu_c *)a)->uniqueID;
                    (mNumPartners)++;
                    if (mNumPartners == CHOROPU_MAX_PARTNERS) break;
                }
            }
        }
        mState = daChoropu_ST_HIDDEN;
        return;
    }
    mState = daChoropu_ST_HIDDEN;
}

void daChoropu_c::KnockUnderground() {
    Vector3 v1;
    Vector3 v3;
    Vector3 v2;
    u8 acc;
    int i;
    daChoropu_c *a;

    mState = daChoropu_ST_HIDDEN;
    mAnmModel.SetAnim((BCA_File *)gChoropuStartAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);

    mAnmModel.currFrame = 0;
    {
        u32 *p150 = (u32 *)LAUND(&mdCcAc_c.flags);
        *p150 |= daChoropu_CC_DISABLED;
    }
    {
        u32 *pb0 = (u32 *)LAUND(&mFlags);
        *pb0 &= ~daChoropu_FLAG_EMERGED;
    }

    PlayBank3SoundAt(NCS_SE_SCT_CHO_DOWN, &mCamSpacePos);

    v1.x = mPos.x;
    {
        int y1 = mPos.y;
        v1.y = y1;
        v1.z = mPos.z;
        v1.y = y1 + (mdCcAc_c.height - FX32_CONST(80));
    }
    v2.x = v1.x;
    v2.y = v1.y;
    v2.z = v1.z;
    PoofDustAt(v2);

    PassTurn();

    acc = mTimesHit;
    i = 0;
    while (i < mNumPartners) {
        a = (daChoropu_c *)dActor_c::FindWithID(mPartnerIDs[i]);
        i = i + 1;
        if (a != 0) {
            acc = (u8)(acc + a->mTimesHit);
        }
    }

    if (acc >= CHOROPU_HITS_TO_SPAWN_1UP) {
        if (acc != CHOROPU_HITS_TO_SPAWN_1UP)
            return;

        v3.x = mPos.x;
        {
            int y3 = mPos.y;
            v3.y = y3;
            v3.z = mPos.z;
            v3.y = y3 + FX32_CONST(100);
        }
        dActor_c::Spawn(daChoropu_ACTOR_ONEUPKINOKO, 0, v3, 0, mAreaId, -1);

        mTimesHit = CHOROPU_HITS_AFTER_1UP;
        return;
    }

    {
        u8 *p184 = (u8 *)LAUND(&mTimesHit);
        (*p184)++;
    }
}

void daChoropu_c::HandleCollision() {
    daPly_c *p;
    unsigned int id = mdCcAc_c.otherOwner;

    if (id == 0)
        return;

    p = (daPly_c *)dActor_c::FindWithID(id);
    if (p == 0)
        return;

    if ((mdCcAc_c.hitFlags & CHOROPU_HIT_FLAGS) != 0) {
        KnockUnderground();
        return;
    }

    if ((mdCcAc_c.hitFlags & daChoropu_HIT_PLAYER) == 0)
        return;

    if (JumpedOnByPlayer(mdCcAc_c, *p)) {
        KnockUnderground();
        p->Bounce(FX32_CONST(40));
        return;
    }

    if (p->mIsVanish != 0)
        return;

    if (p->mIsMetal != 0) {
        KnockUnderground();
        return;
    }

    if ((mdCcAc_c.hitFlags & daChoropu_HIT_MEGA) != 0) {
        PlayBank3SoundAtPosition(NCS_SE_SCT_HIT_SMALL, &mCamSpacePos);
        p->IncMegaKillCount();
        KnockUnderground();
        return;
    }

    {
        Vector3 pos;
        pos.x = mPos.x;
        pos.y = mPos.y;
        pos.z = mPos.z;
        p->Hurt(pos, 2, FX32_CONST(12), 1, 0, 1);
    }
}

void *daChoropu_c::PassTurn() {
    unsigned char n = mGroupMode;
    daChoropu_c *obj;
    if (n == 0)
        return (void *)(unsigned int)n;
    mHasTurn = 0;
    for (;;) {
        unsigned int r = ((unsigned int)RandomIntInternal(&gActorRng.value)) >> 8;
        unsigned int cnt = mNumPartners;
        unsigned int idx = r % cnt;
        unsigned int id = mPartnerIDs[idx];
        obj = (daChoropu_c *)dActor_c::FindWithID(id);
        if (obj == 0)
            continue;
        if (obj->mHasTurn != 0)
            continue;
        obj->mHasTurn = 1;
        return obj;
    }
}

void daChoropu_c::UpdateModelMatrix() {
    Matrix4x3_FromRotationY(&mAnmModel.mat4x3, mAngle.y);
    mAnmModel.mat4x3.t.x = mPos.x >> 3;
    mAnmModel.mat4x3.t.y = mPos.y >> 3;
    mAnmModel.mat4x3.t.z = mPos.z >> 3;
}

void daChoro_Rock_c::UpdateModelMatrix() {
    Matrix4x3_FromRotationY(&this->mModel.mat4x3, this->mAngle.y);
    this->mModel.mat4x3.t.x = this->mPos.x >> 3;
    this->mModel.mat4x3.t.y = this->mPos.y >> 3;
    this->mModel.mat4x3.t.z = this->mPos.z >> 3;
}

s32 daChoropu_c::CleanupResources()
{
    gOneUpMushroomModelFile.Release();
    gChoropuModelFile.Release();
    gRockModelFile.Release();
    int i = 0;
    do {
        sChoropuAnimFiles[i]->Release();
        i++;
    } while (i < CHOROPU_NUM_ANIMS);
    return 1;
}

s32 daChoro_Rock_c::CleanupResources()
{
    gRockModelFile.Release();
    return 1;
}

s32 daChoropu_c::Render()
{
    mAnmModel.Render(0);
    return 1;
}

s32 daChoro_Rock_c::Render()
{
    mModel.Render(&mScale);
    return 1;
}

s32 daChoropu_c::Behavior()
{
    MakeVanishLuigiWork(mdCcAc_c);
    (this->*sChoropuStates[mState].fn[0])();
    HandleCollision();
    UpdateModelMatrix();
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    return 1;
}

s32 daChoro_Rock_c::Behavior()
{
    MakeVanishLuigiWork(mdCcAc_c);

    u32 id = mdCcAc_c.otherOwner;
    if (id != 0) {
        daPly_c *player = (daPly_c *)FindWithID(id);
        if (player != 0 && (mdCcAc_c.hitFlags & daChoropu_HIT_PLAYER)) {
            if (player->mIsMetal) {
                Vector3 pos;
                pos.x = mPos.x;
                pos.y = mPos.y;
                pos.z = mPos.z;
                player->Hurt(pos, 1, FX32_CONST(12), 1, 0, 1);
            } else if (!player->mIsVanish) {
                Vector3 pos;
                pos.x = mPos.x;
                pos.y = mPos.y;
                pos.z = mPos.z;
                player->Hurt(pos, 1, FX32_CONST(12), 1, 0, 1);
            }
        }
    }

    if (mWithMeshClsn.IsOnGround()) {
        if (!mIsSmall) {
            dActor_c *s;
            u32 r;

            s = dActor_c::Spawn(daChoro_Rock_ACTOR_ID, 1, mPos, 0, mAreaId, -1);
            r = RandomIntInternal(&gActorRng.value);
            s->mPrevAngle.x = 0;
            s->mPrevAngle.y = (short)(r >> 8);
            s->mPrevAngle.z = 0;
            s->mHorzSpeed = mHorzSpeed >> 1;
            s->mSpeed.x = 0;
            s->mSpeed.y = FX32_CONST(5);
            s->mSpeed.z = 0;

            s = dActor_c::Spawn(daChoro_Rock_ACTOR_ID, 1, mPos, 0, mAreaId, -1);
            r = RandomIntInternal(&gActorRng.value);
            s->mPrevAngle.x = 0;
            s->mPrevAngle.y = (short)(r >> 8);
            s->mPrevAngle.z = 0;
            s->mHorzSpeed = mHorzSpeed >> 1;
            s->mSpeed.x = 0;
            s->mSpeed.y = FX32_CONST(5);
            s->mSpeed.z = 0;
        }
        MarkForDestruction();
    }

    UpdatePos(0);
    UpdateWMClsn(mWithMeshClsn, 0);
    this->UpdateModelMatrix();
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    return 1;
}

s32 daChoropu_c::InitResources()
{
    int i;
    for (i = 0; i < CHOROPU_NUM_ANIMS; i++) dExtFrameCtrl_c::LoadFile(*sChoropuAnimFiles[i]);
    dExtSimpleModel_c::LoadFile(gOneUpMushroomModelFile);
    dExtSimpleModel_c::LoadFile(gRockModelFile);
    mAnmModel.SetFile(dExtSimpleModel_c::LoadFile(gChoropuModelFile), 1, -1);
    mAnmModel.SetAnim((BCA_File *)gChoropuStartAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mdCcAc_c.Init(this, FX32_CONST(80), FX32_CONST(100), DCC_ENEMY, CHOROPU_HIT_FLAGS);
    mGroupMode = param1 & CHOROPU_NIBBLE_MASK;
    mState = daChoropu_ST_SETUP;
    if (mGroupMode == daChoropu_GROUP_SOLO) mHasTurn = 1;
    else mHasTurn = (param1 >> 8) & 1;
    mGroupId = (param1 >> 4) & CHOROPU_NIBBLE_MASK;
    mTimesHit = 0;
    mNumPartners = 0;
    for (i = 0; i < CHOROPU_MAX_PARTNERS; i++) mPartnerIDs[i] = 0;
    mEmergeSystemID = 0;
    return 1;
}

s32 daChoro_Rock_c::InitResources()
{
    if (!mModel.SetFile(dExtSimpleModel_c::LoadFile(gRockModelFile), 1, -1))
        return 0;
    mdCcAc_c.Init(this, FX32_CONST(30), FX32_CONST(30), DCC_CHAR_PROJECTILE | DCC_ENEMY, 0);
    mIsSmall = param1 & 1;
    mWithMeshClsn.Init(this, FX32_CONST(30), FX32_CONST(30), 0, 0);
    mVertAccel = -FX32_CONST(2);
    mTerminalVelocity = -FX32_CONST(60);
    if (mIsSmall == 0) {
        mScale.x = FX32_ONE;
        mScale.y = FX32_ONE;
        mScale.z = FX32_ONE;
    } else {
        mScale.x = FX32_CONST(0.5);
        mScale.y = FX32_CONST(0.5);
        mScale.z = FX32_CONST(0.5);
    }
    return 1;
}

daChoro_Rock_c *daChoro_Rock_c_classInit() {
    return new daChoro_Rock_c();
}

daChoropu_c *daChoropu_c_classInit() {
    return new daChoropu_c();
}

ModelFile gChoropuModelFile(ASSET_CHOROPU_BMD);
ModelFile gRockModelFile(ASSET_ROCK_BMD);
AnimFile gChoropuEndAnimationFile(ASSET_CHOROPU_END_BCA);
AnimFile gChoropuSearchAnimationFile(ASSET_CHOROPU_SEARCH_BCA);
AnimFile gChoropuStartAnimationFile(ASSET_CHOROPU_START_BCA);
AnimFile gChoropuThrowAnimationFile(ASSET_CHOROPU_THROW_BCA);

ChoropuStateRow sChoropuStates[6] = {
    {{&daChoropu_c::UpdateSetup}},
    {{&daChoropu_c::UpdateHidden}},
    {{&daChoropu_c::UpdateEmerge}},
    {{&daChoropu_c::UpdateThrowRock}},
    {{&daChoropu_c::UpdateWait}},
    {{&daChoropu_c::UpdateLeap}},
};
