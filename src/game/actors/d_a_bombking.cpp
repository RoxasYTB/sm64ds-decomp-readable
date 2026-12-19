//cpp
/* daBombking_c -- King Bob-omb (BOMBKING), Bob-omb Battlefield.
 * The destructor is out of line and first. defer_codegen off emits D1 then
 * D0 at the head, so source order is ROM order.
 */
/* leftovers: the held matrix pointer at actor+0xc8 is dActor_c::mCarryMatrix.
 * UpdateHandMatrix stores the king's own as the member; the stores into
 * the held actor (there and in the throw helper) and the reads in Render and
 * Behavior still use the raw offset on that other actor.
 * dBgCh_Actr::SetWaterTrackFlag is the call
 * that ORs 0x4000 into dBgCh_Actr::mFlags; inlining the or deletes the call.
 * PlayBank3SoundAtPosition plays bank 3 at mCamSpacePos. It is not Sound::PlayBank3. dCamera_c::ShakeFromPoint shakes the camera.
 * BeThrown launches the grabbed player; GrabbedBy
 * starts the hold state. LightFuse arms a bob-omb fuse;
 * ChaseClosestPlayer makes it chase. GetHealth in TickGrabPlayer is
 * called with no receiver: r0 is whatever the previous call left.
 * The resource handles, the carry offsets and the eighteen state records
 * are this TU's statics; mwcc emits their initializer,
 * __sinit_d_a_bombking.cpp. The records keep their
 * data_ov078_* address names, as their handlers keep func_ov078_*.
 */

#include "common.h"
#include "math/CalcLib.h"
#include "math/MtxStack.h"
#include "daBombking_c.h"
#include "SpawnInfo.h"
#include "daBmb_c.h"
#include "SharedFilePtr.h"
#include "dBgCh_Gnd.h"
#include "decl_common.h"
#include "decl_Message.h"
#include "daPly_c.h"
#include "dCamera_c.h"
#include "Message.h"
#include "nitro/fx/fx.h"
#include "Sound.h"
#include "Particle__System.h"
#include "ParticleIds.h"
#include "LevelRng.h"
#include "sound_data.h"
#include "player_talk_ids.h"

/* daBombking_c::mActionStep in the knockback state. */
#define KNOCKBACK_STEP_FALL 0
#define KNOCKBACK_STEP_LANDED 1

/* daBombking_c::mActionStep in the jump back to the arena. */
#define RETURN_STEP_LAUNCH 0
#define RETURN_STEP_FLY 1
#define RETURN_STEP_LANDED 2

/* daBombking_c::mActionStep in the bounce off the hill. */
#define BOUNCE_STEP_FALL 0
#define BOUNCE_STEP_BOUNCED 1

/* daBombking_c::mActionStep while thrown. */
#define THROWN_STEP_FLY 0
#define THROWN_STEP_LANDED 1

/* daBombking_c::mActionStep while held by a player. */
#define HELD_STEP_HELD 0
#define HELD_STEP_STRUGGLE 1


/* Actor ids, from symbols/actor_debug_names.tsv. */
#define ACTOR_PLAYER 191
#define ACTOR_BOMBHEI 206

#define BK_NUM_BOMB_SLOTS 2 /* bombs it can have out at once (mSpawnedId) */
#define BK_POS_SHIFT 3
#define BK_STAR_MARKER_TYPE 2 /* TrackStar's markerType */
#define BK_STAR_SPAWN_HOW 4   /* UntrackAndSpawnStar's howToSpawnStar */
#define BK_STAR_ID_MASK 0xf   /* the star number is param1's low nibble */
#define BK_MAX_HEALTH 3
#define BK_TURN_DIV 5 /* ApproachAngle divisor of its turns */
#define BK_BONE_STOMP 6 /* mBlendAnmModel.data.transforms index whose position is the stomp dust and shake point */
#define BK_BONE_HAND 10 /* transforms index of the hand, mHoldMtx */
#define BK_OPACITY_FULL 0x1f
#define BK_FAST_ANIM_SPEED 2 /* mAnimSpeed while walking fast or defeated */
#define BK_BLEND_FRAMES 8 /* SetAnim's numBlendFrames */
#define BK_BLEND_FRAMES_SHORT 4
#define BK_DEFEATED_FRAMES 50
#define BK_CARRY_FRAMES 50
#define BK_DAMAGED_FRAMES 50
#define BK_KNOCKBACK_FRAMES 200
#define BK_BOUNCE_FRAMES 5
#define BK_WALK_STEP_SOUND_FRAMES 5 /* frames between two footstep sounds */
#define BK_WALK_SOUND_FRAMES 15
#define BK_SWING_SOUND_FRAMES 20
#define BK_THROW_RELEASE_FRAME 0x14 /* animation frame at which the held actor is thrown */
#define BK_STOMP_FRAME 0x46 /* animation frame of the stomp: screen shake and sound */
#define BK_BOMB_RELEASE_FRAME 0x13
#define BK_BOMB_FUSE_FRAMES 0x78
#define BK_BOMBHEI_PARAM 2 /* the param Spawn gets for the bomb-omb it throws */
#define BK_BOMB_TURN_DIV 0xa /* ApproachAngle divisor while it faces the player to throw */
#define BK_THROW_COOLDOWN_FRAMES 100
#define BK_INACTIVE_MUSIC_FRAMES 200
#define BK_SHADOW_SHRINK 0x180
#define BK_SHADOW_ALPHA 0xf
#define BK_MSG_HIT 0x95 /* message when it is hit, except at star 1 */
#define BK_MSG_HIT_BASE 0x9a /* at star 1: plus the player's param1 */
#define BK_MSG_RETURN_HOME 0x94
#define BK_MSG_INTRO 0x93 /* intro message, except at star 1 */
#define BK_MSG_INTRO_BASE 0x96 /* at star 1: plus the player's param1 */
/* Raw mFlags values it writes: the profile's bit 0x10000000 (consumer unrecovered)
   plus the clip bits dActor_c.h describes (0x1 clip test, with 0x2 on render). */
#define BK_FLAGS_BASE 0x10000000
#define BK_FLAG_CLIP_RENDER 0x2
#define BK_FLAG_CLIP_BEHAVIOR 0x1

namespace cstd {
s16 atan2(s32, s32);
}

/* Remaining reconstruction views. Reconciled by hand against include/: every type
 * the real headers already define (Vector3, Matrix4x3, u8/u16/s16,
 * dActor_c, fBase_c, daPly_c, BMD_File, dExtBlendAnmModel_c) was DROPPED here -- the
 * generated preamble redefined all of them. The shapes below are surviving
 * views from the legacy shards, not evidence of original local classes. */

/* A snapshot of a player's mPos is copy-initialized into a POD VecFx32: that
 * copy is a block move (ldm/stm), while any copy of the non-POD Vector3 is
 * memberwise. The six snapshots are therefore VecFx32 locals initialised from
 * the player's Vector3 position (a VecFx32 is the Vector3's own base, so the
 * copy slices to the block move), and the five that reach Vec3_Dist go in as
 * they are. `Vector3 v = p->mPos;` at all six grows five Tick functions by 8
 * bytes and changes TickKnockback's code at the same size. */
struct BCA_File;
typedef daBombking_c::StateFunction PMF;

/* Resource handles owned by this TU. The static initializer constructs the
 * model (id 0x2c7) and twelve animations (ids 0x2bb..0x2c6) and registers
 * each destructor. The constructors, Load and Release use a u16 fileID at +0, a u8
 * reference count at +2 and the loaded file at +4. Names follow the runtime
 * asset paths; they are reconstructed identifiers. */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum BombkingAssetId {
    ASSET_BOMBKING_DAMAGE_BCA = 0x02bb,
    ASSET_BOMBKING_GETUP_BCA = 0x02bc,
    ASSET_BOMBKING_JUMP_BCA = 0x02bd,
    ASSET_BOMBKING_JUMPED_BCA = 0x02be,
    ASSET_BOMBKING_LIFT_BCA = 0x02bf,
    ASSET_BOMBKING_START_BCA = 0x02c0,
    ASSET_BOMBKING_STRUGGLE_BCA = 0x02c1,
    ASSET_BOMBKING_THROW_BCA = 0x02c2,
    ASSET_BOMBKING_WAIT1_BCA = 0x02c3,
    ASSET_BOMBKING_WAIT2_BCA = 0x02c4,
    ASSET_BOMBKING_WALK1_BCA = 0x02c5,
    ASSET_BOMBKING_WALK2_BCA = 0x02c6,
    ASSET_BOMB_KING_BMD = 0x02c7
};

/* This TU's statics, in the order the retail initializer
 * builds them. */
ModelFile gBombkingModelFile(ASSET_BOMB_KING_BMD);
AnimFile gBombkingGetupAnimationFile(ASSET_BOMBKING_GETUP_BCA);
AnimFile gBombkingDamageAnimationFile(ASSET_BOMBKING_DAMAGE_BCA);
AnimFile gBombkingJumpAnimationFile(ASSET_BOMBKING_JUMP_BCA);
AnimFile gBombkingJumpedAnimationFile(ASSET_BOMBKING_JUMPED_BCA);
AnimFile gBombkingLiftAnimationFile(ASSET_BOMBKING_LIFT_BCA);
AnimFile gBombkingStruggleAnimationFile(ASSET_BOMBKING_STRUGGLE_BCA);
AnimFile gBombkingThrowAnimationFile(ASSET_BOMBKING_THROW_BCA);
AnimFile gBombkingWait1AnimationFile(ASSET_BOMBKING_WAIT1_BCA);
AnimFile gBombkingWait2AnimationFile(ASSET_BOMBKING_WAIT2_BCA);
AnimFile gBombkingWalk1AnimationFile(ASSET_BOMBKING_WALK1_BCA);
AnimFile gBombkingWalk2AnimationFile(ASSET_BOMBKING_WALK2_BCA);
AnimFile gBombkingStartAnimationFile(ASSET_BOMBKING_START_BCA);

/* Carry offsets for the held player: AttachHeldPlayer uses the second
 * when daPly_c::param1 is 2. */
Vector3 sHeldPlayerCarryOffsets[2] = {
    Vector3(0x2c000, -0x19000, 0x34000),
    Vector3(0x44000, -0x19000, 0x34000),
};

/* Offset of both collision spheres from the king's position, read
 * field by field in InitResources and Behavior. Initialized data, not
 * built by the initializer. */
VecFx32 sCollisionSphereOffset = {0, 0x3c000, 0};

/* State records: {enter, tick}. KingBobOmb_SetState runs the first and
 * Behavior the second. The handlers keep their address names, so the
 * records keep theirs. */
PMF sInactiveState[2] = {&daBombking_c::EnterInactive, &daBombking_c::TickInactive};
PMF sIntroTalkState[2] = {&daBombking_c::EnterIntroTalk, &daBombking_c::TickIntroTalk};
PMF sActivateState[2] = {&daBombking_c::EnterActivate, &daBombking_c::TickActivate};
PMF sBombkingChaseState[2] = {&daBombking_c::EnterChase, &daBombking_c::TickChase};
PMF sThrowBombState[2] = {&daBombking_c::EnterThrowBomb, &daBombking_c::TickThrowBomb};
PMF sHeldByPlayerState[2] = {&daBombking_c::EnterHeldByPlayer, &daBombking_c::TickHeldByPlayer};
PMF sThrownState[2] = {&daBombking_c::EnterThrown, &daBombking_c::TickThrown};
PMF sBounceOffHillState[2] = {&daBombking_c::EnterBounceOffHill, &daBombking_c::TickBounceOffHill};
PMF sReturnHomeState[2] = {&daBombking_c::EnterReturnHome, &daBombking_c::TickReturnHome};
PMF sHomeTalkState[2] = {&daBombking_c::EnterHomeTalk, &daBombking_c::TickHomeTalk};
PMF sDamagedState[2] = {&daBombking_c::EnterDamaged, &daBombking_c::TickDamaged};
PMF sKnockbackState[2] = {&daBombking_c::EnterKnockback, &daBombking_c::TickKnockback};
PMF sGetUpState[2] = {&daBombking_c::EnterGetUp, &daBombking_c::TickGetUp};
PMF sGrabPlayerState[2] = {&daBombking_c::EnterGrabPlayer, &daBombking_c::TickGrabPlayer};
PMF sCarryPlayerState[2] = {&daBombking_c::EnterCarryPlayer, &daBombking_c::TickCarryPlayer};
PMF sThrowPlayerState[2] = {&daBombking_c::EnterThrowPlayer, &daBombking_c::TickThrowPlayer};
PMF sWalkHomeState[2] = {&daBombking_c::EnterWalkHome, &daBombking_c::TickWalkHome};
PMF sDefeatedState[2] = {&daBombking_c::EnterDefeated, &daBombking_c::TickDefeated};

extern "C" {
/* Canonical single declaration per ROM data symbol -- the generated
     * preamble carried up to three contradictory spellings of each. */
extern unsigned char gCurrentStarId;

extern dCamera_c *gCamera;

extern int gLevelMinY;
}

extern void PlayBank3SoundAtPosition(unsigned int a, const Vector3 *p);
extern "C" void Sound_SetRange0(void);

/* `defer_codegen off` flips .text emission from reversed to source order,
 * which is why this file is written ROM-ASCENDING.
 */
#pragma defer_codegen off

daBombking_c::~daBombking_c() {}

int daBombking_c::CheckKnockbackHit() {
    unsigned int v = this->mdCcAcPos_c2.otherOwner;
    if (v == 0) return 0;
    if (dActor_c::FindWithID(v) == 0) return 0;
    if ((this->mdCcAcPos_c2.hitFlags & DCC_EXPLOSION) == 0) return 0;
    KingBobOmb_SetState(sKnockbackState);
    return 1;
}

/* -------------------------------------------------------------------------- */

void daBombking_c::DetonateSpawnedBombs() {
    int i = 0;
    do {
        daBmb_c *bmb = (daBmb_c *)dActor_c::FindWithID(this->mSpawnedId[i]);
        if (bmb) {
            bmb->mHurtDamage = 0;
            bmb->mDetonate = 1;
        }
        i++;
    } while (i < BK_NUM_BOMB_SLOTS);
}

/* -------------------------------------------------------------------------- */

int daBombking_c::TickDefeated() {
    dCamera_c *cam = gCamera;
    Vector3 v;
    Vector3 t;
    Vector3 u;

    if (this->mTalkingPlayer->GetTalkState() != PLAYER_TALK_NONE) {
        cam->SetFlag_3();
        return 1;
    }

    cam->mFlags &= ~CAMERA_FLAG_SCRIPT_HOLD;
    v.x = 0;
    v.y = 0;
    v.z = 0;
    gScratchMtx = this->mBlendAnmModel.mat4x3;
    MTX_Concat43(&this->mBlendAnmModel.data.transforms[1], &gScratchMtx, &gScratchMtx);

    v.x = gScratchMtx.t.x;
    v.y = gScratchMtx.t.y;
    v.z = gScratchMtx.t.z;
    Vec3_Lsl(&t, &v, BK_POS_SHIFT);
    v.x = t.x;
    v.y = t.y;
    v.z = t.z;
    PlayBank3SoundAtPosition(NCS_SE_SCT_BMK_DOWN, &this->mCamSpacePos);

    this->UntrackAndSpawnStar(this->mStarTracked, this->mStarID, v, BK_STAR_SPAWN_HOW);
    Particle::System::NewSimple(kPtclKingBobOmbDefeat, v.x, v.y, v.z);
    u.x = v.x;
    u.y = v.y;
    u.z = v.z;
    this->TriplePoofDustAt(u);

    if (this->mMusicLayer3 == 1) {
        this->mMusicLayer3 = 0;
        Sound::StopLoadedMusic_Layer3();
        Sound_SetRange0();
        Sound::ChangeMusicVolume(SOUND_VOLUME_MAX, FX32_CONST(21.4));
    }
    this->fBase_c::MarkForDestruction();
    return 1;
}

/* -------------------------------------------------------------------------- */

int daBombking_c::EnterDefeated() {
    this->mAnimSpeed = BK_FAST_ANIM_SPEED;
    this->mHorzSpeed = 0;
    this->mStateTimer = BK_DEFEATED_FRAMES;
    DetonateSpawnedBombs();
    this->mBlendAnmModel.SetAnim(*(BCA_File *)gBombkingDamageAnimationFile.filePtr, 0, ANIM_LOOP, FX32_ONE,
                                 0);
    return 1;
}

/* -------------------------------------------------------------------------- */

int daBombking_c::TickWalkHome() {
    short ang = Vec3_HorzAngle(&this->mPos, &this->mHomePos);
    if (CheckKnockbackHit() == 1)
        return 1;
    daPly_c *p = this->ClosestPlayer();
    if (p != 0) {
        /* A Vector3 copy of p->mPos is memberwise: 0x124 -> 0x12c. */
        VecFx32 v = p->mPos;
        if (Vec3_Dist(&this->mArenaPos, &v) < FX32_CONST(1600)) {
            if (this->mArenaPos.y - FX32_CONST(100) < v.y) {
                KingBobOmb_SetState(sBombkingChaseState);
                return 1;
            }
        }
    }
    if (this->mSoundCooldown == 0) {
        PlayBank3SoundAtPosition(NCS_SE_SCT_BMK_WALK, &this->mCamSpacePos);
        this->mSoundCooldown = BK_WALK_STEP_SOUND_FRAMES;
    }
    ApproachAngle(&this->mPrevAngle.y, ang, BK_TURN_DIV, DEG(22.5), DEG(1.40625));
    this->mAngle.y = this->mPrevAngle.y;
    if (Vec3_Dist(&this->mPos, &this->mHomePos) < FX32_CONST(50)) {
        KingBobOmb_SetState(sInactiveState);
    }
    return 1;
}

/* -------------------------------------------------------------------------- */
int daBombking_c::EnterWalkHome() {
    this->mVertAccel = -FX32_CONST(2);
    this->mAnimSpeed = BK_FAST_ANIM_SPEED;
    this->mHorzSpeed = FX32_CONST(10);
    this->mBlendAnmModel.SetAnim(*(BCA_File *)gBombkingWalk1AnimationFile.filePtr, BK_BLEND_FRAMES_SHORT, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

/* -------------------------------------------------------------------------- */

int daBombking_c::TickThrowPlayer() {
    if (CheckKnockbackHit() == 1) {
        DetonateSpawnedBombs();
        if (this->mHeldActor != 0) {
            (this->mHeldActor)->BeThrown(0, FX32_CONST(80), this->mAngle.y);
            this->mTalkingPlayer = this->mHeldActor;
            this->mHeldActor = 0;
        }
        return 1;
    }
    if ((&this->mBlendAnmModel)->WillHitFrame(BK_THROW_RELEASE_FRAME)) {
        if (this->mHeldActor != 0) {
            (this->mHeldActor)->BeThrown(FX32_CONST(40), FX32_CONST(80), this->mAngle.y);
            this->mTalkingPlayer = this->mHeldActor;
            this->mHeldActor = 0;
            PlayBank3SoundAtPosition(NCS_SE_SCT_BMK_THROW, &this->mCamSpacePos);
        }
    }
    if ((&this->mBlendAnmModel)->Finished()) {
        KingBobOmb_SetState(sWalkHomeState);
    }
    return 1;
}

/* -------------------------------------------------------------------------- */
struct BCA_File;

int daBombking_c::EnterThrowPlayer() {
    this->mBlendAnmModel.SetAnim(*(BCA_File *)gBombkingThrowAnimationFile.filePtr, 0, ANIM_PLAY_ONCE,
                                 FX32_ONE, 0);
    this->mHorzSpeed = 0;
    return 1;
}

/* -------------------------------------------------------------------------- */

int daBombking_c::TickCarryPlayer() {
    if (CheckKnockbackHit() == 1) {
        DetonateSpawnedBombs();
        if (this->mHeldActor != 0) {
            (this->mHeldActor)->BeThrown(0, FX32_CONST(80), this->mAngle.y);
            this->mTalkingPlayer = this->mHeldActor;
            this->mHeldActor = 0;
        }
        return 1;
    }

    Vector3 v;
    v.x = this->mArenaPos.x;
    v.y = this->mArenaPos.y;
    v.z = this->mArenaPos.z;

    if (gCurrentStarId != 1) {
        v.x = this->mPos.x;
        v.y = this->mPos.y;
        v.z = this->mPos.z;
        this->mPrevAngle.y += DEG(22.5);
        this->mHorzSpeed = 0;
    } else {
        s16 a = Vec3_HorzAngle(&this->mPos, &v);
        ApproachAngle(&this->mPrevAngle.y, a, BK_TURN_DIV, DEG(22.5), DEG(1.40625));
    }

    this->mAngle.y = this->mPrevAngle.y;

    if (Vec3_Dist(&this->mPos, &v) > FX32_CONST(30)) {
        if (this->mSoundCooldown == 0) {
            PlayBank3SoundAtPosition(NCS_SE_SCT_BMK_WALK, &this->mCamSpacePos);
            this->mSoundCooldown = BK_WALK_SOUND_FRAMES;
        }
    } else {
        if (this->mSoundCooldown == 0) {
            this->mSoundCooldown = BK_SWING_SOUND_FRAMES;
            PlayBank3SoundAtPosition(NCS_SE_SCT_BMK_SWING, &this->mCamSpacePos);
        }
    }

    if (this->mStateTimer == 0)
        KingBobOmb_SetState(&sThrowPlayerState);
    return 1;
}

/* -------------------------------------------------------------------------- */
int daBombking_c::EnterCarryPlayer() {
    mVertAccel = -FX32_CONST(2);
    mBlendAnmModel.SetAnim(*(BCA_File *)gBombkingWalk2AnimationFile.filePtr, 0, ANIM_LOOP, FX32_ONE, 0);
    mStateTimer = BK_CARRY_FRAMES;
    mHorzSpeed = FX32_CONST(10);
    return 1;
}

/* -------------------------------------------------------------------------- */
int daBombking_c::TickGrabPlayer() {
    if (CheckKnockbackHit() == 1 || (this->mHeldActor != 0 && this->mHeldActor->GetHealth() == 0)) {
        DetonateSpawnedBombs();
        if (this->mHeldActor != 0) {
            (this->mHeldActor)->BeThrown(0, FX32_CONST(80), this->mAngle.y);
            this->mTalkingPlayer = this->mHeldActor;
            this->mHeldActor = 0;
        }
        return 1;
    }
    if ((&this->mBlendAnmModel)->Finished()) {
        KingBobOmb_SetState(sCarryPlayerState);
    }
    return 1;
}

/* -------------------------------------------------------------------------- */

int daBombking_c::EnterGrabPlayer() {
    this->mVertAccel = -FX32_CONST(2);
    this->mBlendAnmModel.SetAnim(*(BCA_File *)gBombkingLiftAnimationFile.filePtr, 0, ANIM_PLAY_ONCE,
                                 FX32_ONE, 0);
    return 1;
}

/* -------------------------------------------------------------------------- */

int daBombking_c::TickGetUp() {
    s16 ang = this->HorzAngleToCPlayer();
    ApproachAngle(&this->mPrevAngle.y, ang, 1, DEG(7.03125), DEG(7.03125));
    this->mAngle.y = this->mPrevAngle.y;
    if ((&this->mBlendAnmModel)->Finished()) {
        KingBobOmb_SetState(sBombkingChaseState);
    }
    return 1;
}

/* -------------------------------------------------------------------------- */

int daBombking_c::EnterGetUp() {
    this->mBlendAnmModel.SetAnim(*(BCA_File *)gBombkingGetupAnimationFile.filePtr, 0, ANIM_PLAY_ONCE,
                                 FX32_ONE, 0);
    return 1;
}

static inline int IsFlagSet(dActor_c *actor, u32 bit) {
    return (actor->mFlags & bit) != 0;
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

/* -------------------------------------------------------------------------- */
int daBombking_c::TickKnockback() {
    short msg;

    if (mWithMeshClsn.IsOnGround() != 0) {
        if (mHealth <= 0) {
            if (mHorzSpeed != 0) {
                mHorzSpeed = 0;
                ShakeScreen(FX32_CONST(2000));
            }
            if ((unsigned short)(mTalkingPlayer->mStateFlags & PLAYER_SF_HELD_BY_MESSAGE) != 0)
                return 1;

            ApproachAngle(&mPrevAngle.y, HorzAngleToCPlayer(), BK_TURN_DIV, DEG(22.5), DEG(2.8125));
            mAngle.y = mPrevAngle.y;
            if (AngleDiff(HorzAngleToCPlayer(), mAngle.y) < DEG(22.5)) {
                daPly_c *pl = mTalkingPlayer;
                if (pl->StartTalk(*this, 1) != 0) {
                    msg = 0;
                    if (gCurrentStarId == 1) {
                        msg += (short)(pl->param1 + BK_MSG_HIT_BASE);
                    } else {
                        msg = BK_MSG_HIT;
                    }
                    Sound::ChangeMusicVolume(SOUND_VOLUME_DUCKED, FX32_CONST(21.4));
                    if (pl->ShowMessage(*this, msg, &mPos, 0, 0) != 0) {
                        PlayBank3SoundAtPosition(NCS_SE_SCT_BMK_MESSAGE, &mCamSpacePos);
                        KingBobOmb_SetState(&sDefeatedState);
                    }
                }
            }
            return 1;
        }

        if (mActionStep == KNOCKBACK_STEP_FALL) {
            PlayBank3SoundAtPosition(NCS_SE_SCT_BMK_FALL, &mCamSpacePos);
            ShakeScreen(FX32_CONST(2000));
            HugeLandingDust(1);
            mActionStep = KNOCKBACK_STEP_LANDED;
        }
        if (mStateTimer == 0) {
            mSpawnSlot = 0;
            KingBobOmb_SetState(&sGetUpState);
            return 1;
        }
        if (Vec3_Dist(&mArenaPos, &mPos) < FX32_CONST(600)) {
            short d = (((unsigned)RandomIntInternal(&gActorRng.value) >> 8) & 0xf) << 12; /* random angle in 22.5-degree steps, clamped to a quarter turn each way below */
            if (d < -DEG(90))
                d = -DEG(90);
            else if (d > DEG(90))
                d = DEG(90);
            mTargetAngY += d;
        } else {
            mTargetAngY = Vec3_HorzAngle(&mPos, &mArenaPos);
        }
        mActionStep = KNOCKBACK_STEP_FALL;
        mSpeed.y = FX32_CONST(30);
        mHorzSpeed = FX32_CONST(10);
    } else {
        if (mSpeed.y < 0) {
            unsigned int id = mdCcAcPos_c.otherOwner;
            if (id != 0) {
                daPly_c *a = static_cast<daPly_c *>(dActor_c::FindWithID(id));
                if (a != 0) {
                    if (IsPlayerActor(a)) {
                        VecFx32 v = a->mPos;
                        if (mPos.y > v.y)
                            a->CrushFromAbove(1);
                    }
                }
            }
        }
    }

    mAngle.y = mPrevAngle.y;
    ApproachAngle(&mPrevAngle.y, mTargetAngY, BK_TURN_DIV, DEG(22.5), DEG(2.8125));
    return 1;
}

/* -------------------------------------------------------------------------- */

int daBombking_c::EnterKnockback() {
    this->mBlendAnmModel.SetAnim(*(BCA_File *)gBombkingDamageAnimationFile.filePtr, 0, ANIM_LOOP, FX32_ONE,
                                 0);
    this->mStateTimer = BK_KNOCKBACK_FRAMES;
    this->mTargetAngY = Vec3_HorzAngle(&this->mPos, &this->mArenaPos);
    this->mHealth -= 1;
    this->mActionStep = KNOCKBACK_STEP_FALL;
    this->mSpeed.y = FX32_CONST(40);
    this->mHorzSpeed = FX32_CONST(5);
    if (this->mHealth <= 0)
        this->mFlags = BK_FLAGS_BASE;
    this->mVertAccel = -FX32_CONST(2);
    return 1;
}

/* -------------------------------------------------------------------------- */

int daBombking_c::TickDamaged() {
    s16 ang = this->HorzAngleToCPlayer();
    ApproachAngle(&this->mPrevAngle.y, ang, 1, DEG(7.03125), DEG(7.03125));
    this->mAngle.y = this->mPrevAngle.y;
    if (this->mStateTimer == 0)
        KingBobOmb_SetState(&sGetUpState);
    return 1;
}

/* -------------------------------------------------------------------------- */

int daBombking_c::EnterDamaged() {
    this->mBlendAnmModel.SetAnim(*(BCA_File *)gBombkingDamageAnimationFile.filePtr, 0, ANIM_LOOP, FX32_ONE,
                                 0);
    this->mStateTimer = BK_DAMAGED_FRAMES;
    return 1;
}

/* -------------------------------------------------------------------------- */

int daBombking_c::TickHomeTalk() {
    Vector3 a;
    Vector3 look;
    Vector3 pos;
    Vector3 in;
    Vector3 out;
    Vector3 ppos;
    Vector3 scaled;
    Vector3 dust;
    dCamera_c *cam;
    daPly_c *player;
    int *pp;
    s16 ang;

    cam = gCamera;
    if ((&this->mBlendAnmModel)->WillHitFrame(BK_STOMP_FRAME)) {
        ShakeScreen(FX32_CONST(2000));
        PlayBank3SoundAtPosition(NCS_SE_SCT_BMK_STOMP, &this->mCamSpacePos);
        a.x = 0;
        a.y = 0;
        a.z = 0;
        gScratchMtx = this->mBlendAnmModel.mat4x3;
        MTX_Concat43(&this->mBlendAnmModel.data.transforms[BK_BONE_STOMP], &gScratchMtx, &gScratchMtx);
        a.x = gScratchMtx.t.x;
        a.y = gScratchMtx.t.y;
        a.z = gScratchMtx.t.z;
        Vec3_Lsl(&scaled, &a, BK_POS_SHIFT);
        a.x = scaled.x;
        dust.x = scaled.x;
        a.y = scaled.y;
        dust.y = scaled.y;
        a.z = scaled.z;
        dust.z = scaled.z;
        this->HugeLandingDustAt(dust, 1);
    }
    player = this->mTalkingPlayer;
    if (player->GetTalkState() != PLAYER_TALK_NONE) {
        pp = &player->mPos.x;
        in.x = 0;
        in.y = 0;
        in.z = 0;
        out.x = 0;
        out.y = 0;
        out.z = 0;
        ppos.x = pp[0];
        ppos.y = pp[1];
        ppos.z = pp[2];
        ang = Vec3_HorzAngle(&this->mPos, &ppos);
        look.x = this->mPos.x;
        look.y = this->mPos.y;
        look.z = this->mPos.z;
        pos.x = this->mPos.x;
        pos.y = this->mPos.y;
        pos.z = this->mPos.z;
        look.y += FX32_CONST(256);
        in.z = FX32_CONST(2048);
        Matrix4x3_FromRotationY(&gScratchMtx, ang);
        MTX_MultVec43(&in, &gScratchMtx, &out);
        pos.y += FX32_CONST(256);
        pos.x += out.x;
        pos.z += out.z;
        cam->SetLookAt(look);
        cam->SetPos(pos);
        ApproachLinear(this->mAngle.y, ang, DEG(11.25));
        this->mPrevAngle.y = this->mAngle.y;
        return 1;
    }
    cam->mFlags &= ~CAMERA_FLAG_SCRIPT_HOLD;
    if ((&this->mBlendAnmModel)->Finished()) {
        KingBobOmb_SetState(&sBombkingChaseState);
    }
    return 1;
}

/* -------------------------------------------------------------------------- */

int daBombking_c::EnterHomeTalk() {
    this->mBlendAnmModel.SetAnim(*(BCA_File *)gBombkingStartAnimationFile.filePtr, BK_BLEND_FRAMES, ANIM_PLAY_ONCE,
                                 FX32_ONE, 0);
    return 1;
}

/* -------------------------------------------------------------------------- */

int daBombking_c::TickReturnHome() {
    short horz;
    short vert;
    Vector3 vA;
    Vector3 vB;
    Vector3 vC;

    if (this->mActionStep != RETURN_STEP_LANDED) {
        horz = Vec3_HorzAngle(&this->mPos, &this->mArenaPos);
        vert = Vec3_VertAngle(&this->mPos, &this->mArenaPos);
        Vec3_Dist(&this->mPos, &this->mArenaPos);
        vA.x = 0;
        vA.y = 0;
        vA.z = 0;
        ApproachAngle(&this->mPrevAngle.x, vert, BK_TURN_DIV, DEG(22.5), DEG(4.21875));
        ApproachAngle(&this->mPrevAngle.y, horz, BK_TURN_DIV, DEG(22.5), DEG(4.21875));
        this->mAngle.y = this->mPrevAngle.y;
        if ((&this->mBlendAnmModel)->Finished() == 0)
            return 1;
        vB.x = 0;
        vB.y = FX32_CONST(60);
        vB.z = FX32_CONST(40);
        vC.x = 0;
        vC.y = 0;
        vC.z = 0;
        Matrix4x3_FromRotationY(&gScratchMtx, this->mPrevAngle.y);
        Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, this->mPrevAngle.x);
        MTX_MultVec43(&vB, &gScratchMtx, &vC);
        this->mSpeed.x = vC.x;
        if (this->mActionStep == RETURN_STEP_LAUNCH) {
            this->mSpeed.y = vC.y;
            if (this->mSpeed.y > FX32_CONST(60))
                this->mSpeed.y = FX32_CONST(60);
            else if (this->mSpeed.y < FX32_CONST(30))
                this->mSpeed.y = FX32_CONST(30);
        }
        this->mSpeed.z = vC.z;
        this->mSpeed.y += this->mVertAccel;
        vA.x = this->mPos.x;
        vA.y = this->mPos.y;
        vA.z = this->mPos.z;
        vA.y = this->mArenaPos.y;
        if (Vec3_Dist(&vA, &this->mArenaPos) > FX32_CONST(1600))
            return 1;
        this->mActionStep = RETURN_STEP_FLY;
    }

    if (this->mWithMeshClsn.IsOnGround() != 0) {
        daPly_c *pl = this->ClosestPlayer();
        if (pl != 0) {
            /* POD: the ROM copy-inits with ldm/stm; a Vector3 copy is memberwise. */
            VecFx32 D = pl->mPos;
            if (Vec3_Dist(&this->mArenaPos, &D) > FX32_CONST(1600) || this->mArenaPos.y - FX32_CONST(100) > D.y) {
                this->mSpeed.x = 0;
                this->mSpeed.y = 0;
                this->mSpeed.z = 0;
                KingBobOmb_SetState(&sWalkHomeState);
                return 1;
            }
        }

        if (this->mActionStep == RETURN_STEP_FLY) {
            this->mBlendAnmModel.SetAnim(*(BCA_File *)gBombkingJumpedAnimationFile.filePtr, 0,
                                         ANIM_PLAY_ONCE, FX32_ONE, 0);
            this->mVertAccel = -FX32_CONST(2);
            this->mFlags = BK_FLAGS_BASE | BK_FLAG_CLIP_RENDER;
            PlayBank3SoundAtPosition(NCS_SE_SCT_BMK_STOMP, &this->mCamSpacePos);
            ShakeScreen(FX32_CONST(4000));
            SpawnBossLandingDustHere(1);
            this->mActionStep = RETURN_STEP_LANDED;
            this->mSpeed.x = 0;
            this->mSpeed.y = 0;
            this->mSpeed.z = 0;
            return 1;
        }

        if ((&this->mBlendAnmModel)->Finished() != 0) {
            daPly_c *pl2 = this->mTalkingPlayer;
            Vector3 E = this->mPos;
            unsigned short m;
            E.y += FX32_CONST(200);
            m = pl2->mStateFlags & PLAYER_SF_HELD_BY_MESSAGE;
            if (m == 0) {
                if (pl2->ShowMessage(*this, BK_MSG_RETURN_HOME, &E, 0, 0) != 0) {
                    gCamera->SetFlag_3();
                    PlayBank3SoundAtPosition(NCS_SE_SCT_BMK_MESSAGE, &this->mCamSpacePos);
                    KingBobOmb_SetState(&sHomeTalkState);
                }
            }
        }
    }

    return 1;
}

/* -------------------------------------------------------------------------- */

int daBombking_c::EnterReturnHome() {
    this->mBlendAnmModel.SetAnim(*(BCA_File *)gBombkingJumpAnimationFile.filePtr, 0, ANIM_PLAY_ONCE,
                                 FX32_ONE, 0);
    PlayBank3SoundAtPosition(NCS_SE_SCT_BMK_JUMP, &this->mCamSpacePos);
    this->mWithMeshClsn.ClearGroundFlag();
    this->mPrevAngle.x = 0;
    this->mHorzSpeed = 0;
    this->mSpeed.x = 0;
    this->mSpeed.y = 0;
    this->mSpeed.z = 0;
    this->mActionStep = RETURN_STEP_LAUNCH;
    this->mVertAccel = -FX32_CONST(6);
    return 1;
}

/* -------------------------------------------------------------------------- */

int daBombking_c::TickBounceOffHill() {
    if (this->mStateTimer != 0)
        return 1;
    if (*&gLevelMinY > this->mPos.y) {
        KingBobOmb_SetState(sReturnHomeState);
        return 1;
    }
    if (this->mWithMeshClsn.IsOnGround() != 0) {
        if (this->mActionStep == BOUNCE_STEP_FALL) {
            ShakeScreen(FX32_CONST(2000));
            SpawnBossLandingDustHere(1);
            PlayBank3SoundAtPosition(NCS_SE_SCT_BMK_FALL, &this->mCamSpacePos);
            this->mStateTimer = BK_BOUNCE_FRAMES;
            this->mSpeed.y = FX32_CONST(20);
            this->mHorzSpeed = FX32_CONST(10);
            this->mActionStep = BOUNCE_STEP_BOUNCED;
        } else {
            KingBobOmb_SetState(sReturnHomeState);
        }
    }
    return 1;
}

/* -------------------------------------------------------------------------- */

int daBombking_c::EnterBounceOffHill() {
    this->mVertAccel = -FX32_CONST(2);
    this->mSpeed.y = FX32_CONST(30);
    this->mHorzSpeed = FX32_CONST(20);
    this->mActionStep = BOUNCE_STEP_FALL;
    this->mStateTimer = BK_BOUNCE_FRAMES;
    this->mFlags = BK_FLAGS_BASE;
    ShakeScreen(FX32_CONST(4000));
    SpawnBossLandingDustHere(1);
    return 1;
}

/* -------------------------------------------------------------------------- */
int daBombking_c::TickThrown() {
    if (this->mWithMeshClsn.IsOnGround() != 0) {
        this->mHorzSpeed = 0;
        if ((this->mArenaPos.y - FX32_CONST(40)) > this->mPos.y) {
            PlayBank3SoundAtPosition(NCS_SE_SCT_BMK_FALL, &this->mCamSpacePos);
            KingBobOmb_SetState(&sBounceOffHillState);
        } else {
            if (this->mActionStep == THROWN_STEP_FLY) {
                PlayBank3SoundAtPosition(NCS_SE_SCT_BMK_FALL, &this->mCamSpacePos);
                PlayBank3SoundAtPosition(NCS_SE_SCT_BMK_DAMAGE, &this->mCamSpacePos);
                ShakeScreen(FX32_CONST(2000));
                SpawnBossLandingDustHere(1);
                this->mActionStep = THROWN_STEP_LANDED;
                this->mHealth -= 1;
            }
            if (this->mHealth > 0) {
                KingBobOmb_SetState(&sDamagedState);
            } else {
                daPly_c *other = this->mTalkingPlayer;
                if (other != 0 && (unsigned short)(other->mStateFlags & PLAYER_SF_HELD_BY_MESSAGE) == 0 &&
                    other->StartTalk(*this, 1) != 0) {
                    short msg = 0;
                    Sound::ChangeMusicVolume(SOUND_VOLUME_DUCKED, FX32_CONST(21.4));
                    if (gCurrentStarId == 1) {
                        msg += (short)(other->param1 + BK_MSG_HIT_BASE);
                    } else {
                        msg = BK_MSG_HIT;
                    }

                    if (other->ShowMessage(*this, msg, &this->mPos, 0, 0) != 0) {
                        PlayBank3SoundAtPosition(NCS_SE_SCT_BMK_MESSAGE, &this->mCamSpacePos);
                        KingBobOmb_SetState(&sDefeatedState);
                    }
                }
            }
        }
    }
    return 1;
}

/* -------------------------------------------------------------------------- */

int daBombking_c::EnterThrown() {
    this->mBlendAnmModel.SetAnim(*(BCA_File *)gBombkingDamageAnimationFile.filePtr, 0, ANIM_LOOP, FX32_ONE,
                                 0);
    if (this->mHealth <= 0)
        this->mFlags = BK_FLAGS_BASE;
    this->mWithMeshClsn.ClearGroundFlag();
    this->mActionStep = THROWN_STEP_FLY;
    this->mVertAccel = -FX32_CONST(2);
    this->mSpeed.y = FX32_CONST(40);
    this->mHorzSpeed = FX32_CONST(20);
    this->mTerminalVelocity = -FX32_CONST(60);
    return 1;
}

/* -------------------------------------------------------------------------- */

int daBombking_c::TickHeldByPlayer() {
    if (this->mActionStep == HELD_STEP_HELD && IsFlagSet(this, ACTOR_FLAG_CARRIED)) {
        this->mBlendAnmModel.SetAnim(*(BCA_File *)gBombkingStruggleAnimationFile.filePtr, 0, ANIM_LOOP,
                                     FX32_ONE, 0);
        this->mActionStep = HELD_STEP_STRUGGLE;
    }

    daPly_c *obj = this->mHeldActor;
    if (obj == 0) {
        KingBobOmb_SetState(&sThrownState);
        return 1;
    }
    /* A Vector3 copy of obj->mPos is memberwise: 0x1a8 -> 0x1b0. */
    VecFx32 copy = obj->mPos;
    if (Vec3_Dist(&this->mArenaPos, &copy) > FX32_CONST(1600) || this->mArenaPos.y - FX32_CONST(10) > copy.y) {
        this->mHeldActor->DropActor();
        this->mHeldActor = 0;
        KingBobOmb_SetState(&sThrownState);
        return 1;
    }

    if (IsFlagSet(this, ACTOR_FLAG_THROWN) || IsFlagSet(this, ACTOR_FLAG_DROPPED) || !IsFlagSet(this, ACTOR_FLAG_HELD)) {
        if (IsFlagSet(this, ACTOR_FLAG_THROWN))
            this->mPrevAngle.y = this->mHeldActor->mAngle.y;
        this->mAngle.y = this->mPrevAngle.y;
        this->mdCcAcPos_c.flags &= ~DCC_CHAR_MOVEMENT;
        KingBobOmb_SetState(&sThrownState);
        daPly_c *p = this->mHeldActor;
        if (p != 0 && p->param1 == PLAYER_CHAR_WARIO) {
            this->mSpeed.y = FX32_CONST(50);
            this->mHorzSpeed = FX32_CONST(30);
        }
        this->mHeldActor = 0;
    }
    return 1;
}
/* -------------------------------------------------------------------------- */

int daBombking_c::EnterHeldByPlayer() {
    this->mdCcAcPos_c.flags |= DCC_CHAR_MOVEMENT;
    this->mVertAccel = 0;
    this->mHorzSpeed = 0;
    this->mActionStep = HELD_STEP_HELD;
    return 1;
}

/* -------------------------------------------------------------------------- */

int daBombking_c::TickThrowBomb() {
    struct Vector3 in, out, v[2];
    daBmb_c *target;
    daPly_c *player;

    if (CheckKnockbackHit() == 1) {
        DetonateSpawnedBombs();
        return 1;
    }

    if (this->mSpawnedThrown[this->mSpawnSlot] == 0) {
        target = (daBmb_c *)dActor_c::FindWithID(this->mSpawnedId[this->mSpawnSlot]);
        if (target != 0) {
            target->mPos.x = this->mThrowPos.x;
            target->mPos.y = this->mThrowPos.y;
            target->mPos.z = this->mThrowPos.z;
            target->mPrevAngle.x = this->mPrevAngle.x;
            target->mPrevAngle.y = this->mPrevAngle.y;
            target->mPrevAngle.z = this->mPrevAngle.z;
            target->mAngle.x = this->mAngle.x;
            target->mAngle.y = this->mAngle.y;
            target->mAngle.z = this->mAngle.z;
            target->LightFuse(BK_BOMB_FUSE_FRAMES);
            if ((&this->mBlendAnmModel)->WillHitFrame(BK_BOMB_RELEASE_FRAME) != 0 || CheckKnockbackHit() == 1) {
                in.x = 0; in.y = 0; in.z = FX32_CONST(40);
                out.x = 0; out.y = 0; out.z = 0;
                v[0].x = 0; v[0].y = 0; v[0].z = 0;
                player = this->ClosestPlayer();
                if (player != 0) {
                    int *q = &player->mPos.x;
                    v[1].x = q[0];
                    v[1].y = q[1];
                    v[1].z = q[2];
                    v[0].x = v[1].x - this->mThrowPos.x;
                    v[0].y = v[1].y - this->mThrowPos.y;
                    v[0].z = v[1].z - this->mThrowPos.z;
                    Matrix4x3_FromRotationY(&gScratchMtx, cstd::atan2(v[0].x, v[0].z));
                    Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx,
                                                      (-cstd::atan2(v[0].y, Vec3_HorzLen(&v[0]))));
                    out.y += FX32_CONST(20);
                    target->ChaseClosestPlayer();
                    target->mSpeed.x = out.x;
                    target->mSpeed.y = out.y;
                    target->mSpeed.z = out.z;
                    target->mHorzSpeed = FX32_CONST(20);
                    target->mVertAccel = -FX32_CONST(2);
                    MTX_MultVec43(&in, &gScratchMtx, &out);
                }
                this->mSpawnedThrown[this->mSpawnSlot] = 1;
                target->mCarryMatrix = 0;
            }
        }
    } else {
        if (CheckKnockbackHit() == 1) {
            return 1;
        }
    }

    if ((&this->mBlendAnmModel)->Finished() != 0) {
        player = this->ClosestPlayer();
        if (player != 0) {
            if (player->param1 != PLAYER_CHAR_YOSHI) {
                this->mThrowCooldown = BK_THROW_COOLDOWN_FRAMES;
            }
        }
        KingBobOmb_SetState(&sBombkingChaseState);
    }
    return 1;
}

/* -------------------------------------------------------------------------- */

int daBombking_c::EnterThrowBomb() {
    int i;
    int r;

    this->mAnimSpeed = 1;
    this->mVertAccel = -FX32_CONST(2);
    this->mBlendAnmModel.SetAnim(*(BCA_File *)gBombkingThrowAnimationFile.filePtr, 0, ANIM_PLAY_ONCE,
                                 FX32_ONE, 0);

    this->mHorzSpeed = 0;

    for (i = 0; i < this->mPhase; i++) {
        if (this->mSpawnedId[i] == 0) {
            r = (int)dActor_c::Spawn(ACTOR_BOMBHEI, BK_BOMBHEI_PARAM, this->mThrowPos, 0, this->mAreaId, -1);
            if (r != 0) {
                this->mSpawnedId[i] = ((dActor_c *)r)->uniqueID;
                this->mSpawnSlot = i;
                return 1;
            }
        }
    }

    this->mActionStep = 0;
    return 1;
}

/* -------------------------------------------------------------------------- */

int daBombking_c::TickChase() {
    daPly_c *p;
    dActor_c *a;
    int isType;
    int index;
    int empty;
    int z;
    unsigned int id;
    int v4a0;
    int slot;

    if (this->mSoundCooldown == 0) {
        PlayBank3SoundAtPosition(NCS_SE_SCT_BMK_WALK, &this->mCamSpacePos);
        this->mSoundCooldown = BK_WALK_SOUND_FRAMES;
    }
    if (CheckKnockbackHit() == 1) {
        DetonateSpawnedBombs();
        return 1;
    }

    p = this->ClosestPlayer();
    if (p != 0) {
        /* A Vector3 copy of p->mPos is memberwise: 0x2ec -> 0x2f4. */
        VecFx32 v = p->mPos;
        if (Vec3_Dist(&this->mArenaPos, &v) > FX32_CONST(1600) || (this->mArenaPos.y - FX32_CONST(10)) > v.y) {
            this->mHorzSpeed = 0;
            KingBobOmb_SetState(sWalkHomeState);
            return 1;
        }

        ApproachAngle(&this->mPrevAngle.y, this->HorzAngleToCPlayer(), BK_BOMB_TURN_DIV, DEG(2.8125), DEG(1.40625));
        {
            s16 ang = this->mPrevAngle.y;
            this->mAngle.y = ang;
            this->mFlags &= ~ACTOR_FLAG_GRABBABLE;
        }

        id = this->mdCcAcPos_c2.otherOwner;
        if (id != 0) {
            a = dActor_c::FindWithID(id);
            if (a != 0) {
                isType = (a->actorID == ACTOR_PLAYER);
                if (isType != 0) {
                    daPly_c *player = static_cast<daPly_c *>(a);
                    if (AngleDiff(this->HorzAngleToCPlayer(), this->mAngle.y) > DEG(56.25)) {
                        if ((this->mdCcAcPos_c2.hitFlags & DCC_GRAB) != 0) {
                            this->mFlags |= ACTOR_FLAG_GRABBABLE;
                            if (player->TryGrab(*this) != 0) {
                                this->mHeldActor = player;
                                this->mHorzSpeed = 0;
                                KingBobOmb_SetState(sHeldByPlayerState);
                            }
                        }
                    } else if ((player)->GrabbedBy(this) != 0) {
                        this->mHeldActor = player;
                        this->mHorzSpeed = 0;
                        KingBobOmb_SetState(sGrabPlayerState);
                    }
                }
            }
            return 1;
        }

        if (this->mThrowCooldown == 0) {
            if (gCurrentStarId == 1) {
                if (this->DistToCPlayer() < FX32_CONST(1000)) {
                    if (AngleDiff(this->HorzAngleToCPlayer(), this->mAngle.y) < DEG(56.25)) {
                        index = 0;
                        empty = index;
                        z = index;
                        for (; index < BK_NUM_BOMB_SLOTS; index++) {
                            slot = this->mSpawnedId[index];
                            if (slot != 0) {
                                if (dActor_c::FindWithID(slot) == 0) {
                                    this->mSpawnedId[index] = z;
                                    this->mSpawnedThrown[index] = z;
                                }
                            }
                            if (this->mSpawnedId[index] == 0) {
                                empty++;
                                if (empty == BK_NUM_BOMB_SLOTS)
                                    this->mPhase ^= 3; /* mPhase swaps between 1 and 2 */
                            }
                        }
                        v4a0 = this->mPhase;
                        if ((v4a0 == 2 /* second slot free */ && this->mSpawnedId[1] == 0)
                            || (v4a0 == 1 && empty == BK_NUM_BOMB_SLOTS)) {
                            KingBobOmb_SetState(sThrowBombState);
                            return 1;
                        }
                    }
                }
            }
        }
    }
    return 1;
}

/* -------------------------------------------------------------------------- */

int daBombking_c::EnterChase() {
    this->mAnimSpeed = 1;
    this->mHorzSpeed = FX32_CONST(5);
    this->mVertAccel = -FX32_CONST(2);
    this->mBlendAnmModel.SetAnim(*(BCA_File *)gBombkingWalk1AnimationFile.filePtr, BK_BLEND_FRAMES, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

/* -------------------------------------------------------------------------- */
int daBombking_c::TickActivate() {
    Vector3 s;
    Vector3 d;
    Vector3 v;
    if (CheckKnockbackHit() == 1)
        return 1;
    ApproachAngle(&this->mPrevAngle.y, this->HorzAngleToCPlayer(), 1, DEG(7.03125), DEG(7.03125));
    this->mAngle.y = this->mPrevAngle.y;
    if ((&this->mBlendAnmModel)->WillHitFrame(BK_STOMP_FRAME)) {
        ShakeScreen(FX32_CONST(2000));
        PlayBank3SoundAtPosition(NCS_SE_SCT_BMK_STOMP, &this->mCamSpacePos);
        s.x = 0;
        s.y = 0;
        s.z = 0;
        gScratchMtx = this->mBlendAnmModel.mat4x3;
        MTX_Concat43(&this->mBlendAnmModel.data.transforms[BK_BONE_STOMP], &gScratchMtx, &gScratchMtx);
        s.x = gScratchMtx.t.x;
        s.y = gScratchMtx.t.y;
        s.z = gScratchMtx.t.z;
        Vec3_Lsl(&d, &s, BK_POS_SHIFT);
        s.x = d.x;
        v.x = d.x;
        s.y = d.y;
        v.y = d.y;
        s.z = d.z;
        v.z = d.z;
        this->HugeLandingDustAt(v, 1);
    }
    if ((&this->mBlendAnmModel)->Finished()) {
        KingBobOmb_SetState(&sBombkingChaseState);
    }
    return 1;
}

/* -------------------------------------------------------------------------- */

int daBombking_c::EnterActivate() {
    this->mVertAccel = -FX32_CONST(2);
    this->mBlendAnmModel.SetAnim(*(BCA_File *)gBombkingStartAnimationFile.filePtr, BK_BLEND_FRAMES, ANIM_PLAY_ONCE,
                                 FX32_ONE, 0);
    if (this->mMusicLayer3 == 0) {
        this->mMusicLayer3 = 1;
        this->mFlags = BK_FLAGS_BASE | BK_FLAG_CLIP_RENDER;
    }
    return 1;
}

/* -------------------------------------------------------------------------- */
int daBombking_c::TickIntroTalk() {
    daPly_c *target = this->mTalkingPlayer;
    int *src = &target->mPos.x;
    Vector3 v;
    int t = src[0];
    v.x = t;
    v.y = src[1];
    v.z = src[2];
    short ang = Vec3_HorzAngle(&this->mPos, &v);
    ApproachLinear(this->mAngle.y, ang, DEG(11.25));
    this->mPrevAngle.y = this->mAngle.y;
    if (target->GetTalkState() == PLAYER_TALK_NONE) {
        Message::EndTalk();
        Sound_SetRange2();
        Sound::LoadAndSetMusic_Layer3(NCS_BGM_BOSS);
        KingBobOmb_SetState(&sActivateState);
    }
    return 1;
}

/* -------------------------------------------------------------------------- */

int daBombking_c::EnterIntroTalk() {
    return 1;
}

/* -------------------------------------------------------------------------- */

int daBombking_c::TickInactive() {
    int dist;
    daPly_c *player;
    unsigned int b;

    if (this->mMusicLayer3 == 1) {
        this->mMusicLayer3Timer++;
        if (this->mMusicLayer3Timer > BK_INACTIVE_MUSIC_FRAMES) {
            this->mFlags = BK_FLAGS_BASE | BK_FLAG_CLIP_RENDER | BK_FLAG_CLIP_BEHAVIOR;
            this->mMusicLayer3 = 0;
            this->mMusicLayer3Timer = 0;
            this->mHealth = BK_MAX_HEALTH;
            Sound::StopLoadedMusic_Layer3();
            Sound_SetRange0();
            this->mIntroTalked = 0;
        }
    }

    ApproachLinear(this->mAngle.y, this->mInitAngleY, DEG(11.25));
    this->mPrevAngle.y = this->mAngle.y;

    if (CheckKnockbackHit() == 1) {
        return 1;
    }

    player = this->ClosestPlayer();
    if (player != 0) {
        /* POD: the ROM copy-inits with ldm/stm; a Vector3 copy is memberwise. */
        VecFx32 ppos = player->mPos;

        if (this->mIntroTalked == 0) {
            dist = Vec3_Dist(&this->mPos, &ppos);
            if (dist < FX32_CONST(300)) {
                this->mTalkingPlayer = player;
                Vector3 v = this->mPos;
                v.y = v.y + FX32_CONST(200);

                if (this->mTalkingPlayer->StartTalk(*this, 1)) {
                    Message::PrepareTalk();
                    b = (gCurrentStarId != 1) ? BK_MSG_INTRO : (short)(player->param1 + BK_MSG_INTRO_BASE);
                    if (player->ShowMessage(*this, b, &v, 0, 0)) {
                        PlayBank3SoundAtPosition(NCS_SE_SCT_BMK_MESSAGE, &this->mCamSpacePos);
                        this->mIntroTalked = 1;
                        KingBobOmb_SetState(&sIntroTalkState);
                    }
                }
            }
        } else {
            dist = Vec3_Dist(&this->mPos, &ppos);
            if (dist < FX32_CONST(600)) {
                if (this->mArenaPos.y - FX32_CONST(10) < ppos.y) {
                    KingBobOmb_SetState(&sActivateState);
                }
            }
        }
    }

    return 1;
}

/* -------------------------------------------------------------------------- */
int daBombking_c::EnterInactive() {
    this->mHorzSpeed = 0;
    this->mAnimSpeed = 1;
    this->mVertAccel = -FX32_CONST(2);
    this->mMusicLayer3Timer = 0;
    this->mBlendAnmModel.SetAnim(*(BCA_File *)gBombkingWait2AnimationFile.filePtr, BK_BLEND_FRAMES, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

/* -------------------------------------------------------------------------- */
void daBombking_c::ShakeScreen(int strength) {
    gCamera->ShakeFromPoint(&mPos, strength);
}

/* -------------------------------------------------------------------------- */
int daBombking_c::KingBobOmb_SetState(void *pv) {
    mState = (PMF *)pv;
    PMF *q = mState;
    if (*q == 0) return 1;
    return (this->**q)();
}

/* -------------------------------------------------------------------------- */
void daBombking_c::UpdateShadow() {
    int h = mPos.y;
    if (this->mWithMeshClsn.IsOnGround() == 0) {
        dBgCh_Gnd rg;
        rg.SetObjAndPos(this->mPos, 0);
        if (rg.DetectClsn() != 0)
            h = rg.clsnY;
    }
    int b = (this->mFlags & ACTOR_FLAG_CARRIED) != 0;
    if (b) {
        daPly_c *p = this->mHeldActor;
        if (p != 0)
            h = p->mPos.y;
    }
    int ip = this->mPos.y - h;
    if (ip <= FX32_ONE)
        ip = FX32_ONE;
    int scale = FX32_CONST(350) - FX_MUL(ip, BK_SHADOW_SHRINK);
    if (scale < FX32_CONST(10.0))
        scale = FX32_CONST(10.0);
    this->mShadowMtx = IDENTITY_MATRIX4X3;
    this->mShadowMtx.t.x = this->mPos.x >> 3;
    this->mShadowMtx.t.y = this->mPos.y >> 3;
    this->mShadowMtx.t.z = this->mPos.z >> 3;
    DropShadowRadHeight(this->mShadowModel, this->mShadowMtx, scale, ip + FX32_CONST(40), BK_SHADOW_ALPHA);
}

/* -------------------------------------------------------------------------- */
void daBombking_c::UpdateHandMatrix() {
    struct Vector3 lv;
    int i;

    Matrix4x3_FromRotationY(&this->mBlendAnmModel.mat4x3, this->mAngle.y);
    this->mBlendAnmModel.mat4x3.t.x = this->mPos.x >> 3;
    this->mBlendAnmModel.mat4x3.t.y = this->mPos.y >> 3;
    this->mBlendAnmModel.mat4x3.t.z = this->mPos.z >> 3;
    MTX_Concat43(&this->mBlendAnmModel.data.transforms[BK_BONE_HAND], &this->mBlendAnmModel.mat4x3,
                 &this->mHoldMtx);

    /* Held-matrix pointer: dActor_c's mCarryMatrix. */
    this->mCarryMatrix = &this->mHoldMtx;
    this->mThrowPos.x = 0;
    this->mThrowPos.y = 0;
    this->mThrowPos.z = 0;
    this->mThrowPos.x = this->mHoldMtx.t.x;
    this->mThrowPos.y = this->mHoldMtx.t.y;
    this->mThrowPos.z = this->mHoldMtx.t.z;
    Vec3_Lsl(&lv, &this->mThrowPos, BK_POS_SHIFT);
    this->mThrowPos.x = lv.x;
    this->mThrowPos.y = lv.y;
    this->mThrowPos.z = lv.z;

    for (i = 0; i < BK_NUM_BOMB_SLOTS; i++) {
        unsigned int id;
        void *actor;

        if (this->mSpawnedThrown[i] != 0)
            continue;
        id = this->mSpawnedId[i];
        if (id == 0)
            continue;
        actor = dActor_c::FindWithID(id);
        if (actor == 0)
            continue;

        gScratchMtx = this->mHoldMtx;
        Matrix4x3_ApplyInPlaceToTranslation(&gScratchMtx, FX32_CONST(11), -FX32_CONST(7), -FX32_CONST(6));
        Matrix4x3_ApplyInPlaceToRotationXYZExt(&gScratchMtx, DEG(90), -DEG(22.5), FX32_CONST(2));
        this->mHoldMtx = gScratchMtx;
        ((dActor_c *)actor)->mCarryMatrix = &this->mHoldMtx;
    }
}

/* -------------------------------------------------------------------------- */

void daBombking_c::AttachHeldPlayer() {
    daPly_c *player = mHeldActor;
    int idx = 0;
    if (player == 0) return;
    if (player->param1 == PLAYER_CHAR_WARIO) idx = 1;
    Matrix4x3 *res = this->UpdateCarry(*player, sHeldPlayerCarryOffsets[idx]);
    this->mBlendAnmModel.mat4x3 = *res;
}

/* -------------------------------------------------------------------------- */
int daBombking_c::CleanupResources()
{
    gBombkingModelFile.Release();
    gBombkingGetupAnimationFile.Release();
    gBombkingDamageAnimationFile.Release();
    gBombkingJumpAnimationFile.Release();
    gBombkingJumpedAnimationFile.Release();
    gBombkingLiftAnimationFile.Release();
    gBombkingStruggleAnimationFile.Release();
    gBombkingThrowAnimationFile.Release();
    gBombkingWait1AnimationFile.Release();
    gBombkingWait2AnimationFile.Release();
    gBombkingWalk1AnimationFile.Release();
    gBombkingWalk2AnimationFile.Release();
    gBombkingStartAnimationFile.Release();
    return 1;
}

/* -------------------------------------------------------------------------- */
void daBombking_c::OnPendingDestroy()
{
}

/* -------------------------------------------------------------------------- */
int daBombking_c::Render()
{
    void *held = mHeldActor;
    if (held != 0) {
        if (IsFlagSet(this, ACTOR_FLAG_CARRIED)) {
            if (((dActor_c *)held)->mCarryMatrix != 0) {
                AttachHeldPlayer();
            }
        }
    }
    mBlendAnmModel.dExtSimpleModel_c::Render(0);
    return 1;
}

/* -------------------------------------------------------------------------- */

int daBombking_c::Behavior()
{
    if (DistToCPlayer() < FX32_CONST(6000)) {
        gCamera->mFramedActor = this;
    }

    if (mState[1] != 0) {
        PMF *p = mState + 1;
        (this->**p)();
    }

    mBlendAnmModel.speed = mAnimSpeed << 0xc;
    mBlendAnmModel.UpdateVerts();
    mBlendAnmModel.Advance();

    if (mState == sHeldByPlayerState) {
        daPly_c *held = mHeldActor;
        if (held == 0 || !IsFlagSet(this, ACTOR_FLAG_CARRIED) || held->mCarryMatrix == 0)
            UpdateHandMatrix();
        UpdateShadow();
        return 1;
    }

    DecIfAbove0_Short(&mStateTimer);
    DecIfAbove0_Byte(&mSoundCooldown);
    DecIfAbove0_Byte(&mThrowCooldown);

    if (mState != sReturnHomeState) {
        UpdatePos(&mdCcAcPos_c);
    } else {
        UpdatePosWithOnlySpeed(&mdCcAcPos_c);
    }

    if (mState != sReturnHomeState || mActionStep == RETURN_STEP_FLY) {
        UpdateWMClsn(mWithMeshClsn, 0);
    }

    if (mState == sBombkingChaseState || mState == sWalkHomeState) {
        if (mWithMeshClsn.IsOnWall() != 0 || mWithMeshClsn.IsOnGround() == 0 ||
            (mArenaPos.y - FX32_CONST(40)) > mPos.y) {
            KingBobOmb_SetState(sReturnHomeState);
        }
    }

    {
        Vector3 v;
        v.x = sCollisionSphereOffset.x;
        v.y = sCollisionSphereOffset.y;
        v.z = sCollisionSphereOffset.z;
        mdCcAcPos_c.SetPosRelativeToActor(v);
    }
    {
        Vector3 v;
        v.x = sCollisionSphereOffset.x;
        v.y = sCollisionSphereOffset.y;
        v.z = sCollisionSphereOffset.z;
        mdCcAcPos_c2.SetPosRelativeToActor(v);
    }
    mdCcAcPos_c.Clear();
    mdCcAcPos_c.Update();
    mdCcAcPos_c2.Clear();
    mdCcAcPos_c2.Update();

    UpdateHandMatrix();
    UpdateShadow();
    return 1;
}

/* -------------------------------------------------------------------------- */
/* SharedFilePtr's complete declaration is included above. The file handles
   below still use their existing ROM-backed data declarations. */
int daBombking_c::InitResources()
{
    BMD_File *f;
    Vector3 v0;
    Vector3 v1;
    int i;
    f = dExtSimpleModel_c::LoadFile(gBombkingModelFile);
    mBlendAnmModel.SetFile(f, 1, 1);
    mShadowModel.InitCylinder();
    dExtFrameCtrl_c::LoadFile(gBombkingGetupAnimationFile);
    dExtFrameCtrl_c::LoadFile(gBombkingDamageAnimationFile);
    dExtFrameCtrl_c::LoadFile(gBombkingJumpAnimationFile);
    dExtFrameCtrl_c::LoadFile(gBombkingJumpedAnimationFile);
    dExtFrameCtrl_c::LoadFile(gBombkingLiftAnimationFile);
    dExtFrameCtrl_c::LoadFile(gBombkingStruggleAnimationFile);
    dExtFrameCtrl_c::LoadFile(gBombkingThrowAnimationFile);
    dExtFrameCtrl_c::LoadFile(gBombkingWait1AnimationFile);
    dExtFrameCtrl_c::LoadFile(gBombkingWait2AnimationFile);
    dExtFrameCtrl_c::LoadFile(gBombkingWalk1AnimationFile);
    dExtFrameCtrl_c::LoadFile(gBombkingWalk2AnimationFile);
    dExtFrameCtrl_c::LoadFile(gBombkingStartAnimationFile);
    mVertAccel = -FX32_CONST(2);
    mTerminalVelocity = -FX32_CONST(60);
    v0.x = sCollisionSphereOffset.x;
    v0.y = sCollisionSphereOffset.y;
    v0.z = sCollisionSphereOffset.z;
    mdCcAcPos_c.Init(this, v0, FX32_CONST(120), FX32_CONST(200), DCC_CHAR_PROJECTILE | DCC_ENEMY, DCC_EGG | DCC_EXPLOSION | DCC_ENEMY);
    v1.x = sCollisionSphereOffset.x;
    v1.y = sCollisionSphereOffset.y;
    v1.z = sCollisionSphereOffset.z;
    mdCcAcPos_c2.Init(this, v1, FX32_CONST(200), FX32_CONST(200), DCC_ENEMY, DCC_GRAB | DCC_EGG | DCC_EXPLOSION | DCC_ENEMY);
    mUnusedAlpha = BK_OPACITY_FULL;
    mHomePos.x = mPos.x;
    mHomePos.y = mPos.y;
    mHomePos.z = mPos.z;
    mArenaPos.x = FX32_CONST(2845);
    mArenaPos.y = FX32_CONST(4192);
    mArenaPos.z = -FX32_CONST(4587);
    mWithMeshClsn.Init(this, FX32_CONST(400), FX32_CONST(400), 0, 0);
    mWithMeshClsn.SetWaterTrackFlag();
    mAnimSpeed = 1;
    mHealth = BK_MAX_HEALTH;
    mStarID = param1 & BK_STAR_ID_MASK;
    mStarTracked = TrackStar(mStarID, BK_STAR_MARKER_TYPE);
    for (i = 0; i < BK_NUM_BOMB_SLOTS; i++) {
        mSpawnedId[i] = 0;
        mSpawnedThrown[i] = 0;
    }
    mPhase = ((unsigned int)RandomIntInternal(&gActorRng.value) >> 0x1e) & 1;
    mPhase = mPhase + 1;
    mInitAngleY = mAngle.y;
    KingBobOmb_SetState(&sInactiveState);
    return 1;
}

/* -------------------------------------------------------------------------- */
/* Egg-aim query. Returns the fixed distance the slot stores. */
s32 daBombking_c::OnAimedAtWithEgg() {
    return FX32_CONST(250);
}

/* -------------------------------------------------------------------------- */
/* Registry factory for the BOMBKING profile. */
daBombking_c *daBombking_c_classInit(void) {
    return new daBombking_c();
}

SpawnInfo<daBombking_c> g_profile_BOMBKING = {
    daBombking_c_classInit,
    0x00bd, /* BOMBKING registry id 189 */
    0x002c,
    0x10000003,
    0x00000000,
    0x00190000,
    0x01fa0000,
    0x01fa0000,
};
