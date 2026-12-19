#include "game/actors/boss/bowser_fire.h"
#include "game/actor/spawn_params.h"
#include "base_types.h"
#include "game/game_common.h"
#include "game/game_decls.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/collision/terrain_query_ground.h"
#include "game/actor/game_actor.h"
#include "game/actors/boss/bowser.h"
#include "game/player/player_actor.h"
#include "engine/save/save_file.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/course_random.h"
#include "engine/math/calc.h"
#include "audio/sound_player.h"

#define KPA_FIRE_SHADOW_RADIUS_MUL 0x10

#define KPA_FIRE_VARIANT_PARAM_MASK 7
#define KPA_FIRE_SUB_VARIANT_PARAM_SHIFT 4
#define KPA_FIRE_SUB_VARIANT_PARAM_MASK 3

#define KPA_FIRE_SHADOW_ALPHA 15
#define KPA_FIRE_WOBBLE_PERIOD_MASK 0x3f
#define KPA_FIRE_PARTICLE_SCALE 0xc
#define KPA_FIRE_CALLBACK_SCALE 0x7fff
#define KPA_FIRE_BOWSER_STATE_BREATH_ANIM 0xf
#define KPA_FIRE_CAP_DROP_CHANCE 2
#define KPA_FIRE_FLIGHT_MAX_FRAMES 0x1c2
#define KPA_FIRE_BOUNCE_MAX_FRAMES 0x96
#define KPA_FIRE_SPLIT_DELAY_FRAMES 0x14
#define KPA_FIRE_SPRAY_PITCH_FRAMES 60
#define KPA_FIRE_SPRAY_LANDING_ODDS 17
#define KPA_FIRE_TOSS_HORZ_SPEED 30
#define KPA_FIRE_CAP_MASK 0xff
#define KPA_FIRE_SOUND_BANK 3
#define KPA_FIRE_MOUTH_ROW_SHORTS 5
#define KPA_FIRE_MOUTH_FORWARD 0x14
#define KPA_FIRE_MOUTH_UP 0x5a
#define KPA_FIRE_MOUTH_PITCH 0x818
#define KPA_FIRE_MOUTH_YAW 0x4700
#define KPA_FIRE_NUM_CHARACTERS 3
#define KPA_FIRE_CAP_TYPE 0xb
#define KPA_FIRE_CAP_CHARACTER_SHIFT 8
#define KPA_FIRE_RAND_RANGE 10
#define KPA_FIRE_RAND_FRAC_MASK 0xfff
#define KPA_FIRE_FRAMES_PER_SCALE 10
#define KPA_FIRE_MIN_GROW_FRAMES 5
#define KPA_FIRE_SPRAY_GROWTH 0x255
#define KPA_FIRE_SPRAY_DIVISOR 896
#define KPA_FIRE_SPLIT_COUNT 3
#define KPA_FIRE_SUB_SPLIT_A 1
#define KPA_FIRE_SUB_SPLIT_B 2
#define PARTICLE_FLAME_A2 0xa2

typedef void (dActor_c::*PMF)();
struct Entry { PMF pmf; };

enum {
    ACTOR_PLAYER = 191,
    ACTOR_OBJ_MARIO_CAP = 269,
    ACTOR_KOOPA = 279,
    ACTOR_KOOPAFIRE = 280,
    ACTOR_COIN = 288
};

enum {
    VARIANT_MOUTH = 0,
    VARIANT_GROW = 1,
    VARIANT_FLIGHT = 2,
    VARIANT_SCATTER = 3,
    VARIANT_BOUNCING = 4,
    VARIANT_SPRAY = 5,
    VARIANT_FALL = 6,
    VARIANT_TOSS_UP = 7
};

#define FIRE_PARAM(variant, sub) (((sub) << 4) | (variant))

enum {
    PARTICLE_SCALED_9A = 0x9a,
    PARTICLE_VARIANT_4 = 0xa6
};

enum { SOUND_ID_MOUTH = 0x180 };

extern "C" {
extern Entry sUpdateByVariant[];
extern PMF sInitByVariant[];

extern const int sTerminalVelocityBySubVariant[] = {-0x8000, -0x6000, -0x6000};
extern const int sFlightParticleBySubVariant[] = {0xa2, 0xa4, 0xa4};
extern const u16 sMouthPoseRows[] = {
    0x0000, 0x00e5, 0x008b, 0xffff, 0x0803, 0x0000, 0x00e0, 0x0090, 0xffff, 0x08c0, 0x0000, 0x00de,
    0x0093, 0xffff, 0x0928, 0x0000, 0x00dd, 0x0094, 0xffff, 0x099d, 0x0000, 0x00dd, 0x0095, 0xffff,
    0x0a16, 0x0000, 0x00dd, 0x0096, 0xffff, 0x0a8d, 0x0000, 0x00dd, 0x0096, 0xffff, 0x0af6, 0x0000,
    0x00de, 0x0096, 0xffff, 0x0b4a, 0x0000, 0x00de, 0x0096, 0xffff, 0x0b84, 0x0000, 0x00de, 0x0095,
    0x020a, 0x0ba0, 0x0000, 0x00df, 0x0095, 0x0524, 0x0b9e, 0x0000, 0x00e1, 0x0094, 0x07ec, 0x0b84,
    0x0000, 0x00e2, 0x0093, 0x0a3f, 0x0b57, 0x0000, 0x00e3, 0x0091, 0x0bfb, 0x0b1f, 0x0000, 0x00e4,
    0x0090, 0x0d00, 0x0ae5, 0x0000, 0x00e6, 0x008e, 0x0d6f, 0x0aa0, 0x0000, 0x00e8, 0x008c, 0x0d8b,
    0x0a48, 0x0000, 0x00e9, 0x008a, 0x0d5d, 0x09de, 0x0000, 0x00ec, 0x0088, 0x0ced, 0x096a, 0x0000,
    0x00ee, 0x0086, 0x0c49, 0x08ea, 0x0000, 0x00ef, 0x0084, 0x0b76, 0x0863, 0x0000, 0x00f1, 0x0082,
    0x0a80, 0x07d9, 0x0000, 0x00f4, 0x0080, 0x0970, 0x074e, 0x0000, 0x00f6, 0x007d, 0x084e, 0x06c7,
    0x0000, 0x00f8, 0x007a, 0x0723, 0x0649, 0x0000, 0x00fb, 0x0078, 0x05f8, 0x05d7, 0x0000, 0x00fd,
    0x0075, 0x04d6, 0x0579, 0x0000, 0x00fe, 0x0072, 0x03c3, 0x0532, 0x0000, 0x0100, 0x006f, 0x02c9,
    0x0509, 0x0000, 0x0103, 0x006c, 0x01f0, 0x0504, 0x0000, 0x0105, 0x0069, 0x0141, 0x0525, 0x0000,
    0x0106, 0x0067, 0x00c3, 0x0572, 0x0000, 0x0108, 0x0064, 0x006e, 0x0619, 0x0000, 0x010b, 0x0061,
    0x0032, 0x0734, 0x0000, 0x010c, 0x005f, 0x000c, 0x08af, 0x0000, 0x010d, 0x005d, 0xffff, 0x0a74,
    0x0000, 0x0110, 0x005a, 0xffff, 0x0c70, 0x0000, 0x0111, 0x0058, 0xffff, 0x0e8e, 0x0000, 0x0112,
    0x0056, 0x0014, 0x10b6, 0x0000, 0x0113, 0x0054, 0x0032, 0x12da, 0x0000, 0x0114, 0x0052, 0x006e,
    0x14b0, 0x0000, 0x0116, 0x0050, 0x00c3, 0x1694, 0x0000, 0x0118, 0x004e, 0x0111, 0x1870, 0x0000,
};
}

daKpaFire_c *daKpaFire_c_classInit(void) {
    return new daKpaFire_c;
}

extern "C" SpawnInfo<daKpaFire_c> g_profile_KOOPAFIRE = {daKpaFire_c_classInit,
                                                         0x0118,
                                                         0x0090,
                                                         0x00000002,
                                                         0x00050000,
                                                         0x00050000,
                                                         0x01000000,
                                                         0x00800000};

int daKpaFire_c::InitResources()
{
    Vector3 pos;

    if (this->mShadowModel.InitCylinder() == 0)
        return 0;

    this->mdCcAc_c.Init(this, FX32_CONST(40), FX32_CONST(80), DCC_CHAR_MOVEMENT | DCC_ENEMY,
                        0);
    this->mWithMeshClsn.Init(
        this, FX32_CONST(50), FX32_CONST(50), 0,
        0);

    this->mVertAccel = -FX32_CONST(4);
    this->mTerminalVelocity = -FX32_CONST(30);
    this->mVariant = this->param1 & KPA_FIRE_VARIANT_PARAM_MASK;
    this->mFrameCount = 0;
    if (this->mVariant == VARIANT_MOUTH)
        this->mDropsShadow = 0;
    else
        this->mDropsShadow = 1;
    this->mLanded = 0;
    this->mSubVariant = (this->param1 >> KPA_FIRE_SUB_VARIANT_PARAM_SHIFT) & KPA_FIRE_SUB_VARIANT_PARAM_MASK;
    if (this->mVariant == VARIANT_MOUTH)
        this->mdCcAc_c.flags |= DCC_DISABLED;
    this->mFireScale = FX32_CONST(2.0);
    this->mParticleHandle2 = 0;
    this->mParticleHandle = this->mParticleHandle2;
    this->mKpaUniqueID = 0;

    dBgCh_Gnd gnd;
    {
        int y;
        pos.x = this->mPos.x;
        y = this->mPos.y;
        pos.y = y;
        pos.z = this->mPos.z;
        pos.y = y + FX32_CONST(50);
    }
    gnd.SetObjAndPos(pos, 0);
    if (gnd.DetectClsn())
        this->mGroundY = gnd.clsnY;
    else
        this->mGroundY = this->mPos.y;

    (this->*sInitByVariant[this->mVariant])();

    this->mSoundHandle = 0;
    this->mSoundID = 0;
    return 1;
}

int daKpaFire_c::Behavior()
{
    mTickCount += 1;
    (this->*sUpdateByVariant[mVariant].pmf)();
    mFrameCount += 1;
    if (mVertAccel != 0) {
        dBgCh_Actr_UpdateDiscreteNoLava_veneer(&mWithMeshClsn);
        if (mVariant != VARIANT_BOUNCING) {
            if (mWithMeshClsn.IsOnGround() != 0) {
                mSpeed.y = 0;
                mVertAccel = 0;
            }
        }
    }
    BurnPlayer();
    UpdateShadow();
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    return 1;
}

int daKpaFire_c::Render()
{
    return 1;
}

int daKpaFire_c::CleanupResources()
{
    return 1;
}

void daKpaFire_c::UpdateShadow() {
    if (mDropsShadow == 0)
        return;
    Matrix4x3_FromTranslation(&gScratchMtx, mPos.x >> 3, mGroundY >> 3, mPos.z >> 3);
    mShadowMat = gScratchMtx;
    DropShadowRadHeight(mShadowModel, mShadowMat, mShadowRadiusMul * mFireScale, FX32_CONST(30), KPA_FIRE_SHADOW_ALPHA);
}

void daKpaFire_c::UpdateRideMouth() {
    daKpa_c *koopa;
    int n;
    int yaw;
    const u16 *t;
    int s1;
    int s0;
    Vector3 kpaPos;
    int side;
    int fwd;

    koopa = (daKpa_c *)dActor_c::FindWithID(this->mKpaUniqueID);
    if (koopa == 0) {
        this->MarkForDestruction();
        return;
    }

    if (koopa->mState != KPA_FIRE_BOWSER_STATE_BREATH_ANIM)
        return;

    n = koopa->GetMouthFireRow();
    if (n < 0)
        return;

    yaw = (u16)koopa->mAngle.y;
    s1 = FX_CosIdx(yaw >> 4);
    s0 = FX_SinIdx(yaw >> 4);
    {
        const Vector3 &p = koopa->mPos;
        kpaPos = p;
    }
    t = sMouthPoseRows;

    if (n == koopa->mAnmModel.GetFrameCount())
        n = 0;

    t += n * KPA_FIRE_MOUTH_ROW_SHORTS;

    if (this->mSoundID != SOUND_ID_MOUTH)
        this->mSoundHandle = 0;
    this->mSoundID = SOUND_ID_MOUTH;
    this->mSoundHandle =
        Sound::PlayLong(this->mSoundHandle, KPA_FIRE_SOUND_BANK, this->mSoundID, this->mCamSpacePos, 0);

    side = t[0];
    fwd = t[2] + KPA_FIRE_MOUTH_FORWARD;
    this->mPos.x = kpaPos.x + (fwd * s0 + side * s1);
    this->mPos.y = kpaPos.y + ((t[1] - KPA_FIRE_MOUTH_UP) << 12);
    this->mPos.z = kpaPos.z + (fwd * s1 - side * s0);
    this->mPrevAngle.x = (short)(t[4] + KPA_FIRE_MOUTH_PITCH);
    this->mPrevAngle.y = (short)(t[3] + yaw - KPA_FIRE_MOUTH_YAW);

    if (n & 1)
        return;

    dActor_c::Spawn(ACTOR_KOOPAFIRE, FIRE_PARAM(VARIANT_SPRAY, 0), this->mPos, &this->mPrevAngle, this->mAreaId,
                    -1);
}

void daKpaFire_c::EndBurnOut() {
    Particle::System::NewSimple(kPtclFlameOutPuff, mPos.x, mPos.y, mPos.z);
    this->MarkForDestruction();

    if ((((u32)RandomIntInternal(&gActorRng.value) >> 0x10) % 10) >= KPA_FIRE_CAP_DROP_CHANCE) {
        return;
    }

    {
        daPly_c *player = this->ClosestPlayer();
        daKpa_c* koopa;
        if (player != 0 && player->param1 == PLAYER_CHAR_YOSHI &&
            (koopa = (daKpa_c*)dActor_c::FindWithActorID(ACTOR_KOOPA, 0)) != 0 &&
            koopa->mCapActorAlive == 0) {
            int chr;
            int idx;
            int mask = 0;
            for (chr = 0; chr < KPA_FIRE_NUM_CHARACTERS; chr++) {
                if (SaveData::IsCharacterUnlocked(chr) != 0) {
                    mask = (mask | (1 << chr)) & KPA_FIRE_CAP_MASK;
                }
            }
            do {
                idx = ((u32)RandomIntInternal(&gActorRng.value) >> 0x10) % KPA_FIRE_NUM_CHARACTERS;
            } while ((mask & (1 << idx)) == 0);
            {
                dActor_c *spawned = dActor_c::Spawn(ACTOR_OBJ_MARIO_CAP, (idx << KPA_FIRE_CAP_CHARACTER_SHIFT) | KPA_FIRE_CAP_TYPE,
                                                    this->mPos, &this->mAngle, this->mAreaId, -1);
                if (spawned != 0) {
                    koopa->mCapActorAlive = 1;
                }
            }
            return;
        }
    }

    {
        dActor_c *spawned = dActor_c::Spawn(ACTOR_COIN, 0, this->mPos, 0, this->mAreaId, -1);
        if (spawned != 0) {
            spawned->mSpeed.x = 0;
            spawned->mSpeed.y = 0;
            spawned->mSpeed.z = 0;
        }
    }
}

int daKpaFire_c::FrameCountExceeds(unsigned int n) {
    return mFrameCount > n;
}

void daKpaFire_c::InitFall() {
    unsigned int r;
    this->mPrevAngle.y = (short)((unsigned int)RandomIntInternal(&gActorRng.value) >> 0x10);
    r = (unsigned int)RandomIntInternal(&gActorRng.value) >> 0x10;
    if (r % KPA_FIRE_RAND_RANGE < KPA_FIRE_CAP_DROP_CHANCE)
        this->mSpeed.y = FX32_CONST(30);
    else
        this->mSpeed.y = FX32_CONST(10);
    this->mHorzSpeed = FX32_CONST(5);
    this->mVertAccel = -FX32_CONST(1.0);
    this->mFireScale =
        (int)(((unsigned int)RandomIntInternal(&gActorRng.value) >> 16) & KPA_FIRE_RAND_FRAC_MASK) + FX32_CONST(1);
    this->mShadowRadiusMul = KPA_FIRE_SHADOW_RADIUS_MUL;
}

void daKpaFire_c::InitTossUp() {
    unsigned int r = RandomIntInternal(&gActorRng.value);
    this->mPrevAngle.y = r >> 0x10;
    this->mSpeed.y = FX32_CONST(10);
    this->mHorzSpeed = 0;
    this->mFireScale = FX32_CONST(6.0);
    this->mShadowRadiusMul = KPA_FIRE_SHADOW_RADIUS_MUL;
}

void daKpaFire_c::ApplySideWobble() {
    s16 phase = ((mTickCount + mPhaseOffset) & KPA_FIRE_WOBBLE_PERIOD_MASK) << 10;
    mPos.x += ((FX_SinIdx((u16)mPrevAngle.y >> 4) * FX_SinIdx((u16)phase >> 4)) << 2) / 0x1000;
    mPos.z += ((FX_CosIdx((u16)mPrevAngle.y >> 4) * FX_CosIdx((u16)phase >> 4)) << 2) / 0x1000;
}

void daKpaFire_c::UpdateFallAndBurn() {
    this->UpdatePos(0);
    if (this->mSpeed.y < -FX32_CONST(4))
        this->mSpeed.y = -FX32_CONST(4);

    if (this->mLanded == 0) {
        this->mParticleHandle =
            Particle::System::NewCleanParticle(this->mParticleHandle, kPtclFlameSmall, this->mPos.x,
                                               this->mPos.y + FX32_CONST(55), this->mPos.z, 0);
        this->mdCcAc_c.flags |= DCC_DISABLED;
        ApplySideWobble();
        if (this->mWithMeshClsn.IsOnGround()) {
            this->mLanded++;
            if (this->mVariant == VARIANT_TOSS_UP) {
                this->mFireScale = FX32_CONST(6.0);
            } else {
                this->mFireScale =
                    ((u32)RandomIntInternal(&gActorRng.value) >> 16 & KPA_FIRE_RAND_FRAC_MASK) * 2 + FX32_CONST(6);
            }
            this->mHorzSpeed = 0;
            this->mSpeed.y = 0;
            this->mVertAccel = 0;
            this->mParticleHandle2 = 0;
            this->mParticleHandle = this->mParticleHandle2;
        }
    } else {
        KeepParticlePair(kPtclFlame, 1, this->mFireScale * KPA_FIRE_PARTICLE_SCALE);
        this->mdCcAc_c.flags &= ~DCC_DISABLED;
        if (this->mFrameCount > this->mFireScale * KPA_FIRE_FRAMES_PER_SCALE / FX32_CONST(1) + KPA_FIRE_MIN_GROW_FRAMES) {
            this->mFireScale -= FX32_CONST(0.15);
            if (this->mFireScale <= 0)
                EndBurnOut();
        }
    }
    if (this->mPos.y < 0)
        this->MarkForDestruction();
}

void daKpaFire_c::InitSpray() {
    this->mHorzSpeed = KPA_FIRE_TOSS_HORZ_SPEED;
    this->mFireScale = FX32_CONST(2.0);
    this->mShadowRadiusMul = KPA_FIRE_SHADOW_RADIUS_MUL;
}

void daKpaFire_c::UpdateSpray() {
    if (mFireScale < FX32_CONST(5.0))
        mFireScale += KPA_FIRE_SPRAY_GROWTH;
    if (mPrevAngle.x > DEG(11.25))
        mPrevAngle.x -= DEG(2.8125);

    mSpeed.x =
        FX_CosIdx((u16)mPrevAngle.y >> 4) * (mHorzSpeed * FX_SinIdx((u16)mPrevAngle.x >> 4)) / KPA_FIRE_SPRAY_DIVISOR;
    mSpeed.y = -mHorzSpeed * FX_SinIdx((u16)mPrevAngle.x >> 4);
    mSpeed.z =
        FX_SinIdx((u16)mPrevAngle.y >> 4) * (-mHorzSpeed * FX_SinIdx((u16)mPrevAngle.x >> 4)) / KPA_FIRE_SPRAY_DIVISOR;
    mPos.x += mSpeed.x;
    mPos.y += mSpeed.y;
    mPos.z += mSpeed.z;

    KeepParticlePair(PARTICLE_SCALED_9A, 1, mFireScale * KPA_FIRE_PARTICLE_SCALE);
    if (mWithMeshClsn.IsOnGround() != 0) {
        u32 rnd = RandomIntInternal(&gActorRng.value);
        unsigned int roll = rnd >> 16;
        if (roll % KPA_FIRE_SPRAY_LANDING_ODDS != 0)
            dActor_c::Spawn(ACTOR_KOOPAFIRE, FIRE_PARAM(VARIANT_FALL, 0), mPos, 0, mAreaId, -1);
        MarkForDestruction();
    }
    if (mFrameCount < KPA_FIRE_SPRAY_PITCH_FRAMES)
        return;
    MarkForDestruction();
}

void daKpaFire_c::InitFlight() {
    unsigned int r;
    this->mPrevAngle.y = (short)(((unsigned int)RandomIntInternal(&gActorRng.value)) >> 0x10);
    if (this->mSubVariant != 0) {
        r = ((unsigned int)RandomIntInternal(&gActorRng.value)) >> 0x10;
        this->mHorzSpeed = (int)((r % KPA_FIRE_RAND_RANGE) << 0xc) >> 1;
    } else {
        r = ((unsigned int)RandomIntInternal(&gActorRng.value)) >> 0x10;
        this->mHorzSpeed = (int)((r % KPA_FIRE_RAND_RANGE) * FX32_CONST(7)) >> 1;
    }

    r = ((unsigned int)RandomIntInternal(&gActorRng.value)) >> 0x10;
    this->mSpeed.y = (r % KPA_FIRE_RAND_RANGE) << 0xc;
    this->mVertAccel = -FX32_CONST(1.0);

    this->mPhaseOffset = (short)(((unsigned int)RandomIntInternal(&gActorRng.value)) >> 0x10);
    this->mTerminalVelocity = sTerminalVelocityBySubVariant[this->mSubVariant];
    this->mFireScale = FX32_CONST(2.0);
    this->mShadowRadiusMul = KPA_FIRE_SHADOW_RADIUS_MUL;
}

void daKpaFire_c::UpdateFlight() {
    KeepParticlePair(sFlightParticleBySubVariant[this->mSubVariant], 0, FX32_CONST(70));
    ApplySideWobble();
    if (this->FrameCountExceeds(KPA_FIRE_FLIGHT_MAX_FRAMES))
        this->MarkForDestruction();
    this->UpdatePos(0);
    if (this->mWithMeshClsn.IsOnGround()) {
        if (this->mSubVariant == 0)
            dActor_c::Spawn(ACTOR_KOOPAFIRE, FIRE_PARAM(VARIANT_TOSS_UP, 0), this->mPos, 0, this->mAreaId, -1);
        else
            dActor_c::Spawn(ACTOR_KOOPAFIRE, FIRE_PARAM(VARIANT_SCATTER, 0), this->mPos, 0, this->mAreaId, -1);
        this->MarkForDestruction();
    } else {
        if (this->mPos.y >= 0)
            return;
        this->MarkForDestruction();
    }
}

void daKpaFire_c::InitGrow() {
    this->mSpeed.y = FX32_CONST(7);
    this->mHorzSpeed = FX32_CONST(17.5);
    this->mFireScale = FX32_CONST(2.0);
    this->mVertAccel = FX32_CONST(1.0);
    this->mPhaseOffset = (unsigned int)RandomIntInternal(&gActorRng.value) >> 0x10;
    this->mShadowRadiusMul = KPA_FIRE_SHADOW_RADIUS_MUL;
}

void daKpaFire_c::UpdateGrowAndSplit() {
    int i;
    daKpaFire_c* child;
    if (this->mFireScale < FX32_CONST(5.0)) {
        this->mFireScale += FX32_CONST(0.125);
    }
    this->UpdatePos(0);
    KeepParticlePair(PARTICLE_SCALED_9A, 1, FX32_CONST(120));
    if (this->mFrameCount <= KPA_FIRE_SPLIT_DELAY_FRAMES)
        return;
    if (this->mSubVariant == 0) {
        for (i = 0; i < KPA_FIRE_SPLIT_COUNT; i++) {
            child = (daKpaFire_c *)dActor_c::Spawn(ACTOR_KOOPAFIRE, FIRE_PARAM(VARIANT_FLIGHT, 0), this->mPos,
                                                   &this->mPrevAngle, this->mAreaId, -1);
            child->mFireScale = FX32_CONST(5.0);
        }
    } else {
        child = (daKpaFire_c *)dActor_c::Spawn(ACTOR_KOOPAFIRE, FIRE_PARAM(VARIANT_FLIGHT, KPA_FIRE_SUB_SPLIT_A), this->mPos,
                                               &this->mPrevAngle, this->mAreaId, -1);
        child->mFireScale = FX32_CONST(8.0);
        child = (daKpaFire_c *)dActor_c::Spawn(ACTOR_KOOPAFIRE, FIRE_PARAM(VARIANT_FLIGHT, KPA_FIRE_SUB_SPLIT_B), this->mPos,
                                               &this->mPrevAngle, this->mAreaId, -1);
        child->mFireScale = FX32_CONST(8.0);
    }
    this->MarkForDestruction();
}

void daKpaFire_c::InitBounce() {
    this->mSpeed.y = FX32_CONST(30);
    this->mHorzSpeed = FX32_CONST(15);
    this->mPhaseOffset = (unsigned int)RandomIntInternal(&gActorRng.value) >> 16;
    this->mWithMeshClsn.SetLimMovFlag();
    this->mShadowRadiusMul = KPA_FIRE_SHADOW_RADIUS_MUL;
}

void daKpaFire_c::UpdateBounce() {
    daKpa_c* koopa;
    if (this->mFrameCount == 0) {
        dActor_c* found = dActor_c::FindWithActorID(ACTOR_KOOPA, 0);
        koopa = (daKpa_c*)found;
        this->mKpaUniqueID = koopa->uniqueID;
    } else {
        koopa = (daKpa_c *)dActor_c::FindWithID(this->mKpaUniqueID);
    }
    if (this->mWithMeshClsn.JustHitGround() != 0) {
        this->mSpeed.y = FX32_CONST(30);
    }
    this->UpdatePos(0);
    KeepParticlePair(PARTICLE_VARIANT_4, 0, FX32_CONST(50));
    if (this->FrameCountExceeds(KPA_FIRE_BOUNCE_MAX_FRAMES) != 0) {
        this->MarkForDestruction();
    }
    if (koopa == 0) return;
    if (koopa->mHoldState != 0) return;
    if (Vec3_HorzDist(&this->mPos, &koopa->mPos) >= FX32_CONST(150))
        return;
    this->MarkForDestruction();
}

void daKpaFire_c::UpdateScatter() {
    dActor_c* player;
    if (this->mFrameCount != 0)
        return;
    player = this->ClosestPlayer();
    if (player == 0) return;
    this->mPrevAngle.y = Vec3_HorzAngle(&this->mPos, &player->mPos);
    this->mFireScale = FX32_CONST(5.0);
    {
        int i = 0;
        int ang = 0;
        do {
            daKpaFire_c *child = (daKpaFire_c *)dActor_c::Spawn(ACTOR_KOOPAFIRE, FIRE_PARAM(VARIANT_BOUNCING, 0),
                                                                this->mPos, 0, this->mAreaId, -1);
            short heading = this->mPrevAngle.y + ang;
            child->mPrevAngle.x = 0;
            child->mPrevAngle.y = heading;
            child->mPrevAngle.z = 0;
            child->mFireScale = this->mFireScale;
            i++;
            ang += DEG(120);
        } while (i < KPA_FIRE_SPLIT_COUNT);
    }
    this->MarkForDestruction();
}

void daKpaFire_c::InitNoCylinder() {
    this->mdCcAc_c.flags |= DCC_DISABLED;
    this->mFireScale = FX32_CONST(2.0);
    this->mShadowRadiusMul = KPA_FIRE_SHADOW_RADIUS_MUL;
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

void daKpaFire_c::BurnPlayer() {
    unsigned int id = mdCcAc_c.otherOwner;
    if (id == 0)
        return;
    daPly_c *player = (daPly_c *)dActor_c::FindWithID(id);
    if (player == 0) return;

    if (!IsPlayerActor(player))
        return;
    if (player->mIsMetal != 0) return;
    if (player->mIsVanish != 0) return;
    player->Burn();
}

void daKpaFire_c::KeepParticlePair(u32 kind, int resize, int yOffset) {
    Particle::System *sys;

    if (kind == PARTICLE_FLAME_A2 || kind == kPtclFlameBlue) {
        this->mParticleHandle = Particle::System::NewCleanParticle(
            this->mParticleHandle, kind, this->mPos.x, this->mPos.y + yOffset, this->mPos.z, 0);
    } else {
        this->mParticleHandle = Particle::System::New(this->mParticleHandle, kind, this->mPos.x,
                                                      this->mPos.y + yOffset, this->mPos.z, 0, 0);
    }

    if (this->mParticleHandle != 0 && resize != 0) {
        sys = Particle::System::FromUniqueID(this->mParticleHandle);
        if (this->mFireScale >= FX32_CONST(8.0)) {
            sys->callbackScale = KPA_FIRE_CALLBACK_SCALE;
        } else {
            sys->callbackScale = (short)this->mFireScale;
        }

        if (kind == PARTICLE_SCALED_9A) {
            sys->emitRadius = FX_MUL((this->mFireScale), FX32_CONST(2.5));
            sys->callbackVelocity = (short)FX_MUL((this->mFireScale), FX32_CONST(0.65));
        }
    }

    this->mParticleHandle2 = Particle::System::New(this->mParticleHandle2, kind + 1, this->mPos.x,
                                                   this->mPos.y + yOffset, this->mPos.z, 0, 0);
    if (this->mParticleHandle2 == 0)
        return;
    if (resize == 0)
        return;

    sys = Particle::System::FromUniqueID(this->mParticleHandle2);
    if (this->mFireScale >= FX32_CONST(8.0)) {
        sys->callbackScale = KPA_FIRE_CALLBACK_SCALE;
    } else {
        sys->callbackScale = (short)this->mFireScale;
    }

    if (kind != PARTICLE_SCALED_9A)
        return;

    sys->emitRadius = FX_MUL((this->mFireScale), FX32_CONST(2.5));
    sys->callbackVelocity = (short)FX_MUL((this->mFireScale), FX32_CONST(0.65));
}

extern PMF sInitBouncePmf;
extern PMF sInitFlightPmf;
extern PMF sUpdateFallAndBurnPmf;
extern PMF sInitNoCylinderPmf;
extern PMF sInitGrowPmf;
extern PMF sInitNoCylinderPmf2;
extern PMF sUpdateBouncePmf;
extern PMF sUpdateFlightPmf;
extern PMF sUpdateSprayPmf;
extern PMF sUpdateScatterPmf;
extern PMF sUpdateFallAndBurnPmf2;
extern PMF sUpdateGrowAndSplitPmf;
extern PMF sUpdateRideMouthPmf;
extern PMF sInitTossUpPmf;
extern PMF sInitFallPmf;
extern PMF sInitSprayPmf;

#pragma defer_codegen off
daKpaFire_c::~daKpaFire_c() {}
#pragma defer_codegen on

extern "C" Entry sUpdateByVariant[8] = {
    {sUpdateRideMouthPmf}, {sUpdateGrowAndSplitPmf}, {sUpdateFlightPmf}, {sUpdateScatterPmf},
    {sUpdateBouncePmf}, {sUpdateSprayPmf}, {sUpdateFallAndBurnPmf}, {sUpdateFallAndBurnPmf2}};
extern "C" PMF sInitByVariant[8] = {
    sInitNoCylinderPmf2, sInitGrowPmf, sInitFlightPmf, sInitNoCylinderPmf,
    sInitBouncePmf, sInitSprayPmf, sInitFallPmf, sInitTossUpPmf};
