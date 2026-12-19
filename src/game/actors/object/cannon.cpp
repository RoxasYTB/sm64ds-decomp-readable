enum d_a_cnn_AssetId { ASSET_HOUDAI_BMD = 0x045e };

#include "game/game_common.h"
#include "game/actors/object/cannon.h"
#include "game/actors/enemy/bob_omb.h"
#include "engine/file/shared_file_ref.h"
#include "game/player/player_actor.h"
#include "audio/sound_player.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/math/course_random.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_ids.h"

#define STATE_AIM 0
#define STATE_FIRE 1
#define STATE_WAIT_FOR_RIDER 2
#define STATE_LOAD 3

#define LOAD_STEP_RISE 0
#define LOAD_STEP_TURN 1
#define LOAD_STEP_TILT_UP 2
#define LOAD_STEP_WAIT_FOR_SHOT 3
#define LOAD_STEP_LOWER 4

#define MFLAG_CLIP_BEHAVIOR 0x1

typedef void (daCnn_c::*State)();

extern ModelFile gWaterBombModelFile;
extern ModelFile gAbukuModelFile;
extern u16 sCnnUpAxis[3];

extern "C" {
int AngleDiff(int a, int b);
short GetAngleToCamera(int playerNo);

int Player_StartCannonAim(daPly_c *player);
}

ModelFile gHoudaiModelFile(ASSET_HOUDAI_BMD);

extern State sCnnStateAimPmf;
extern State sCnnStateFirePmf;
extern State sCnnStateWaitForRiderPmf;
extern State sCnnStateLoadPmf;

State sCnnStates[4] = {
    sCnnStateAimPmf,
    sCnnStateFirePmf,
    sCnnStateWaitForRiderPmf,
    sCnnStateLoadPmf,
};

enum {
    kPlayerActorID = 0xbf,
    kBobOmbActorID = 0xce,
    kWaterBombActorID = 0xd0,
};

#define CNN_PITCH_RANGE_MASK 0xfff
#define CNN_PITCH_MIN 0x1000
#define CNN_YAW_RANGE_MASK 0x3fff
#define CNN_AIM_STEP 0x100
#define CNN_FIRE_FRAMES 120
#define CNN_SHOT_FRAME 60
#define CNN_BALL_SPAWN_PARAM 3
#define CNN_SHOT_SPEED 100
#define CNN_LOAD_DELAY 10
#define CNN_LOAD_TURN_STEP 0x200
#define CNN_SETTLE_STEP 0x800

daCnn_c *daCnn_c_classInit() {
    return new daCnn_c();
}

int daCnn_c::InitResources() {
    BMD_File *file = dExtSimpleModel_c::LoadFile(gHoudaiModelFile);
    mModel.SetFile(file, 1, -1);
    mBarrelRestY = mModel.data.bones[1].transY;
    mVariant = param1 & 3;
    mTimer = 0;
    mPos.y -= FX32_CONST(80);
    mSpawnPos.x = mPos.x;
    mSpawnPos.y = mPos.y;
    mSpawnPos.z = mPos.z;
    mHomeAngleY = mPrevAngle.y;
    mLoadStep = LOAD_STEP_RISE;

    if (mVariant != 2) {
        if (mVariant == 1)
            mAngle.x = DEG(45);
        mTargetPitch = DEG(45);
        mTargetAngleY = mAngle.y;
        mState = STATE_AIM;
        PickNextAim();
        mdCcAc_c.Init(this, FX32_CONST(160), FX32_CONST(300), DCC_CHAR_PROJECTILE | DCC_PLAYER_INTERACT, 0);
    } else {
        mPos.y -= FX32_CONST(400);
        mTargetAngleY = mAngle.z;
        mTargetPitch = DEG(45);
        mState = STATE_WAIT_FOR_RIDER;
        mFlags &= ~MFLAG_CLIP_BEHAVIOR;
        mdCcAc_c.Init(this, FX32_CONST(80), FX32_CONST(300), DCC_CHAR_PROJECTILE | DCC_PLAYER_INTERACT, 0);
    }

    dExtSimpleModel_c::LoadFile(gWaterBombModelFile);
    dExtSimpleModel_c::LoadFile(gAbukuModelFile);
    return 1;
}

int daCnn_c::Behavior() {
    if (mVariant != 1)
        (this->*sCnnStates[mState])();

    UpdateModel();
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    return 1;
}

int daCnn_c::Render() {
    if (mState == STATE_LOAD && mLoadStep >= LOAD_STEP_WAIT_FOR_SHOT)
        return 1;

    mModel.UpdateVerts();
    mModel.Render(0);
    return 1;
}

int daCnn_c::CleanupResources() {
    gHoudaiModelFile.Release();
    gWaterBombModelFile.Release();
    gAbukuModelFile.Release();
    return 1;
}

void daCnn_c::PickNextAim() {
    int angleY;
    mTargetPitch = (((unsigned int)RandomIntInternal(&gActorRng.value) >> 16 & CNN_PITCH_RANGE_MASK) + CNN_PITCH_MIN);
    angleY = mAngle.y;
    do {
        mTargetAngleY = (mHomeAngleY + DEG(315) +
                         ((unsigned int)RandomIntInternal(&gActorRng.value) >> 16 & CNN_YAW_RANGE_MASK));
    } while (AngleDiff(angleY, mTargetAngleY) < DEG(11.25));
}

void daCnn_c::StateAim() {
    short prevAngleY = mPrevAngle.y;
    ApproachLinear(mPrevAngle.x, mTargetPitch, CNN_AIM_STEP);
    ApproachLinear(mPrevAngle.y, mTargetAngleY, CNN_AIM_STEP);
    mAngle.x = mPrevAngle.x;
    mAngle.y = mPrevAngle.y;
    {
        short target = mTargetAngleY;
        if (prevAngleY != target && mPrevAngle.y == target)
            Sound::PlayBank3(NCS_SE_SCT_THO_SET1_1, mCamSpacePos);
    }
    if (mPrevAngle.x != mTargetPitch)
        return;
    if (mPrevAngle.y == mTargetAngleY) {
        mState = STATE_FIRE;
        mTimer = CNN_FIRE_FRAMES;
    }
}

void daCnn_c::StateFire() {
    Vector3_16 rot;
    Vector3 pos;

    volatile int vel[3];
    daPly_c *closest;
    int timer;

    if (mTimer != 0)
        mTimer -= 1;

    closest = ClosestPlayer();
    if (Vec3_Dist(&mPos, &closest->mPos) >= FX32_CONST(2048))
        return;

    timer = mTimer;
    if (timer == 0) {
        mState = STATE_AIM;
        PickNextAim();
        Sound::PlayBank3(NCS_SE_SCT_THO_SET1, mCamSpacePos);
        return;
    }

    if (timer == CNN_SHOT_FRAME) {
        dActor_c *ball;
        const s16 *sinCos;
        s16 elevation;
        int idx;

        pos = mPos;
        pos.y += FX32_CONST(128);

        {
            dActor_c *spawned = dActor_c::Spawn(kWaterBombActorID, CNN_BALL_SPAWN_PARAM, pos, 0, mAreaId, -1);
            const s16 *table = FX_SinCosTable_;
            s16 pitch = mPrevAngle.x;
            int up = (s16)(DEG(90) - pitch);
            int i = (u16)up >> 4;
            int sine = table[i * 2];
            sinCos = table;
            ball = spawned;
            ball->mSpeed.x = 0;
            ball->mSpeed.y = sine * CNN_SHOT_SPEED;
            ball->mSpeed.z = 0;
        }

        elevation = (DEG(90) - mPrevAngle.x);
        idx = (u16)elevation >> 4;
        ball->mHorzSpeed = sinCos[idx * 2 + 1] * CNN_SHOT_SPEED;

        {
            s16 yaw = mPrevAngle.y;
            ball->mPrevAngle.x = 0;
            ball->mPrevAngle.y = yaw;
            ball->mPrevAngle.z = 0;
        }

        ball->UpdatePos(0);

        {
            const Vector3 *vp = &ball->mSpeed;
            int vx = vp->x;
            int px = pos.x;
            vel[0] = vx;
            int vy = vp->y;
            int py = pos.y;
            vel[1] = vy;
            int vz = vp->z;
            int x = px + (vx << 1);
            int pz = pos.z;
            vel[2] = vz;
            int y = py + (vy << 1);
            mMuzzlePos.x = x;
            mMuzzlePos.y = y;
            mMuzzlePos.z = pz + (vz << 1);
        }

        rot.x = sCnnUpAxis[0];
        rot.y = sCnnUpAxis[1];
        rot.z = sCnnUpAxis[2];
        rot.x = FX_SinIdx((u16)mPrevAngle.y >> 4);
        rot.z = FX_CosIdx((u16)mPrevAngle.y >> 4);

        Particle::System::New(0, kPtclCannonShotA, mMuzzlePos.x, mMuzzlePos.y, mMuzzlePos.z,
                              (const Vector3_16f *)(&rot), 0);
        Particle::System::New(0, kPtclCannonShotB, mMuzzlePos.x, mMuzzlePos.y, mMuzzlePos.z,
                              (const Vector3_16f *)(&rot), 0);

        Sound::PlayBank3(NCS_SE_SCT_TAIHOU, mCamSpacePos);
        mRecoilSpeed = -FX32_CONST(1.5);
        return;
    }

    mRecoil += mRecoilSpeed;
    mRecoilSpeed += FX32_CONST(0.75);
    if (mRecoilSpeed >= FX32_CONST(0.5))
        mRecoilSpeed = FX32_CONST(0.5);
    if (mRecoil >= 0) {
        mRecoilSpeed = 0;
        mRecoil = mRecoilSpeed;
    }
}

void daCnn_c::StateWaitForRider() {
    u32 id = mdCcAc_c.otherOwner;
    dActor_c *other;
    if (id == 0)
        return;
    other = dActor_c::FindWithID(id);
    if (other == 0)
        return;
    int isPlayer = other->actorID == kPlayerActorID;
    if (isPlayer) {
        daPly_c *player = (daPly_c *)other;
        dActor_c *held = (dActor_c *)player->mHeldObj;
        if (held != 0) {
            int isBobOmb = held->actorID == kBobOmbActorID;
            if (isBobOmb) {
                ((daBmb_c *)held)->Explode();
                return;
            }
        }
        if (player->TryEnterCannonState() == 0)
            return;
        mState = STATE_LOAD;
        mLoadStep = LOAD_STEP_RISE;
        mPlayer = player;
        mdCcAc_c.flags |= DCC_DISABLED;
        Sound::PlayBank3(NCS_SE_SCT_THO_SET0, mCamSpacePos);
    }
}

void daCnn_c::StateLoad() {
    Vector3 pos;
    Vector3 quakePos;

    if (mLoadStep < LOAD_STEP_LOWER) {
        daPly_c *rider;
        int x, y, z;
        z = mPos.z;
        y = mPos.y + FX32_CONST(208);
        rider = mPlayer;
        x = mPos.x;
        rider->mPos.x = x;
        rider->mPos.y = y;
        rider->mPos.z = z;
        if (mLoadStep < LOAD_STEP_WAIT_FOR_SHOT) {
            s16 angleY = mAngle.y;
            s16 angleX = mAngle.x;
            rider = mPlayer;
            rider->mAngle.x = angleX;
            rider->mAngle.y = angleY;
            rider->mAngle.z = 0;
            angleY = mAngle.y;
            angleX = mAngle.x;
            rider = mPlayer;
            rider->mPrevAngle.x = angleX;
            rider->mPrevAngle.y = angleY;
            rider->mPrevAngle.z = 0;
        }
    }

    switch (mLoadStep) {
    case LOAD_STEP_RISE:
        mPos.y += FX32_CONST(10);
        if (mPos.y < mSpawnPos.y)
            break;
        mPos.y = mSpawnPos.y;
        mLoadStep++;
        mTimer = 0;
        quakePos.x = mPos.x;
        quakePos.y = mPos.y;
        quakePos.z = mPos.z;
        Earthquake(quakePos, FX32_CONST(500));
        Sound::PlayBank3(NCS_SE_SCT_THO_SET1, mCamSpacePos);
        break;

    case LOAD_STEP_TURN:
        if (mTimer <= CNN_LOAD_DELAY)
            break;
        if (!ApproachLinear(mAngle.y, mTargetAngleY, CNN_LOAD_TURN_STEP))
            break;
        mLoadStep++;
        mTimer = 0;
        Sound::PlayBank3(NCS_SE_SCT_THO_SET1_1, mCamSpacePos);
        break;

    case LOAD_STEP_TILT_UP:
        if (mTimer <= CNN_LOAD_DELAY)
            break;
        if (!ApproachLinear(mAngle.x, DEG(45), CNN_LOAD_TURN_STEP))
            break;
        if (!Player_StartCannonAim(mPlayer))
            break;
        Sound::PlayBank3(NCS_SE_SCT_THO_SET2, mCamSpacePos);
        mTimer = 0;
        mLoadStep++;
        break;

    case LOAD_STEP_WAIT_FOR_SHOT:
        mAngle.y = GetAngleToCamera(mPlayer->mPlayerNo) + DEG(90);
        if (!mPlayer->IsBeingShotOutOfCannon())
            break;
        mLoadStep++;
        mTimer = 0;
        break;

    case LOAD_STEP_LOWER: {
        u8 settled = 0;
        mPos.y -= FX32_CONST(50);
        if (ApproachLinear(mAngle.x, 0, CNN_SETTLE_STEP))
            settled++;
        if (ApproachLinear(mAngle.y, mHomeAngleY, CNN_SETTLE_STEP))
            settled++;
        if (settled != 2)
            break;
        if (mPos.y > mSpawnPos.y - FX32_CONST(400))
            break;
        mState = STATE_WAIT_FOR_RIDER;
        mdCcAc_c.flags &= ~DCC_DISABLED;
        mPos.y = mSpawnPos.y - FX32_CONST(400);
        mPlayer = 0;
        mAngle.y = mHomeAngleY;
        mPrevAngle.y = mAngle.y;
        break;
    }
    }

    mTimer++;
}

void daCnn_c::UpdateModel() {
    u16 pitch = mAngle.x;
    s16 yaw = mAngle.y;
    ModelBone *bones;

    Matrix4x3_FromTranslation(&mModel.mat4x3, mPos.x >> 3, mPos.y >> 3, mPos.z >> 3);

    bones = mModel.data.bones;

    bones[0].rotY = yaw;
    bones[1].rotX = pitch;
    bones[1].transX = 0;
    bones[1].transY = mBarrelRestY + (mRecoil * FX_CosIdx(pitch >> 4)) / 0x1000;
    bones[1].transZ = (mRecoil * FX_SinIdx(pitch >> 4)) / 0x1000;
}
