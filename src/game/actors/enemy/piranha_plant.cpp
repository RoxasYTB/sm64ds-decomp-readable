#include "game/game_common.h"
#include "engine/math/vector3_s16.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "game/actors/enemy/piranha_plant.h"
#include "engine/file/shared_file_ref.h"
#include "game/player/player_actor.h"
#include "audio/sound_player.h"
#include "engine/math/approach_helpers.h"
#include "game/actor/spawn_params.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_ids.h"

#define PKN_DIST_NONE 0x7fffffff

#define PKN_FLAGS_BASE 0x10000000

#define PKN_HURT_DAMAGE 3

#define PKN_NUM_ANIM_FILES 6
#define PKN_NUM_POSE_BONES 5

#define PKN_STATE_WAKE_STATE_TIMER_FRAMES_LIMIT 11
#define PKN_STATE_DIE_STATE_TIMER_FRAMES_LIMIT 10

#define PKN_POS_SHIFT 3
#define PKN_BUBBLE_DIST 0xe0
#define PKN_KILL_MODE 1
#define PKN_KILLED_BY_INVINCIBLE_CHAR 2
#define PKN_BGM_FADE_RATE 0x1451
#define PKN_BITE_FRAME_1 0x10
#define PKN_BITE_FRAME_2 0x20
#define PKN_BITE_FRAME_3 0x34
#define PKN_BITE_FRAME_4 0x4b
#define PKN_SHRINK_STEP 0xa3
#define PKN_REGROW_START_SCALE 0x4cc
#define PKN_REGROW_STEP 0x52
#define PKN_HEAD_BONE 6
#define PKN_HEAD_LIFT_UNITS 0x14
#define PKN_BUBBLE_PEAK_FRAME 0x28
#define PKN_BUBBLE_GROWTH_DIVISOR 10
#define PKN_BUBBLE_BASE_SCALE 0x400
#define PKN_BUBBLE_RAISE_UNITS 0x18

#define PKN_VULN_FLAGS (DCC_GROUND_POUND | DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_EGG | DCC_FIRE)
#define PKN_HIT_MASK (DCC_MEGA_CHARACTER | DCC_GROUND_POUND | DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_DIVE | DCC_EGG | DCC_EXPLOSION | 0x20800)

#define STATE_WAIT 0
#define STATE_SLEEP 1
#define STATE_BITE 2
#define STATE_WAKE 3
#define STATE_DOZE 4
#define STATE_DIE 5
#define STATE_SHRINK 6
#define STATE_GONE 7
#define STATE_REGROW 8

#define ACTOR_YOSHI_EGG 9
#define ACTOR_PLAYER 191
#define ACTOR_BLUE_COIN 290

enum daPkn_c_AssetId {
    ASSET_PAKKUN_ATTACK_BCA = 0x03cf,
    ASSET_PAKKUN_DEAD_BCA = 0x03d0,
    ASSET_PAKKUN_FIRE_BCA = 0x03d1,
    ASSET_PAKKUN_FIRE_ED_BCA = 0x03d2,
    ASSET_PAKKUN_MODEL_BMD = 0x03d3,
    ASSET_PAKKUN_SLEEP_BCA = 0x03d4,
    ASSET_PAKKUN_SLEEP_LOOP_BCA = 0x03d5
};

ModelFile gPakkunModelModelFile(ASSET_PAKKUN_MODEL_BMD);
AnimFile gPakkunAttackAnimationFile(ASSET_PAKKUN_ATTACK_BCA);
AnimFile gPakkunDeadAnimationFile(ASSET_PAKKUN_DEAD_BCA);
AnimFile gPakkunSleepAnimationFile(ASSET_PAKKUN_SLEEP_BCA);
AnimFile gPakkunSleepLoopAnimationFile(ASSET_PAKKUN_SLEEP_LOOP_BCA);
AnimFile gPakkunFireAnimationFile(ASSET_PAKKUN_FIRE_BCA);
AnimFile gPakkunFireEdAnimationFile(ASSET_PAKKUN_FIRE_ED_BCA);

extern ModelFile gAbukuModelFile;

extern SharedFilePtr *const sPknAnimFiles[6];

typedef void (daPkn_c::*PknStatePMF)();

PknStatePMF sPknStates[9] = {
    &daPkn_c::StateWait,   &daPkn_c::StateSleep, &daPkn_c::StateBite,
    &daPkn_c::StateWake,   &daPkn_c::StateDoze,  &daPkn_c::StateDie,
    &daPkn_c::StateShrink, &daPkn_c::StateGone,  &daPkn_c::StateRegrow,
};

extern void PlayBank3SoundAtPosition(u32 id, const Vector3 *pos);

extern const u8 sPoseBones[8] = {0, 3, 4, 5, 6, 0, 0, 0};
SharedFilePtr *const sPknAnimFiles[6] = {
    &gPakkunAttackAnimationFile, &gPakkunDeadAnimationFile, &gPakkunSleepAnimationFile,
    &gPakkunSleepLoopAnimationFile, &gPakkunFireAnimationFile, &gPakkunFireEdAnimationFile,
};
extern const int sDieSlideCurve[5] = {0x78, 0x70, 0x40, 0x10, 0};
extern const int sDieUnusedCurve[5] = {-8, -0x20, -0x30, -0x40, -0x40};
extern const int sDieRiseCurve[10] = {0x40, 0x80, 0xc0, 0xd0, 0xd0,
                                            0xd0, 0xd0, 0xc8, 0xc0, 0xc0};

daPkn_c *daPkn_c_classInit() {
    return new daPkn_c();
}

SpawnInfo<daPkn_c> g_profile_PAKUN = {
    daPkn_c_classInit,
    0x00fa,
    0x006c,
    0x10000002,
    0x64000,
    0xc8000,
    0x1000000,
    0x1000000
};

int daPkn_c::InitResources()
{
    int i;
    Vector3 v;
    for (i = 0; i < PKN_NUM_ANIM_FILES; i++)
        dExtFrameCtrl_c::LoadFile(*sPknAnimFiles[i]);
    LoadBlueCoinModel();
    dExtSimpleModel_c::LoadFile(gPakkunModelModelFile);
    dExtSimpleModel_c::LoadFile(gAbukuModelFile);
    if (mAnmModel.SetFile((BMD_File *)gPakkunModelModelFile.filePtr, 1, -1) == 0)
        return 0;
    if (mModel.SetFile((BMD_File *)gAbukuModelFile.filePtr, 1, -1) == 0)
        return 0;
    mdCcAc_c1.Init(this, FX32_CONST(50), FX32_CONST(100), DCC_CHAR_PROJECTILE | DCC_ENEMY, PKN_VULN_FLAGS);
    mdCcAc_c2.Init(this, FX32_CONST(130), FX32_CONST(100), DCC_CHAR_MOVEMENT, PKN_VULN_FLAGS);
    v.x = 0; v.y = 0; v.z = 0;
    mdCcAcPos_c.Init(this, v, FX32_CONST(70), FX32_CONST(100), DCC_CHAR_MOVEMENT | DCC_ENEMY, 0);
    mScale.x = FX32_ONE;
    mScale.y = FX32_ONE;
    mScale.z = FX32_ONE;
    mState = STATE_WAIT;
    mTargetAngleY = mPrevAngle.y;
    mPlayerDist = PKN_DIST_NONE;
    mClosestPlayer = 0;
    mClsnEnabled = 0;
    mSubSoundFadedOut = 1;
    mStateTimer = 0;
    mCoinType = ENEMY_COIN_BLUE;
    mPlayerAirborne = 0;
    mWithMeshClsn.Init(this, FX32_CONST(100), FX32_CONST(100), 0, 0);
    mHeadClsnOffset.x = mPos.x;
    mHeadClsnOffset.y = mPos.y;
    mHeadClsnOffset.z = mPos.z;
    {
        Vector3 *home = &mHeadClsnOffset;
        mHomePos = *home;

        int ang = (u16)mAngle.y >> 4;
        int y0 = mPos.y;
        int z0 = mPos.z;
        int cosv = FX_CosIdx(ang);
        int sinv = FX_SinIdx(ang);
        int z = cosv * PKN_BUBBLE_DIST + z0;
        int y = y0 + FX32_CONST(55.5);
        int x = sinv * PKN_BUBBLE_DIST + mPos.x;
        mBubblePos.x = x;
        mBubblePos.y = y;
        mBubblePos.z = z;
    }
    mParticleHandle2 = 0;
    mParticleHandle = mParticleHandle2;
    mLoopSoundHandle = 0;
    mAnmModel.SetAnim((BCA_File *)gPakkunSleepLoopAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

int daPkn_c::Behavior()
{
    int r;
    int old;
    int cur;
    r = UpdateKillByInvincibleChar(mWithMeshClsn, mAnmModel, PKN_KILL_MODE);
    if (r != 0) {
        if (r == PKN_KILLED_BY_INVINCIBLE_CHAR) {
            mCoinType = ENEMY_COIN_NONE;
            mState = STATE_GONE;
            mScale.x = 0;
            mScale.y = 0;
            mScale.z = 0;
            mPos.x = mHomePos.x;
            mPos.y = mHomePos.y;
            mPos.z = mHomePos.z;
        }
        return 1;
    }
    MakeVanishLuigiWork(mdCcAc_c1);
    mAnmModel.Advance();
    TrackClosestPlayer();
    old = mState;
    (this->*sPknStates[old])();
    mStateTimer++;
    cur = mState;
    if (old != cur) {
        if (cur == STATE_DIE) {
            mFlags &= ~PKN_FLAGS_BASE;
        }
        mStateTimer = 0;
        mLoopSoundHandle = 0;
    }
    UpdatePose();
    mdCcAc_c1.Clear();
    mdCcAc_c2.Clear();
    mdCcAcPos_c.Clear();
    if (mClsnEnabled != 0) {
        mdCcAc_c1.Update();
        mdCcAc_c2.Update();
        if (mState == STATE_BITE) {
            mdCcAcPos_c.SetPosRelativeToActor(mHeadClsnOffset);
            mdCcAcPos_c.Update();
        }
    }
    return 1;
}

int daPkn_c::Render()
{
    if (mScale.x == 0)
        return 1;
    mAnmModel.Render(&mScale);
    if (mAnmModel.file == gPakkunSleepLoopAnimationFile.filePtr)
        mModel.Render(&mBubbleScale);
    return 1;
}

void daPkn_c::OnPendingDestroy()
{
}

int daPkn_c::CleanupResources()
{
    int i;
    gPakkunModelModelFile.Release();
    for (i = 0; i < PKN_NUM_ANIM_FILES; i++)
        sPknAnimFiles[i]->Release();
    UnloadBlueCoinModel();
    gAbukuModelFile.Release();
    return 1;
}

void daPkn_c::StateWait()
{
    mScale.x = FX32_ONE;
    mScale.y = FX32_ONE;
    mScale.z = FX32_ONE;
    mClsnEnabled = 1;
    mFlags |= PKN_FLAGS_BASE;
    mAnmModel.SetAnim((BCA_File *)gPakkunSleepLoopAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    if (mPlayerDist < FX32_CONST(1200))
        mState = STATE_SLEEP;
    CheckHits();
}

void daPkn_c::StateSleep()
{
    mClsnEnabled = 1;
    if (mAnmModel.Finished() || mAnmModel.WillHitFrame(0))
        mAnmModel.SetAnim((BCA_File *)gPakkunSleepLoopAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    int thr = (mPlayerAirborne != 0) ? FX32_CONST(300) : FX32_CONST(400);
    if (mPlayerDist < thr && PlayerMovingFast()) {
        mAnmModel.SetAnim((BCA_File *)gPakkunSleepAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
        mState = STATE_WAKE;
        PlayBank3SoundAtPosition(NCS_SE_SCT_PKF_AWAKE, &mCamSpacePos);
        Particle::System::NewSimple(kPtclPiranhaWakeA, mBubblePos.x, mBubblePos.y, mBubblePos.z);
        Particle::System::NewSimple(kPtclPiranhaWakeB, mBubblePos.x, mBubblePos.y, mBubblePos.z);
        return;
    }
    mLoopSoundHandle = Sound::PlayLong(mLoopSoundHandle, NCS_SEQARC_SCENE, NCS_SE_SCT_PKF_SLEEP_LV, mCamSpacePos, 0);
    if (mPlayerDist < FX32_CONST(850)) {
        Sound::PlaySub(NCS_BGM_PUKKUN, 0, SOUND_VOLUME_MAX, PKN_BGM_FADE_RATE, 0);
        mSubSoundFadedOut = 0;
    } else if (mSubSoundFadedOut == 0) {
        if (Sound::PlaySub(NCS_BGM_PUKKUN, SOUND_VOLUME_MAX, 0, PKN_BGM_FADE_RATE, 0))
            mSubSoundFadedOut = 1;
    }
    CheckHits();
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

static inline int IsActorID(dActor_c *actor, int id) {
    return actor->actorID == id;
}

void daPkn_c::StateBite()
{
    dActor_c *actor;
    u32 flags;
    Vector3 pos1;
    Vector3 pos2;

    mClsnEnabled = 1;

    if (mAnmModel.WillHitFrame(PKN_BITE_FRAME_1) || mAnmModel.WillHitFrame(PKN_BITE_FRAME_2) ||
        mAnmModel.WillHitFrame(PKN_BITE_FRAME_3) || mAnmModel.WillHitFrame(PKN_BITE_FRAME_4)) {
        PlayBank3SoundAt(NCS_SE_SCT_PKF_ATTACK, &mCamSpacePos);
    }

    ApproachLinear(mPrevAngle.y, mTargetAngleY, DEG(11.25));
    mAngle.y = mPrevAngle.y;

    if (mAnmModel.Finished() != 0) {
        int thr;
        if (mPlayerAirborne != 0)
            thr = FX32_CONST(300);
        else
            thr = FX32_CONST(400);
        thr = thr + FX32_CONST(100);
        if (mPlayerDist > thr)
            mState = STATE_DOZE;
        else
            mAnmModel.currFrame = 0;
    }

    if (mdCcAc_c1.otherOwner != 0) {
        actor = dActor_c::FindWithID(mdCcAc_c1.otherOwner);
        if (actor != 0) {
            if (IsPlayerActor(actor)) {
                flags = mdCcAc_c1.hitFlags;
                if (flags & DCC_MEGA_CHARACTER) {
                    ((daPly_c *)actor)->IncMegaKillCount();
                    PlayBank3SoundAtPosition(NCS_SE_SCT_HIT_SMALL, &mCamSpacePos);
                    Die();
                    return;
                }
                if (((daPly_c *)actor)->mIsMetal != 0) {
                    Die();
                    return;
                }
                if (((daPly_c *)actor)->mIsVanish == 0) {
                    pos1.x = mPos.x;
                    pos1.y = mPos.y;
                    pos1.z = mPos.z;
                    ((daPly_c *)actor)->Hurt(pos1, PKN_HURT_DAMAGE, FX32_CONST(12), 1, 0, 1);
                    return;
                }
                if ((flags & DCC_FIRE) == 0)
                    return;
                Die();
                return;
            }
            if ((mdCcAc_c1.hitFlags & DCC_EGG) != 0) {
                if (IsActorID(actor, ACTOR_YOSHI_EGG)) {
                    Die();
                    return;
                }
            }
        }
    }

    if (mdCcAc_c2.otherOwner != 0) {
        actor = dActor_c::FindWithID(mdCcAc_c2.otherOwner);
        if (actor != 0) {
            if (IsPlayerActor(actor)) {
                if ((mdCcAc_c1.hitFlags & DCC_MEGA_CHARACTER) != 0) {
                    ((daPly_c *)actor)->IncMegaKillCount();
                    PlayBank3SoundAtPosition(NCS_SE_SCT_HIT_SMALL, &mCamSpacePos);
                    Die();
                    return;
                }
                if (((daPly_c *)actor)->mIsMetal != 0) {
                    Die();
                    return;
                }
                if ((mdCcAc_c2.hitFlags & DCC_FIRE) == 0)
                    return;
                Die();
                return;
            }
            if ((mdCcAc_c2.hitFlags & DCC_EGG) != 0) {
                if (IsActorID(actor, ACTOR_YOSHI_EGG)) {
                    Die();
                    return;
                }
            }
        }
    }

    if (mdCcAcPos_c.otherOwner == 0)
        return;
    actor = dActor_c::FindWithID(mdCcAcPos_c.otherOwner);
    if (actor == 0)
        return;
    if (!IsPlayerActor(actor))
        return;
    if ((mdCcAcPos_c.hitFlags & DCC_MEGA_CHARACTER) != 0) {
        ((daPly_c *)actor)->IncMegaKillCount();
        PlayBank3SoundAtPosition(NCS_SE_SCT_HIT_SMALL, &mCamSpacePos);
        Die();
        return;
    }
    if (((daPly_c *)actor)->mIsMetal != 0)
        return;
    pos2.x = mPos.x;
    pos2.y = mPos.y;
    pos2.z = mPos.z;
    ((daPly_c *)actor)->Hurt(pos2, PKN_HURT_DAMAGE, FX32_CONST(12), 1, 0, 1);
}

void daPkn_c::StateWake()
{
    Sound::PlaySub(NCS_BGM_PUKKUN, SOUND_VOLUME_MAX, 0, FX32_CONST(12.7), 0);
    if (CheckHits() != 0) return;
    if (mStateTimer <= PKN_STATE_WAKE_STATE_TIMER_FRAMES_LIMIT)
        return;
    if (!mAnmModel.Finished())
        return;
    mAnmModel.SetAnim((BCA_File *)gPakkunAttackAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    mState = STATE_BITE;
}

void daPkn_c::StateDoze()
{
    mClsnEnabled = 1;
    if (mAnmModel.Finished()) {
        mAnmModel.SetAnim((BCA_File *)gPakkunSleepAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
        mState = STATE_SLEEP;
    } else {
        int thresh = (mPlayerAirborne != 0) ? FX32_CONST(300) : FX32_CONST(400);
        if (mPlayerDist < thresh) {
            if (PlayerMovingFast() != 0) {
                mAnmModel.currFrame = 0;
                mState = STATE_BITE;
            }
        }
    }
}

void daPkn_c::StateDie()
{
    Vector3 pos;

    Sound::PlaySub(NCS_BGM_PUKKUN, SOUND_VOLUME_MAX, 0, FX32_CONST(12.7), 0);
    mClsnEnabled = 0;
    if (mStateTimer < PKN_STATE_DIE_STATE_TIMER_FRAMES_LIMIT) {
        pos.x = mPos.x;
        pos.y = mPos.y;
        pos.z = mPos.z;
        pos.x += sDieSlideCurve[mStateTimer] * FX_SinIdx((u16)mAngle.y >> 4);
        pos.z += sDieSlideCurve[mStateTimer] * FX_CosIdx((u16)mAngle.y >> 4);
        pos.y += sDieRiseCurve[mStateTimer] << 12;
        mParticleHandle = Particle::System::New(mParticleHandle, kPtclPiranhaDeathBurst, pos.x,
                                                pos.y, pos.z, 0, 0);
    }
    if (mAnmModel.Finished() == 0)
        return;
    mState = STATE_SHRINK;
    mParticleHandle2 = 0;
    mParticleHandle = mParticleHandle2;
}

void daPkn_c::StateShrink()
{
    int scale;

    mClsnEnabled = 0;
    scale = mScale.x;
    if (mStateTimer == 0) {
        PlayBank3SoundAtPosition(NCS_SE_SCT_HNA_SMALL, &mCamSpacePos);
        scale = FX32_CONST(1.0);
    }

    mParticleHandle = Particle::System::New(mParticleHandle, kPtclPiranhaDeathSmokeA, mPos.x,
                                            mPos.y + FX32_CONST(30), mPos.z, 0, 0);
    mParticleHandle2 = Particle::System::New(mParticleHandle2, kPtclPiranhaDeathSmokeB, mPos.x,
                                             mPos.y + FX32_CONST(30), mPos.z, 0, 0);

    if (scale > 0) {
        scale = scale - PKN_SHRINK_STEP;
    } else {
        scale = 0;
        if (mCoinType != ENEMY_COIN_NONE) {
            Vector3 v(mPos.x, mPos.y + FX32_CONST(120), mPos.z);
            dActor_c::Spawn(ACTOR_BLUE_COIN, 0, v, 0, mAreaId, -1);
            mCoinType = ENEMY_COIN_NONE;
        }
        mState = STATE_GONE;
    }
    mScale.x = scale;
    mScale.y = scale;
    mScale.z = scale;
}

void daPkn_c::StateGone()
{
    mClsnEnabled = 0;
    if (mPlayerDist <= FX32_CONST(1200)) return;
    mState = STATE_REGROW;
    mParticleHandle2 = 0;
    mParticleHandle = mParticleHandle2;
    mAnmModel.SetAnim((BCA_File *)gPakkunSleepAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
}

void daPkn_c::StateRegrow()
{
    int v;
    mClsnEnabled = 0;
    v = mScale.x;
    if (mStateTimer == 0)
        v = PKN_REGROW_START_SCALE;
    if (v < FX32_CONST(1)) {
        v += PKN_REGROW_STEP;
    } else {
        mState = STATE_WAIT;
        v = FX32_CONST(1);
    }
    mScale.x = v;
    mScale.y = v;
    mScale.z = v;
}

void daPkn_c::TrackClosestPlayer()
{
    Vector3 v;
    mClosestPlayer = ClosestPlayer();
    daPly_c *p = mClosestPlayer;
    if (p != 0) {
        Vector3 *pos = &p->mPos;
        v.x = pos->x;
        v.y = pos->y;
        v.z = pos->z;
        mPlayerDist = Vec3_Dist(&mPos, &v);
        mTargetAngleY = Vec3_HorzAngle(&mPos, &v);
        mPlayerAirborne = mClosestPlayer->mIsAirborne;
    } else {
        mPlayerDist = PKN_DIST_NONE;
        mTargetAngleY = mAngle.y;
    }
}

int daPkn_c::PlayerMovingFast()
{
    daPly_c *p = mClosestPlayer;
    if (p == 0) return 0;
    if (p->mSpeed.y > FX32_CONST(10))
        return 1;
    return p->mHorzSpeed > FX32_CONST(10);
}

int daPkn_c::CheckHits()
{
    daPly_c *actor;
    u32 flags;
    u32 id;

    id = mdCcAc_c1.otherOwner;
    if (id != 0) {
        actor = static_cast<daPly_c *>(dActor_c::FindWithID(id));
        if (actor != 0) {
            if (IsPlayerActor(actor)) {
                flags = mdCcAc_c1.hitFlags & PKN_HIT_MASK;
                if (flags != 0) {
                    if (flags & DCC_MEGA_CHARACTER) {
                        actor->IncMegaKillCount();
                        PlayBank3SoundAtPosition(NCS_SE_SCT_HIT_SMALL, &mCamSpacePos);
                    }
                    PlayLandingSound(flags);
                    Die();
                } else if (JumpedOnByPlayer(mdCcAc_c1, *actor) != 0) {
                    actor->Bounce(FX32_CONST(40));
                    Die();
                } else if (mdCcAc_c1.hitFlags & DCC_FIRE) {
                    Die();
                } else {
                    Vector3 v;
                    v.x = mPos.x;
                    v.y = mPos.y;
                    v.z = mPos.z;
                    actor->Hurt(v, PKN_HURT_DAMAGE, FX32_CONST(12), 1, 0, 1);
                    mAnmModel.SetAnim((BCA_File *)gPakkunSleepAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
                    mAnmModel.SetFlags(ANIM_PLAY_ONCE);
                    mState = STATE_WAKE;
                    PlayBank3SoundAtPosition(NCS_SE_SCT_PKF_AWAKE, &mCamSpacePos);
                    return 0;
                }
                return 1;
            } else if (mdCcAc_c1.hitFlags & DCC_EGG) {
                if (IsActorID(actor, ACTOR_YOSHI_EGG)) {
                    Die();
                    return 1;
                }
            }
        }
    }

    id = mdCcAc_c2.otherOwner;
    if (id != 0) {
        actor = static_cast<daPly_c *>(dActor_c::FindWithID(id));
        if (actor != 0) {
            if (IsPlayerActor(actor)) {
                flags = mdCcAc_c2.hitFlags & PKN_HIT_MASK;
                if (flags != 0) {
                    if (flags & DCC_MEGA_CHARACTER) {
                        actor->IncMegaKillCount();
                        PlayBank3SoundAtPosition(NCS_SE_SCT_HIT_SMALL, &mCamSpacePos);
                    }
                    PlayLandingSound(flags);
                    Die();
                    return 1;
                }
                if (JumpedOnByPlayer(mdCcAc_c1, *actor) != 0) {
                    actor->Bounce(FX32_CONST(40));
                    Die();
                    return 1;
                }
                if (mdCcAc_c2.hitFlags & DCC_FIRE) {
                    Die();
                    return 1;
                }
            } else if (mdCcAc_c2.hitFlags & DCC_EGG) {
                if (IsActorID(actor, ACTOR_YOSHI_EGG)) {
                    Die();
                    return 1;
                }
            }
        }
    }
    return 0;
}

void daPkn_c::UpdatePose()
{
    Vector3s ang;
    Matrix4x3 saved;
    Vector3 bubblePos;
    Vector3 pos;
    int i;
    int scale;

    Vec3_Asr(&pos, &mPos, PKN_POS_SHIFT);
    Matrix4x3_FromTranslation(&gScratchMtx, pos.x, pos.y, pos.z);
    saved = gScratchMtx;
    Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, mAngle.y);
    mAnmModel.mat4x3 = gScratchMtx;

    ang.x = 0;
    ang.y = 0;
    ang.z = 0;
    {
        ModelBone *bones = mAnmModel.data.bones;
        for (i = 0; i < PKN_NUM_POSE_BONES; i++)
            ang.y += (s16)bones[sPoseBones[i]].rotY;
    }

    mHeadClsnOffset.x = 0;
    mHeadClsnOffset.y = 0;
    mHeadClsnOffset.z = 0;
    gScratchMtx = saved;
    MTX_Concat43(&mAnmModel.data.transforms[PKN_HEAD_BONE], &gScratchMtx, &gScratchMtx);
    mHeadClsnOffset.x = gScratchMtx.t.x;
    mHeadClsnOffset.y = gScratchMtx.t.y;
    mHeadClsnOffset.z = gScratchMtx.t.z;
    Vec3_LslInPlace(&mHeadClsnOffset, PKN_POS_SHIFT);
    VEC_Subtract(&mHeadClsnOffset, &mPos, &mHeadClsnOffset);

    mHeadClsnOffset.y -= FX_SinCosTable_[((u16)ang.x >> 4) << 1] * PKN_HEAD_LIFT_UNITS + FX32_CONST(50);
    mHeadClsnOffset.z += FX32_CONST(50);

    bubblePos = mPos;

    {
        int rr = ((u32)(mAnmModel.currFrame << 4) >> 0x10);
        int d = rr - PKN_BUBBLE_PEAK_FRAME;
        if (d < 0)
            d = -d;
        scale = ((d << 12) / PKN_BUBBLE_GROWTH_DIVISOR) + PKN_BUBBLE_BASE_SCALE;
        if (scale < FX32_CONST(0.5))
            scale = FX32_CONST(0.5);
        mBubbleScale.x = scale;
        mBubbleScale.y = scale;
        mBubbleScale.z = scale;
    }

    bubblePos.x += FX_SinIdx((u16)mAngle.y >> 4) * PKN_BUBBLE_DIST;
    scale = scale - FX32_CONST(0.75);
    bubblePos.z += FX_CosIdx((u16)mAngle.y >> 4) * PKN_BUBBLE_DIST;
    bubblePos.y += scale * PKN_BUBBLE_RAISE_UNITS + FX32_CONST(56);

    mBubblePos = bubblePos;

    Matrix4x3_FromTranslation(&mModel.mat4x3, bubblePos.x >> 3, bubblePos.y >> 3, bubblePos.z >> 3);
}

s32 daPkn_c::OnAimedAtWithEgg()
{
    return FX32_CONST(70);
}

void daPkn_c::EnterLunge(int frame)
{
    mState = STATE_BITE;
    mAnmModel.SetAnim((BCA_File *)gPakkunAttackAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    mAnmModel.currFrame = (u16)frame << 12;
}

void daPkn_c::Die()
{
    PlayBank3SoundAt(NCS_SE_SCT_PKF_DOWN, &mCamSpacePos);
    mState = STATE_DIE;
    mAnmModel.SetAnim((BCA_File *)gPakkunDeadAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
}

u32 sPknBssTail[6];
