//cpp
/* Variant 2 starts sunk into the ground. When a player touches it, it climbs
 * them in, rises, turns, tilts up, follows the camera until the player has
 * been shot out, then sinks again. The other variants aim at a random heading
 * near their home angle and, while a player is within 2048.0, fire a water
 * bomb (WATERBOMB, spawn parameter 3) and recoil; variant 1 never runs its
 * states and only holds its barrel up.
 * Behavior runs one of four states out of a pointer-to-member table that the
 * module's static initializer fills:
 *
 *   0 StateAim           ease the barrel to its target, then fire
 *   1 StateFire          count down, launch a water bomb, recoil
 *   2 StateWaitForRider  wait for a player to climb in
 *   3 StateLoad          rise, turn, shoot the player out
 *
 * THE DESTRUCTOR IS INLINE AND EMPTY in the class header, so this TU emits
 * _ZTV7daCnn_c, _ZTI7daCnn_c and _ZTS7daCnn_c with the inherited bases' RTTI
 * records, and D1 then D0 in the cartridge's order.
 *
 * FUNCTION ORDER IS DELIBERATELY THE REVERSE OF THE ROM'S. mwccarm 2004/b56
 * emits one .text section per function in the REVERSE of source order, so
 * the highest-address ROM function, the factory, is written FIRST here. Do
 * not reorder.
 *
 * The state, aim and pose names are descriptive; the cartridge keeps no
 * names for them. The state table's pointer-to-member records are still the
 * sinit's .data words, resolved to the mangled spellings through symbols.txt.
 * Leftover: UpdateModel and InitResources reach the model's bone
 *   records through raw offsets; BMD_Bone does not name those fields.
 * Leftover: the fire state's launch block keeps the legacy match's shape (a
 *   volatile velocity copy read through an opaque pointer, hand-hoisted
 *   sine/cosine operands); written plainly it schedules differently and
 *   grows 4 bytes. The load state keeps an unused Vector3 that holds the
 *   ROM's 0x1c frame. The smoke rotation is read as three u16 words: copied
 *   as a Vector3_16 the compiler loads it with ldrsh, the ROM with ldrh.
 * Leftover: the water bomb's model file handles (gWaterBombModelFile,
 *   d_a_wbm.cpp's; gAbukuModelFile, ov002's) and the particle rotation
 *   (sCnnUpAxis) are unnamed rows this TU does not own;
 *   Player_StartCannonAim / daPly_c::TryEnterCannonState is an unnamed
 *   daPly_c helper.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum d_a_cnn_AssetId { ASSET_HOUDAI_BMD = 0x045e };

#include "common.h"
#include "daCnn_c.h"
#include "daBmb_c.h"
#include "SharedFilePtr.h"
#include "daPly_c.h"
#include "Sound.h"
#include "math/Approach.h"
#include "math/CalcLib.h"
#include "math/MtxStack.h"
#include "Particle__System.h"
#include "ParticleIds.h"
#include "LevelRng.h"
#include "nitro/fx/fx_trig.h"
#include "sound_data.h"

/* daCnn_c::mState, the index into sCnnStates. */
#define STATE_AIM 0
#define STATE_FIRE 1
#define STATE_WAIT_FOR_RIDER 2
#define STATE_LOAD 3

/* daCnn_c::mLoadStep, the steps of StateLoad. */
#define LOAD_STEP_RISE 0
#define LOAD_STEP_TURN 1
#define LOAD_STEP_TILT_UP 2
#define LOAD_STEP_WAIT_FOR_SHOT 3
#define LOAD_STEP_LOWER 4

/* dActor_c::mFlags bits, after the bit table in include/dActor_c.h. */
#define MFLAG_CLIP_BEHAVIOR 0x1

typedef void (daCnn_c::*State)();

/* The two models the water bomb loads (d_a_wbm.cpp defines
   gWaterBombModelFile), which InitResources preloads for the bombs it fires. */
extern ModelFile gWaterBombModelFile;
extern ModelFile gAbukuModelFile;
/* The smoke particles' base rotation, x/y/z. */
extern u16 sCnnUpAxis[3];

/* local extern: arm9/ov002/ov102 C helpers with no shared header yet. The
   two daPly_c helpers are defined in d_a_ply_methods.cpp, the Bob-omb one in
   d_a_bmb.cpp. */
extern "C" {
int AngleDiff(int a, int b);
short GetAngleToCamera(int playerNo);

int Player_StartCannonAim(daPly_c *player);
}

/* ------------------------------------------------------------------------
 * The model handle and the state table's four member pointers, in
 * static-initializer order: the initializer constructs the handle, registers
 * its destructor, then copies the pointers from .data. InitResources feeds
 * the model to dExtSimpleModel_c::LoadFile.
 * ------------------------------------------------------------------------ */
ModelFile gHoudaiModelFile(ASSET_HOUDAI_BMD);

/* The member pointers the initializer copies into the table. Each record is one
   eight-byte {fn, adj} pair. */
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
    kBobOmbActorID = 0xce,    /* BOMBHEI */
    kWaterBombActorID = 0xd0, /* WATERBOMB */
};

#define CNN_PITCH_RANGE_MASK 0xfff
#define CNN_PITCH_MIN 0x1000 /* the target pitch is this plus a random 0..0xfff */
#define CNN_YAW_RANGE_MASK 0x3fff
#define CNN_AIM_STEP 0x100
#define CNN_FIRE_FRAMES 120
#define CNN_SHOT_FRAME 60 /* mTimer value at which the ball is spawned */
#define CNN_BALL_SPAWN_PARAM 3 /* spawnParam */
#define CNN_SHOT_SPEED 100 /* units per frame, times the sine or cosine of the barrel pitch */
#define CNN_LOAD_DELAY 10
#define CNN_LOAD_TURN_STEP 0x200
#define CNN_SETTLE_STEP 0x800

/* -------------------------------------------------------------------------- */
daCnn_c *daCnn_c_classInit() {
    return new daCnn_c();
}

/* -------------------------------------------------------------------------- */
int daCnn_c::InitResources() {
    BMD_File *file = dExtSimpleModel_c::LoadFile(gHoudaiModelFile);
    mModel.SetFile(file, 1, -1);
    mBarrelRestY = mModel.data.bones[1].transY;
    mVariant = param1 & 3; /* param1's low two bits */
    mTimer = 0;
    mPos.y -= FX32_CONST(80);
    mSpawnPos.x = mPos.x;
    mSpawnPos.y = mPos.y;
    mSpawnPos.z = mPos.z;
    mHomeAngleY = mPrevAngle.y;
    mLoadStep = LOAD_STEP_RISE;

    if (mVariant != 2) { /* variant 2 skips this block */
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

/* -------------------------------------------------------------------------- */
int daCnn_c::Behavior() {
    if (mVariant != 1)
        (this->*sCnnStates[mState])();

    UpdateModel();
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    return 1;
}

/* -------------------------------------------------------------------------- */
int daCnn_c::Render() {
    if (mState == STATE_LOAD && mLoadStep >= LOAD_STEP_WAIT_FOR_SHOT)
        return 1;

    mModel.UpdateVerts();
    mModel.Render(0);
    return 1;
}

/* -------------------------------------------------------------------------- */
int daCnn_c::CleanupResources() {
    gHoudaiModelFile.Release();
    gWaterBombModelFile.Release();
    gAbukuModelFile.Release();
    return 1;
}

/* -------------------------------------------------------------------------- */
/* Pick the next aim: a random pitch in 0x1000..0x1fff and a random heading
   within a quarter turn either side of home, at least 0x800 from the current
   heading. */
void daCnn_c::PickNextAim() {
    int angleY;
    mTargetPitch = (((unsigned int)RandomIntInternal(&gActorRng.value) >> 16 & CNN_PITCH_RANGE_MASK) + CNN_PITCH_MIN);
    angleY = mAngle.y;
    do {
        mTargetAngleY = (mHomeAngleY + DEG(315) +
                         ((unsigned int)RandomIntInternal(&gActorRng.value) >> 16 & CNN_YAW_RANGE_MASK));
    } while (AngleDiff(angleY, mTargetAngleY) < DEG(11.25));
}

/* -------------------------------------------------------------------------- */
/* State 0, aim. */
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

/* -------------------------------------------------------------------------- */
/* State 1, fire: while a player is within 2048.0, count down; at 60 launch a
   water bomb out of the barrel with a puff of smoke and kick the barrel back,
   and at 0 pick a new aim. The barrel slides back under mRecoilSpeed and
   springs home. */
void daCnn_c::StateFire() {
    Vector3_16 rot;
    Vector3 pos;
    /* The launch block keeps the legacy match's statement shape: the
       sine/cosine operands are hoisted by hand and the ball's velocity is
       read through an opaque pointer into a volatile copy. Written as plain
       member expressions the block schedules differently and grows 4 bytes.
       A Vector3 copy of mSpeed drops the stores (0x2ac / 0x2b0 against 0x2bc). */
    /* Kept: an inline TwoStepsAhead(out, from, step) helper fed a Vector3 copy, an
       assigned copy or &ball->mSpeed, and a plain int[3], are 0x2ac, 0x2c0, 0x2ac and 0x2b0
       against 0x2bc. */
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

        /* The muzzle is two frames of the ball's travel out from the spawn
           point. */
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

/* -------------------------------------------------------------------------- */
/* State 2, wait: when a player touches the collider, climb them in and start
   the load sequence. A player carrying a Bob-omb has it handed to
   daBmb_c::Explode instead. */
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

/* -------------------------------------------------------------------------- */
/* State 3, the load sequence. The rider is pinned 208.0 above the cannon
   (and turned with it until step 3) while the cannon
     0  rises out of the ground to its spawn height and shakes the camera,
     1  turns to mTargetAngleY,
     2  tilts its barrel up and hands the rider over to Player_StartCannonAim,
     3  follows the camera until the rider has been shot out,
     4  sinks back into the ground and returns to waiting. */
void daCnn_c::StateLoad() {
    /* Never used, but it holds the frame at the ROM's 0x1c with quakePos at
       sp+0xc; without it the frame is 0xc. */
    Vector3 pos;
    Vector3 quakePos;

    if (mLoadStep < LOAD_STEP_LOWER) {
        daPly_c *rider;
        int x, y, z;
        /* z first (statement order) colors y into r2 like the ROM */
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
        if (settled != 2) /* both axes are back at their rest angle */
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

/* -------------------------------------------------------------------------- */
/* Place the model and pose the barrel: yaw on the root bone, pitch and the
   recoil slide on the barrel bone. */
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

/* NOT WRITTEN HERE ON PURPOSE. The inline destructor in the header
   emits D1 then D0 -- the cartridge's order -- and no D2. */
