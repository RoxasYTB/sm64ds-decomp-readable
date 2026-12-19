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

#include "game/game_common.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "game/actors/enemy/mr_blizzard.h"
#include "engine/file/shared_file_ref.h"
#include "engine/path/path_cursor.h"
#include "engine/save/save_file.h"
#include "game/player/player_actor.h"
#include "audio/sound_player.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/course_random.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"
#include "game/actor/enemy_defeat_ids.h"

#define SNOWMAN_SQUASH_STEP 0x50

#define SNOWMAN_FLAGS_BASE 0x10000000

#define SNOWMAN_HURT_DAMAGE 2
#define SNOWMAN_EXTRA_COIN_COUNT 2

#define SNOWMAN_ROTATE_TOWARD_PLAYER_TIMER_FRAMES_LIMIT 40
#define SNOWMAN_STATE_MELT_EXECUTE_STATE_TIMER_FRAMES 20
#define SNOWMAN_STATE_DEATH_EXECUTE_TIMER_FRAMES_LIMIT 40
#define SNOWMAN_STATE_SPAWN_SNOWBALL_ENTER_STATE_TIMER_FRAMES 100
#define SNOWMAN_STATE_ROTATE_ENTER_STATE_TIMER_FRAMES 20
#define SNOWMAN_STATE_WALK_ENTER_STATE_TIMER_FRAMES 10

#define SNOWMAN_PATH_ID_PARAM_MASK 0xff

#define SNOWMAN_POS_SHIFT 3

#define SNOWMAN_SHADOW_ALPHA 15
#define SNOWMAN_CAP_SPIN_MASK 0xf
#define SNOWMAN_DEATH_SOUND_PENDING 2
#define SNOWMAN_SINK_STEP 0x199
#define SNOWMAN_THROW_FRAME 10
#define SNOWMAN_WALK_STEP_PRE_JUMP 1
#define SNOWMAN_WALK_STEP_AIRBORNE 2
#define SNOWMAN_WALK_NUM_STEPS 0xb
#define SNOWMAN_NUM_CAP_BONE 5
#define SNOWMAN_CAP_MATERIAL 2
#define SNOWMAN_KILL_MODE 3
#define SNOWMAN_CAP_SPAWN_FALL 0xc
#define SNOWMAN_PARAM_KIND_MASK 0xff00
#define SNOWMAN_NO_VALUE 0xff

#define MFLAG_CLIP_BEHAVIOR 0x1
#define MFLAG_CLIP_RENDER 0x2

#define SNOWMAN_TYPE_CAP_WEARER 2
#define SNOWMAN_TYPE_WATCHER 3

#define CAP_PHASE_CHECK 0
#define CAP_PHASE_CAP_LOST 1
#define CAP_PHASE_WAIT_LOSS 2

namespace cstd {
s16 atan2(s32, s32);
}

enum {
    kPlayerId = 0xbf,
    kSnowmanId = 0xdf,
    kSnowballId = 0xe0,
    kMarioCapId = 0x10d
};

enum {
    kSpawnCapWearer = 0x200,
    kSpawnWatcher = 0x300
};

struct daSnowmanTurnRate {
    s16 divisor;
    s16 band;
    s16 maxStep;
};
extern daSnowmanTurnRate sTurnParams[2];
extern "C" int AngleDiff(int a, int b);
void PlayBank3SoundAtPosition(unsigned int a, const Vector3 *p);

struct SnowmanCylinderOffset {
    fx32 x, y, z;
};
extern SnowmanCylinderOffset sCylinderOffset;
extern unsigned char gNumPlayers;
extern daPly_c *gPlayers[];
extern union Matrix4x3 gScratchMtx;

typedef char daSnowman_State_size_must_be_0x10[sizeof(daSnowman_c::State) == 0x10 ? 1 : -1];

extern ModelFile gSnowBallModelFile;
extern ModelFile gSnowmanModelModelFile;
extern AnimFile gSnowmanWaitAnimationFile;
extern AnimFile gSnowmanThrowAnimationFile;
extern AnimFile gSnowmanSleepAnimationFile;
extern AnimFile gSnowmanJumpStAnimationFile;
extern AnimFile gSnowmanJumpEdAnimationFile;

extern daSnowman_c::State sRotateState;
extern daSnowman_c::State sMeltState;
extern daSnowman_c::State sSpawnSnowballState;
extern daSnowman_c::State sThrowSnowballState;
extern daSnowman_c::State sSnowmanWalkState;
extern daSnowman_c::State sBurrowState;
extern daSnowman_c::State sHopState;
extern daSnowman_c::State sHideUnhideState;
extern daSnowman_c::State sDeathState;
extern daSnowman_c::State sRiseFromGroundState;

static inline int IsPlayer(dActor_c *a) {
    return a->actorID == kPlayerId;
}

daSnowman_c::~daSnowman_c()
{
}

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

void daSnowman_c::RotateTowardPlayer(int idx) {
    daPly_c *player;
    struct Vector3 v;
    short ang;
    int lim;

    player = this->ClosestNonVanishPlayer();
    if (player == 0)
        return;

    {
        int *pp = &player->mPos.x;
        int py = pp[1];
        int pz = pp[2];
        v.x = pp[0];
        v.y = py;
        v.z = pz;
    }
    ang = Vec3_HorzAngle(&this->mPos, &v);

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
                int *s = &obj->mPos.x;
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

int daSnowman_c::StateMeltExecute() {
    Vector3 v;
    if (this->mType != 0 || this->mWithMeshClsn.IsOnGround() != 0) {
        ApproachLinear(this->mScale.x, FX32_CONST(1.4375), SNOWMAN_SQUASH_STEP);
        ApproachLinear(this->mScale.z, FX32_CONST(1.4375), SNOWMAN_SQUASH_STEP);
        ApproachLinear(this->mScale.y, 0, SNOWMAN_SQUASH_STEP);
        ApproachLinear(this->mSinkOffsetY, -FX32_CONST(4), SNOWMAN_SINK_STEP);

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

int daSnowman_c::StateDeathExecute() {
    Vector3 v;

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
                    int *q = &player->mPos.x;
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

int daSnowman_c::StateThrowSnowballEnter() {
    this->mAnmModel.SetAnim((BCA_File *)gSnowmanThrowAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    return 1;
}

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

int daSnowman_c::StateSpawnSnowballEnter() {
    dActor_c *a = dActor_c::Spawn(kSnowballId, 0, this->mHandPos, 0, this->mAreaId, -1);
    if (a)
        this->mSnowballID = a->uniqueID;
    this->mStateTimer = SNOWMAN_STATE_SPAWN_SNOWBALL_ENTER_STATE_TIMER_FRAMES;
    this->mStep = 0;
    return 1;
}

int daSnowman_c::StateRotateExecute() {
    RotateTowardPlayer(0);
    if (this->mStateTimer == 0)
        SetState(&sSpawnSnowballState);
    if (FindClosestPlayerDist() > FX32_CONST(800))
        SetState(&sBurrowState);
    return 1;
}

int daSnowman_c::StateRotateEnter() {
    this->mAnmModel.SetAnim((BCA_File *)gSnowmanWaitAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    if (this->mType == SNOWMAN_TYPE_CAP_WEARER)
        this->mFlags = SNOWMAN_FLAGS_BASE | ACTOR_FLAG_SPAWN_IF_DEAD | MFLAG_CLIP_RENDER;
    else
        this->mFlags = SNOWMAN_FLAGS_BASE | MFLAG_CLIP_RENDER;
    this->mStateTimer = SNOWMAN_STATE_ROTATE_ENTER_STATE_TIMER_FRAMES;
    return 1;
}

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

int daSnowman_c::StateHideUnhideExecute() {
    if (FindClosestPlayerDist() < FX32_CONST(600))
        SetState(&sRiseFromGroundState);
    return 1;
}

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

int daSnowman_c::StateHopEnter() {
    return 1;
}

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

int daSnowman_c::SetState(State *state) {
    this->mState = state;
    if (this->mState->enter == 0)
        return 1;
    return (this->*this->mState->enter)();
}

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

s32 daSnowman_c::OnAimedAtWithEgg() {
    return FX32_CONST(152);
}

daSnowman_c *daSnowman_c_classInit() {
    return new daSnowman_c();
}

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
