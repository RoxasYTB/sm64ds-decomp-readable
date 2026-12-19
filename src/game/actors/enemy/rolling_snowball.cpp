#pragma defer_codegen off

#include "game/game_decls.h"
#include "game/actors/enemy/rolling_snowball.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "engine/particle/particle_engine.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"

#define SNOWBALL_INIT_STATE0_STATE_TIMER_FRAMES 200

#define SNOWBALL_POS_SHIFT 3

extern ModelFile gSnowBallModelFile;
extern daSnowball_StateRec sSnowballState;

void PlayBank3SoundAtPosition(unsigned int a0, const Vector3 *a1);

daSnowball_c::~daSnowball_c() {}

enum SnowballBool { SNOWBALL_FALSE, SNOWBALL_TRUE };

enum { ACTOR_ID_PLAYER = 191 };

enum { PTCL_SNOWBALL_BURST = 0x11c };

enum { SND3_SNOWBALL_BURST = 0x3c };

enum {
    SNOWBALL_CC_FLAGS = 0x200004,
    SNOWBALL_CC_VULN = 0x40010
};

enum { SNOWBALL_HIT_BIT_0x10 = 0x10, SNOWBALL_HIT_BIT_0x40000 = 0x40000 };

void daSnowball_c::HandleContact() {
    dActor_c *other;
    int flags;
    unsigned int id = mdCcAc_c.otherOwner;
    if (id == 0)
        return;
    other = dActor_c::FindWithID(id);
    if (other == 0)
        return;
    flags = mdCcAc_c.hitFlags;
    if ((flags & SNOWBALL_HIT_BIT_0x10) || (flags & SNOWBALL_HIT_BIT_0x40000)) {
        Particle::System::NewSimple(PTCL_SNOWBALL_BURST, mPos.x, mPos.y, mPos.z);
        MarkForDestruction();
        return;
    }
    {
        SnowballBool eq = (SnowballBool)(other->actorID == ACTOR_ID_PLAYER);
        if (eq != SNOWBALL_FALSE) {
            daPly_c *player = static_cast<daPly_c *>(other);
            if (player->mIsVanish != 0)
                return;
            if (player->mIsMetal == 1) {
                Particle::System::NewSimple(PTCL_SNOWBALL_BURST, mPos.x, mPos.y, mPos.z);
                MarkForDestruction();
                return;
            }
            {
                Vector3 pos;
                pos.x = mPos.x;
                pos.y = mPos.y;
                pos.z = mPos.z;
                player->Hurt(pos, 1, FX32_CONST(12), 1, 0, 1);
                PlayBank3SoundAtPosition(SND3_SNOWBALL_BURST, &mCamSpacePos);
                Particle::System::NewSimple(PTCL_SNOWBALL_BURST, mPos.x, mPos.y, mPos.z);
                MarkForDestruction();
                return;
            }
        }
    }
}

int daSnowball_c::State0() {
    if (this->mReachedSpawnY == 0 && this->mTerminalVelocity == -FX32_CONST(60)) {
        if (this->mSpawnPos.y > this->mPos.y) {
            this->mSpeed.y = 0;
            this->mVertAccel = 0;
            this->mReachedSpawnY = 1;
        }
    }
    if (this->mStateTimer == 0 || mWithMeshClsn.IsOnGround() != 0) {
        PlayBank3SoundAtPosition(SND3_SNOWBALL_BURST, &this->mCamSpacePos);
        Particle::System::NewSimple(PTCL_SNOWBALL_BURST, this->mPos.x, this->mPos.y, this->mPos.z);
        MarkForDestruction();
    }
    if (this->mSpeed.x != 0 || this->mSpeed.z != 0) {
        HandleContact();
    }
    return 1;
}

int daSnowball_c::InitState0() {
    this->mReachedSpawnY = 0;
    this->mStateTimer = SNOWBALL_INIT_STATE0_STATE_TIMER_FRAMES;
    return 1;
}

int daSnowball_c::SetState(daSnowball_StateRec *p) {
    mStateRec = p;
    daSnowball_StateRec *q = mStateRec;
    if (q->enter == 0)
        return 1;
    return (this->*(q->enter))();
}

void daSnowball_c::UpdateModelMatrix() {
    Vector3 v;
    Vec3_Asr(&v, &mPos, SNOWBALL_POS_SHIFT);
    Matrix4x3_FromTranslation(&gScratchMtx, v.x, v.y, v.z);
    Matrix4x3_ApplyInPlaceToRotationXYZExt(&gScratchMtx, mAngle.x, mAngle.y, mAngle.z);
    mModel.mat4x3 = gScratchMtx;
}

int daSnowball_c::CleanupResources() {
    gSnowBallModelFile.Release();
    return 1;
}

void daSnowball_c::OnPendingDestroy() {}

int daSnowball_c::Render() {
    mModel.Render(0);
    return 1;
}

int daSnowball_c::Behavior() {
    DecIfAbove0_Short(&mStateTimer);
    daSnowball_StateRec *rec = mStateRec;
    if (rec->update != 0)
        (this->*(rec->update))();
    int v = mSpeed.y + mVertAccel;
    int hi = mTerminalVelocity;
    if (v >= hi)
        hi = v;
    int speedZ = mSpeed.z;
    mSpeed.y = hi;
    mSpeed.z = speedZ;
    UpdatePosWithOnlySpeed(&mdCcAc_c);
    UpdateWMClsn(mWithMeshClsn, 0);
    mAngle.y = mPrevAngle.y;
    UpdateModelMatrix();
    mdCcAc_c.Clear();
    daPly_c *player = ClosestPlayer();
    if (player != 0 && player->mIsVanish == 0)
        mdCcAc_c.Update();
    return 1;
}

int daSnowball_c::InitResources() {
    BMD_File *file = dExtSimpleModel_c::LoadFile(gSnowBallModelFile);
    if (mModel.SetFile(file, 1, -1) == 0)
        return 0;

    mShadowModel.InitCylinder();

    mVertAccel = -FX32_CONST(2);
    mTerminalVelocity = -FX32_CONST(60);
    mdCcAc_c.Init(this, FX32_CONST(30), FX32_CONST(30), SNOWBALL_CC_FLAGS, SNOWBALL_CC_VULN);

    mSpawnPos.x = mPos.x;
    mSpawnPos.y = mPos.y;
    mSpawnPos.z = mPos.z;
    mPos.y += FX32_CONST(50);
    mAngle.y = mPrevAngle.y;
    mWithMeshClsn.Init(this, FX32_CONST(20), FX32_CONST(20), 0, 0);

    SetState(&sSnowballState);
    return 1;
}

daSnowball_c *daSnowball_c_classInit() {
    return new daSnowball_c();
}

daSnowball_StateRec sSnowballState = {
    &daSnowball_c::InitState0,
    &daSnowball_c::State0,
};
