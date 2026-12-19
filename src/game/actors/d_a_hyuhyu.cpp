//cpp
/* *
 * Fwoosh, the cloud that blows (profile HYUHYU).
 *
 * The cloud (mVariant 0) turns toward the nearest player. Once that player
 * is within 1000.0 and passes the signed bearing threshold, it plays its
 * blow animation; on
 * frames 31 and later it emits the two gust particle streams and, every
 * other frame, spawns a gust -- another HYUHYU actor with param1 = 1 --
 * aimed at the player with a little random spread in heading. When the
 * animation ends it waits 100 frames before it can blow again.
 *
 * A gust (mVariant 1) has no model. It flies 30.0 a frame along its pitch
 * and heading while its pitch climbs, and removes itself after 40 frames or
 * on touching the ground or a wall. A player it hits, unless metal, mega,
 * already collecting a cap, is blown away. Wings and balloon form prevent
 * the subsequent cap loss; otherwise an eligible cap is dropped as an
 * OBJ_MARIO_CAP actor that flies off.
 *
 * FUNCTION ORDER IS THE REVERSE OF THE ROM'S -- mwccarm emits one .text
 * section per function in the reverse of source order.
 *
 * The six state handlers (StateWait*, StateBlow*, StateGustFly*), SetState
 * and the two helpers are daHyuhyu_c members. ov091's static initializer
 * copies the handlers' pointer-to-members into the three state records
 * mState points at.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum d_a_hyuhyu_AssetId {
    ASSET_HYUHYU_BMD = 0x032f,
    ASSET_HYUHYU_ATTACK_BCA = 0x0330,
    ASSET_HYUHYU_WAIT_BCA = 0x0331
};

#include "common.h"
#include "daHyuhyu_c.h"
#include "daPly_c.h"
#include "SaveData.h"
#include "SharedFilePtr.h"
#include "Particle__System.h"
#include "ParticleIds.h"
#include "math/MtxStack.h"
#include "LevelRng.h"
#include "nitro/fx/fx_trig.h"
#include "math/CalcLib.h"
#include "sound_data.h"
#include "enemy_death_ids.h"

/* dActor_c::mFlags bits, after the bit table in include/dActor_c.h. */
#define MFLAG_OFF_SCREEN 0x8
#define MFLAG_YOSHI_MOUTH_B 0x40000


/* Actor ids, from symbols/actor_debug_names.tsv. */
#define ACTOR_PLAYER 191
#define ACTOR_HYUHYU 231
#define ACTOR_OBJ_MARIO_CAP 269

#define HYUHYU_PARAM_MASK 0xff /* param1's low byte: the variant, 0xff stands for 0 */
#define HYUHYU_FLAGS_BASE 0x10000000 /* profile bit, consumer unrecovered */
#define HYUHYU_POS_SHIFT 3
#define HYUHYU_APPROACH_RATE 0xa
#define HYUHYU_BREATH_FRAME 31 /* animation frame that plays the breath sound */
#define HYUHYU_JITTER_MASK 3 /* a random 0..3 quarter steps of 0x1000 */
#define HYUHYU_WAIT_TIME 100
#define HYUHYU_GUST_TIME 40
#define HYUHYU_PITCH_STEP 0x80

struct BCA_File;
struct BMD_File;

extern ModelFile gMarioCapModelFile;
extern ModelFile gLuigiCapModelFile;
extern ModelFile gWarioCapModelFile;
extern daHyuhyu_c_State sHyuhyuBlowState; /* cloud: blowing */
extern daHyuhyu_c_State sHyuhyuGustFlyState; /* gust: flying */
extern daHyuhyu_c_State sHyuhyuWaitState; /* cloud: waiting */

/* C helpers with no shared header. */

void PlayBank3SoundAtPosition(u32 id, const Vector3 *pos);

extern ModelFile gHyuhyuModelFile; /* BMD */
extern AnimFile gHyuhyuAttackAnimationFile;  /* BCA: blow */
extern AnimFile gHyuhyuWaitAnimationFile;  /* BCA: wait */

/* Actor ID 0xbf is PLAYER; dActor_c::mFlags bit 0x40000 is set while the
 * actor is in Yoshi's mouth. int-returning, so the ROM materializes the 0/1
 * before testing it; a direct test does not. */
static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

static inline int IsInYoshiMouth(dActor_c *actor) {
    return (actor->mFlags & MFLAG_YOSHI_MOUTH_B) != 0;
}

ModelFile gHyuhyuModelFile(ASSET_HYUHYU_BMD);       /* BMD */
AnimFile gHyuhyuAttackAnimationFile(ASSET_HYUHYU_ATTACK_BCA); /* BCA: blow */
AnimFile gHyuhyuWaitAnimationFile(ASSET_HYUHYU_WAIT_BCA);   /* BCA: wait */

typedef int (daHyuhyu_c::*HyuhyuStateFn)();

/* The six state member-pointer records live in .data; the static initializer copies them into the
 * three state records below, one {enter, execute} pair each. */
extern HyuhyuStateFn sHyuhyuWaitInitPmf; /* StateWaitInit */
extern HyuhyuStateFn sHyuhyuWaitMainPmf; /* StateWaitMain */
extern HyuhyuStateFn sHyuhyuBlowInitPmf; /* StateBlowInit */
extern HyuhyuStateFn sHyuhyuBlowMainPmf; /* StateBlowMain */
extern HyuhyuStateFn sHyuhyuGustFlyInitPmf; /* StateGustFlyInit */
extern HyuhyuStateFn sHyuhyuGustFlyMainPmf; /* StateGustFlyMain */

daHyuhyu_c_State sHyuhyuWaitState = {sHyuhyuWaitInitPmf,
                                        sHyuhyuWaitMainPmf}; /* cloud: waiting */
daHyuhyu_c_State sHyuhyuBlowState = {sHyuhyuBlowInitPmf,
                                        sHyuhyuBlowMainPmf}; /* cloud: blowing */
daHyuhyu_c_State sHyuhyuGustFlyState = {sHyuhyuGustFlyInitPmf,
                                        sHyuhyuGustFlyMainPmf}; /* gust: flying */

/* The dEnemyBase_c C2, the vptr store and the dCcAc_c / dBgCh_Actr /
   dExtAnmModel_c C1s at 0x110 / 0x144 / 0x300 all fall out of the one `new`. */
daHyuhyu_c *daHyuhyu_c_classInit() {
    return new daHyuhyu_c();
}

int daHyuhyu_c::OnYoshiTryEat() {
    return YOSHI_EAT_SWALLOW;
}

void daHyuhyu_c::OnTurnIntoEgg(daPly_c &player) {
    MarkForDestruction();
}

int daHyuhyu_c::OnAimedAtWithEgg() {
    return FX32_CONST(31);
}

int daHyuhyu_c::InitResources() {
    mVariant = param1 & HYUHYU_PARAM_MASK;
    mTerminalVelocity = -FX32_CONST(30);
    if (mVariant == HYUHYU_PARAM_MASK)
        mVariant = 0;
    if (mVariant == 1) {
        mdCcAc_c.Init(this, FX32_CONST(60), FX32_CONST(20), DCC_CHAR_MOVEMENT | DCC_ENEMY, 0);
        SetState(&sHyuhyuGustFlyState);
        mWithMeshClsn.Init(this, FX32_CONST(20), 0, 0, 0);
        mFlags = 0;
        return 1;
    }
    mdCcAc_c.Init(this, FX32_CONST(100), FX32_CONST(100), DCC_CHAR_MOVEMENT | DCC_ENEMY, DCC_MEGA_CHARACTER | DCC_EGG | DCC_YOSHI_TONGUE | DCC_FIRE);
    mFlags = HYUHYU_FLAGS_BASE;
    dExtSimpleModel_c::LoadFile(gMarioCapModelFile);
    dExtSimpleModel_c::LoadFile(gLuigiCapModelFile);
    dExtSimpleModel_c::LoadFile(gWarioCapModelFile);
    mAnmModel.SetFile(dExtSimpleModel_c::LoadFile(gHyuhyuModelFile), 1, -1);
    dExtFrameCtrl_c::LoadFile(gHyuhyuAttackAnimationFile);
    dExtFrameCtrl_c::LoadFile(gHyuhyuWaitAnimationFile);
    mAnmModel.speed = FX32_ONE;
    SetState(&sHyuhyuWaitState);
    return 1;
}

int daHyuhyu_c::Behavior() {
    if (UpdateYoshiEat(mWithMeshClsn) != 0) {
        mdCcAc_c.Clear();
        if (mEatenByYoshi != 0 && mSpitOutTimer == 0)
            mdCcAc_c.Update();
        UpdateModelTransform();
        return 1;
    }

    DecIfAbove0_Short(&mStateTimer);
    {
        daHyuhyu_c_State *state = mState;
        if (state->execute != 0)
            (this->*state->execute)();
    }
    mAngle.x = mPrevAngle.x;
    mAngle.y = mPrevAngle.y;
    mAngle.z = mPrevAngle.z;
    /* Fall, no faster than mTerminalVelocity. The cartridge reloads and
       rewrites mSpeed.z here too (a whole-vector store, most likely); a plain
       clamp misses. */
    {
        int speed = mSpeed.y + mVertAccel;
        int limit = mTerminalVelocity;
        if (speed >= limit)
            limit = speed;
        int speedZ = mSpeed.z;
        mSpeed.y = limit;
        mSpeed.z = speedZ;
    }
    UpdatePosWithOnlySpeed(&mdCcAc_c);
    HandleCylinderHit();
    mdCcAc_c.Clear();
    mdCcAc_c.Update();

    if (mVariant == 1) {
        UpdateWMClsn(mWithMeshClsn, 0);
        return 1;
    }

    mAnmModel.Advance();
    UpdateModelTransform();
    return 1;
}

int daHyuhyu_c::Render() {
    if (mVariant == 1)
        return 1;
    if (IsInYoshiMouth(this))
        return 1;
    mAnmModel.Render(0);
    return 1;
}

void daHyuhyu_c::OnPendingDestroy() {}

int daHyuhyu_c::CleanupResources() {
    if (mVariant == 1)
        return 1;
    gMarioCapModelFile.Release();
    gLuigiCapModelFile.Release();
    gWarioCapModelFile.Release();
    gHyuhyuModelFile.Release();
    gHyuhyuAttackAnimationFile.Release();
    gHyuhyuWaitAnimationFile.Release();
    return 1;
}

/* The model matrix: translation at 1/8 scale, then the rotation. */
void daHyuhyu_c::UpdateModelTransform() {
    Vector3 pos;
    Vec3_Asr(&pos, &mPos, HYUHYU_POS_SHIFT);
    Matrix4x3_FromTranslation(&gScratchMtx, pos.x, pos.y, pos.z);
    Matrix4x3_ApplyInPlaceToRotationXYZExt(&gScratchMtx, mAngle.x, mAngle.y, mAngle.z);
    mAnmModel.mat4x3 = gScratchMtx;
}

/* Enter `state`, running its enter handler if it has one. */
int daHyuhyu_c::SetState(daHyuhyu_c_State *state) {
    mState = state;
    daHyuhyu_c_State *cur = mState;
    if (cur->enter == 0)
        return 1;
    return (this->*cur->enter)();
}

/* Cloud, waiting: enter. Loop the wait animation. */
int daHyuhyu_c::StateWaitInit() {
    mAnmModel.SetAnim((BCA_File *)gHyuhyuWaitAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

/* Cloud, waiting: execute. Turn toward the nearest player; blow once the
   cool-down is over, that player is within 1000.0, and the signed bearing
   returned by Vec3_HorzAngle is below 0x1000. */
int daHyuhyu_c::StateWaitMain() {
    daPly_c *player = ClosestPlayer();

    if (player != 0) {
        Vector3 target;
        s16 angle;
        {
            Vector3 *pos = &player->mPos;
            target.x = pos->x;
            target.y = pos->y;
            target.z = pos->z;
        }
        angle = Vec3_HorzAngle(&mPos, &target);
        ApproachAngle(&mPrevAngle.y, angle, HYUHYU_APPROACH_RATE, DEG(2.8125), DEG(1.40625));
        if (mStateTimer == 0 && Vec3_Dist(&mPos, &target) < FX32_CONST(1000.0) && angle < DEG(22.5))
            SetState(&sHyuhyuBlowState);
    }
    return 1;
}

/* Cloud, blowing: enter. Play the blow animation once. */
int daHyuhyu_c::StateBlowInit() {
    mAnmModel.SetAnim((BCA_File *)gHyuhyuAttackAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    return 1;
}

/* Cloud, blowing: execute. From frame 31 on, stream the gust particles
   and spawn a gust at the nearest player every other frame; when the
   animation ends, cool down for 100 frames and wait again. */
int daHyuhyu_c::StateBlowMain() {
    Vector3_16 rot;
    Vector3 pos;
    Vector3 target;
    dActor_c *gust;
    daPly_c *player;
    s16 heading;

    pos.x = mPos.x;
    pos.y = mPos.y;
    pos.z = mPos.z;

    u16 frame = (u16)(mAnmModel.currFrame >> 12);
    if (frame == HYUHYU_BREATH_FRAME)
        PlayBank3SoundAtPosition(NCS_SE_SCT_HYU_BREATH, &mCamSpacePos);

    if ((u16)(mAnmModel.currFrame >> 12) > HYUHYU_BREATH_FRAME - 1) {
        rot.x = FX_SinIdx((u16)mAngle.y >> 4);
        rot.y = 0;
        rot.z = FX_CosIdx((u16)mAngle.y >> 4);

        pos.y = pos.y + FX32_CONST(40);

        mGustParticle = Particle::System::New(mGustParticle, kPtclFwooshGustA, pos.x, pos.y, pos.z,
                                              (const Vector3_16f *)(&rot), 0);
        mGustParticle2 = Particle::System::New(mGustParticle2, kPtclFwooshGustB, pos.x, pos.y,
                                               pos.z, (const Vector3_16f *)(&rot), 0);

        if (!((u16)(mAnmModel.currFrame >> 12) & 1)) {
            gust = dActor_c::Spawn(ACTOR_HYUHYU, 1, mPos, 0, mAreaId, -1);
            if (gust != 0) {
                player = ClosestPlayer();
                if (player != 0) {
                    Vector3 *ppos = &player->mPos;
                    target.x = ppos->x;
                    target.y = ppos->y;
                    target.z = ppos->z;
                    target.y = player->mGroundY;

                    {
                        s16 base = mPrevAngle.y;
                        heading =
                            base + (s16)(DEG(45) -
                                         ((((u32)RandomIntInternal(&gActorRng.value) >> 8) & HYUHYU_JITTER_MASK)
                                          << 12));
                    }

                    gust->mPrevAngle.x = Vec3_VertAngle(&mPos, &target);
                    gust->mPrevAngle.y = heading;
                    gust->mPrevAngle.z = 0;
                }
            }
        }
    }

    if (mAnmModel.Finished() != 0) {
        mStateTimer = HYUHYU_WAIT_TIME;
        SetState(&sHyuhyuWaitState);
    }

    return 1;
}

/* Gust, flying: enter. Live 40 frames. */
int daHyuhyu_c::StateGustFlyInit() {
    mStateTimer = HYUHYU_GUST_TIME;
    return 1;
}

/* Gust, flying: execute. Climb, fly 30.0 a frame along pitch and heading,
   and go away when the time runs out or the gust touches ground or wall. */
int daHyuhyu_c::StateGustFlyMain() {
    Vector3 fwd;
    fwd.x = 0;
    fwd.y = 0;
    fwd.z = FX32_CONST(30);
    mPrevAngle.x -= HYUHYU_PITCH_STEP;
    Matrix4x3_FromRotationY(&gScratchMtx, mPrevAngle.y);
    Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, mPrevAngle.x);
    MTX_MultVec43(&fwd, &gScratchMtx, &mSpeed);
    if (mStateTimer == 0 || mWithMeshClsn.IsOnGround() != 0 || mWithMeshClsn.IsOnWall() != 0 ||
        (mFlags & MFLAG_OFF_SCREEN))
        MarkForDestruction();
    return 1;
}

/* What the collision cylinder hit this frame.
   The cloud: fire hurts it, an egg or a metal player pops it, and a mega
   player destroys it for a mega-kill.
   A gust: blows a player away unless metal, mega or collecting a cap.
   Wings and balloon form prevent the subsequent cap loss. When mCharacter
   and the player's param1 differ the player is switched back with
   SetNewHatCharacter; otherwise the cap is recorded as lost (once). Either
   way an OBJ_MARIO_CAP is dropped and flies off along the gust. The player
   tests go through the int-returning IsPlayerActor: a plain `!=` misses. */
void daHyuhyu_c::HandleCylinderHit() {
    u32 hitFlags;
    u32 id = mdCcAc_c.otherOwner;
    daPly_c *player;

    if (id == 0)
        return;
    player = (daPly_c *)dActor_c::FindWithID(id);
    if (mVariant == 0) {
        hitFlags = mdCcAc_c.hitFlags;
        if ((hitFlags & DCC_FIRE) != 0) {
            mDeathState = ENEMY_DEATH_FIRE;
            KillByAttack(player, 0);
            return;
        }
        if ((hitFlags & DCC_EGG) != 0) {
            PoofDust();
            MarkForDestruction();
            return;
        }
        if (!IsPlayerActor(player))
            return;
        if (player->mIsMetal == 1) {
            PoofDust();
            MarkForDestruction();
            return;
        }
        if ((hitFlags & DCC_MEGA_CHARACTER) == 0)
            return;
        PoofDust();
        SpawnMegaCharParticles(*player, 0);
        player->IncMegaKillCount();
        PlayBank3SoundAtPosition(NCS_SE_SCT_HIT_SMALL, &mCamSpacePos);
        MarkForDestruction();
        return;
    }

    if (!IsPlayerActor(player))
        return;
    if (player->mIsMetal != 0)
        return;
    if (player->mIsMega != 0)
        return;
    if (player->IsCollectingCap() != 0)
        return;
    player->BlowAway(mPrevAngle.y);
    {
        u8 hasWings = player->mHasWings;
        u8 character = player->mCharacter;
        if (hasWings != 0)
            return;
        if (player->mIsBalloon != 0)
            return;
        {
            u32 cur = player->param1;
            u32 capParam = 1;
            if (character != cur) {
                player->SetNewHatCharacter(character, 0, 0);
            } else {
                if (SaveData::HasPlayerLostCap() != 0)
                    return;
                SaveData::PlayerLoseCap();
            }
            {
                u32 capChar = player->param1;
                Vector3_16 rot;
                dActor_c *cap;
                rot.x = 0;
                rot.y = 0;
                rot.z = 0;
                rot.y = mPrevAngle.y;
                capParam = capParam | (capChar << 8);
                cap = dActor_c::Spawn(ACTOR_OBJ_MARIO_CAP, capParam, mPos, &rot, mAreaId, -1);
                if (cap == 0)
                    return;
                cap->mHorzSpeed = FX32_CONST(50);
                cap->mSpeed.x = 0;
                cap->mSpeed.y = FX32_CONST(20);
                cap->mSpeed.z = 0;
            }
        }
    }
}

/* NOT WRITTEN HERE ON PURPOSE. The inline destructor in the header
   emits D1 then D0 -- the cartridge's order -- and no D2. */
