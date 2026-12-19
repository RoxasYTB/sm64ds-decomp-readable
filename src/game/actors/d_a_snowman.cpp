//cpp
/* daSnowman_c — Mr. Blizzard (SNOWMAN, registry id 0xdf).
 *
 * param1's low byte is the path, the next byte is the kind. Kind 0 walks
 * that path and throws a snowball (SNOWBALL, 0xe0). Any other kind starts
 * buried and rises when a player comes near. Kind 2 wears Mario's cap
 * (OBJ_MARIO_CAP, 0x10d). When that one is gone it plants a kind-3 watcher
 * here (param 0x300) which turns into kind 2 the next time the player loses
 * the cap. Kind 3 does not render.
 *
 * The ten state handlers stay address-named: each one is a pointer-to-member
 * in a daSnowman_c::State, and the ROM symbol is the address.
 *
 * deslop leftovers:
 * - RotateTowardPlayer: naming player mPos.x/.y/.z is 0x190 -> 0x18c.
 * - FindClosestPlayerDist: the same loads are 0xb8 -> 0xb4.
 * - StateThrowSnowballExecute: the same loads differ by 3 words; size stays 0x17c.
 * - CheckAttacks: `if (actorID == PLAYER)` is 0x21c -> 0x210.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum daSnowman_c_AssetId {
    ASSET_SNOWMAN_JUMP_ED_BCA = 0x041e,
    ASSET_SNOWMAN_JUMP_ST_BCA = 0x041f,
    ASSET_SNOWMAN_MODEL_BMD = 0x0420,
    ASSET_SNOWMAN_SLEEP_BCA = 0x0421,
    ASSET_SNOWMAN_THROW_BCA = 0x0422,
    ASSET_SNOWMAN_WAIT_BCA = 0x0423,
    ASSET_SNOW_BALL_BMD = 0x0424
};

#pragma defer_codegen off

#include "common.h"
#include "Particle__System.h"
#include "ParticleIds.h"
#include "daSnowman_c.h"
#include "SharedFilePtr.h"
#include "PathPtr.h"
#include "SaveData.h"
#include "daPly_c.h"
#include "Sound.h"
#include "math/Approach.h"
#include "LevelRng.h"
#include "nitro/fx/fx_cp.h"
#include "math/MtxStack.h"
#include "math/CalcLib.h"
#include "sound_data.h"
#include "enemy_death_ids.h"

#define SNOWMAN_SQUASH_STEP 0x50 /* mScale change per frame while the snowman flattens; also the height at which it counts as flat */

#define SNOWMAN_FLAGS_BASE 0x10000000 /* dActor_c::mFlags profile bit, consumer unrecovered */

#define SNOWMAN_HURT_DAMAGE 2  /* second argument of daPly_c::Hurt for this actor's attacks */
#define SNOWMAN_EXTRA_COIN_COUNT 2  /* mExtraCoinCount: SpawnCoin drops this plus one coins */

/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
#define SNOWMAN_ROTATE_TOWARD_PLAYER_TIMER_FRAMES_LIMIT 40
#define SNOWMAN_STATE_MELT_EXECUTE_STATE_TIMER_FRAMES 20
#define SNOWMAN_STATE_DEATH_EXECUTE_TIMER_FRAMES_LIMIT 40
#define SNOWMAN_STATE_SPAWN_SNOWBALL_ENTER_STATE_TIMER_FRAMES 100
#define SNOWMAN_STATE_ROTATE_ENTER_STATE_TIMER_FRAMES 20
#define SNOWMAN_STATE_WALK_ENTER_STATE_TIMER_FRAMES 10

/* Fields of the spawn parameters (param1 etc.), named after the member each one fills. */
#define SNOWMAN_PATH_ID_PARAM_MASK 0xff

/* Positions are shifted right by this to build a model or shadow matrix translation. */
#define SNOWMAN_POS_SHIFT 3

/* Opacity (0..31) of the drop shadow. */
#define SNOWMAN_SHADOW_ALPHA 15
#define SNOWMAN_CAP_SPIN_MASK 0xf /* the knocked-off cap gets a random yaw of this many 22.5-degree steps */
#define SNOWMAN_DEATH_SOUND_PENDING 2 /* mDeathSound: the disappear sound is still owed when the death ends */
#define SNOWMAN_SINK_STEP 0x199 /* ApproachLinear step of mSinkOffsetY, ~0.1 unit per frame */
#define SNOWMAN_THROW_FRAME 10 /* frame of the throw animation on which the snowball is let go */
#define SNOWMAN_WALK_STEP_PRE_JUMP 1 /* mStep: waiting to jump to the next node */
#define SNOWMAN_WALK_STEP_AIRBORNE 2 /* mStep: in the air */
#define SNOWMAN_WALK_NUM_STEPS 0xb /* mStep counts landings up to this value, then resets to 0 */
#define SNOWMAN_NUM_CAP_BONE 5 /* animation transform whose matrix the cap follows */
#define SNOWMAN_CAP_MATERIAL 2 /* material list index of bone 0 that holds the cap */
#define SNOWMAN_KILL_MODE 3 /* last argument of UpdateKillByInvincibleChar */
#define SNOWMAN_CAP_SPAWN_FALL 0xc /* param1 low byte of the OBJ_MARIO_CAP it drops: type FALL */
#define SNOWMAN_PARAM_KIND_MASK 0xff00 /* param1's high byte is the kind */
#define SNOWMAN_NO_VALUE 0xff /* mPathId / mType value meaning "unset": both become 0 */

/* dActor_c::mFlags bits, after the bit table in include/dActor_c.h. */
#define MFLAG_CLIP_BEHAVIOR 0x1
#define MFLAG_CLIP_RENDER 0x2

/* mType (param1 bits 8..15): the kinds kSpawnCapWearer / kSpawnWatcher spawn. */
#define SNOWMAN_TYPE_CAP_WEARER 2   /* wears the lost cap */
#define SNOWMAN_TYPE_WATCHER 3      /* waits for the cap to be lost */

/* mCapPhase, the watcher's wait in Behavior. */
#define CAP_PHASE_CHECK 0
#define CAP_PHASE_CAP_LOST 1
#define CAP_PHASE_WAIT_LOSS 2


namespace cstd {
s16 atan2(s32, s32);
}

/* Registry ids this file spawns or compares. */
enum {
    kPlayerId = 0xbf,     /* PLAYER */
    kSnowmanId = 0xdf,    /* SNOWMAN */
    kSnowballId = 0xe0,   /* SNOWBALL */
    kMarioCapId = 0x10d   /* OBJ_MARIO_CAP */
};

/* param1 values whose high byte is the kind. */
enum {
    kSpawnCapWearer = 0x200, /* kind 2 */
    kSpawnWatcher = 0x300    /* kind 3 */
};

/* Sound::Play2D(NCS_SEQARC_SYSTEM, id). This TU calls the wrapper, not Play2D. */
/* How fast RotateTowardPlayer turns, as ApproachAngle's three limits. */
struct daSnowmanTurnRate {
    s16 divisor;
    s16 band;
    s16 maxStep;
};
extern daSnowmanTurnRate sTurnParams[2];
extern "C" int AngleDiff(int a, int b);
/* Sound::Play(NCS_SEQARC_SCENE, id, pos) — PlayBank3. This TU calls the wrapper. */
void PlayBank3SoundAtPosition(unsigned int a, const Vector3 *p);
/* Cylinder offset (0, 0x1e000, 0): a POD twin, since a Vector3 global
 * would carry its constructor into .bss. */
struct SnowmanCylinderOffset {
    fx32 x, y, z;
};
extern SnowmanCylinderOffset sCylinderOffset;
extern unsigned char gNumPlayers;
extern daPly_c *gPlayers[];
extern union Matrix4x3 gScratchMtx;

typedef char daSnowman_State_size_must_be_0x10[sizeof(daSnowman_c::State) == 0x10 ? 1 : -1];

extern ModelFile gSnowBallModelFile;        /* snowball model, file 0x424 */
extern ModelFile gSnowmanModelModelFile;        /* body model, file 0x420 */
extern AnimFile gSnowmanWaitAnimationFile;   /* wait, file 0x423 */
extern AnimFile gSnowmanThrowAnimationFile;         /* throw, file 0x422 */
extern AnimFile gSnowmanSleepAnimationFile;         /* sink, file 0x421 */
extern AnimFile gSnowmanJumpStAnimationFile; /* hop start, file 0x41f */
extern AnimFile gSnowmanJumpEdAnimationFile; /* hop land, file 0x41e */

/* The ten states, by the address of their .bss record, with the handlers
   the static initializer pairs into each as (enter, execute). */
extern daSnowman_c::State sRotateState;   /* daSnowman_c::StateRotateEnter, daSnowman_c::StateRotateExecute: face the player */
extern daSnowman_c::State sMeltState;   /* daSnowman_c::StateMeltEnter, daSnowman_c::StateMeltExecute: melt away */
extern daSnowman_c::State sSpawnSnowballState;   /* daSnowman_c::StateSpawnSnowballEnter, daSnowman_c::StateSpawnSnowballExecute: make a snowball */
extern daSnowman_c::State sThrowSnowballState;   /* daSnowman_c::StateThrowSnowballEnter, daSnowman_c::StateThrowSnowballExecute: throw it */
extern daSnowman_c::State sSnowmanWalkState;   /* daSnowman_c::StateWalkEnter, daSnowman_c::StateWalkExecute: walk the path */
extern daSnowman_c::State sBurrowState;   /* daSnowman_c::StateBurrowEnter, daSnowman_c::StateBurrowExecute: sink */
extern daSnowman_c::State sHopState;   /* daSnowman_c::StateHopEnter, daSnowman_c::StateHopExecute: hop to a node */
extern daSnowman_c::State sHideUnhideState;   /* daSnowman_c::StateHideUnhideEnter, daSnowman_c::StateHideUnhideExecute: wait buried */
extern daSnowman_c::State sDeathState;   /* daSnowman_c::StateDeathEnter, daSnowman_c::StateDeathExecute: spin and fall */
extern daSnowman_c::State sRiseFromGroundState;   /* daSnowman_c::StateRiseFromGroundEnter, daSnowman_c::StateRiseFromGroundExecute: rise */

/* The touch handler tests the toucher's actor id as a 0/1 value. */
static inline int IsPlayer(dActor_c *a) {
    return a->actorID == kPlayerId;
}

daSnowman_c::~daSnowman_c()
{
}

/* Drops the snowball and flings the cap. Kind 2 also plants a kind-3
   watcher at home. */
void daSnowman_c::ReleaseHeldObjects() {
    dActor_c *a;
    unsigned int id = this->mSnowballID;
    if (id) {
        a = dActor_c::FindWithID(id);
        if (a) {
            a->mVertAccel = -FX32_CONST(2);
            a->mTerminalVelocity = -FX32_CONST(40);
            this->mSnowballID = 0;
        }
    }
    id = this->mCapUniqueID;
    if (id) {
        a = dActor_c::FindWithID(id);
        if (a) {
            a->mVertAccel = -FX32_CONST(2);
            unsigned int rv = ((unsigned int)RandomIntInternal(&gActorRng.value) >> 8) & SNOWMAN_CAP_SPIN_MASK;
            a->mPrevAngle.x = 0;
            a->mPrevAngle.y = rv << 0xc;
            a->mPrevAngle.z = 0;
            a->mSpeed.x = 0;
            a->mSpeed.y = FX32_CONST(20);
            a->mSpeed.z = 0;
            a->mHorzSpeed = FX32_CONST(10);
            a->mCarryMatrix = 0;
        }
        Sound_PlayBank2_2D(NCS_SE_SYS_SMALL_HAPPY);
        this->mCapUniqueID = 0;
    }
    if (this->mType == SNOWMAN_TYPE_CAP_WEARER) {
        dActor_c::Spawn(kSnowmanId, kSpawnWatcher, this->mHomePos, 0, this->mAreaId, -1);
    }
}

/* Turns toward the closest visible player at the rate row idx gives. With
   idx 1 it also leans back while the player stays off to one side, and
   after 40 frames of that topples over. */
void daSnowman_c::RotateTowardPlayer(int idx) {
    daPly_c *player;
    struct Vector3 v;
    short ang;
    int lim;

    player = this->ClosestNonVanishPlayer();
    if (player == 0)
        return;

    /* Read through one base pointer, y and z first: naming the three
       fields directly reschedules the loads. */
    {
        int *pp = &player->mPos.x;
        int py = pp[1];
        int pz = pp[2];
        v.x = pp[0];
        v.y = py;
        v.z = pz;
    }
    ang = Vec3_HorzAngle(&this->mPos, &v);

    /* Both rows in the ROM are 1, 0x1000, 0x1000; idx still selects one. */
    ApproachAngle(&this->mPrevAngle.y, ang, sTurnParams[idx].divisor,
                  sTurnParams[idx].band, sTurnParams[idx].maxStep);

    if (idx != 1) {
        this->mInitAngleY = 0;
        this->mTimer = 0;
    } else if (AngleDiff(ang, this->mAngle.y) > DEG(2.8125)) {
        lim = -FX32_CONST(2);
        this->mInitAngleY -= DEG(1.40625);
        if (this->mInitAngleY < lim) {
            this->mInitAngleY = lim;
            this->mTimer++;
            if (this->mTimer > SNOWMAN_ROTATE_TOWARD_PLAYER_TIMER_FRAMES_LIMIT) {
                this->mStep = this->mAngle.y - ang;
                SetState(&sDeathState);
                return;
            }
        }
    } else {
        this->mTimer = 0;
        ApproachAngle(&this->mInitAngleY, 0, 1, DEG(7.03125), DEG(7.03125));
    }

    ApproachAngle(&this->mAngle.x, this->mInitAngleY, sTurnParams[idx].divisor,
                  sTurnParams[idx].band, sTurnParams[idx].maxStep);
    this->mAngle.y = this->mPrevAngle.y;
}

/* Reacts to whatever the collision cylinder touched this frame. */
void daSnowman_c::CheckAttacks() {
    Vector3 v;
    v.x = sCylinderOffset.x;
    v.y = sCylinderOffset.y;
    v.z = sCylinderOffset.z;
    this->mdCcAcPos_c.SetPosRelativeToActor(v);

    u32 id = this->mdCcAcPos_c.otherOwner;
    if (id == 0) return;
    daPly_c *found = (daPly_c *)dActor_c::FindWithID(id);
    if (found == 0) return;

    int hit;
    s32 flags = this->mdCcAcPos_c.hitFlags;
    hit = 0;

    if (flags & DCC_EGG) {
        this->mDeathState = ENEMY_DEATH_PUNCH;
        KillByAttack(found, 0);
        this->mPrevAngle.y = (this->HorzAngleToCPlayer() + DEG(180));
        hit = 1;
    }
    if (flags & DCC_FIRE) {
        PlayBank3SoundAtPosition(NCS_SE_SCT_SNM_DOWN, &this->mCamSpacePos);
        hit = 1;
        SetState(&sMeltState);
    }
    if (IsPlayer(found)) {
        if (found->mIsVanish != 0) return;
        if (found->mIsMetal == 1) {
            this->mDeathState = ENEMY_DEATH_PUNCH;
            KillByAttack(found, 0);
            this->mPrevAngle.y = (this->HorzAngleToCPlayer() + DEG(180));
            hit = 1;
        }
        if (flags & DCC_MEGA_CHARACTER) {
            Vector3_16 vv;
            vv.x = -FX32_CONST(1.125);
            vv.y = 0;
            vv.z = 0;
            KillByInvincibleChar(vv, *found, 0);
            PlayBank3SoundAtPosition(NCS_SE_SCT_HIT_SMALL, &this->mCamSpacePos);
            hit = 1;
        }
        if ((flags & DCC_PUNCH) && found->param1 == PLAYER_CHAR_WARIO) {
            this->mDeathState = ENEMY_DEATH_PUNCH;
            KillByAttack(found, 0);
            this->mDeathSound = SNOWMAN_DEATH_SOUND_PENDING;
            this->mPrevAngle.y = (this->HorzAngleToCPlayer() + DEG(180));
            hit = 1;
        }
        if (hit == 0) {
            Vector3 hv;
            hv = this->mPos;
            found->Hurt(hv, SNOWMAN_HURT_DAMAGE, FX32_CONST(12), 1, 0, 1);
        }
    }
    if (hit != 1) return;
    ReleaseHeldObjects();
}

/* Distance to the closest player; leaves that player's index behind. */
int daSnowman_c::FindClosestPlayerDist() {
    int min = FX32_CONST(10000);
    int i = 0;
    Vector3 v;
    this->mClosestPlayerIdx = -1;
    if ((int)gNumPlayers > 0) {
        do {
            daPly_c *obj = gPlayers[i];
            if (obj != 0) {
                int dist;
                int *s = &obj->mPos.x; /* one base pointer; see daSnowman_c::RotateTowardPlayer */
                v.x = s[0];
                v.y = s[1];
                v.z = s[2];
                dist = Vec3_Dist(&this->mPos, &v);
                if (i == 0) {
                    min = dist;
                    this->mClosestPlayerIdx = 0;
                } else if (dist < min) {
                    min = dist;
                    this->mClosestPlayerIdx = i;
                }
            }
            i++;
        } while (i < gNumPlayers);
    }
    return min;
}

/* State "melt", execute: shrink and sink, then pay out coins and die. */
int daSnowman_c::StateMeltExecute() {
    Vector3 v;
    if (this->mType != 0 || this->mWithMeshClsn.IsOnGround() != 0) {
        ApproachLinear(this->mScale.x, FX32_CONST(1.4375), SNOWMAN_SQUASH_STEP);
        ApproachLinear(this->mScale.z, FX32_CONST(1.4375), SNOWMAN_SQUASH_STEP);
        ApproachLinear(this->mScale.y, 0, SNOWMAN_SQUASH_STEP);
        ApproachLinear(this->mSinkOffsetY, -FX32_CONST(4), SNOWMAN_SINK_STEP);
        /* Every read of mStateTimer here is ldrh: it is counted down
           through DecIfAbove0_Short, which takes it unsigned. */
        if (this->mStateTimer == 0)
            this->mStateTimer = SNOWMAN_STATE_MELT_EXECUTE_STATE_TIMER_FRAMES;
        if (this->mScale.y < SNOWMAN_SQUASH_STEP) {
            if (this->mCapPhase == CAP_PHASE_CHECK) {
                v.x = this->mPos.x;
                v.y = this->mPos.y;
                v.z = this->mPos.z;
                SpawnCoins(v, this->mExtraCoinCount + 1, FX32_CONST(10), 0);
            }
            ReleaseHeldObjects();
            this->KillAndTrackInDeathTable();
        }
    }
    return 1;
}

/* State "melt", enter. */
int daSnowman_c::StateMeltEnter() {
    this->mInitAngleY = 0;
    this->mTimer = 0;
    this->mStateTimer = 0;
    if (this->mType == 0)
        this->mVertAccel = -FX32_CONST(2);
    if (this->mCapUniqueID != 0) {
        dActor_c *a = dActor_c::FindWithID(this->mCapUniqueID);
        if (a != 0) {
            a->mVertAccel = -FX32_CONST(2);
            int rv = ((unsigned int)RandomIntInternal(&gActorRng.value) >> 8) & SNOWMAN_CAP_SPIN_MASK;
            a->mPrevAngle.x = 0;
            a->mPrevAngle.y = rv << 0xc;
            a->mPrevAngle.z = 0;
            a->mHorzSpeed = FX32_CONST(10);
            a->mSpeed.x = 0;
            a->mSpeed.y = FX32_CONST(20);
            a->mSpeed.z = 0;
            a->mCarryMatrix = 0;
        }
        Sound_PlayBank2_2D(NCS_SE_SYS_SMALL_HAPPY);
        this->mCapUniqueID = 0;
    }
    if (this->mType == SNOWMAN_TYPE_CAP_WEARER)
        dActor_c::Spawn(kSnowmanId, kSpawnWatcher, this->mHomePos, 0, this->mAreaId, -1);
    return 1;
}

/* State "spin and fall", execute. */
int daSnowman_c::StateDeathExecute() {
    Vector3 v;
    /* Source written as (>0 ? sub : add) so mwccarm inversion emits the
       ROM's le/add arm first, then the unconditional sub arm. */
    if (this->mStep > 0)
        this->mInitAngleY -= DEG(2.8125);
    else
        this->mInitAngleY += DEG(2.8125);

    this->mPrevAngle.y += this->mInitAngleY;
    ApproachAngle(&this->mAngle.x, -DEG(56.25), 1, DEG(7.03125), DEG(7.03125));
    this->mTimer++;
    if (this->mTimer > SNOWMAN_STATE_DEATH_EXECUTE_TIMER_FRAMES_LIMIT) {
        if (this->mCapPhase == CAP_PHASE_CHECK) {
            v.x = this->mPos.x;
            v.y = this->mPos.y;
            v.z = this->mPos.z;
            SpawnCoins(v, this->mExtraCoinCount + 1, FX32_CONST(10), 0);
        }
        ReleaseHeldObjects();
        this->KillAndTrackInDeathTable();
    }
    return 1;
}

/* State "spin and fall", enter. */
int daSnowman_c::StateDeathEnter() {
    int id = this->mSnowballID;
    if (id != 0) {
        dActor_c *a = dActor_c::FindWithID(id);
        if (a != 0) {
            a->mVertAccel = -FX32_CONST(2);
            a->mTerminalVelocity = -FX32_CONST(40);
            this->mSnowballID = 0;
        }
    }
    PlayBank3SoundAtPosition(NCS_SE_SCT_SNM_DOWN, &this->mCamSpacePos);
    this->mInitAngleY = 0;
    this->mTimer = 0;
    return 1;
}

/* State "sink", execute. */
int daSnowman_c::StateBurrowExecute() {
    struct Vector3 pos;
    int t;

    pos = this->mHomePos;
    this->mParticleID1 =
        Particle::System::New(this->mParticleID1, kPtclSnowmanSinkA, pos.x, pos.y, pos.z, 0, 0);
    pos.y = pos.y + FX32_CONST(30);
    this->mParticleID2 =
        Particle::System::New(this->mParticleID2, kPtclSnowmanSinkB, pos.x, pos.y, pos.z, 0, 0);

    if (this->mHomePos.y > this->mPos.y) {
        ApproachAngle(&this->mAngle.x, this->mInitAngleY, 1, DEG(22.5), DEG(22.5));
    }
    t = this->mHomePos.y - FX32_CONST(280);
    if (t > this->mPos.y) {
        this->mPos.y = t;
        this->mSpeed.y = 0;
        this->mVertAccel = 0;
        SetState(&sHideUnhideState);
    }
    this->mPrevAngle.y += DEG(45);
    this->mAngle.y = this->mPrevAngle.y;
    return 1;
}

/* State "sink", enter. */
int daSnowman_c::StateBurrowEnter() {
    unsigned int id = this->mSnowballID;
    if (id != 0) {
        dActor_c *a = dActor_c::FindWithID(id);
        if (a != 0) {
            a->mVertAccel = -FX32_CONST(2);
            a->mTerminalVelocity = -FX32_CONST(40);
            this->mSnowballID = 0;
        }
    }
    this->mSpeed.y = FX32_CONST(10);
    this->mVertAccel = -FX32_CONST(4);
    this->mInitAngleY = 0;
    this->mAnmModel.SetAnim((BCA_File *)gSnowmanSleepAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

/* State "throw", execute: lets go on frame 10, aimed at the closest player. */
int daSnowman_c::StateThrowSnowballExecute() {
    Vector3 in, out, v[2];
    dActor_c *target;
    daPly_c *player;

    if (this->mSnowballID != 0) {
        target = dActor_c::FindWithID(this->mSnowballID);
        if (target != 0) {
            target->mPos.x = this->mHandPos.x;
            target->mPos.y = this->mHandPos.y;
            target->mPos.z = this->mHandPos.z;
            if (this->mAnmModel.WillHitFrame(SNOWMAN_THROW_FRAME) != 0) {
                in.x = 0; in.y = 0; in.z = FX32_CONST(30);
                out.x = 0; out.y = 0; out.z = 0;
                v[0].x = 0; v[0].y = 0; v[0].z = 0;
                player = this->ClosestPlayer();
                if (player != 0) {
                    int angle;
                    int *q = &player->mPos.x; /* one base pointer; see daSnowman_c::RotateTowardPlayer */
                    v[1].x = q[0];
                    v[1].y = q[1];
                    v[1].z = q[2];
                    v[0].x = v[1].x - this->mHandPos.x;
                    v[0].y = v[1].y - this->mHandPos.y;
                    v[0].z = v[1].z - this->mHandPos.z;
                    angle = cstd::atan2(v[0].x, v[0].z);
                    Matrix4x3_FromRotationY(&gScratchMtx, angle);
                    Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx,
                                                      (-cstd::atan2(v[0].y, Vec3_HorzLen(&v[0]))));
                    MTX_MultVec43(&in, &gScratchMtx, &out);
                }
                out.y += FX32_CONST(20);
                target->mSpeed.x = out.x;
                target->mSpeed.y = out.y;
                target->mSpeed.z = out.z;
                target->mVertAccel = -FX32_CONST(2);
                this->mSnowballID = 0;
            }
        }
    }
    if (this->mAnmModel.Finished() != 0) {
        SetState(&sRotateState);
    }
    return 1;
}

/* State "throw", enter. */
int daSnowman_c::StateThrowSnowballEnter() {
    this->mAnmModel.SetAnim((BCA_File *)gSnowmanThrowAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    return 1;
}

/* State "make a snowball", execute. */
int daSnowman_c::StateSpawnSnowballExecute() {
    dActor_c *ball = dActor_c::FindWithID(this->mSnowballID);
    if (ball != 0 && ball->mVertAccel == 0) {
        RotateTowardPlayer(1);
        ball->mPos.x = this->mHandPos.x;
        ball->mPos.y = this->mHandPos.y;
        ball->mPos.z = this->mHandPos.z;
    }

    if (this->mStateTimer == 0) {
        SetState(&sThrowSnowballState);
        return 1;
    }

    if (FindClosestPlayerDist() > FX32_CONST(800)) {
        SetState(&sBurrowState);
    }
    return 1;
}

/* State "make a snowball", enter: spawns it in the hand. */
int daSnowman_c::StateSpawnSnowballEnter() {
    dActor_c *a = dActor_c::Spawn(kSnowballId, 0, this->mHandPos, 0, this->mAreaId, -1);
    if (a)
        this->mSnowballID = a->uniqueID;
    this->mStateTimer = SNOWMAN_STATE_SPAWN_SNOWBALL_ENTER_STATE_TIMER_FRAMES;
    this->mStep = 0;
    return 1;
}

/* State "face the player", execute. */
int daSnowman_c::StateRotateExecute() {
    RotateTowardPlayer(0);
    if (this->mStateTimer == 0)
        SetState(&sSpawnSnowballState);
    if (FindClosestPlayerDist() > FX32_CONST(800))
        SetState(&sBurrowState);
    return 1;
}

/* State "face the player", enter. */
int daSnowman_c::StateRotateEnter() {
    this->mAnmModel.SetAnim((BCA_File *)gSnowmanWaitAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    if (this->mType == SNOWMAN_TYPE_CAP_WEARER)
        this->mFlags = SNOWMAN_FLAGS_BASE | ACTOR_FLAG_SPAWN_IF_DEAD | MFLAG_CLIP_RENDER;
    else
        this->mFlags = SNOWMAN_FLAGS_BASE | MFLAG_CLIP_RENDER;
    this->mStateTimer = SNOWMAN_STATE_ROTATE_ENTER_STATE_TIMER_FRAMES;
    return 1;
}

/* State "rise", execute. */
int daSnowman_c::StateRiseFromGroundExecute() {
    if (this->mSpeed.y < 0) {
        if (this->mHomePos.y > this->mPos.y) {
            this->mSpeed.y = 0;
            this->mVertAccel = 0;
            this->mPos.y = this->mHomePos.y;
            SetState(&sRotateState);
        }
    }
    RotateTowardPlayer(0);
    return 1;
}

/* State "rise", enter. */
int daSnowman_c::StateRiseFromGroundEnter() {
    struct Vector3 pos;

    this->mSpeed.y = FX32_CONST(60);
    this->mVertAccel = -FX32_CONST(4);
    PlayBank3SoundAtPosition(NCS_SE_SCT_SNM_APPEAR, &this->mCamSpacePos);
    pos.x = this->mHomePos.x;
    pos.y = this->mHomePos.y;
    pos.z = this->mHomePos.z;
    this->mParticleID1 =
        Particle::System::New(this->mParticleID1, kPtclSnowmanRiseA, pos.x, pos.y, pos.z, 0, 0);
    pos.y = pos.y + FX32_CONST(30);
    this->mParticleID2 =
        Particle::System::New(this->mParticleID2, kPtclSnowmanRiseB, pos.x, pos.y, pos.z, 0, 0);
    return 1;
}

/* State "wait buried", execute: rise when a player comes near. */
int daSnowman_c::StateHideUnhideExecute() {
    if (FindClosestPlayerDist() < FX32_CONST(600))
        SetState(&sRiseFromGroundState);
    return 1;
}

/* State "wait buried", enter. */
int daSnowman_c::StateHideUnhideEnter() {
    int v = this->mType;
    if (v != SNOWMAN_TYPE_CAP_WEARER && v != SNOWMAN_TYPE_WATCHER) {
        this->mFlags = MFLAG_CLIP_BEHAVIOR | MFLAG_CLIP_RENDER;
    } else if (v == SNOWMAN_TYPE_CAP_WEARER) {
        this->mFlags = MFLAG_CLIP_RENDER | ACTOR_FLAG_SPAWN_IF_DEAD;
    }
    this->mAnmModel.SetAnim((BCA_File *)gSnowmanWaitAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

/* State "hop to a node", execute. */
int daSnowman_c::StateHopExecute() {
    struct Vector3 node;
    struct Vector3 diff;
    struct Vector3 scaled;
    int len;

    if (this->mWithMeshClsn.IsOnGround()) {
        PlayBank3SoundAtPosition(NCS_SE_SCT_NOK_WALK, &this->mCamSpacePos);
        SetState(&sSnowmanWalkState);
        this->mAnmModel.SetAnim((BCA_File *)gSnowmanJumpEdAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE,
                                0);
        return 1;
    }

    PathPtr p;
    p.FromID(this->mPathId);
    p.GetNode(node, this->mPathNodeIndex);
    node.y = this->mPos.y;
    Vec3_Sub(&diff, &this->mPos, &node);
    len = VEC_Mag(&diff);
    ApproachAngle(&this->mPrevAngle.y, Vec3_HorzAngle(&this->mPos, &node), 1, DEG(22.5), DEG(7.03125));
    if (len == 0 || len <= this->mHopStep)
        return 1;
    {
        int q = FX_Div(this->mHopStep, len);
        Vec3_MulScalar(&scaled, &diff, q);
        VEC_Subtract(&this->mPos, &scaled, &this->mPos);
    }
    return 1;
}

/* State "hop to a node", enter: nothing to do. */
int daSnowman_c::StateHopEnter() {
    return 1;
}

/* State "walk the path", execute. */
int daSnowman_c::StateWalkExecute() {
    struct Vector3 node;

    if (this->mStateTimer == 0) {
        if (this->mStep == SNOWMAN_WALK_STEP_PRE_JUMP) {
            this->mSpeed.y = FX32_CONST(20);
            this->mVertAccel = -FX32_CONST(4);
            this->mStep = SNOWMAN_WALK_STEP_AIRBORNE;
            PlayBank3SoundAtPosition(NCS_SE_SCT_SNM_JUMP, &this->mCamSpacePos);
        }

        PathPtr p;
        p.FromID(this->mPathId);
        p.GetNode(node, this->mPathNodeIndex);
        ApproachAngle(&this->mPrevAngle.y, Vec3_HorzAngle(&this->mPos, &node), 1, DEG(22.5), DEG(7.03125));

        if (AngleDiff(this->mPrevAngle.y, Vec3_HorzAngle(&this->mPos, &node)) < DEG(1.40625) &&
            this->mWithMeshClsn.IsOnGround()) {
            int st = this->mStep;
            if (st != 0) {
                if (st == SNOWMAN_WALK_STEP_PRE_JUMP)
                    PlayBank3SoundAtPosition(NCS_SE_SCT_NOK_WALK, &this->mCamSpacePos);
                this->mStep++;
                if (this->mStep < SNOWMAN_WALK_NUM_STEPS)
                    return 1;
            }
            this->mStep = 0;
            this->mSpeed.y = FX32_CONST(58);
            this->mVertAccel = -FX32_CONST(4);
            this->mAnmModel.SetAnim((BCA_File *)gSnowmanJumpStAnimationFile.filePtr, ANIM_PLAY_ONCE,
                                    FX32_ONE, 0);
            PlayBank3SoundAtPosition(NCS_SE_SCT_SNM_JUMP, &this->mCamSpacePos);
            SetState(&sHopState);
        }
    }
    return 1;
}

/* State "walk the path", enter: step onto the next node when close enough. */
int daSnowman_c::StateWalkEnter() {
    struct Vector3 node;
    struct Vector3 diff;
    int len;

    PathPtr pp;
    pp.FromID(this->mPathId);
    pp.GetNode(node, this->mPathNodeIndex);
    node.y = this->mPos.y;
    Vec3_Sub(&diff, &this->mPos, &node);
    len = VEC_Mag(&diff);
    this->mHopStep = FX32_CONST(10);
    this->mStep = 0;
    if (len == 0 || len <= this->mHopStep) {
        this->mPos.x = node.x;
        this->mPos.y = node.y;
        this->mPos.z = node.z;
        this->mPathNodeIndex++;
        if (this->mPathNodeIndex >= this->mPathNodeCount)
            this->mPathNodeIndex = 0;
        this->mStep = 1;
    }
    this->mStateTimer = SNOWMAN_STATE_WALK_ENTER_STATE_TIMER_FRAMES;
    this->mAnmModel.SetAnim((BCA_File *)gSnowmanWaitAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    return 1;
}

/* Enters a state: records it, then runs its enter handler if it has one. */
int daSnowman_c::SetState(State *state) {
    this->mState = state;
    if (this->mState->enter == 0)
        return 1;
    return (this->*this->mState->enter)();
}

/* Poses the model, then carries the cap on bone 5 and the snowball on
   bone 3, and drops the shadow while standing on the path. */
void daSnowman_c::UpdateModelMatrices() {
    Vector3 src, dst;
    int t;
    dActor_c *actor;

    this->mAnmModel.UpdateVerts();

    src.x = this->mPos.x;
    t = this->mPos.y;
    src.y = t;
    src.z = this->mPos.z;
    src.y = t + this->mSinkOffsetY;
    Vec3_Asr(&dst, &src, SNOWMAN_POS_SHIFT);
    Matrix4x3_FromTranslation(&gScratchMtx, dst.x, dst.y, dst.z);

    Matrix4x3_ApplyInPlaceToRotationXYZExt(&gScratchMtx, this->mAngle.x, this->mAngle.y,
                                           this->mAngle.z);
    this->mAnmModel.mat4x3 = gScratchMtx;

    if (this->mCapUniqueID != 0) {
        this->mCapPos.x = 0;
        this->mCapPos.y = 0;
        this->mCapPos.z = 0;
        actor = dActor_c::FindWithID(this->mCapUniqueID);
        if (actor != 0) {
            MTX_Concat43(&this->mAnmModel.data.transforms[SNOWMAN_NUM_CAP_BONE], &this->mAnmModel.mat4x3,
                         &this->mCapMatrix);

            this->mCapPos.x = gScratchMtx.t.x;
            this->mCapPos.y = gScratchMtx.t.y;
            this->mCapPos.z = gScratchMtx.t.z;
            this->mCapPos.x <<= 3;
            this->mCapPos.y <<= 3;
            this->mCapPos.z <<= 3;
            actor->mPos.x = this->mCapPos.x;
            actor->mPos.y = this->mCapPos.y;
            actor->mPos.z = this->mCapPos.z;

            Matrix4x3_FromTranslation(&gScratchMtx, 0, FX32_CONST(4), 0);
            Matrix4x3_ApplyInPlaceToRotationXYZExt(&gScratchMtx, 0, DEG(45), 0);
            MTX_Concat43(&gScratchMtx, &this->mCapMatrix, &this->mCapMatrix);
            actor->mCarryMatrix = &this->mCapMatrix;
        }
    }

    this->mHandPos.x = 0;
    this->mHandPos.y = 0;
    this->mHandPos.z = 0;
    gScratchMtx = this->mAnmModel.mat4x3;
    MTX_Concat43(&this->mAnmModel.data.transforms[3], &gScratchMtx, &gScratchMtx);
    Matrix4x3_ApplyInPlaceToTranslation(&gScratchMtx, FX32_CONST(12), -FX32_CONST(1), 0);

    this->mHandPos.x = gScratchMtx.t.x;
    this->mHandPos.y = gScratchMtx.t.y;
    this->mHandPos.z = gScratchMtx.t.z;
    this->mHandPos.x <<= 3;
    this->mHandPos.y <<= 3;
    this->mHandPos.z <<= 3;

    if (this->mType != 0)
        return;

    Matrix4x3_FromTranslation(&gScratchMtx, this->mPos.x >> 3, (this->mPos.y - FX32_CONST(14)) >> 3,
                              this->mPos.z >> 3);
    this->mShadowMatrix = gScratchMtx;
    DropShadowRadHeight(this->mShadowModel, this->mShadowMatrix, FX32_CONST(120), FX32_CONST(200), SNOWMAN_SHADOW_ALPHA);
}

int daSnowman_c::CleanupResources()
{
    gSnowBallModelFile.Release();
    gSnowmanModelModelFile.Release();
    gSnowmanWaitAnimationFile.Release();
    gSnowmanThrowAnimationFile.Release();
    gSnowmanSleepAnimationFile.Release();
    gSnowmanJumpStAnimationFile.Release();
    gSnowmanJumpEdAnimationFile.Release();
    return 1;
}

void daSnowman_c::OnPendingDestroy()
{
}

int daSnowman_c::Render()
{
    int s = mType;
    if (s == SNOWMAN_TYPE_WATCHER) return 1;
    if (s == SNOWMAN_TYPE_CAP_WEARER) {
        if (mCapUniqueID)
            mAnmModel.HideMaterial(0, SNOWMAN_CAP_MATERIAL);
        else
            mAnmModel.ShowMaterial(0, SNOWMAN_CAP_MATERIAL);
    }
    mAnmModel.dExtSimpleModel_c::Render(&mScale);
    return 1;
}

int daSnowman_c::Behavior()
{
    daPly_c *p;
    dActor_c *cap;
    if (mType == SNOWMAN_TYPE_WATCHER) {
        switch (mCapPhase) {
        case CAP_PHASE_CHECK:
            if (SaveData::HasPlayerLostCap()) mCapPhase = CAP_PHASE_CAP_LOST;
            else mCapPhase = CAP_PHASE_WAIT_LOSS;
            break;
        case CAP_PHASE_CAP_LOST:
            if (!SaveData::HasPlayerLostCap()) mCapPhase = CAP_PHASE_WAIT_LOSS;
            break;
        case CAP_PHASE_WAIT_LOSS:
            if (SaveData::HasPlayerLostCap()) mType = SNOWMAN_TYPE_CAP_WEARER;
            break;
        }
        return 1;
    }
    if (UpdateKillByInvincibleChar(mWithMeshClsn, mAnmModel, SNOWMAN_KILL_MODE))
        return 1;
    if (mDeathState != ENEMY_DEATH_NONE) {
        if (UpdateDeath(mWithMeshClsn) && mType == SNOWMAN_TYPE_CAP_WEARER) {
            dActor_c::Spawn(kSnowmanId, kSpawnWatcher, mHomePos, 0, mAreaId, -1);
            mType = 0;
        }
        if (mDeathState == ENEMY_DEATH_NONE && mDeathSound != 0) {
            PlayBank3SoundAtPosition(NCS_SE_SCT_DISAPPEAR, &mCamSpacePos);
            mDeathSound = 0;
        }
        UpdateModelMatrices();
        return 1;
    }
    if (mType == SNOWMAN_TYPE_CAP_WEARER
        && mState != &sDeathState
        && mState != &sMeltState
        && SaveData::HasPlayerLostCap()
        && mCapUniqueID == 0) {

        p = ClosestPlayer();
        if (p != 0) {
            int param = SNOWMAN_CAP_SPAWN_FALL;
            param = param | (p->mCharacter << 8);
            cap = dActor_c::Spawn(kMarioCapId, param, mPos, 0, mAreaId, -1);
            if (cap != 0) {
                cap->SetRanges(FX32_CONST(100), FX32_CONST(200), FX32_CONST(4096), FX32_CONST(4096));
                mCapUniqueID = cap->uniqueID;
            }
        }

    }
    mAngle.x = mPrevAngle.x;
    mAngle.y = mPrevAngle.y;
    mAngle.z = mPrevAngle.z;
    DecIfAbove0_Short(&mStateTimer);
    if (mState->execute != 0)
        (this->*mState->execute)();
    UpdatePos(&mdCcAcPos_c);
    if (mType == 0)
        UpdateWMClsn(mWithMeshClsn, 0);
    UpdateModelMatrices();
    if (mState != &sHideUnhideState
        && mState != &sBurrowState
        && mState != &sDeathState
        && mState != &sMeltState)
        CheckAttacks();
    mdCcAcPos_c.Clear();
    {
        p = ClosestPlayer();
        if (p != 0 && p->mIsVanish == 0)
            mdCcAcPos_c.Update();
    }
    mAnmModel.speed = FX32_ONE;
    mAnmModel.Advance();
    return 1;
}

int daSnowman_c::InitResources()
{
    Vector3 v;

    mAnmModel.SetFile(dExtSimpleModel_c::LoadFile(gSnowmanModelModelFile), 1, -1);
    dExtSimpleModel_c::LoadFile(gSnowBallModelFile);
    mShadowModel.InitCylinder();
    dExtFrameCtrl_c::LoadFile(gSnowmanWaitAnimationFile);
    dExtFrameCtrl_c::LoadFile(gSnowmanThrowAnimationFile);
    dExtFrameCtrl_c::LoadFile(gSnowmanSleepAnimationFile);
    dExtFrameCtrl_c::LoadFile(gSnowmanJumpStAnimationFile);
    dExtFrameCtrl_c::LoadFile(gSnowmanJumpEdAnimationFile);

    mPathId = param1 & SNOWMAN_PATH_ID_PARAM_MASK;
    mType = ((s32)param1 & SNOWMAN_PARAM_KIND_MASK) >> 8;
    if (mPathId == SNOWMAN_NO_VALUE)
        mPathId = 0;
    if (mType == SNOWMAN_NO_VALUE)
        mType = 0;

    mHomePos.x = mPos.x;
    mHomePos.y = mPos.y;
    mHomePos.z = mPos.z;

    if (GetBitInDeathTable() != 0) {
        if (mType == SNOWMAN_TYPE_CAP_WEARER) {
            if (SaveData::HasPlayerLostCap() != 0) {
                dActor_c::Spawn(kSnowmanId, kSpawnCapWearer, mHomePos, 0, mAreaId, -1);
            } else {
                dActor_c::Spawn(kSnowmanId, kSpawnWatcher, mHomePos, 0, mAreaId, -1);
            }
        }
        if (mType != SNOWMAN_TYPE_WATCHER)
            return 0;
    }

    mSnowballID = 0;
    mCapUniqueID = 0;

    if (mType == 0) {
        PathPtr pp;
        pp.FromID(mPathId);
        mPathNodeCount = pp.NumNodes();
    }

    mScale.x = FX32_ONE;
    mScale.y = FX32_ONE;
    mScale.z = FX32_ONE;
    mTerminalVelocity = -FX32_CONST(200);

    v.x = sCylinderOffset.x;
    v.y = sCylinderOffset.y;
    v.z = sCylinderOffset.z;
    mdCcAcPos_c.Init(this, v, FX32_CONST(60), FX32_CONST(150), DCC_CHAR_PROJECTILE | DCC_ENEMY, DCC_MEGA_CHARACTER | DCC_PUNCH | DCC_EGG | DCC_FIRE);

    mAngle.y = mPrevAngle.y;
    mInitAngleY = mAngle.y;
    mWithMeshClsn.Init(this, FX32_CONST(20), FX32_CONST(15), 0, 0);

    mCoinType = ENEMY_COIN_PLAIN;
    mExtraCoinCount = SNOWMAN_EXTRA_COIN_COUNT;

    if (mType == 0) {
        PathPtr pp;
        pp.FromID(mPathId);
        pp.GetNode(mPos, mPathNodeIndex);
        mPathNodeIndex = 1;
        mVertAccel = -FX32_CONST(2);
        mFlags = SNOWMAN_FLAGS_BASE;
        SetState(&sSnowmanWalkState);
    } else {
        mPos.y -= FX32_CONST(280);
        SetState(&sHideUnhideState);
        if (mType == SNOWMAN_TYPE_WATCHER) {
            mCoinType = ENEMY_COIN_NONE;
            mExtraCoinCount = 0;
            mFlags = MFLAG_CLIP_RENDER;
        }
        if (mType == SNOWMAN_TYPE_CAP_WEARER)
            mFlags = MFLAG_CLIP_RENDER | ACTOR_FLAG_SPAWN_IF_DEAD;
        else
            mFlags = MFLAG_CLIP_BEHAVIOR | MFLAG_CLIP_RENDER;
    }

    return 1;
}

/* Slot 29. Callers add this to the actor's Y before the egg-aim particles. */
s32 daSnowman_c::OnAimedAtWithEgg() {
    return FX32_CONST(152);
}

daSnowman_c *daSnowman_c_classInit() {
    return new daSnowman_c();
}

/* Formerly the handwritten __sinit_ov081_02128154. Definition order is
 * the retail initializer's construction order. */
ModelFile gSnowBallModelFile(ASSET_SNOW_BALL_BMD);
ModelFile gSnowmanModelModelFile(ASSET_SNOWMAN_MODEL_BMD);
AnimFile gSnowmanWaitAnimationFile(ASSET_SNOWMAN_WAIT_BCA);
AnimFile gSnowmanThrowAnimationFile(ASSET_SNOWMAN_THROW_BCA);
AnimFile gSnowmanSleepAnimationFile(ASSET_SNOWMAN_SLEEP_BCA);
AnimFile gSnowmanJumpStAnimationFile(ASSET_SNOWMAN_JUMP_ST_BCA);
AnimFile gSnowmanJumpEdAnimationFile(ASSET_SNOWMAN_JUMP_ED_BCA);

daSnowman_c::State sSnowmanWalkState(&daSnowman_c::StateWalkEnter,
                                       &daSnowman_c::StateWalkExecute);
daSnowman_c::State sHopState(&daSnowman_c::StateHopEnter, &daSnowman_c::StateHopExecute);
daSnowman_c::State sHideUnhideState(&daSnowman_c::StateHideUnhideEnter,
                                       &daSnowman_c::StateHideUnhideExecute);
daSnowman_c::State sRiseFromGroundState(&daSnowman_c::StateRiseFromGroundEnter,
                                       &daSnowman_c::StateRiseFromGroundExecute);
daSnowman_c::State sRotateState(&daSnowman_c::StateRotateEnter,
                                       &daSnowman_c::StateRotateExecute);
daSnowman_c::State sSpawnSnowballState(&daSnowman_c::StateSpawnSnowballEnter,
                                       &daSnowman_c::StateSpawnSnowballExecute);
daSnowman_c::State sThrowSnowballState(&daSnowman_c::StateThrowSnowballEnter,
                                       &daSnowman_c::StateThrowSnowballExecute);
daSnowman_c::State sBurrowState(&daSnowman_c::StateBurrowEnter,
                                       &daSnowman_c::StateBurrowExecute);
daSnowman_c::State sDeathState(&daSnowman_c::StateDeathEnter,
                                       &daSnowman_c::StateDeathExecute);
daSnowman_c::State sMeltState(&daSnowman_c::StateMeltEnter,
                                       &daSnowman_c::StateMeltExecute);

SnowmanCylinderOffset sCylinderOffset = {0, 0x1e000, 0};
daSnowmanTurnRate sTurnParams[2] = {{1, 0x1000, 0x1000}, {1, 0x1000, 0x1000}};
