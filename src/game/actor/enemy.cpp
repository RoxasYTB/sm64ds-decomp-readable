#include "game/actor/enemy.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/collision/surface_hit_decls.h"
#include "engine/collision/terrain_query_ray.h"
#include "game/player/player_actor.h"
#include "engine/collision/surface_attributes.h"
#include "engine/collision/terrain_query_actor.h"
#include "audio/sound_player.h"
#include "msl/msl_core.h"
#include "engine/math/course_random.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"
#include "game/actor/enemy_defeat_ids.h"

#define ENEMY_COIN_SPEED_MIN_PERCENT   100
#define ENEMY_COIN_SPEED_RANGE_PERCENT 50
#define ENEMY_STOMP_SQUASH_FRAMES      5
#define ENEMY_STOMP_MIN_SCALE_Y        0x4cc
#define ENEMY_YOSHI_THROW_SPEED        FX32_CONST(20)
#define ENEMY_YOSHI_THROW_BONUS        FX32_CONST(10)
#define ENEMY_YOSHI_THROW_SCALE        0x14cc
#define ENEMY_PERCENT                  100
#define ENEMY_DCC_YOSHI_EATEN          0x20000

#define ENEMY_ACTOR_ID_PLAYER   0xbf
#define ENEMY_ACTOR_ID_COIN     0x120
#define ENEMY_ACTOR_ID_RED_COIN 0x121
#define ENEMY_STOMP_DEATH_FRAMES          15
#define ENEMY_SHORT_KNOCKBACK_DEATH_FRAMES 8
#define ENEMY_INVINCIBLE_DEATH_FRAMES     30
#define ENEMY_SPIT_OUT_FRAMES             5
#define ENEMY_NUM_COIN_TYPES              4
#define ENEMY_CLSN_CONTINUOUS_NO_LAVA 1
#define ENEMY_CLSN_DISCRETE_NO_LAVA   2
#define ENEMY_CLSN_DISCRETE_NO_LAVA_2 3
#define ENEMY_KILL_SPAWN_COIN  0x1
#define ENEMY_KILL_TRACK_DEATH 0x2

dEnemyBase_c::dEnemyBase_c()
{
}

dEnemyBase_c::~dEnemyBase_c()
{
}

void dEnemyBase_c::UpdateWMClsn(dBgCh_Actr &clsn, unsigned int sel) {
    switch (sel) {
    case ENEMY_CLSN_CONTINUOUS_NO_LAVA:
        dBgCh_Actr_UpdateContinuousNoLava_Veneer(&clsn);
        break;
    case ENEMY_CLSN_DISCRETE_NO_LAVA:
        dBgCh_Actr_UpdateDiscreteNoLava_veneer(&clsn);
        break;
    case ENEMY_CLSN_DISCRETE_NO_LAVA_2:
        clsn.UpdateDiscreteNoLava2Veneer();
        break;
    default:
        dBgCh_Actr_UpdateContinuous_Veneer(&clsn);
        break;
    }
    if (clsn.IsOnGround()) {
        clsn.GetFloorResult()->surface.CopyNormalTo(mFloorNormal);
        if (clsn.GetLimMovFlag() == 0) {
            int dz = mFloorNormal.y;
            if (dz != 0) {
                int nx = mFloorNormal.x;
                int vx = mSpeed.x;
                int nz = mFloorNormal.z;
                int vz = mSpeed.z;
                int a = FX_MUL(nx, vx);
                int b = FX_MUL(nz, vz);
                int num = a + b;
                int q = FX_Div(num, dz);
                mSpeed.y = -(q + FX32_CONST(8));
            }
        }
    }
    if (clsn.IsOnWall()) {
        clsn.GetWallResult()->surface.CopyNormalTo(mWallNormal);
    }
}

extern const u16 sEnemyCoinActorIds[];

void dEnemyBase_c::SpawnCoin()
{
    int i;
    Vector3 v;
    if (mCoinType != 0) {
        int tz = mPos.z;
        int ty = mPos.y + FX32_CONST(120);
        int tx = mPos.x;
        v.x = tx;
        v.y = ty;
        v.z = tz;
        if (mCoinType >= ENEMY_NUM_COIN_TYPES)
            mCoinType = 1;
        for (i = 0; i < mExtraCoinCount + 1; i++) {
            dActor_c *coin =
                dActor_c::Spawn(sEnemyCoinActorIds[mCoinType - 1], 0xf2, v, 0, mAreaId, -1);
            if (coin != 0) {
                u32 rnd1 = RandomIntInternal(&gActorRng.value);
                u32 rnd2 = RandomIntInternal(&gActorRng.value);
                int a = (int)(rnd1 >> 16 << 27) >> 16;
                u32 b = rnd2 >> 16;
                coin->mPrevAngle.x = 0;
                coin->mPrevAngle.y = (s16)(a * i);
                coin->mPrevAngle.z = 0;
                coin->mHorzSpeed = (((b % ENEMY_COIN_SPEED_RANGE_PERCENT) + ENEMY_COIN_SPEED_MIN_PERCENT) << 15) / ENEMY_PERCENT;
            }
        }
    }
    PoofDust();
}

typedef void (dEnemyBase_c::*DeathStartPMF)(dActor_c *, dBgCh_Actr *);
extern DeathStartPMF sEnemyDeathStartFuncs[];

void dEnemyBase_c::KillByAttack(dActor_c *a, dBgCh_Actr *b) {
    if (mDeathState == ENEMY_DEATH_NONE)
        return;
    mFlags &= ~0x10000000;
    mDeathTimer = 0;
    (this->*sEnemyDeathStartFuncs[mDeathState - 1])(a, b);
    mVertAccel = -FX32_CONST(2);
    mFlags &= ~0x10000000;
}

void dEnemyBase_c::StartInvincibleCharDeath(dActor_c *, dBgCh_Actr *) {}

int dEnemyBase_c::UpdateInvincibleCharDeath(dBgCh_Actr &) {
    return 0;
}

void dEnemyBase_c::StartStompDeath(dActor_c *, dBgCh_Actr *) {
    mHorzSpeed = 0;
    mSpeed.y = 0;
    mDeathTimer = ENEMY_STOMP_DEATH_FRAMES;
    mFlags &= ~0x1;
}

extern "C" {
extern const u16 sPlayerKnockbackStrength[];
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ENEMY_ACTOR_ID_PLAYER;
}

void dEnemyBase_c::SetLowKnockback(dActor_c *arg) {
    mSpeed.y = FX32_CONST(20);
    if (IsPlayerActor(arg)) {
        u16 t = sPlayerKnockbackStrength[(u16)arg->param1];
        mHorzSpeed = (t << 0xf) / 50;
    } else {
        mHorzSpeed = FX32_CONST(20);
    }
    mFlags &= ~1;
    Sound::PlayBank0(NCS_SE_PT_HIT_S, mCamSpacePos);
}

void dEnemyBase_c::StartPunchDeath(dActor_c *a, dBgCh_Actr *) {
    mPrevAngle.y = a->mAngle.y;
    SetLowKnockback(a);
}

void dEnemyBase_c::SetHighKnockback(dActor_c *arg) {
    if (IsPlayerActor(arg)) {
        u16 t = sPlayerKnockbackStrength[(u16)arg->param1];
        int scaled = t << 3;
        int ip = scaled << 12;
        int d1 = ip / ENEMY_PERCENT;
        int d2 = scaled / ENEMY_PERCENT;
        mHorzSpeed = d1;
        mSpeed.y = (d2 + 0x20) << 12;
    } else {
        mHorzSpeed = FX32_CONST(10);
        mSpeed.y = FX32_CONST(40);
    }
    mFlags &= ~1;
}

void dEnemyBase_c::StartKickDeath(dActor_c *a, dBgCh_Actr *) {
    mPrevAngle.y = a->mAngle.y;
    SetHighKnockback(a);
    Sound::PlayBank0(NCS_SE_PT_HIT_H, mCamSpacePos);
}

void dEnemyBase_c::StartFireDeath(dActor_c *a, dBgCh_Actr *) {
    mPrevAngle.y = a->mAngle.y;
    SetHighKnockback(a);
}

void dEnemyBase_c::StartDiveDeath(dActor_c *a, dBgCh_Actr *) {
    s16 angle = Vec3_HorzAngle(&a->mPos, &mPos);
    mPrevAngle.y = angle;
    SetLowKnockback(a);
}

void dEnemyBase_c::StartExplosionDeath(dActor_c *a, dBgCh_Actr *) {
    mPrevAngle.y = Vec3_HorzAngle(&a->mPos, &mPos);
    SetHighKnockback(a);
}

void dEnemyBase_c::StartShortKnockbackDeath(dActor_c *a, dBgCh_Actr *) {
    mPrevAngle.y = Vec3_HorzAngle(&a->mPos, &mPos);
    mSpeed.y = FX32_CONST(10);

    if (IsPlayerActor(a))
        mHorzSpeed = (sPlayerKnockbackStrength[(unsigned short)a->param1] << 15) / 50;
    else
        mHorzSpeed = FX32_CONST(20);

    mHorzSpeed /= 6;
    mDeathTimer = ENEMY_SHORT_KNOCKBACK_DEATH_FRAMES;
    mFlags &= ~1;
    Sound::PlayBank0(NCS_SE_PT_HIT_H, mCamSpacePos);
}

typedef int (dEnemyBase_c::*DeathPMF)(dBgCh_Actr &);
extern DeathPMF sEnemyDeathFuncs[];

int dEnemyBase_c::UpdateDeath(dBgCh_Actr &clsn) {
    int ret;
    if (mDeathState == ENEMY_DEATH_NONE)
        return 0;
    DecIfAbove0_Short(&mDeathTimer);
    ret = (this->*sEnemyDeathFuncs[mDeathState - 1])(clsn);
    UpdatePos(0);
    UpdateWMClsn(clsn, 0);
    return ret;
}

int dEnemyBase_c::UpdateStompDeath(dBgCh_Actr &clsn) {
    int x = (int)&clsn;
    if (mDeathTimer >= ENEMY_STOMP_SQUASH_FRAMES) {
        int v = mScale.y - FX32_CONST(0.14);
        if (v < ENEMY_STOMP_MIN_SCALE_Y)
            v = ENEMY_STOMP_MIN_SCALE_Y;
        mScale.y = v;
        mScale.z = FX32_CONST(2) - mScale.y;
        mScale.x = mScale.z;
    }
    return FinishStompDeath(x);
}

int dEnemyBase_c::UpdateKnockbackDeath(dBgCh_Actr &clsn) {
    if (clsn.IsOnGround() == 0)
        return 0;
    SpawnCoin();
    KillAndTrackInDeathTable();
    mDeathState = ENEMY_DEATH_NONE;
    return 1;
}

int dEnemyBase_c::FinishStompDeath(int x) {
    if (mDeathTimer != 0)
        return 0;
    SpawnCoin();
    KillAndTrackInDeathTable();
    mDeathState = ENEMY_DEATH_NONE;
    return 1;
}

int dEnemyBase_c::UpdateFireDeath(dBgCh_Actr &clsn) {
    Vector3 v;
    int n = mScale.y;
    if (n == 0) {
        int z = mPos.z;
        int y = mPos.y + FX32_CONST(80);
        int x = mPos.x;
        v.x = x;
        v.y = y;
        v.z = z;
    } else {
        int z = mPos.z;
        int y = mPos.y + n * 0x50;
        int x = mPos.x;
        v.x = x;
        v.y = y;
        v.z = z;
    }
    if (clsn.IsOnGround()) {
        SpawnCoin();
        KillAndTrackInDeathTable();
        mDeathState = ENEMY_DEATH_NONE;
        return 1;
    }
    mDeathParticleID0 = Particle::System::New(mDeathParticleID0, kPtclDeathA, v.x, v.y, v.z, 0, 0);
    mDeathParticleID1 =
        Particle::System::NewCleanParticle(mDeathParticleID1, kPtclDeathB, v.x, v.y, v.z, 0);
    return 0;
}

int dEnemyBase_c::UpdateShortKnockbackDeath(dBgCh_Actr &clsn) {
    if (mDeathTimer == 0 || clsn.IsOnGround() != 0 || clsn.IsOnWall() != 0) {
        SpawnCoin();
        KillAndTrackInDeathTable();
        mDeathState = ENEMY_DEATH_NONE;
        return 1;
    }
    return 0;
}

int dEnemyBase_c::IsGoingOffCliff(dBgCh_Actr &clsn, fx32 down, s16 maxSlope, bool detectWater,
                                  bool allowObjFloor, fx32 up) {
    Vector3 start;
    Vector3 end;
    mCliffState = 0;
    if (clsn.IsOnGround() != 0) {
        dBgCh_Lin line;
        start.x = mPos.x;
        start.y = mPos.y;
        start.z = mPos.z;
        start.y += up;
        end.x = mPos.x;
        end.y = mPos.y;
        end.z = mPos.z;
        end.y -= down;
        line.SetObjAndLine(start, end, this);
        if (detectWater)
            line.StartDetectingWater();
        if (line.DetectClsn()) {
            if (line.clsnDist - up >= down)
                mCliffState = 1;
            if (!allowObjFloor) {
                dBgPi result;
                line.CopyTo(result);
                if (result.GetClsnID() != -1) {
                    mCliffState = 1;
                    return 1;
                }
            }
            Vector3 normal;
            line.surface.CopyNormalTo(normal);
            if (normal.y < FX_CosIdx((u16)maxSlope >> 4))
                mCliffState = 2;
        } else {
            mCliffState = 1;
        }
    }
    return mCliffState != 0;
}

int dEnemyBase_c::AngleAwayFromWallOrCliff(dBgCh_Actr &clsn, short &outAngle) {
    if (clsn.IsOnWall()) {
        outAngle = ReflectAngle(mWallNormal.x, mWallNormal.z, outAngle);
    } else if (mCliffState) {
        outAngle = (short)(mPrevAngle.y + DEG(180));
    } else {
        return 0;
    }
    return 1;
}

enum { YOSHI_SWALLOWED = 0x20000, YOSHI_HOLDING = 0x40000, YOSHI_SPAT_OUT = 0x80000 };

static inline int HasFlag(int flags, int bit) {
    return (flags & bit) != 0;
}

int dEnemyBase_c::UpdateYoshiEat(dBgCh_Actr &clsn) {
    int flags;
    int v;
    int lim;

    flags = mFlags;
    if (HasFlag(flags, YOSHI_HOLDING)) {
        if (mEatingPlayer == 0) {
            mFlags &= ~YOSHI_HOLDING;
        } else {
            Vector3 *o = &mEatingPlayer->mPos;
            mPos.x = o->x;
            mPos.y = o->y;
            mPos.z = o->z;
            mPos.y += FX32_CONST(48);
        }
        mEatenByYoshi = 0;
        return 2;
    }
    if (HasFlag(flags, YOSHI_SWALLOWED)) {
        mEatenByYoshi = 0;
        return 1;
    }
    if (HasFlag(flags, YOSHI_SPAT_OUT) || mEatenByYoshi != 0) {
        if (mSpitOutTimer != 0)
            mSpitOutTimer -= 1;
        if (HasFlag(mFlags, YOSHI_SPAT_OUT)) {
            mEatenByYoshi = 1;
            mSpitOutTimer = ENEMY_SPIT_OUT_FRAMES;
            mFlags &= ~YOSHI_SPAT_OUT;
            if (mEatingPlayer != 0) {
                Vector3 *o2 = &mEatingPlayer->mPos;
                mPos.x = o2->x;
                mPos.y = o2->y;
                mPos.z = o2->z;
                mPos.y += FX32_CONST(50);
                {
                    u16 ang = mEatingPlayer->mAngle.y;
                    mPos.x += FX_MUL(FX_SinIdx(ang >> 4), FX32_CONST(50));
                    mPos.z += FX_MUL(FX_CosIdx(ang >> 4), FX32_CONST(50));
                }
                {
                    Vector3_16 *p = &mEatingPlayer->mAngle;
                    mPrevAngle.x = p->x;
                    mPrevAngle.y = p->y;
                    mPrevAngle.z = p->z;
                }
                v = mEatingPlayer->mHorzSpeed;
            } else {
                v = ENEMY_YOSHI_THROW_SPEED;
            }
            if (v >= ENEMY_YOSHI_THROW_SPEED)
                mHorzSpeed = v + ENEMY_YOSHI_THROW_BONUS;
            else
                mHorzSpeed = FX_MUL(v, FX32_CONST(0.5)) + FX32_CONST(20.0);
            mHorzSpeed = FX_MUL(mHorzSpeed, ENEMY_YOSHI_THROW_SCALE);
            mSpeed.y = FX32_CONST(12);
            mEatingPlayer = 0;
        }
        lim = clsn.GetLimMovFlag();
        clsn.SetLimMovFlag();
        UpdatePos(0);
        dBgCh_Actr_UpdateContinuous_Veneer(&clsn);
        if (clsn.IsOnGround() != 0) {
            dBgPi *fr = clsn.GetFloorResult();
            fr->surface.CopyNormalTo(mFloorNormal);
            if (clsn.JustHitGround() == 0) {
                mSpeed.y = 0;
                mEatenByYoshi = 0;
            } else {
                fr->surface.CopyNormalTo(mFloorNormal);
                mSpeed.y = FX_Div((mSpeed.y * -50) / 100, mFloorNormal.y);
            }
            mSpeed.x += mFloorNormal.x << 3;
            mSpeed.z += mFloorNormal.z << 3;
            mHorzSpeed = Vec3_HorzLen(&mSpeed);
        }
        mAngle.y = mPrevAngle.y;
        if (lim == 0)
            clsn.ClearLimMovFlag();
        return 3;
    }
    mEatingPlayer = 0;
    mFlags &= ~(YOSHI_SWALLOWED | YOSHI_HOLDING | YOSHI_SPAT_OUT);
    mEatenByYoshi = 0;
    return 0;
}

int dEnemyBase_c::SpawnParticlesIfHitOtherObj(dCc_c &clsn) {
    if (mEatenByYoshi != 0) {
        unsigned int id = clsn.otherOwner;
        if (id != 0) {
            dActor_c *other = dActor_c::FindWithID(id);
            if (other != 0) {
                unsigned short otherID = other->actorID;
                int isCoin = otherID == ENEMY_ACTOR_ID_COIN;
                if (!isCoin) {
                    int isRedCoin = otherID == ENEMY_ACTOR_ID_RED_COIN;
                    if (!isRedCoin) {
                        SpawnMegaCharParticles(*other, (char *)&clsn);
                        return 1;
                    }
                }
            }
        }
        clsn.flags |= ENEMY_DCC_YOSHI_EATEN;
    } else {
        clsn.flags &= ~ENEMY_DCC_YOSHI_EATEN;
    }
    return 0;
}

extern "C" {
}

void dEnemyBase_c::SpawnMegaCharParticles(dActor_c &other, char *p) {
    s16 dirvec[3];
    Vector3 v;
    Vector3 dst, src;

    dst.x = mPos.x;
    dst.y = mPos.y;
    {
        Vector3 *pv = &other.mPos;
        dst.z = mPos.z;
        src.x = pv->x;
        src.y = pv->y;
        src.z = pv->z;
    }

    dirvec[0] = FX_SinIdx((u16)mAngle.y >> 4);
    dirvec[1] = 0;
    dirvec[2] = FX_CosIdx((u16)mAngle.y >> 4);

    if (p != 0) {
        Vector3 delta;
        s32 w = ((dCc_c *)p)->radius;
        s32 aX, aY;
        s32 iX, iY;
        s32 s;

        Vec3_Sub(&delta, &src, &dst);

        v.x = delta.x;
        v.y = delta.y;
        v.z = delta.z;

        aX = cstd::atan2(v.x, v.z);
        aY = cstd::atan2(v.y, Vec3_HorzLen(&v));

        iX = (u16)aX >> 4;
        iY = (u16)aY >> 4;

        s = FX_MUL(w, FX_CosIdx(iY));
        dst.x += FX_MUL(s, FX_SinIdx(iX));
        dst.y += FX_MUL(w, FX_SinIdx(iY));
        dst.z += FX_MUL(s, FX_CosIdx(iX));

        dst.y += ((dCc_c *)p)->height >> 1;
    } else {
        Vector3 delta;
        Vec3_Sub(&delta, &src, &dst);
        dst.x = delta.x;
        dst.y = delta.y;
        dst.z = delta.z;
        Vec3_AsrInPlace(&dst, 1);
        dst.y += FX32_CONST(70);
    }

    Particle::System::New(0, kPtclKnockAwayA, dst.x, dst.y, dst.z, 0, 0);
    Particle::System::New(0, kPtclKnockAwayB, dst.x, dst.y, dst.z, 0, 0);
    Particle::System::New(0, kPtclAttackHitA, dst.x, dst.y, dst.z, (const Vector3_16f *)(dirvec),
                          0);
    Particle::System::New(0, kPtclAttackHitB, dst.x, dst.y, dst.z, 0, 0);
}

void dEnemyBase_c::KillByInvincibleChar(const Vector3_16 &spin, daPly_c &player, fx32) {
    mFlags &= ~0x10000001;
    mPrevAngle.y = Vec3_HorzAngle(&player.mPos, &mPos);
    mHorzSpeed = FX32_CONST(10);
    mSpeed.y = FX32_CONST(40);
    mDeathTimer = ENEMY_INVINCIBLE_DEATH_FRAMES;
    mSpinRateX = spin.x;
    mSpinRateY = spin.y;
    mSpinRateZ = spin.z;
    mDeathState = ENEMY_DEATH_INVINCIBLE_CHAR;
    mVertAccel = -FX32_CONST(2);
    mTerminalVelocity = -FX32_CONST(50);
    Sound::PlayBank0(NCS_SE_PT_HIT_S, mCamSpacePos);
    Vector3 pos = mPos;
    pos.y += OnAimedAtWithEgg();
    Particle::System::NewSimple(kPtclKnockAwayA, pos.x, pos.y, pos.z);
    Particle::System::NewSimple(kPtclKnockAwayB, pos.x, pos.y, pos.z);
    player.IncMegaKillCount();
}

int dEnemyBase_c::UpdateKillByInvincibleChar(dBgCh_Actr &clsn, dExtAnmModel_c &anim,
                                             unsigned int flags) {
    Vector3 v;

    if (mDeathState != ENEMY_DEATH_INVINCIBLE_CHAR)
        return 0;

    if (mDeathTimer != 0)
        mDeathTimer -= 1;

    if (mDeathTimer == 0 || (&clsn != 0 && clsn.IsOnGround() != 0 && mSpeed.y < 0)) {
        if (flags & ENEMY_KILL_SPAWN_COIN)
            SpawnCoin();
        if (flags & ENEMY_KILL_TRACK_DEATH)
            KillAndTrackInDeathTable();
        mDeathState = ENEMY_DEATH_NONE;
        return 2;
    }

    UpdatePos(0);
    if (&clsn != 0) {
        UpdateWMClsn(clsn, 0);
        if (clsn.IsOnWall() != 0)
            mPrevAngle.y = ReflectAngle(mWallNormal.x, mWallNormal.z, mPrevAngle.y);
    }

    if (&anim != 0) {
        mAngle.x += mSpinRateX;
        mAngle.y += mSpinRateY;
        mAngle.z += mSpinRateZ;
        Vec3_Asr(&v, &mPos, 3);
        Matrix4x3_FromTranslation(&gScratchMtx, v.x, v.y, v.z);
        Matrix4x3_ApplyInPlaceToTranslation(&gScratchMtx, 0, OnAimedAtWithEgg() >> 3, 0);
        Matrix4x3_ApplyInPlaceToRotationZXYExt(&gScratchMtx, mAngle.x, mAngle.y, mAngle.z);
        Matrix4x3_ApplyInPlaceToTranslation(&gScratchMtx, 0, (-OnAimedAtWithEgg()) >> 3, 0);
        anim.mat4x3 = gScratchMtx;
    }
    return 1;
}

DeathStartPMF sEnemyDeathStartFuncs[8] = {
    &dEnemyBase_c::StartStompDeath,     &dEnemyBase_c::StartPunchDeath,
    &dEnemyBase_c::StartKickDeath,      &dEnemyBase_c::StartFireDeath,
    &dEnemyBase_c::StartDiveDeath,      &dEnemyBase_c::StartExplosionDeath,
    &dEnemyBase_c::StartShortKnockbackDeath, &dEnemyBase_c::StartInvincibleCharDeath,
};

DeathPMF sEnemyDeathFuncs[8] = {
    &dEnemyBase_c::UpdateStompDeath,     &dEnemyBase_c::UpdateKnockbackDeath,
    &dEnemyBase_c::UpdateKnockbackDeath, &dEnemyBase_c::UpdateFireDeath,
    &dEnemyBase_c::UpdateKnockbackDeath, &dEnemyBase_c::UpdateKnockbackDeath,
    &dEnemyBase_c::UpdateShortKnockbackDeath,  &dEnemyBase_c::UpdateInvincibleCharDeath,
};

const unsigned short sEnemyCoinActorIds[4] = {288, 289, 290, 0};
const unsigned short sPlayerKnockbackStrength[6] = {150, 150, 400, 80, 400, 0};
