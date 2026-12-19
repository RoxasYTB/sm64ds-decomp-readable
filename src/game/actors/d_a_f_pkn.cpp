//cpp
/* daFPkn_c -- the fire piranha plant (PAKUN2 / FIREPAKUN_S / FIREPAKUN),
 * ov084.
 *
 * Behavior dispatches mState: STATE_INIT picks the group leader,
 * STATE_WAIT emerges and idles, STATE_SPIT lobs a fireball, STATE_GROW is
 * the grow-in lunge (PAKUN2 only) and STATE_DEFEATED does nothing.
 * CheckClsnHits runs the body and mouth colliders; a hit spins the plant
 * down in place, and the group leader spawns the star once five members
 * are defeated.
 *
 * `#pragma defer_codegen off` is load-bearing: the destructor defined
 * first emits D1 then D0 in parse order, as the cartridge has them.
 * That destructor is the key function, so this object owns its vtable
 * and RTTI.
 */
/* leftovers:
 * - CheckClsnHits, StateGrow and StateSpit keep their int locals and
 *   gotos. The direct spelling at each of those sites stops matching.
 * - mFlags bit 0x10000000 and the sound ids stay numeric. They are named
 *   by the site that uses them; no flag or sound table gives them a name.
 */

#include "common.h"
#include "Vector3s.h"
#include "daFPkn_c.h"
#include "daPkn_c.h"
#include "SharedFilePtr.h"
#include "daPly_c.h"
#include "Sound.h"
#include "Particle__System.h"
#include "ParticleIds.h"
#include "nitro/fx/fx.h"
#include "math/Approach.h"
#include "math/MtxStack.h"
#include "nitro/fx/fx_trig.h"
#include "math/CalcLib.h"

#pragma defer_codegen off


/* Actor ids, from symbols/actor_debug_names.tsv. */
enum {
    ACTOR_STAR = 178,
    ACTOR_PLAYER = 191,
    ACTOR_PAKUN = 250,
    ACTOR_FIREPAKUN = 251,
    ACTOR_FIREPAKUN_S = 252,
    ACTOR_PAKUN2 = 253
};

/* mState, as Behavior dispatches it. State 4 has no case body: StateWait sets
   it after a group member is defeated with mRespawnMode == 1. */
enum {
    STATE_INIT = 0,
    STATE_WAIT = 1,
    STATE_SPIT = 2,
    STATE_GROW = 3,
    STATE_DEFEATED = 4
};

#define PKN_NUM_CLSN_BONES 5 /* sClsnRotationBones entries */
#define PKN_NUM_ANIMS 6
#define PKN_POS_SHIFT 3
#define PKN_BONE_CLSN 6 /* mAnmModel.data.transforms index that positions the collision */
#define PKN_CLSN_OFFSET 0x32 /* units of collision offset at full tilt */
#define PKN_SPIN_FRAMES 0xa /* mSpinCount when it is defeated */
#define PKN_FLAGS_BASE 0x10000000 /* mFlags profile bit (consumer unrecovered), cleared while it is down */
#define PKN_BITE_FRAME_0 0x10 /* growth animation frames at which it bites */
#define PKN_BITE_FRAME_1 0x20
#define PKN_BITE_FRAME_2 0x34
#define PKN_BITE_FRAME_3 0x4b
#define PKN_NO_REWARD 2 /* mSuppressDeathReward after its lunge target is set */
#define PKN_FIRE_AIM_FRAMES 58 /* it keeps turning to the player until this state timer */
#define PKN_FIRE_FRAME 0x3a /* fire animation frame that spawns the fireball */
#define PKN_MOUTH_FORWARD 0x3c /* fireball start, in units per 1.0 of scale: forward ... */
#define PKN_MOUTH_HEIGHT 0x5a /* ... and up */
#define PKN_DEATH_COINS 2
#define PKN_GROUP_SIZE 5 /* the fifth defeated member of a group spawns the star */
#define PKN_RESPAWN_FRAMES 100
#define PKN_MARKER_COLLECTED 3 /* SetStarMarker's marker type: star already collected */
#define PKN_MARKER_UNCOLLECTED 2
#define PKN_STAR_ID_MASK 0xf
#define PKN_YOSHI_EAT_RESULT 4 /* OnYoshiTryEat's result for the small fire plant */
#define PKN_BASE_REACH 100 /* units per 1.0 of scale

/* dActor_c::mFlags bits written by actor code (see the bit table in
   dActor_c.h). */
enum {
    MFLAG_YOSHI_MOUTH_A = 0x20000,
    MFLAG_YOSHI_MOUTH_B = 0x40000
};

/* dCc_c::hitFlags bits, with the names include/dCc_c.h gives its table. */
enum {
    HIT_MEGA_CHARACTER = 0x10,
    HIT_DAMAGE = 0x66ff0          /* every hit kind that defeats the plant */
};

/* Sound ids for PlayBank3SoundAt / PlayBank3SoundAtPosition (bank-3 veneers that play an
   id at the actor's camera-space position) and Sound::PlayBank0. Named by
   where they are played; the sounds themselves are not identified. */
enum {
    SND_HIT_S = 0xa,             /* bank 0: FIREPAKUN_S hit / squashed */
    SND_JUMPED_ON = 0xb6,        /* bank 0: FIREPAKUN_S jumped on */
    SND_GROW_BITE = 0xc0,        /* the attack frames of the grow-in lunge */
    SND_SPIT_END_S = 0xe3,       /* FIREPAKUN_S finishes its spit */
    SND_EMERGE_S = 0x104,        /* FIREPAKUN_S emerges */
    SND_FIREBALL_S = 0x105,      /* FIREPAKUN_S lobs the fireball */
    SND_SPUN_DOWN = 0x11f,       /* the spin-down ends */
    SND_SPIT_END = 0x120,
    SND_EMERGE = 0x121,
    SND_FIREBALL = 0x122,
    SND_MEGA_KILL = 0x1d,        /* a mega player lands the kill */
    SND_HIT = 0x1e               /* FIREPAKUN is hit */
};


/* daPkn_c::EnterLunge, declared on the class's own header: hands the
   spawned PAKUN the grow-in frame. */

void PlayBank3SoundAtPosition(u32 id, const Vector3 *pos);
int IsStarCollectedInCurLevel(s32 flag);
void SetStarMarker(int i, dActor_c *self, int v);

extern ModelFile gPakkunModelModelFile;              /* the plant's model */
extern SharedFilePtr *const sPknAnimFiles[]; /* the six shared animation handles */
extern ModelFile gAbukuModelFile;              /* the sleep-bubble model, out of ov002 */
extern AnimFile gPakkunSleepLoopAnimationFile;               /* idle animation */
extern AnimFile gPakkunFireAnimationFile;               /* spit animation */
extern AnimFile gPakkunAttackAnimationFile;               /* grow-in lunge animation */
extern AnimFile gPakkunFireEdAnimationFile;               /* post-spit animation */
extern AnimFile gPakkunDeadAnimationFile;               /* death animation */
/* Per-frame SpawnDeathBurst reach and height, and the five bone indices
 * UpdateClsnOffset maps. */
extern const int sDeathBurstReach[10] = {0x78, 0x70,  0x40,  0x10,  0,
                                            -8,   -0x20, -0x30, -0x40, -0x40};
extern const int sDeathBurstHeights[10] = {0x40, 0x80, 0xc0, 0xd0, 0xd0,
                                            0xd0, 0xd0, 0xc8, 0xc0, 0xc0};
extern const u8 sClsnRotationBones[8] = {0, 3, 4, 5, 6, 0, 0, 0};

/* One vtable store and four destructor calls, every one a consequence of
 * `struct daFPkn_c : dEnemyBase_c` and the members that declaration types,
 * destroyed in reverse declaration order, then dEnemyBase_c::~dEnemyBase_c.
 * That body is the evidence for the header: each member's size closes
 * exactly on the next one's offset. D0 ends in dEnemyBase_c's inline
 * operator delete, reachable because dEnemyBase_c is the immediate base. */
daFPkn_c::~daFPkn_c()
{
}

void daFPkn_c::SpawnDeathSmoke()
{
    Particle::System *particle;
    if (mAnmModel.file != gPakkunDeadAnimationFile.filePtr)
        return;

    mParticleHandle1 = Particle::System::New(mParticleHandle1, kPtclPiranhaDeathSmokeA, mPos.x,
                                             mPos.y + FX32_CONST(30), mPos.z, 0, 0);
    if (mParticleHandle1 != 0) {
        particle = Particle::System::FromUniqueID(mParticleHandle1);
        if (particle != 0) {
            particle->callbackScale = (short)FX_MUL(mMaxScale, FX32_CONST(2.5));
        }
    }

    mParticleHandle2 = Particle::System::New(mParticleHandle2, kPtclPiranhaDeathSmokeB, mPos.x,
                                             mPos.y + FX32_CONST(30), mPos.z, 0, 0);
    if (mParticleHandle2 == 0)
        return;
    particle = Particle::System::FromUniqueID(mParticleHandle2);
    if (particle == 0)
        return;
    particle->callbackScale = (short)FX_MUL(mMaxScale, FX32_CONST(2.5));
}

void daFPkn_c::SpawnDeathBurst()
{
    Vector3 pos;
    int frame, burstReach, product;

    if (mAnmModel.file != gPakkunDeadAnimationFile.filePtr)
        return;
    frame = (unsigned)(mAnmModel.currFrame << 4) >> 16; /* whole frames */
    if (frame >= 0xa) /* only the first ten frames of the animation act */
        return;

    pos.x = mPos.x;
    pos.y = mPos.y;
    pos.z = mPos.z;
    burstReach = sDeathBurstReach[frame];
    product = burstReach * FX_SinIdx((u16)mAngle.y >> 4);
    pos.x = pos.x + FX_MUL(product, mScale);
    product = burstReach * FX_CosIdx((u16)mAngle.y >> 4);
    pos.z = pos.z + FX_MUL(product, mScale);
    pos.y = pos.y + mScale * sDeathBurstHeights[frame];
    mParticleHandle1 =
        Particle::System::New(mParticleHandle1, kPtclPiranhaDeathBurst, pos.x, pos.y, pos.z, 0, 0);
}

/* Empty. StateWait passes this in r0 and nothing reads it. */
void daFPkn_c::OnGroupMemberDefeated()
{
}

void daFPkn_c::UpdateClsnOffset()
{
    Vector3s rot;
    Vector3 pos;
    int scaledSinAcc0, sinAcc1, cosAcc1, scaledCosAcc0, isFirepakun;

    Matrix4x3_FromRotationY(&mAnmModel.mat4x3, mAngle.y);
    mAnmModel.mat4x3.t.x = mPos.x >> 3;
    mAnmModel.mat4x3.t.y = mPos.y >> 3;
    mAnmModel.mat4x3.t.z = mPos.z >> 3;

    if ((u32)(mState - STATE_SPIT) > 1) return;
    if (mScale != mMaxScale) return;

    rot.x = 0;
    rot.y = 0;
    rot.z = 0;
    {
        ModelBone *bones = mAnmModel.data.bones;
        int i;
        for (i = 0; i < PKN_NUM_CLSN_BONES; i++) {
            const u8 *p = sClsnRotationBones + i;
            rot.x += (s16)bones[*p].rotX;
            rot.y += (s16)bones[*p].rotY;
            rot.z += (s16)bones[*p].rotZ;
        }
    }

    mClsnOffset.x = 0;
    mClsnOffset.y = 0;
    mClsnOffset.z = 0;

    Vec3_Asr(&pos, &mPos, PKN_POS_SHIFT);
    Matrix4x3_FromTranslation(&gScratchMtx, pos.x, pos.y, pos.z);
    MTX_Concat43(&mAnmModel.data.transforms[PKN_BONE_CLSN], &gScratchMtx, &gScratchMtx);
    mClsnOffset.x = gScratchMtx.t.x;
    mClsnOffset.y = gScratchMtx.t.y;
    mClsnOffset.z = gScratchMtx.t.z;
    Vec3_LslInPlace(&mClsnOffset, PKN_POS_SHIFT);
    VEC_Subtract(&mClsnOffset, &mPos, &mClsnOffset);

    scaledSinAcc0 = FX_SinIdx((u16)rot.x >> 4) * PKN_CLSN_OFFSET;
    sinAcc1 = FX_SinIdx((u16)rot.y >> 4);

    mClsnOffset.x = mClsnOffset.x + FX_MUL(scaledSinAcc0, sinAcc1);

    /* The int isFirepakun keeps the ROM's compare; a direct test DIFFs. */
    isFirepakun = (actorID == ACTOR_FIREPAKUN);
    if (isFirepakun != false) {
        scaledCosAcc0 = FX_CosIdx((u16)rot.x >> 4) * PKN_CLSN_OFFSET;
        mClsnOffset.y = mClsnOffset.y - (FX32_CONST(25.0) - scaledCosAcc0);
    } else {
        scaledCosAcc0 = FX_CosIdx((u16)rot.x >> 4) * PKN_CLSN_OFFSET;
        mClsnOffset.y = mClsnOffset.y - (FX32_CONST(50.0) - scaledCosAcc0);
    }

    cosAcc1 = FX_CosIdx((u16)rot.y >> 4);
    mClsnOffset.z = mClsnOffset.z + FX_MUL(scaledSinAcc0, cosAcc1);

    mClsnOffset.x = FX_MUL(mClsnOffset.x, mScale);
    mClsnOffset.y = FX_MUL(mClsnOffset.y, mScale);
    mClsnOffset.z = FX_MUL(mClsnOffset.z, mScale);
}

void daFPkn_c::CheckClsnHits()
{
    dActor_c *hitter;
    int cmp;
    int hitBits;
    Vector3 pos1;
    Vector3 pos2;
    u32 otherId;

    /* The two gotos share the defeat path; a goto-free nesting of it DIFFs. */
    otherId = mdCcAc_c.otherOwner;
    if (otherId == 0)
        goto second;

    hitBits = mdCcAc_c.hitFlags & HIT_DAMAGE;
    if (hitBits != 0) {
        cmp = (actorID == ACTOR_FIREPAKUN);
        if (cmp != 0)
            PlayBank3SoundAtPosition(SND_HIT, &mCamSpacePos);
        else
            Sound::PlayBank0(SND_HIT_S, mCamSpacePos);
    activate_path:
        cmp = (actorID == ACTOR_FIREPAKUN_S);
        if (cmp != 0) {
            mCoinType = ENEMY_COIN_PLAIN; /* the coin kind SpawnCoin drops */
            SpawnCoin();
            KillAndTrackInDeathTable();
            Sound::PlayBank0(SND_HIT_S, mCamSpacePos);
        } else {
            mState = STATE_WAIT;
            mSpinCount = PKN_SPIN_FRAMES;
            mSpinSpeed = DEG(43.945);
            mdCcAc_c.flags |= DCC_DISABLED;
            mFlags &= ~PKN_FLAGS_BASE;
            mAnmModel.SetAnim((BCA_File *)gPakkunDeadAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
            mSuppressDeathReward = 0;
            mParticleHandle1 = 0;
        }
        if ((mdCcAc_c.hitFlags & HIT_MEGA_CHARACTER) == 0)
            goto second;
        Sound::PlayBank0(SND_HIT_S, mCamSpacePos);
        hitter = dActor_c::FindWithID(mdCcAc_c.otherOwner);
        if (hitter == 0)
            goto second;
        ((daPly_c *)hitter)->IncMegaKillCount();
        PlayBank3SoundAtPosition(SND_MEGA_KILL, &mCamSpacePos);
        goto second;
    }

    hitter = dActor_c::FindWithID(otherId);
    if (hitter == 0)
        goto second;
    cmp = (hitter->actorID == ACTOR_PLAYER);
    if (cmp == 0)
        goto second;
    if (((daPly_c *)hitter)->mIsMetal != 0) {
        Sound::PlayBank0(SND_HIT_S, mCamSpacePos);
        goto activate_path;
    }
    cmp = (actorID == ACTOR_FIREPAKUN_S);
    if (cmp != 0) {
        daPly_c *player = (daPly_c *)hitter;
        if (JumpedOnByPlayer(mdCcAc_c, *player) != 0) {
            Sound::PlayBank0(SND_JUMPED_ON, mCamSpacePos);
            ((daPly_c *)hitter)->Bounce(FX32_CONST(40));
            goto activate_path;
        }
    }
    if (((daPly_c *)hitter)->mIsVanish != 0)
        goto second;
    cmp = (actorID == ACTOR_FIREPAKUN);
    if (cmp != 0)
        goto second;
    pos1.x = mPos.x;
    pos1.y = mPos.y;
    pos1.z = mPos.z;
    ((daPly_c *)hitter)->Hurt(pos1, 2, FX32_CONST(12), 1, 0, 1); /* second argument: hurt strength, above 1 plays the damage voice */

second:
    otherId = mdCcAcPos_c.otherOwner;
    if (otherId == 0)
        return;
    hitter = dActor_c::FindWithID(otherId);
    if (hitter == 0)
        return;
    cmp = (hitter->actorID == ACTOR_PLAYER);
    if (cmp == 0)
        return;

    hitBits = mdCcAcPos_c.hitFlags & HIT_DAMAGE;
    if (hitBits != 0) {
        if ((hitBits & HIT_MEGA_CHARACTER) != 0) {
            ((daPly_c *)hitter)->IncMegaKillCount();
            PlayBank3SoundAtPosition(SND_MEGA_KILL, &mCamSpacePos);
        } else {
            cmp = (actorID == ACTOR_FIREPAKUN);
            if (cmp != 0)
                PlayBank3SoundAtPosition(SND_HIT, &mCamSpacePos);
            else
                Sound::PlayBank0(SND_HIT_S, mCamSpacePos);
        }
        mState = STATE_WAIT;
        mSpinCount = PKN_SPIN_FRAMES;
        mSpinSpeed = DEG(43.945);
        mdCcAc_c.flags |= DCC_DISABLED;
        mFlags &= ~PKN_FLAGS_BASE;
        mAnmModel.SetAnim((BCA_File *)gPakkunDeadAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
        mSuppressDeathReward = 0;
        mParticleHandle1 = 0;
        return;
    }

    if (((daPly_c *)hitter)->mIsMetal != 0)
        return;
    if (((daPly_c *)hitter)->mIsVanish != 0)
        return;
    pos2.x = mPos.x;
    pos2.y = mPos.y;
    pos2.z = mPos.z;
    ((daPly_c *)hitter)->Hurt(pos2, 2, FX32_CONST(12), 1, 0, 1); /* second argument: hurt strength, above 1 plays the damage voice */
}

void daFPkn_c::StateGrow()
{
    daPly_c *player;
    Vector3 playerPos;
    short targetAngle;
    daPkn_c *spawned;
    int *src;

    if (ApproachLinear(mScale, mMaxScale, mScaleRate) != 0) {
        if (mAnmModel.WillHitFrame(PKN_BITE_FRAME_0) || mAnmModel.WillHitFrame(PKN_BITE_FRAME_1) ||
            mAnmModel.WillHitFrame(PKN_BITE_FRAME_2) || mAnmModel.WillHitFrame(PKN_BITE_FRAME_3)) {
            PlayBank3SoundAt(SND_GROW_BITE, &mCamSpacePos);
        }

        targetAngle = mAngle.y;
        player = ClosestPlayer();
        /* Read through src before the null test; direct member reads DIFF. */
        src = &player->mPos.x;
        playerPos.x = src[0];
        playerPos.y = src[1];
        playerPos.z = src[2];
        if (player != 0) {
            targetAngle = Vec3_HorzAngle(&mPos, &playerPos);
        }
        ApproachLinear(mAngle.y, targetAngle, DEG(5.625));

        if (mSuppressDeathReward == 1) {
            spawned = (daPkn_c *)dActor_c::Spawn(ACTOR_PAKUN, 0, mPos, &mAngle, mAreaId, -1);
            if (spawned != 0) {
                mSuppressDeathReward = PKN_NO_REWARD;
                spawned->EnterLunge((short)((unsigned int)(mAnmModel.currFrame << 4) >> 16));
                mdCcAc_c.flags |= DCC_DISABLED;
                mdCcAcPos_c.flags |= DCC_DISABLED;
            }
        } else {
            MarkForDestruction();
        }
    } else {
        mdCcAc_c.flags |= DCC_DISABLED;
    }
}

void daFPkn_c::StateSpit()
{
    Vector3 pos;
    s16 targetAngle;
    int cmp;
    daPly_c *player;

    if (ApproachLinear(mScale, mMaxScale, mScaleRate) != 0) {
        /* The int flag cmp keeps the ROM's compare; a direct test DIFFs. */
        if (mAnmModel.Finished() != 0) {
            cmp = (actorID == ACTOR_FIREPAKUN_S);
            if (cmp != 0)
                PlayBank3SoundAt(SND_SPIT_END_S, &mCamSpacePos);
            else
                PlayBank3SoundAt(SND_SPIT_END, &mCamSpacePos);
            mState = STATE_WAIT;
            mAnmModel.SetAnim((BCA_File *)gPakkunFireEdAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
        } else if (mStateTimer < PKN_FIRE_AIM_FRAMES) {
            targetAngle = mAngle.y;
            player = ClosestPlayer();
            if (player != 0)
                targetAngle = Vec3_HorzAngle(&mPos, &player->mPos);
            ApproachLinear(mAngle.y, targetAngle, DEG(5.625));
        }

        if (mAnmModel.WillHitFrame(PKN_FIRE_FRAME) != 0) {
            cmp = (actorID == ACTOR_FIREPAKUN_S);
            if (cmp != 0)
                PlayBank3SoundAt(SND_FIREBALL_S, &mCamSpacePos);
            else
                PlayBank3SoundAt(SND_FIREBALL, &mCamSpacePos);

            pos.x = mPos.x;
            pos.y = mPos.y;
            pos.z = mPos.z;
            pos.x += FX_MUL((mMaxScale * PKN_MOUTH_FORWARD), FX_SinIdx((u16)mAngle.y >> 4));
            pos.z += FX_MUL((mMaxScale * PKN_MOUTH_FORWARD), FX_CosIdx((u16)mAngle.y >> 4));
            pos.y += mMaxScale * PKN_MOUTH_HEIGHT;
            mAngle.x = DEG(22.5);

            SpawnFireball(pos, &mAngle, FX32_CONST(30.0), FX32_CONST(10.0), 3); /* horzSpeed 30, targetSpeed 10, param1 3 */
        }
    } else if (mScale > (mMaxScale >> 1)) {
        mdCcAc_c.flags &= ~DCC_DISABLED;
        mFlags |= PKN_FLAGS_BASE;
    }
}

void daFPkn_c::StateWait()
{
    Vector3 coinPos;
    Vector3 coinPos2;
    daFPkn_c *leader;
    daPly_c *player;
    int dist;
    int cmp;

    if (mSpinCount != 0) {
        mAngle.y += mSpinSpeed;
        ApproachLinear(mSpinSpeed, 0, DEG(1.1));
        SpawnDeathBurst();
        if (mAnmModel.Finished() == 0)
            return;
        mSpinCount--;
        if (mSpinCount != 0)
            return;
        PlayBank3SoundAtPosition(SND_SPUN_DOWN, &mCamSpacePos);
        mParticleHandle2 = 0;
        mParticleHandle1 = mParticleHandle2;
        return;
    }

    SpawnDeathSmoke();
    if (ApproachLinear(mScale, 0, mScaleRate) == 0)
        return;
    mFlags &= ~PKN_FLAGS_BASE;
    mdCcAc_c.flags |= DCC_DISABLED;

    /* The int flag cmp keeps the ROM's compares; direct tests DIFF. */
    if (mEmerged != 0) {
        mEmerged = 0;
        cmp = 0;
        if (actorID == ACTOR_FIREPAKUN)
            cmp = 1;
        if (cmp != false) {
            leader = (daFPkn_c *)dActor_c::FindWithID(mGroupLeaderID);
            if (leader == 0)
                return;
            leader->mGroupAliveCount--;
            if (mSuppressDeathReward != 0)
                return;
            leader->mGroupDefeatedCount++;
            if (mAlive != 0) {
                coinPos.x = mPos.x;
                coinPos.y = mPos.y;
                coinPos.z = mPos.z;
                SpawnCoins(coinPos, PKN_DEATH_COINS, FX32_CONST(10), 0);
            }
            if (leader->mGroupDefeatedCount == PKN_GROUP_SIZE) {
                dActor_c::Spawn(ACTOR_STAR, mStarID | 0x40, mPos, 0, mAreaId, -1); /* 0x40 is ORed into the star's param */
                leader->KillAndTrackInDeathTable();
                KillAndTrackInDeathTable();
                return;
            }
            OnGroupMemberDefeated();
            if (mRespawnMode != 1) {
                KillAndTrackInDeathTable();
                return;
            }
            TrackInDeathTable();
            mState = STATE_DEFEATED;
            return;
        }
        cmp = actorID == ACTOR_PAKUN2;
        if (cmp == false)
            return;
        if (mSuppressDeathReward != 0)
            return;
        coinPos2.x = mPos.x;
        coinPos2.y = mPos.y;
        coinPos2.z = mPos.z;
        SpawnCoins(coinPos2, 1, FX32_CONST(10), 0);
        KillAndTrackInDeathTable();
        return;
    }

    dist = DistToCPlayer();
    cmp = actorID == ACTOR_FIREPAKUN;
    if (cmp != false) {
        leader = (daFPkn_c *)dActor_c::FindWithID(mGroupLeaderID);
        if (leader == 0)
            return;
    }
    if (mStateTimer <= PKN_RESPAWN_FRAMES)
        return;
    if (dist <= FX32_CONST(100))
        return;
    if (dist >= FX32_CONST(800))
        return;
    cmp = actorID == ACTOR_FIREPAKUN;
    if (cmp != false) {
        if (leader->mGroupAliveCount >= 2) /* nothing more while two or more group members are alive */
            return;
    }
    cmp = actorID == ACTOR_FIREPAKUN_S;
    if (cmp != false)
        PlayBank3SoundAt(SND_EMERGE_S, &mCamSpacePos);
    else
        PlayBank3SoundAt(SND_EMERGE, &mCamSpacePos);
    cmp = 1;
    mEmerged = 1;
    if (actorID != ACTOR_FIREPAKUN)
        cmp = 0;
    if (cmp != false)
        leader->mGroupAliveCount++;
    cmp = actorID == ACTOR_PAKUN2;
    if (cmp != false) {
        mState = STATE_GROW;
        mAnmModel.SetAnim((BCA_File *)gPakkunAttackAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    } else {
        mState = STATE_SPIT;
        mAnmModel.SetAnim((BCA_File *)gPakkunFireAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
        mAnmModel.currFrame = 0;
    }
    cmp = actorID == ACTOR_FIREPAKUN;
    if (cmp != false) {
        if (leader->mStarMarkerIdx >= 0) {
            int marker;
            if (IsStarCollectedInCurLevel(mStarID) != 0)
                marker = PKN_MARKER_COLLECTED;
            else
                marker = PKN_MARKER_UNCOLLECTED;
            SetStarMarker(leader->mStarMarkerIdx, this, marker);
            leader->mMarkedMemberID = uniqueID;
        }
    }
    player = ClosestPlayer();
    if (player == 0)
        return;
    mAngle.y = Vec3_HorzAngle(&mPos, &player->mPos);
}

int daFPkn_c::StateInit()
{
    daFPkn_c *member;
    if (mRespawnMode == 0) {
        mStarMarkerIdx = -1;
        mGroupLeaderID = uniqueID;
        mMarkedMemberID = uniqueID;
        mRespawnMode = 1;
        member = 0;
        for (;;) {  /* a while loop over the assignment DIFFs */
            member = (daFPkn_c *)FindWithActorID(ACTOR_FIREPAKUN, member);
            if (member == 0) break;
            if (member != this) {
                member->mRespawnMode = 2; /* respawn mode of the other members */
                member->mGroupLeaderID = uniqueID;
            }
        }
    }
    mState = STATE_WAIT;
    return 1;
}

int daFPkn_c::CleanupResources()
{
    gPakkunModelModelFile.Release();
    for (int i = 0; i < PKN_NUM_ANIMS; i++)
        sPknAnimFiles[i]->Release();
    gAbukuModelFile.Release();
    UnloadBlueCoinModel();
    return 1;
}

/* The int inMouth keeps the ROM's flag test; a plain `||` DIFFs. */
int daFPkn_c::Render()
{
    int scale = mScale;
    int inMouth;
    if (scale == 0 || (inMouth = (mFlags & MFLAG_YOSHI_MOUTH_B) != 0, inMouth != 0)) {
        return 1;
    }
    Vector3 size;
    size.x = scale;
    size.y = scale;
    size.z = scale;
    mAnmModel.Render(&size);
    return 1;
}

int daFPkn_c::Behavior()
{
    MakeVanishLuigiWork(mdCcAc_c);
    /* The int flags inYoshiMouth and isFirepakunS keep the ROM's tests; direct tests DIFF. */
    int inYoshiMouth = (mFlags & (MFLAG_YOSHI_MOUTH_A | MFLAG_YOSHI_MOUTH_B)) != 0;
    if (inYoshiMouth != 0) {
        UpdateClsnOffset();
        return 1;
    }
    mAnmModel.Advance();
    int prevState = mState;
    switch (prevState) {
    case STATE_INIT:
        StateInit();
        break;
    case STATE_WAIT:
        StateWait();
        break;
    case STATE_SPIT:
        StateSpit();
        break;
    case STATE_GROW:
        StateGrow();
        break;
    case STATE_DEFEATED:
        break;
    }
    mStateTimer++;
    if (prevState != mState)
        mStateTimer = 0;
    CheckClsnHits();
    UpdateClsnOffset();
    mdCcAc_c.Clear();
    mdCcAc_c.radius = mScale * mClsnRadiusFactor;
    mdCcAc_c.height = mScale * mClsnHeightFactor;
    mdCcAc_c.Update();
    mdCcAcPos_c.Clear();
    int isFirepakunS = actorID == ACTOR_FIREPAKUN_S;
    if (isFirepakunS == 0
        && (unsigned int)(mState - STATE_SPIT) <= 1
        && mScale == mMaxScale) {
        mdCcAcPos_c.SetPosRelativeToActor(mClsnOffset);
        mdCcAcPos_c.Update();
    }
    return 1;
}

int daFPkn_c::InitResources()
{
    int i;
    Vector3 clsnPos;
    int type;
    int cmp;

    mAnmModel.SetFile(dExtSimpleModel_c::LoadFile(gPakkunModelModelFile), 1, -1);

    for (i = 0; i < PKN_NUM_ANIMS; i++)
        dExtFrameCtrl_c::LoadFile(*sPknAnimFiles[i]);

    dExtSimpleModel_c::LoadFile(gAbukuModelFile);
    LoadBlueCoinModel();

    mAnmModel.SetAnim((BCA_File *)gPakkunSleepLoopAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);

    mdCcAc_c.Init(this, 0, 0, DCC_DISABLED | DCC_ENEMY, HIT_DAMAGE & ~HIT_MEGA_CHARACTER);

    clsnPos.x = 0;
    clsnPos.y = 0;
    clsnPos.z = 0;
    mdCcAcPos_c.Init(this, clsnPos, FX32_CONST(75), FX32_CONST(100), DCC_CHAR_MOVEMENT | DCC_ENEMY, HIT_DAMAGE & ~HIT_MEGA_CHARACTER);

    mScale = 0;
    mRespawnMode = 0;
    mState = STATE_INIT;
    mGroupLeaderID = 0;
    mMarkedMemberID = 0;
    mGroupAliveCount = 0;
    mGroupDefeatedCount = 0;
    mEmerged = 0;
    mSpinCount = 0;
    mSuppressDeathReward = 1;
    mParticleHandle2 = 0;
    mParticleHandle1 = mParticleHandle2;

    type = actorID;
    /* type and cmp keep the ROM's compares; direct tests DIFF. */
    cmp = (type == ACTOR_FIREPAKUN_S);
    if (cmp != 0) {
        mClsnRadiusFactor = 0x3c; /* collision radius factor */
        mClsnHeightFactor = 0xaa; /* collision height factor */
        mMaxScale = FX32_CONST(0.5);
        mScaleRate = 0x52; /* scale growth per frame */
        mState = STATE_WAIT;
        mdCcAc_c.vulnFlags |= DCC_YOSHI_TONGUE;
    } else {
        cmp = (type == ACTOR_PAKUN2);
        if (cmp != 0) {
            mClsnRadiusFactor = 0x28; /* collision radius factor */
            mClsnHeightFactor = 0xaa; /* collision height factor */
            mMaxScale = FX32_CONST(1.0);
            mScaleRate = 0xa4; /* scale growth per frame */
            mState = STATE_WAIT;
        } else {
            mClsnRadiusFactor = 0x28; /* collision radius factor */
            mClsnHeightFactor = 0x96; /* collision height factor */
            mMaxScale = FX32_CONST(2.0);
            mScaleRate = 0x147; /* scale growth per frame */
            mdCcAcPos_c.radius = FX32_CONST(100);
            mdCcAcPos_c.height = FX32_CONST(100);
            if (GetBitInDeathTable() != 0)
                mAlive = 0;
            else
                mAlive = 1;
        }
    }

    mStarID = (unsigned char)(param1 & PKN_STAR_ID_MASK);
    return 1;
}

s32 daFPkn_c::OnAimedAtWithEgg() {
    if (mdCcAc_c.flags & DCC_DISABLED)
        return mScale * PKN_BASE_REACH;
    int reach = mScale * mClsnHeightFactor >> 1;
    int floor = mScale * PKN_BASE_REACH;
    if (reach <= floor)
        reach = floor;
    return reach;
}

void daFPkn_c::OnTurnIntoEgg(daPly_c &player) {
    GivePlayerCoins(player, 1, 0);
    KillAndTrackInDeathTable();
}

/* Two steps; `return actorID == ACTOR_FIREPAKUN_S ? 4 : 0` DIFFs. */
s32 daFPkn_c::OnYoshiTryEat() {
    int r;
    if (actorID == ACTOR_FIREPAKUN_S)
        r = 1;
    else
        r = 0;
    if (r != 0)
        r = PKN_YOSHI_EAT_RESULT;
    else
        r = 0;
    return r;
}

daFPkn_c *daFPkn_c_classInit_PAKUN2() {
    return new daFPkn_c();
}

daFPkn_c *daFPkn_c_classInit_FIREPAKUN_S() {
    return new daFPkn_c();
}

daFPkn_c *daFPkn_c_classInit_FIREPAKUN() {
    return new daFPkn_c();
}
