#pragma defer_codegen off

#include "game/actors/object/rolling_iron_ball.h"
#include "base_types.h"
#include "nitro/fx/fx_types.h"
#include "game/game_common.h"
#include "engine/file/shared_file_ref.h"
#include "game/actor/spawn_params.h"
#include "game/player/player_actor.h"
#include "engine/model/model_simple.h"
#include "game/actor/game_actor.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/collision/hitbox.h"
#include "audio/sound_player.h"
#include "msl/msl_core.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "engine/particle/particle_engine.h"
#include "nitro/fx/fx_trigonometry.h"
#include "nitro/fx/fx_coprocessor.h"
#include "game/stage/area_ids.h"

#define MFLAG_CLIP_BEHAVIOR 0x1

#define IBL_SHADOW_OFFSET 0x32
#define IBL_SHADOW_DEPTH_GROUND 0x28
#define IBL_SHADOW_DEPTH_AIR 0x190
#define IBL_SHADOW_RADIUS 0xc8
#define IBL_SHADOW_ALPHA 0xf
#define IBL_KILL_MODE 3
#define IBL_KILL_RESULT_BREAK 2
#define IBL_SLOPE_PUSH 3
#define IBL_MAX_BALLS_BOMBHEI 3
#define IBL_MAX_BALLS 6
#define IBL_PLAYER_POS_OFFSET 0x5c
#define IBL_PARAM_MASK 0xf
#define IBL_SPAWN_DELAY_SHORT 63
#define IBL_SPAWN_DELAY 127

inline void *Particle::System::NewSimple(u32 id, const Vector3 &pos) {
    return NewSimple(id, pos.x, pos.y, pos.z);
}

enum {
    daIbl_ACTOR_PLAYER   = 191,
    daIbl_ACTOR_IRONBALL = 220
};

enum {
    daIbl_HIT_MEGA   = 0x10,
    daIbl_HIT_ATTACK = 0x3c0
};

enum { daIbl_DEATH_KNOCKED = 8 };

enum {
    daIbl_SND_LAND          = 0x40,
    daIbl_SND_ROLL          = 0x8a,
    daIbl_SND_BREAK         = 0x173,
    daIbl_SND_HIT_NOT_BROKEN = 0xb5
};

enum { daIbl_PTCL_BREAK = 0xf };

void PlayBank3SoundAtPosition(unsigned int a, const Vector3 *p);

extern signed char gCurrentSublevel;
extern int gLevelMinY;

typedef void (daIbl_c::*IblKindHandler)();

enum daIbl_c_AssetId {
    ASSET_IRON_BALL_BMD = 0x9c00
};

ModelFile gIronBallModelFile(ASSET_IRON_BALL_BMD);

IblKindHandler gIblKindHandlers[5] = {
    &daIbl_c::SpawnerBehavior, &daIbl_c::FreeRollBehavior, &daIbl_c::PathBehavior,
    &daIbl_c::RollOffBehavior, &daIbl_c::PathBehavior,
};

daIbl_c::~daIbl_c()
{
}

s32 daIbl_c::OnAimedAtWithEgg()
{
    return FX32_CONST(130);
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == daIbl_ACTOR_PLAYER;
}

void daIbl_c::CheckContact() {
    daPly_c *a;
    u32 fl;
    u32 id = mdCcAc_c.otherOwner;

    if (id == 0) return;
    dActor_c *actor = dActor_c::FindWithID(id);
    if (actor == 0) return;
    {
        if (!IsPlayerActor(actor))
            return;
    }
    a = static_cast<daPly_c *>(actor);
    if (a->mIsVanish != 0) return;
    fl = mdCcAc_c.hitFlags;
    if ((fl & daIbl_HIT_MEGA) != 0) {
        Vector3_16 s;
        u32 r = OnAimedAtWithEgg();
        mPos.y += r;
        s.x = 0; s.y = 0; s.z = 0;
        KillByInvincibleChar(s, *a, 0);
        mWithMeshClsn.ClearGroundFlag();
        return;
    }
    if ((fl & daIbl_HIT_ATTACK) != 0) {
        if (a->param1 == PLAYER_CHAR_WARIO) {
            Particle::System::NewSimple(daIbl_PTCL_BREAK, mPos.x, mPos.y, mPos.z);
            PoofDust();
            MarkForDestruction();
            PlayBank3SoundAtPosition(daIbl_SND_BREAK, &mCamSpacePos);
            return;
        }
        Sound::PlayBank0(daIbl_SND_HIT_NOT_BROKEN, mCamSpacePos);
        return;
    }
    {
        Vector3 v;
        v.x = mPos.x;
        v.y = mPos.y;
        v.z = mPos.z;
        a->Hurt(v, 2, FX32_CONST(12), 1, 0, 1);
    }
}

void daIbl_c::UpdateWallAndFloor() {
    mHitWall = 0;
    if (gCurrentSublevel == SUBLEVEL_TIBI_DEKA_T)
        dBgCh_Actr_UpdateContinuousNoLava_Veneer(&mWithMeshClsn);
    else
        mWithMeshClsn.UpdateDiscreteNoLava2Veneer();
    if (mWithMeshClsn.IsOnWall() != 0) {
        mWithMeshClsn.GetWallResult()->surface.CopyNormalTo(mWallNormal);
        short a = cstd::atan2(mWallNormal.x, mWallNormal.z);
        if (GetSubtraction(mPrevAngle.y, a) > DEG(90))
            mHitWall = 1;
    }
    if (mWithMeshClsn.IsOnGround() == 0)
        return;
    mWithMeshClsn.GetFloorResult()->surface.CopyNormalTo(mFloorNormal);
    if (mHitWall != 0) return;
    mPos.x = mPrevPos.x;
    mPos.z = mPrevPos.z;
    if (mFloorNormal.y == 0)
        return;
    int s = FX_MUL(mFloorNormal.x, mSpeed.x) + FX_MUL(mFloorNormal.z, mSpeed.z);
    mSpeed.y = -(FX_Div(s, mFloorNormal.y) + FX32_CONST(8));
}

void daIbl_c::UpdateModelMatrix() {
    mModel.mat4x3 = IDENTITY_MATRIX4X3;
    mModel.mat4x3.t.x = mPos.x >> 3;
    mModel.mat4x3.t.y = mPos.y >> 3;
    mModel.mat4x3.t.z = mPos.z >> 3;
    mShadowMtx = mModel.mat4x3;
    int k = IBL_SHADOW_OFFSET;
    mShadowMtx.t.y = (mDrawScale.x * k + mPos.y) >> 3;
    if (mWithMeshClsn.IsOnGround() != 0)
        k += IBL_SHADOW_DEPTH_GROUND;
    else
        k += IBL_SHADOW_DEPTH_AIR;
    DropShadowRadHeight(mShadowModel, mShadowMtx, mDrawScale.x * IBL_SHADOW_RADIUS, k * mDrawScale.x, IBL_SHADOW_ALPHA);
}

int daIbl_c::AdvancePath() {
    int px = mNextNodePos.x;
    int ax = mPos.x;
    int prevx = mPrevNodePos.x;
    int A = px - prevx;
    int pz = mNextNodePos.z;
    int az = mPos.z;
    int prevz = mPrevNodePos.z;
    int py = mNextNodePos.y;
    int prevy = mPrevNodePos.y;
    int B = py - prevy;
    int C8 = pz - prevz;
    int ay = mPos.y;
    int C7 = py - ay;
    int C6 = px - ax;
    int Csl = pz - az;
    int sA, sB, s8, s7, s6, ssl;
    int dot;

    mHeadingToNode = cstd::atan2(C6, Csl);

    if (A != 0) {
        if (A < 0)
            s6 = -1;
        else
            s6 = 1;
    } else {
        s6 = 0;
    }
    if (B != 0) {
        if (B < 0)
            s7 = -1;
        else
            s7 = 1;
    } else {
        s7 = 0;
    }
    if (C8 != 0) {
        if (C8 < 0)
            s8 = -1;
        else
            s8 = 1;
    } else {
        s8 = 0;
    }
    if (C6 != 0) {
        if (C6 < 0)
            sA = -1;
        else
            sA = 1;
    } else {
        sA = 0;
    }
    if (C7 != 0) {
        if (C7 < 0)
            ssl = -1;
        else
            ssl = 1;
    } else {
        ssl = 0;
    }
    if (Csl != 0) {
        if (Csl < 0)
            sB = -1;
        else
            sB = 1;
    } else {
        sB = 0;
    }

    dot = s6 * sA + s7 * ssl + s8 * sB;
    if (dot <= 0) {
        int v = mNextNodePos.x;
        mPrevNodePos.x = v;
        v = mNextNodePos.y;
        mPrevNodePos.y = v;
        v = mNextNodePos.z;
        mPrevNodePos.z = v;
        mPathNodeIndex++;
        if (mPathNodeIndex >= mNumPathNodes) {
            mPathNodeIndex = 0;
        }
        mPathPtr.GetNode(mNextNodePos, mPathNodeIndex);
        return (mPathNodeIndex == 0) ? -1 : 1;
    }
    return 0;
}

void daIbl_c::PathBehavior() {
    int r;
    int vy;

    MakeVanishLuigiWork(mdCcAc_c);
    r = this->UpdateKillByWallOrGround(&mWithMeshClsn, &mModel, IBL_KILL_MODE);
    if (r != 0) {
        if (r != IBL_KILL_RESULT_BREAK)
            return;
        Particle::System::NewSimple(daIbl_PTCL_BREAK, mPos.x, mPos.y, mPos.z);
        PlayBank3SoundAtPosition(daIbl_SND_BREAK, &mCamSpacePos);
        return;
    }

    CheckContact();
    if (mDeathState == daIbl_DEATH_KNOCKED)
        return;

    r = AdvancePath();
    ApproachLinear(mPrevAngle.y, mHeadingToNode, DEG(11.25));

    if (r == -1) {
        mVariant = daIbl_KIND_ROLL_OFF;
        if (mVariant != daIbl_KIND_PATH_RAMP && mWithMeshClsn.IsOnGround() != 0) {
            mSpeed.y = 0;
            mPos.y += FX32_CONST(15);
        } else {
            UpdateWallAndFloor();
        }
    } else {
        int had = (mHitWall != 0);
        vy = mSpeed.y;
        UpdateWallAndFloor();
        if (mHitWall != 0 && had == 0) {
            mPrevAngle.y = ReflectAngle(mWallNormal.x, mWallNormal.z, mPrevAngle.y);
            mRollSoundHandle = 0;
        } else if (mWithMeshClsn.IsOnGround() != 0) {
            if (mWithMeshClsn.JustHitGround() != 0) {
                PlayBank3SoundAtPosition(daIbl_SND_LAND, &mCamSpacePos);
                LandingDust(1);
                if (vy < -FX32_CONST(20))
                    mSpeed.y = (int)(-vy + ((u32)-vy >> 31)) >> 1;
                mRollSoundHandle = 0;
            } else {
                mRollSoundHandle =
                    Sound::PlayLong(mRollSoundHandle, NCS_SEQARC_SCENE, daIbl_SND_ROLL, mCamSpacePos, 0);
            }
            if (mHorzSpeed >= FX32_CONST(35)) {
                mHorzSpeed = FX32_CONST(35);
            } else if (mVariant == daIbl_KIND_PATH_RAMP) {
                ApproachLinear(mHorzSpeed, FX32_CONST(35), FX32_CONST(0.25));
            } else {
                mSpeed.x += mFloorNormal.x;
                mSpeed.z += mFloorNormal.z;
                mHorzSpeed = Vec3_HorzLen(&mSpeed);
            }
        }
    }

    UpdatePos(0);
    UpdateModelMatrix();
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
}

void daIbl_c::RollOffBehavior() {
    int r;

    MakeVanishLuigiWork(mdCcAc_c);
    r = this->UpdateKillByWallOrGround(&mWithMeshClsn, &mModel, IBL_KILL_MODE);
    if (r != 0) {
        if (r != IBL_KILL_RESULT_BREAK)
            return;

        Particle::System::NewSimple(daIbl_PTCL_BREAK, mPos.x, mPos.y, mPos.z);
        PlayBank3SoundAtPosition(daIbl_SND_BREAK, &mCamSpacePos);
        return;
    }

    CheckContact();
    UpdateWallAndFloor();

    if (mPos.y < mKillY || mHitWall != 0) {
        Particle::System::NewSimple(daIbl_PTCL_BREAK, mPos);
        PlayBank3SoundAtPosition(daIbl_SND_BREAK, &mCamSpacePos);
        TriplePoofDust();
        MarkForDestruction();
        return;
    }

    if (mWithMeshClsn.IsOnGround()) {
        mSpeed.x += mFloorNormal.x * IBL_SLOPE_PUSH;
        mSpeed.z += mFloorNormal.z * IBL_SLOPE_PUSH;
        mHorzSpeed = Vec3_HorzLen(&mSpeed);

        mPrevAngle.y = cstd::atan2(mSpeed.x, mSpeed.z);

        if (mWithMeshClsn.JustHitGround()) {
            PlayBank3SoundAtPosition(daIbl_SND_LAND, &mCamSpacePos);
            LandingDust(1);

            if (mSpeed.y < -FX32_CONST(8))
                mSpeed.y = mSpeed.y * -3 / 2 ;
        } else {
            mRollSoundHandle =
                Sound::PlayLong(mRollSoundHandle, NCS_SEQARC_SCENE, daIbl_SND_ROLL, mCamSpacePos, 0);
        }
    }

    {
        int v;
        int lim;

        v = mSpeed.y + mVertAccel;
        lim = mTerminalVelocity;
        if (v >= lim)
            lim = v;
        mSpeed.y = lim;
    }

    UpdatePosWithOnlySpeed(0);
    UpdateModelMatrix();
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
}

void daIbl_c::FreeRollBehavior() {
    int r;
    MakeVanishLuigiWork(mdCcAc_c);
    r = this->UpdateKillByWallOrGround(&mWithMeshClsn, &mModel, IBL_KILL_MODE);
    if (r != 0) {
        if (r != IBL_KILL_RESULT_BREAK)
            return;
        Particle::System::NewSimple(daIbl_PTCL_BREAK, mPos.x, mPos.y, mPos.z);
        PlayBank3SoundAtPosition(daIbl_SND_BREAK, &mCamSpacePos);
        return;
    }

    CheckContact();
    if (mDeathState == daIbl_DEATH_KNOCKED)
        return;
    UpdateWallAndFloor();

    if (mHitWall != 0) {
        mPrevAngle.y = ReflectAngle(mWallNormal.x, mWallNormal.z, mPrevAngle.y);
        mSpeed.x = FX_MUL(mHorzSpeed, FX_SinIdx((u16)mPrevAngle.y >> 4));
        mSpeed.z = FX_MUL(mHorzSpeed, FX_CosIdx((u16)mPrevAngle.y >> 4));
        mSpeed.x -= mWallNormal.x * IBL_SLOPE_PUSH;
        mSpeed.z -= mWallNormal.z * IBL_SLOPE_PUSH;
        mHorzSpeed = Vec3_HorzLen(&mSpeed);
    } else if (mWithMeshClsn.IsOnGround()) {
        mSpeed.x += mFloorNormal.x * IBL_SLOPE_PUSH;
        mSpeed.z += mFloorNormal.z * IBL_SLOPE_PUSH;
        mHorzSpeed = Vec3_HorzLen(&mSpeed);
        if (mFloorNormal.y == FX32_ONE && mHorzSpeed > FX32_CONST(28)) {
            mHorzSpeed = FX32_CONST(28);
            mPrevAngle.y = cstd::atan2(mSpeed.x, mSpeed.z);
            UpdatePosWithHorzSpeedAndAng();
        }

        if (mWithMeshClsn.JustHitGround()) {
            PlayBank3SoundAtPosition(daIbl_SND_LAND, &mCamSpacePos);
            LandingDust(1);
        } else {
            mRollSoundHandle =
                Sound::PlayLong(mRollSoundHandle, NCS_SEQARC_SCENE, daIbl_SND_ROLL, mCamSpacePos, 0);
        }
    }

    {
        int nv = mSpeed.y + mVertAccel;
        int lim = mTerminalVelocity;
        if (nv >= lim)
            lim = nv;
        mSpeed.y = lim;
    }
    UpdatePosWithOnlySpeed(0);
    UpdateModelMatrix();
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
}

void daIbl_c::SpawnerBehavior() {
    Vector3 pos;
    daPly_c *pl;
    u32 r1;

    if (mStateTimer != 0) {
        mStateTimer--;
        return;
    }

    if (gCurrentSublevel == SUBLEVEL_BOMBHEI_MAP)
        r1 = IBL_MAX_BALLS_BOMBHEI;
    else
        r1 = IBL_MAX_BALLS;
    if (mLiveBalls >= r1)
        return;

    pl = ClosestPlayer();
    if (pl == 0) return;

    {
        const unsigned char *coords = reinterpret_cast<const unsigned char *>(pl) + IBL_PLAYER_POS_OFFSET;
        pos.x = *reinterpret_cast<const s32 *>(coords);
        pos.y = *reinterpret_cast<const s32 *>(coords + 4 );
        pos.z = *reinterpret_cast<const s32 *>(coords + 8 );
    }

    if ((param1 & IBL_PARAM_MASK) != daIbl_KIND_PATH_RAMP) {
        if (pos.y >= mPos.y - FX32_CONST(40))
            return;
    }

    {
        int d = Vec3_HorzDist(&mPos, &pos);
        if (d < mMinSpawnDist) return;
        if (d > mMaxSpawnDist) return;
    }

    if (gCurrentSublevel == SUBLEVEL_HIGH_MT) {
        if (pos.y < -FX32_CONST(2500))
            return;
        mStateTimer = IBL_SPAWN_DELAY_SHORT;
    } else {
        mStateTimer = IBL_SPAWN_DELAY;
    }

    {
        daIbl_c *a;
        int cc = mAreaId;
        a = (daIbl_c *)dActor_c::Spawn(daIbl_ACTOR_IRONBALL, param1, mPos, &mPrevAngle, cc, -1);
        if (a == 0) return;
        {
            mLiveBalls++;
        }
        a->mDispenser = this;
    }
}

int daIbl_c::CleanupResources()
{
    daIbl_c *dispenser = mDispenser;

    if (dispenser != 0) {
        (dispenser->mLiveBalls)--;
    }

    gIronBallModelFile.Release();
    return 1;
}

int daIbl_c::Render()
{
    unsigned char b = mVariant;
    if (b) {
        mModel.Render(&mDrawScale);
    }
    return 1;
}

int daIbl_c::Behavior()
{
    (this->*gIblKindHandlers[mVariant])();
    return 1;
}

inline u32 daIbl_c::GetParam1() const {
    return param1;
}

int daIbl_c::InitResources()
{
    int kind;
    int d;

    mModel.SetFile(dExtSimpleModel_c::LoadFile(gIronBallModelFile), 1, -1);
    if (mShadowModel.InitCylinder() == 0)
        return 0;
    mVertAccel = -FX32_CONST(4);
    mTerminalVelocity = -FX32_CONST(70);
    mVariant = param1 & IBL_PARAM_MASK;

    param1 = GetParam1() >> 4;
    kind = mVariant;

    if (kind == daIbl_KIND_PATH_SLOPE || kind == daIbl_KIND_PATH_RAMP) {
        mPathPtr.FromID(param1 & IBL_PARAM_MASK);
        mNumPathNodes = mPathPtr.NumNodes();
        mPathNodeIndex = 0;
        mPrevNodePos.x = mPos.x;
        mPrevNodePos.y = mPos.y;
        mPrevNodePos.z = mPos.z;
        mPathPtr.GetNode(mNextNodePos, mPathNodeIndex);
        if (Vec3_Equal(&mPos, &mNextNodePos)) {
            mPathNodeIndex += 1;
            mPathPtr.GetNode(mNextNodePos, mPathNodeIndex);
        }
        AdvancePath();
        mPrevAngle.y = mHeadingToNode;
        mKillY = gLevelMinY;
        d = gCurrentSublevel;

        if (d == SUBLEVEL_TIBI_DEKA_T) {
            mHorzSpeed = FX32_CONST(10);
            mDrawScale.x = FX32_CONST(0.5);
            mDrawScale.y = FX32_CONST(0.5);
            mDrawScale.z = FX32_CONST(0.5);
            mdCcAc_c.Init(this, FX32_CONST(30), FX32_CONST(30), DCC_CHAR_PROJECTILE | DCC_ENEMY, DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK);
            mWithMeshClsn.Init(this, FX32_CONST(30), FX32_CONST(30), 0, 0);
            mKillY = -0x640000;
        } else {
            mDrawScale.x = FX32_ONE;
            mDrawScale.y = FX32_ONE;
            mDrawScale.z = FX32_ONE;
            mdCcAc_c.Init(this, FX32_CONST(100), FX32_CONST(100), DCC_CHAR_PROJECTILE | DCC_ENEMY, DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK);
            mWithMeshClsn.Init(this, FX32_CONST(100), FX32_CONST(100), 0, 0);

            d = gCurrentSublevel;
            if (d == SUBLEVEL_TIBI_DEKA_D) {
                mHorzSpeed = FX32_CONST(25);
                mKillY = 0xfec78000;
            } else if (d == SUBLEVEL_HIGH_MT) {
                mHorzSpeed = FX32_CONST(10);
                mKillY = 0xff63c000;
            } else {
                if (d == SUBLEVEL_BOMBHEI_MAP)
                    mHorzSpeed = FX32_CONST(20);
                else
                    mHorzSpeed = FX32_CONST(10);
            }
        }
        UpdatePos(0);
        mWithMeshClsn.SetLimMovFlag();
    } else if (kind == daIbl_KIND_FREE_ROLL) {
        mFlags |= MFLAG_CLIP_BEHAVIOR;
        mDrawScale.x = FX32_ONE;
        mDrawScale.y = FX32_ONE;
        mDrawScale.z = FX32_ONE;
        mdCcAc_c.Init(this, FX32_CONST(100), FX32_CONST(100), DCC_CHAR_PROJECTILE | DCC_ENEMY, DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK);
        mWithMeshClsn.Init(this, FX32_CONST(100), FX32_CONST(100), 0, 0);
        mWithMeshClsn.SetLimMovFlag();
    } else if (kind == daIbl_KIND_SPAWNER) {
        d = gCurrentSublevel;
        if (d == SUBLEVEL_TIBI_DEKA_T) {
            mMinSpawnDist = FX32_CONST(512);
            mMaxSpawnDist = FX32_CONST(6000);
        } else {
            mMinSpawnDist = FX32_CONST(1024);
            if (d == SUBLEVEL_TIBI_DEKA_D)
                mMaxSpawnDist = FX32_CONST(7000);
            else if (d == SUBLEVEL_BOMBHEI_MAP)
                mMaxSpawnDist = FX32_CONST(4600);
            else if (d == SUBLEVEL_HIGH_MT)
                mMaxSpawnDist = FX32_CONST(7000);
            else
                mMaxSpawnDist = FX32_CONST(6500);
        }
    }

    mStateTimer = 0;
    mCoinType = ENEMY_COIN_NONE;
    mRollSoundHandle = 0;
    mDispenser = 0;
    mLiveBalls = 0;
    return 1;
}

daIbl_c *daIbl_c_classInit(void) {
    return new daIbl_c;
}

SpawnInfo<daIbl_c> g_profile_IRONBALL = {
    daIbl_c_classInit,
    0x00dc,
    0x0045,
    2,
    0x64000,
    0x7d0000,
    0x01800000,
    0x01800000
};
