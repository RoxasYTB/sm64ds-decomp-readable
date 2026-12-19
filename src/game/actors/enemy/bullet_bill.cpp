#include "game/actors/enemy/bullet_bill.h"
#include "game/game_decls.h"
#include "engine/math/matrix_stack.h"
#include "engine/file/shared_file_ref.h"
#include "game/player/player_actor.h"
#include "audio/sound_player.h"
#include "engine/collision/surface_hit.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/math/approach_helpers.h"
#include "engine/particle/particle_engine.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"

#define KLR_HURT_DAMAGE 3
#define KLR_SHIVER_FRAMES 40
#define KLR_FIRE_FRAME 50
#define KLR_LIFETIME_FRAMES 150

#define KLR_STATE_SHOT_DOWN_STATE_TIMER_FRAMES_LIMIT 90

#define KLR_SHADOW_ALPHA 15

#define STATE_FLY 0
#define STATE_SHOT_DOWN 1

struct BMD_File;

extern ModelFile gKillerBodyModelFile;
extern ModelFile gKillerFaceModelFile;

void PlayBank3SoundAtPosition(u32 id, const Vector3 *pos);

typedef void (daKlr_c::*KlrStateFunc)();
extern KlrStateFunc sKlrStates[2];

enum {
    kPlayerActorID = 0xbf,
    kBurstParticle = 0x8f,
    kSmokeParticle = 0x90,
};

daKlr_c *daKlr_c_classInit() {
    return new daKlr_c();
}

s32 daKlr_c::InitResources() {
    dExtSimpleModel_c::LoadFile(gKillerBodyModelFile);
    dExtSimpleModel_c::LoadFile(gKillerFaceModelFile);
    if (mModel.SetFile((BMD_File *)gKillerBodyModelFile.filePtr, 1, -1) == 0)
        return 0;
    if (mModel2.SetFile((BMD_File *)gKillerFaceModelFile.filePtr, 1, -1) == 0)
        return 0;
    if (mShadow.InitCylinder() == 0)
        return 0;
    {
        Vector3 offset;
        offset.x = 0;
        offset.y = -FX32_CONST(80);
        offset.z = 0;
        mCylClsn.Init(this, offset, FX32_CONST(120), FX32_CONST(160), DCC_DISABLED | DCC_CHAR_PROJECTILE | DCC_ENEMY, DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK);
    }
    mState = STATE_FLY;
    mStateTimer = 0;
    mWallClsn.Init(this, FX32_CONST(50), 0, 0, 0);
    mSmokeTrailID = 0;
    return 1;
}

s32 daKlr_c::Behavior() {
    int flags;
    u32 which;
    u32 id;

    MakeVanishLuigiWorkByPtr(&mCylClsn);
    UpdatePos(0);

    which = mState;
    (this->*sKlrStates[which])();

    id = mCylClsn.otherOwner;
    if (id != 0) {
        flags = mCylClsn.hitFlags;
        if (flags & DCC_MEGA_CHARACTER) {
            ((daPly_c *)FindWithID(id))->IncMegaKillCount();
            Particle::System::NewSimple(kBurstParticle, mPos.x, mPos.y, mPos.z);
            MarkForDestruction();
            PlayBank3SoundAtPosition(NCS_SE_KILLER_BOMB, &mCamSpacePos);
        } else if (flags & (DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK)) {
            mState = STATE_SHOT_DOWN;
            Sound::PlayBank0(NCS_SE_PT_ENEMY_HIT, mCamSpacePos);
        } else {
            dActor_c *o = FindWithID(id);
            if (o != 0) {
                int isPlayer = o->actorID == kPlayerActorID;
                if (isPlayer) {
                    if (!((daPly_c *)o)->mIsVanish) {
                        Vector3 pos;
                        pos.x = mPos.x;
                        pos.y = mPos.y;
                        pos.z = mPos.z;
                        ((daPly_c *)o)->Hurt(pos, KLR_HURT_DAMAGE, FX32_CONST(12), 1, 0, 1);
                        mState = STATE_SHOT_DOWN;
                        Sound::PlayBank0(NCS_SE_PT_ENEMY_HIT, mCamSpacePos);
                    }
                }
            }
        }
    }

    mStateTimer++;
    if (which != mState)
        mStateTimer = 0;

    UpdateModelAndShadow();

    mCylClsn.Clear();
    {
        Vector3 offset;
        offset.x = 0;
        offset.y = -FX32_CONST(80);
        offset.z = 0;
        mCylClsn.SetPosRelativeToActor(offset);
    }
    mCylClsn.Update();

    mPrevAngle.x = mAngle.x;
    mPrevAngle.y = mAngle.y;
    mPrevAngle.z = mAngle.z;
    return 1;
}

s32 daKlr_c::Render() {
    mModel.Render(0);
    mModel2.Render(0);
    return 1;
}

s32 daKlr_c::CleanupResources() {
    gKillerBodyModelFile.Release();
    gKillerFaceModelFile.Release();
    return 1;
}

void daKlr_c::StateFly() {
    Vector3 nose;
    u16 timer = this->mStateTimer;
    if (timer < KLR_SHIVER_FRAMES) {
        this->mHorzSpeed = FX32_CONST(3);
        return;
    }
    if (timer < KLR_FIRE_FRAME) {
        if (timer % 2)
            this->mHorzSpeed = FX32_CONST(3);
        else
            this->mHorzSpeed = -FX32_CONST(3);
        return;
    }
    this->UpdateWMClsn(this->mWallClsn, 0);
    this->mHorzSpeed = -FX32_CONST(30);
    this->UpdatePosWithHorzSpeedAndAng();
    Vec3_Add(&nose, &this->mPos, &this->mSpeed);
    this->mSmokeTrailID =
        Particle::System::New(this->mSmokeTrailID, kSmokeParticle, nose.x, nose.y, nose.z, 0, 0);
    this->mHorzSpeed = FX32_CONST(30);
    if (this->DistToCPlayer() > FX32_CONST(300))
        ApproachLinear(this->mPrevAngle.y, this->HorzAngleToCPlayer(), DEG(2.8125));
    this->mAngle.y = this->mPrevAngle.y;
    if (this->mStateTimer == KLR_FIRE_FRAME) {
        PlayBank3SoundAt(NCS_SE_SCT_TAIHOU, &this->mCamSpacePos);
        this->mCylClsn.flags &= ~DCC_DISABLED;
    }
    {
        int hit = 0;
        if (this->mStateTimer > KLR_LIFETIME_FRAMES)
            hit = 1;
        if (this->mWallClsn.IsOnWall() != 0) {
            dBgPi *wall = this->mWallClsn.GetWallResult();
            if (wall->GetClsnID() != (u32)-1) {
                if (dActor_c::FindWithID(wall->GetClsnID()) != this->mLauncher)
                    hit = 1;
            } else {
                hit = 1;
            }
        }
        if (hit == 0)
            return;
    }
    if (this->mStateTimer > KLR_LIFETIME_FRAMES) {
        PlayBank3SoundAtPosition(NCS_SE_KILLER_DISAPPEAR, &this->mCamSpacePos);
        this->PoofDust();
    } else {
        PlayBank3SoundAtPosition(NCS_SE_KILLER_BOMB, &this->mCamSpacePos);
        Particle::System::NewSimple(kBurstParticle, nose.x, nose.y, nose.z);
    }
    this->MarkForDestruction();
}

void daKlr_c::StateShotDown() {
    if (this->mStateTimer == 0) {
        this->mHorzSpeed = -FX32_CONST(30);
        this->mCylClsn.flags |= DCC_DISABLED;
    }
    this->mAngle.x += DEG(45);
    this->mPos.y += FX32_CONST(20);
    if (this->mStateTimer <= KLR_STATE_SHOT_DOWN_STATE_TIMER_FRAMES_LIMIT)
        return;
    Particle::System::NewSimple(kBurstParticle, this->mPos.x, this->mPos.y, this->mPos.z);
    PlayBank3SoundAtPosition(NCS_SE_KILLER_BOMB, &this->mCamSpacePos);
    this->MarkForDestruction();
}

void daKlr_c::UpdateModelAndShadow() {
    Matrix4x3_FromRotationXYZExt(&mModel.mat4x3, mAngle.x, mAngle.y, mAngle.z);
    mModel.mat4x3.t.x = mPos.x >> 3;
    mModel.mat4x3.t.y = mPos.y >> 3;
    mModel.mat4x3.t.z = mPos.z >> 3;

    mModel2.mat4x3 = mModel.mat4x3;
    DropShadowRadHeight(mShadow, mModel.mat4x3, FX32_CONST(80), FX32_CONST(80), KLR_SHADOW_ALPHA);
}

int daKlr_c::OnAimedAtWithEgg() {
    return 0;
}

KlrStateFunc sKlrStates[2] = {
    &daKlr_c::StateFly,
    &daKlr_c::StateShotDown,
};
