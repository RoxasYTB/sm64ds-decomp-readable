enum daKrb_c_AssetId {
    ASSET_KURIBO_MODEL_BMD = 0x0386,
    ASSET_KURIBO_RECOVER_BCA = 0x0387,
    ASSET_KURIBO_ROLLING_BCA = 0x0388,
    ASSET_KURIBO_RUN_BCA = 0x0389,
    ASSET_KURIBO_STRETCH_BCA = 0x038a,
    ASSET_KURIBO_UNBALANCE_BCA = 0x038b,
    ASSET_KURIBO_WAIT_BCA = 0x038c,
    ASSET_KURIBO_WALK_BCA = 0x038d,
    ASSET_KURIBO_LOW_MODEL_BMD = 0x038e
};

#pragma defer_codegen off

#include "game/actors/enemy/goomba.h"
#include "nitro/fx/fx_types.h"
#include "game/actor/spawn_params.h"
#include "game/game_common.h"
#include "engine/collision/terrain_query_ground.h"
#include "base_types.h"
#include "engine/collision/terrain_query_actor.h"
#include "game/game_decls.h"
#include "engine/file/shared_file_ref.h"
#include "game/actor/capturable_enemy_decls.h"
#include "engine/math/course_random.h"
#include "engine/model/model_material_anim.h"
#include "game/player/player_actor.h"
#include "game/actors/boss/goomboss.h"
#include "game/actors/item/star_marker.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_coprocessor.h"
#include "nitro/fx/fx_trigonometry.h"
#include "game/actors/item/power_star.h"
#include "game/stage/area_ids.h"

#define KRB_NO_CAP 6
#define KRB_CAP_ID_MASK 0xf
#define KRB_STAR_PARAM_MARKER 0x50
#define KRB_SILVER_STAR_PARAM 0x10
#define KRB_STAR_PARAM_VS 0x30
#define KRB_SAND_SOUND_TYPE 8
#define KRB_SPIT_TURN_FRAME 5
#define KRB_EAT_STATE_SWALLOWING 3
#define KRB_DIVE_SPEED_BOOST 0x20
#define KRB_BOUNCE_STEP 0x500
#define KRB_BOUNCE_REBOUND_PERCENT 80
#define KRB_PERCENT 100
#define KRB_LATER_BOUNCES 2
#define KRB_WANDER_RAND_MASK 3
#define KRB_MINION_TURN_DIV 4
#define KRB_MINION_SPEED_DIV 4
#define KRB_KING_STATE_PLAYER_BEHIND 4
#define KRB_KILL_MODE 3
#define KRB_KILL_RELEASES_CAP 2
#define KRB_CLIFF_ANGLE_LIMIT 0x1f49
#define KRB_WMCLSN_NORMAL 2
#define KRB_WMCLSN_FAST 3

#define KRB_NO_FLOOR_Y 0x80000000
#define KRB_DIST_NONE 0x7fffffff

#define KRB_FLAGS_BASE 0x10000000

#define KRB_NUM_KURIBO_ANIMATION_FILES 7

#define KRB_ENTER_TUMBLE_BOUNCE_COUNTDOWN_FRAMES 60
#define KRB_ACT_TUMBLE_BOUNCE_COUNTDOWN_FRAMES_LIMIT 60
#define KRB_ACT_TUMBLE_BOUNCE_COUNTDOWN_FRAMES 30
#define KRB_UPDATE_WALK_UNSTICK_TIMER_FRAMES_LIMIT 0
#define KRB_UPDATE_WALK_STUCK_TIMER_FRAMES_LIMIT 30
#define KRB_UPDATE_MINION_WALK_FREE_ROAM_TIMER_FRAMES 30
#define KRB_BEHAVIOR_UNSTICK_TIMER_FRAMES 90
#define KRB_BEHAVIOR_UNSTICK_TIMER_FRAMES_LIMIT 0

#define KRB_PARAM1_PARAM_MASK 0xff0f
#define KRB_REWARD_TYPE_PARAM_SHIFT 4
#define KRB_REWARD_TYPE_PARAM_MASK 0xf
#define KRB_HAD_BANK1_CAP_PARAM_SHIFT 8
#define KRB_HAD_BANK1_CAP_PARAM_MASK 0xf
#define KRB_STAR_ID_PARAM_SHIFT 0xc
#define KRB_STAR_ID_PARAM_MASK 0xf
#define KRB_PARAM1_2_PARAM_MASK 0xf0ff

#define KRB_VULN_FLAGS (DCC_GROUND_POUND | DCC_PUNCH | DCC_KICK | DCC_BREAKDANCE | DCC_SLIDE_KICK | DCC_DIVE | DCC_EGG | DCC_EXPLOSION | DCC_YOSHI_TONGUE | DCC_FIRE | DCC_ENEMY | DCC_PLAYER_INTERACT | 0x20800)

#define KRB_SHADOW_ALPHA 15

#define KRB_STUCK_GRACE_FRAMES 10
#define KRB_CHASE_RADIUS_MAX FX32_CONST(500)
#define KRB_CHASE_RADIUS_SHRINK_PER_FRAME 20
#define KRB_SHADOW_RADIUS 0x50
#define KRB_CLSN_UNITS_PER_SCALE 0x3c
#define KRB_MOUTH_OFFSET 10
#define KRB_WALK_HORZ_ACCEL 0x500
#define KRB_TURN_STEP_SLOW DEG(2.8125)
#define KRB_TURN_STEP_HOME DEG(5.625)
#define KRB_TURN_STEP_UNSTICK DEG(8.4375)
#define KRB_TURN_STEP_RUN DEG(11.25)
#define KRB_LOST_TARGET_HOLD_FRAMES 25
#define KRB_WANDER_HOLD_FRAMES 100
#define KRB_WANDER_REROLL_MIN_FRAMES 30
#define KRB_STUCK_PAYOUT_FRAMES 300

#define MFLAG_CLIP_RENDER 0x2
#define MFLAG_OFF_SCREEN 0x8
#define MFLAG_YOSHI_MOUTH_B 0x40000

#define KRB_NO_TARGET_DIST 0x61a8000

typedef struct {
    unsigned char b0 : 1;
    unsigned char flag : 1;
} Flags;

typedef void (daKrb_c::*StateHandler)();

enum {
    ACTOR_SILVER_STAR = 179,
    ACTOR_STARBASE = 180,
    ACTOR_PLAYER = 191,
    ACTOR_KURIKING = 198,
    ACTOR_KURIBO = 200,
    ACTOR_KURIBO_S = 201,
    ACTOR_KURIBO_L = 202
};

enum {
    HIT_MEGA = 0x10,
    HIT_SPIN_OR_POUND = 0x20,
    HIT_PUNCH = 0x40,
    HIT_KICK = 0x80,
    HIT_BREAKDANCE = 0x100,
    HIT_SLIDE_KICK = 0x200,
    HIT_DIVE = 0x400,
    HIT_EGG = 0x2000,
    HIT_EXPLOSION = 0x4000,
    HIT_YOSHI_TONGUE = 0x8000,
    HIT_UNLISTED_20000 = 0x20000,
    HIT_FIRE = 0x40000,
    HIT_PLAYER = 0x400000
};

enum {
    SND_FOOTSTEP = 0xd0,
    SND_STOMPED = 0xe0,
    SND_DEATH_SMALL = 0x110,
    SND_DEATH_NORMAL = 0xd6,
    SND_DEATH_LARGE = 0x111,
    SND_HOP = 0x118,
    SND_TUMBLE_BOUNCE_FIRST = 0x13a,
    SND_TUMBLE_BOUNCE_LATER = 0x13b
};

extern AnimFile gKuriboUnbalanceAnimationFile;
extern AnimFile gKuriboWaitAnimationFile;
extern AnimFile gKuriboStretchAnimationFile;
extern AnimFile gKuriboRecoverAnimationFile;
extern AnimFile gKuriboRollingAnimationFile;
extern AnimFile gKuriboWalkAnimationFile;
extern AnimFile gKuriboRunAnimationFile;
extern ModelFile gKuriboModelModelFile;
extern ModelFile gKuriboLowModelModelFile;
extern StateHandler sKrbStates[];
extern "C" int CLPS_IsToxic(int *p);
void PlayBank3SoundAtPosition(unsigned int id, const Vector3 *pos);
int SurfaceInfo_TestFlag0x20(int *p);
extern u8 gNumVsStarsCollected;
extern u8 *gVsStarSpawnOrder;
extern const u8 sHurtDamageByType[4];
extern const int sHitHeightByType[4];
extern const int sDeathSoundByType[4];
extern const int sWalkSpeedByType[4];
extern const int sGravityByType[4];
extern const int sJumpSpeedByType[4];
extern const int sScaleByType[4];
extern const int sRunSpeedByType[4];
extern BMA_File sKuriboEatenMaterialAnimation;
extern BMA_File sKuriboTumbleMaterialAnimation;
extern "C" int ApproachAsymptoticMinStep(int *v, int target, int a, int b, int c);
extern s8 gCurrentSublevel;
void LoadSilverStarAndNumber(void);
extern SharedFilePtr *const sKuriboAnimationFiles[7];

daKrb_c::~daKrb_c() {}

static inline int IsActorID(dActor_c *actor, int id) {
    return actor->actorID == id;
}

static inline int IsOffScreen(dActor_c *actor) {
    return (actor->mFlags & MFLAG_OFF_SCREEN) != 0;
}

static inline int IsInYoshiMouth(dActor_c *actor) {
    return (actor->mFlags & MFLAG_YOSHI_MOUTH_B) != 0;
}

inline s32 *chaseRadius(daKrb_c *goomba)
{
    return &goomba->mChaseRadius;
}

void daKrb_c::UpdateChaseRadius() {
    daKrb_c *self2;
    int state;
    if (mUnstickTimer != 0) {
        state = mState;
        if (state == daKrb_c::STATE_ATTACKED_MARIO) {
            mUnstickTimer = 0;
        } else {
            mUnstickTimer--;
        }
        return;
    }
    if ((self2 = this)->mCapId < KRB_NO_CAP) {
        *chaseRadius(self2) = FX32_CONST(500);
        return;
    }
    unsigned short stuck = mStuckTimer;
    if (stuck > KRB_STUCK_GRACE_FRAMES)
    {
        *chaseRadius(self2) = KRB_CHASE_RADIUS_MAX - (((stuck - KRB_STUCK_GRACE_FRAMES) * KRB_CHASE_RADIUS_SHRINK_PER_FRAME) << 12);
        if ((*chaseRadius(self2)) < FX32_CONST(10))
        {
            *chaseRadius(self2) = FX32_CONST(10);
        }
        return;
    }
    *chaseRadius(self2) = FX32_CONST(500);
}

void daKrb_c::EnterTumble(dActor_c *actor) {
    mBounceCountdown = KRB_ENTER_TUMBLE_BOUNCE_COUNTDOWN_FRAMES;
    mSpeed.y = FX_Div(FX32_CONST(13) - mVertAccel, mFloorNormal.y);
    mHorzSpeed = Vec3_HorzLen(&mSpeed) * -1;
    if (actor != 0)
        mPrevAngle.y = Vec3_HorzAngle(&mPos, &actor->mPos);
    mAnmModel.SetAnim((BCA_File *)gKuriboUnbalanceAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mState = daKrb_c::STATE_TUMBLE;
    mEatenByYoshi = 0;
    mWithMeshClsn.SetLimMovFlag();
    mWithMeshClsn.ResetSphereQuery();
    mWithMeshClsn.ClearJustHitGroundFlag();
    mWithMeshClsn.ClearGroundFlag();
    PlayBank3SoundAtPosition(SND_TUMBLE_BOUNCE_FIRST, &mCamSpacePos);
    mBounceCount = 0;
}

void daKrb_c::CheckHazardBelow() {
    if (mWithMeshClsn.IsOnGround() != 0)
        return;
    {
        Vector3 pos;
        {
            int vx = mPos.x;
            int vz = mPos.z;
            int vy = mPos.y + FX32_CONST(400);
            pos.x = vx;
            pos.y = vy;
            pos.z = vz;
        }
        dBgCh_Gnd rg;
        rg.StartDetectingWater();
        rg.StartDetectingToxic();
        rg.StopDetectingOrdinary();
        rg.SetObjAndPos(pos, this);
        if (rg.DetectClsn() != 0) {
            if (CLPS_IsToxic((int *)&rg.surface) != 0) {
                if (rg.clsnY != KRB_NO_FLOOR_Y) {
                    if (mPos.y < rg.clsnY) {
                        SpawnCoin();
                        PoofDust();
                        RemoveSelf();
                        {
                            Vector3 cap;
                            cap.x = 0;
                            cap.y = FX32_CONST(108);
                            cap.z = 0;
                            ReleaseCap(cap);
                        }
                        mPos.x = mHomePos.x;
                        mPos.y = mHomePos.y;
                        mPos.z = mHomePos.z;
                        RespawnIfHasCap();
                    }
                }
            }
        }
    }
}

void daKrb_c::PlayFootstepSound() {
    unsigned int kind;
    int frame;
    int type;

    if (mState != daKrb_c::STATE_WALK)
        return;

    if (!mWithMeshClsn.IsOnGround())
        return;

    frame = mAnmModel.currFrame;
    kind = (unsigned short)((unsigned)frame >> 12);
    type = (int)mAnmModel.file;

    if (type == (int)gKuriboWalkAnimationFile.filePtr) {
        if (kind <= 4 || (kind >= 0xc && kind <= 0x10)) {
            if (((Flags *)&mMoveFlags)->flag)
                return;
            PlayBank3SoundAtPosition(SND_FOOTSTEP, &mCamSpacePos);
            mMoveFlags |= daKrb_c::MOVE_STEP_SOUND_LATCH;
            return;
        }
        mMoveFlags &= ~daKrb_c::MOVE_STEP_SOUND_LATCH;
        return;
    }

    if (type == (int)gKuriboRunAnimationFile.filePtr) {
        if (kind <= 3 || (kind >= 0x10 && kind <= 0x13)) {
            if (((Flags *)&mMoveFlags)->flag)
                return;
            PlayBank3SoundAtPosition(SND_FOOTSTEP, &mCamSpacePos);
            mMoveFlags |= daKrb_c::MOVE_STEP_SOUND_LATCH;
            return;
        }
        mMoveFlags &= ~daKrb_c::MOVE_STEP_SOUND_LATCH;
    }
}

void daKrb_c::RemoveSelf() {
    if ((mCapId & KRB_CAP_ID_MASK) < KRB_NO_CAP)
        MarkForDestruction();
    else
        KillAndTrackInDeathTable();
}

void daKrb_c::CheckGroundSurface() {
    if (!mWithMeshClsn.IsOnGround())
        return;

    if (SurfaceInfo_TestFlag0x20((int *)&mWithMeshClsn.GetFloorResult()->surface)) {
        PayOutReward();
        SpawnCoin();
        RemoveSelf();
        ReleaseCap(Vector3(0, FX32_CONST(108), 0));
        mPos = mHomePos;
        RespawnIfHasCap();
        return;
    }

    dBgPi floor(*mWithMeshClsn.GetFloorResult());
    int surfaceType = floor.surface.clps.GetSurfaceType();
    if ((floor.surface.clps.GetSoundType() == KRB_SAND_SOUND_TYPE &&
         (surfaceType == SURFACE_TYPE_QUICKSAND_SHALLOW || surfaceType == SURFACE_TYPE_QUICKSAND_MEDIUM || surfaceType == SURFACE_TYPE_QUICKSAND_DEEP || surfaceType == SURFACE_TYPE_QUICKSAND_SINK)) ||
        surfaceType == SURFACE_TYPE_WIND || surfaceType == SURFACE_TYPE_LAVA || surfaceType == SURFACE_TYPE_DEATH_PIT || surfaceType == SURFACE_TYPE_SAFE_PIT) {
        SpawnCoin();
        RemoveSelf();
        if ((mCapId & KRB_CAP_ID_MASK) < KRB_NO_CAP || mRewardType == REWARD_SILVER_STAR_IF_CURRENT) {
            mPos = mHomePos;
            ReleaseCap(Vector3(0, FX32_CONST(108), 0));
            RespawnIfHasCap();
        }
    }
}

void daKrb_c::SetHomePos(Vector3 *pos) {
    daKrb_c *goomba = (daKrb_c *)this;
    goomba->mHomePos.x = pos->x;
    goomba->mHomePos.y = pos->y;
    goomba->mHomePos.z = pos->z;
}

inline u32 daKrb_c::GetParam1() const {
    return param1;
}

void daKrb_c::PayOutReward() {
    if (mRewardType == daKrb_c::REWARD_SILVER_STAR) {
        char *starMarker;
        char *silverStar;
        UntrackStar(mStarTracked);
        starMarker = (char *)dActor_c::Spawn(ACTOR_STARBASE, KRB_STAR_PARAM_MARKER, mHomePos, 0, mAreaId, -1);
        silverStar = (char *)dActor_c::Spawn(ACTOR_SILVER_STAR, KRB_SILVER_STAR_PARAM, mPos, 0, mAreaId, -1);
        if (starMarker != 0 && silverStar != 0) {
            ((daStar_c *)silverStar)->mMarkerID = ((dActor_c *)starMarker)->uniqueID;
            ((daStarBase_c *)starMarker)->LinkSilverStarAndStarMarker((daStar_c *)silverStar);
            SpawnSoundObj(1);
        }
        param1 = GetParam1() & KRB_PARAM1_PARAM_MASK;
        return;
    }
    if (mRewardType != daKrb_c::REWARD_SILVER_STAR_IF_CURRENT)
        return;
    if (mStarID != gVsStarSpawnOrder[gNumVsStarsCollected])
        return;
    UntrackStar(mStarTracked);
    dActor_c::Spawn(ACTOR_STARBASE, mStarID | KRB_STAR_PARAM_VS, mPos, 0, mAreaId, -1);
    dActor_c::Spawn(ACTOR_SILVER_STAR, mStarID | KRB_STAR_PARAM_VS, mPos, 0, mAreaId, -1);
    mRewardType = daKrb_c::REWARD_SPENT;
    param1 = GetParam1() & KRB_PARAM1_PARAM_MASK;
    SpawnSoundObj(1);
}

void daKrb_c::TrackSilverStar() {
    if (mRewardType != daKrb_c::REWARD_SILVER_STAR_IF_CURRENT)
        return;
    if (mStarTracked >= 0)
        return;
    unsigned int current = gVsStarSpawnOrder[gNumVsStarsCollected];
    if (mStarID != current)
        return;
    mStarTracked = TrackStar(mStarID, 1);
}

int daKrb_c::UpdateDeathState() {
    int deathState = UpdateDeath(mWithMeshClsn);
    if ((unsigned int)(mDeathState - DEATH_PUNCHED) <= DEATH_EXPLOSION - DEATH_PUNCHED) {
        mAnmModel.speed = FX32_ONE;
        (&mAnmModel)->Advance();
        if (mGoombaType == daKrb_c::GOOMBA_KING_MINION) {
            unsigned int id = mdCcAc_c.otherOwner;
            if (id != 0) {
                dActor_c *r = dActor_c::FindWithID(id);
                if (r != 0) {
                    if (IsActorID(r, ACTOR_KURIKING)) {
                        SpawnCoin();
                        RemoveSelf();
                    }
                }
            }
            mdCcAc_c.flags |= HIT_UNLISTED_20000;
            mdCcAc_c.Clear();
            mdCcAc_c.Update();
        }
    }
    if (deathState != 0) {
        PlayBank3SoundAtPosition(sDeathSoundByType[mGoombaType], &mCamSpacePos);
        PayOutReward();
        if ((mCapId & KRB_CAP_ID_MASK) < KRB_NO_CAP || mRewardType == daKrb_c::REWARD_SILVER_STAR_IF_CURRENT) {
            mPos.x = mHomePos.x;
            mPos.y = mHomePos.y;
            mPos.z = mHomePos.z;
            RespawnIfHasCap();
        }
        if ((mCapId & KRB_CAP_ID_MASK) < KRB_NO_CAP)
            UntrackInDeathTable();
    }
    return deathState;
}

int daKrb_c::UpdateYoshiEatAndHit() {
    int eatState = UpdateYoshiEat(mWithMeshClsn);
    if (eatState != 0) {
        if (eatState == YOSHI_EAT_STATE_SWALLOWED) {
            Vector3 v;
            dActor_c *actor = mEatingPlayer;
            v.x = 0;
            v.y = FX32_CONST(108);
            v.z = 0;
            if (GetCapEatenOffIt(v) != 0) {
                EnterTumble(actor);
                mHorzSpeed = -FX32_CONST(15);
                mSpeed.y = FX32_CONST(20);
                dExtAnmMaterial_c::Prepare(*(BMD_File *)(gKuriboModelModelFile.filePtr),
                                           sKuriboEatenMaterialAnimation);
                mMaterialChanger.SetFile(sKuriboEatenMaterialAnimation, ANIM_PLAY_ONCE, FX32_ONE, 0);
                mMaterialChanger.currFrame = 0;
                (&mdCcAc_c)->Clear();
                return 0;
            }
        } else if (eatState == YOSHI_EAT_STATE_SPAT_OUT) {
            if (mWithMeshClsn.IsOnGround())
                mHorzSpeed >>= 1;
        }

        if (SpawnParticlesIfHitOtherObj(mdCcAc_c) != 0) {
            void *actor = dActor_c::FindWithID(mdCcAc_c.otherOwner);
            mDeathState = daKrb_c::DEATH_HIT_20000;
            KillByAttack((dActor_c *)actor, &mWithMeshClsn);
            mAnmModel.SetAnim((BCA_File *)gKuriboRollingAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
            mdCcAc_c.flags |= DCC_DISABLED;
            return 1;
        }

        UpdatePose();
        (&mdCcAc_c)->Clear();
        if (mEatenByYoshi != 0) {
            CheckGroundSurface();
            {
                u16 s = mSpitOutTimer;
                if (s == 0) {
                    (&mdCcAc_c)->Update();
                } else if (s == KRB_SPIT_TURN_FRAME) {
                    mAnmModel.SetAnim((BCA_File *)gKuriboRollingAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE,
                                      0);
                    mPrevAngle.y += 0x8000;
                    mHorzSpeed = -mHorzSpeed;
                    dExtAnmMaterial_c::Prepare(*(BMD_File *)(gKuriboModelModelFile.filePtr),
                                               sKuriboEatenMaterialAnimation);
                    mMaterialChanger.SetFile(sKuriboEatenMaterialAnimation, ANIM_PLAY_ONCE, FX32_ONE, 0);
                    mMaterialChanger.currFrame = 0;
                }
            }
            (&mAnmModel)->Advance();
            if (mWithMeshClsn.JustHitGround())
                EnterTumble(0);
        }

        if (mGoombaType == daKrb_c::GOOMBA_KING_MINION && eatState >= KRB_EAT_STATE_SWALLOWING &&
            mPos.y < mHomePos.y - FX32_CONST(1000)) {
            MarkForDestruction();
            return 1;
        }
        return 1;
    }
    return 0;
}

void daKrb_c::BeginJump() {
    PlayBank3SoundAtPosition(SND_HOP, &mCamSpacePos);
    mState = daKrb_c::STATE_JUMP;
    mHorzSpeed = 0;
    mSpeed.y = sJumpSpeedByType[mGoombaType];
    mWithMeshClsn.ClearGroundFlag();
    mdCcAc_c.flags |= DCC_CHAR_PROJECTILE;
}

void daKrb_c::ChooseTarget(fx32 distThresh) {
    struct Vector3 ppos;

    mClosestPlayer = ClosestPlayer();

    if (mClosestPlayer == 0 || (Vec3_Dist(&mPos, &mHomePos) > distThresh && mCapId >= KRB_NO_CAP)) {
        mInitAngleY = Vec3_HorzAngle(&mPos, &mHomePos);
        mDistToPlayer = KRB_NO_TARGET_DIST;
        return;
    }

    {
        int *ppos_src = (&mClosestPlayer->mPos.x);
        ppos.x = ppos_src[0];
        ppos.y = ppos_src[1];
        ppos.z = ppos_src[2];
    }

    if (mCapId < KRB_NO_CAP) {
        if (Vec3_Dist(&mPos, &mHomePos) > distThresh && !mWithMeshClsn.IsOnWall()) {
            mDistToPlayer = KRB_NO_TARGET_DIST;
            mInitAngleY = Vec3_HorzAngle(&mPos, &mHomePos);
            return;
        }

        if (Vec3_Dist(&mPos, &ppos) < mChaseRadius) {
            mDistToPlayer = Vec3_Dist(&mPos, &ppos);
            if (mUnstickTimer != 0) {
                mInitAngleY = Vec3_HorzAngle(&mPos, &ppos);
                return;
            }
            mInitAngleY = Vec3_HorzAngle(&ppos, &mPos);
            return;
        }
        mDistToPlayer = KRB_NO_TARGET_DIST;
        return;
    }

    if (Vec3_Dist(&mHomePos, &ppos) > distThresh) {
        mDistToPlayer = KRB_NO_TARGET_DIST;
        return;
    }
    mDistToPlayer = Vec3_Dist(&mPos, &ppos);
    mInitAngleY = Vec3_HorzAngle(&mPos, &ppos);
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

void daKrb_c::ReactToCollision() {
    Vector3_16 killDirNormal;
    Vector3_16 killDirVariant;
    Vector3_16 killDirPlayer;
    Vector3 playerPos;
    Vector3 playerPosJump;
    Vector3 capReleaseOnHit;
    Vector3 capReleaseOnKill;
    Vector3 hurtOriginFirstHit;
    Vector3 hurtOriginRepeat;
    Vector3 hurtOriginJumped;
    Vector3 capReleaseOnExit;
    daPly_c *other;
    u32 flags;
    s32 turnAround;
    s32 hurtKnockback;
    u32 id;

    id = mdCcAc_c.otherOwner;
    if (id == 0)
        return;
    other = static_cast<daPly_c *>(dActor_c::FindWithID(id));
    if (other == 0)
        return;

    flags = mdCcAc_c.hitFlags;
    hurtKnockback = 0xc000;
    mLastHitFlags = flags;
    turnAround = 0;
    if (mGoombaType == daKrb_c::GOOMBA_KING_MINION)
        hurtKnockback = 0x5000;
    if (!IsActorID(this, ACTOR_KURIBO_S) && (flags & HIT_MEGA)) {
        capReleaseOnHit.x = 0;
        capReleaseOnHit.y = FX32_CONST(108);
        capReleaseOnHit.z = 0;
        ReleaseCap(capReleaseOnHit);
        if (IsActorID(this, ACTOR_KURIBO)) {
            killDirNormal.x = -FX32_CONST(2);
            killDirNormal.y = 0;
            killDirNormal.z = 0;
            KillByInvincibleChar(killDirNormal, *other, FX32_CONST(65));
            return;
        }
        killDirVariant.x = -FX32_CONST(1.5);
        killDirVariant.y = 0;
        killDirVariant.z = 0;
        KillByInvincibleChar(killDirVariant, *other, FX32_CONST(150));
        return;
    }

    if (flags & HIT_SPIN_OR_POUND) {
        mDeathState = daKrb_c::DEATH_STOMPED;
        if (mGoombaType == daKrb_c::GOOMBA_LARGE)
            mCoinType = daKrb_c::COIN_BLUE;
        mScale.x = FX32_ONE;
        mScale.y = FX32_ONE;
        mScale.z = FX32_ONE;
        PlayBank3SoundAtPosition(SND_STOMPED, &mCamSpacePos);
    } else if (flags & HIT_FIRE) {
        turnAround = 1;
        mAnmModel.SetAnim((BCA_File *)gKuriboStretchAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
        mDeathState = daKrb_c::DEATH_FIRE;
    } else {
        if (!IsActorID(this, ACTOR_KURIBO_L)) {
            if (flags & HIT_UNLISTED_20000) {
                mDeathState = daKrb_c::DEATH_HIT_20000;
                mAnmModel.SetAnim((BCA_File *)gKuriboRollingAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
                mdCcAc_c.flags |= DCC_DISABLED;
            } else if (flags & (HIT_EGG | HIT_DIVE)) {
                mDeathState = daKrb_c::DEATH_DIVE_OR_EGG;
                mAnmModel.SetAnim((BCA_File *)gKuriboRollingAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
            } else if (flags & HIT_EXPLOSION) {
                mDeathState = daKrb_c::DEATH_EXPLOSION;
                mAnmModel.SetAnim((BCA_File *)gKuriboStretchAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
            } else if (flags & (HIT_KICK | HIT_BREAKDANCE | HIT_SLIDE_KICK)) {
                turnAround = 1;
                mAnmModel.SetAnim((BCA_File *)gKuriboStretchAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
                mDeathState = daKrb_c::DEATH_KICKED;
            } else if (flags & HIT_PUNCH) {
                mAnmModel.SetAnim((BCA_File *)gKuriboRollingAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
                mDeathState = daKrb_c::DEATH_PUNCHED;
                turnAround = 1;
            } else if (!(flags & HIT_YOSHI_TONGUE)) {
                if (IsPlayerActor(other)) {
                    if (other->mIsMetal != 0) {
                        capReleaseOnKill.x = 0;
                        capReleaseOnKill.y = FX32_CONST(108);
                        capReleaseOnKill.z = 0;
                        ReleaseCap(capReleaseOnKill);
                        killDirPlayer.x = FX32_CONST(2);
                        killDirPlayer.y = 0;
                        killDirPlayer.z = 0;
                        KillByInvincibleChar(killDirPlayer, *other, FX32_CONST(65));
                        return;
                    }
                    {
                        const Vector3 &p = other->mPos;
                        playerPos = p;
                    }
                    if (other->IsOnShell() != 0) {
                        mDeathState = daKrb_c::DEATH_DIVE_OR_EGG;
                        turnAround = 1;
                        mAnmModel.SetAnim((BCA_File *)gKuriboRollingAnimationFile.filePtr, ANIM_PLAY_ONCE,
                                          FX32_ONE, 0);
                    } else if (JumpedOnByPlayer(mdCcAc_c, *other) != 0) {
                        other->Bounce(FX32_CONST(40));
                        PlayBank3SoundAtPosition(SND_STOMPED, &mCamSpacePos);
                        mDeathState = daKrb_c::DEATH_STOMPED;
                        mScale.x = FX32_ONE;
                        mScale.y = FX32_ONE;
                        mScale.z = FX32_ONE;
                    } else {
                        if (other->mIsVanish != 0)
                            return;
                        if (mState == daKrb_c::STATE_WALK) {
                            if (mGoombaType == daKrb_c::GOOMBA_SMALL) {
                                SmallPoofDust();
                                hurtOriginFirstHit = mPos;
                                other->Hurt(hurtOriginFirstHit, 0, hurtKnockback, 1, 0, 1);
                                RemoveSelf();
                                PlayBank3SoundAtPosition(SND_DEATH_SMALL, &mCamSpacePos);
                                return;
                            }
                            if ((mdCcAc_c.hitFlags & HIT_PLAYER) == 0)
                                return;
                            hurtOriginRepeat = mPos;
                            other->Hurt(hurtOriginRepeat, sHurtDamageByType[mGoombaType],
                                        hurtKnockback, 1, 0, 1);
                            mState = daKrb_c::STATE_ATTACKED_MARIO;
                            return;
                        }
                    }
                }
            }
        } else {
            if (IsPlayerActor(other)) {
                {
                    const Vector3 &p = other->mPos;
                    playerPosJump = p;
                }
                if (JumpedOnByPlayer(mdCcAc_c, *other) != 0) {
                    other->Bounce(FX32_CONST(40));
                    PlayBank3SoundAtPosition(SND_STOMPED, &mCamSpacePos);
                    mDeathState = daKrb_c::DEATH_STOMPED;
                    mScale.x = FX32_ONE;
                    mScale.y = FX32_ONE;
                    mScale.z = FX32_ONE;
                } else {
                    if (other->mIsVanish != 0)
                        return;
                    if (mState == daKrb_c::STATE_WALK) {
                        mState = daKrb_c::STATE_ATTACKED_MARIO;
                        if ((mdCcAc_c.hitFlags & HIT_PLAYER) == 0)
                            return;
                        hurtOriginJumped = mPos;
                        other->Hurt(hurtOriginJumped, sHurtDamageByType[mGoombaType],
                                    hurtKnockback, 1, 0, 1);
                        return;
                    }
                }
            }
        }
    }

    if (mDeathState != 0) {
        capReleaseOnExit.x = 0;
        capReleaseOnExit.y = FX32_CONST(108);
        capReleaseOnExit.z = 0;
        ReleaseCap(capReleaseOnExit);
    }
    KillByAttack((dActor_c *)other, &mWithMeshClsn);
    if (turnAround != 0) {
        mAngle.y = (mPrevAngle.y + 0x8000);
    }
    if (mGoombaType != daKrb_c::GOOMBA_KING_MINION)
        return;
    if ((mLastHitFlags & HIT_PUNCH) ||
        (mLastHitFlags & (HIT_KICK | HIT_BREAKDANCE | HIT_SLIDE_KICK))) {
        mHorzSpeed += (other)->mHorzSpeed;
    }
    if (mLastHitFlags & HIT_DIVE) {
        mHorzSpeed += KRB_DIVE_SPEED_BOOST;
    }
}

void daKrb_c::UpdatePose() {
    Vector3_16 rotation;
    Vector3 pos;

    Matrix4x3_FromRotationY(&mAnmModel.mat4x3, mAngle.y);
    mAnmModel.mat4x3.t.x = mPos.x >> 3;
    mAnmModel.mat4x3.t.y = mPos.y >> 3;
    mAnmModel.mat4x3.t.z = mPos.z >> 3;
    rotation = mAngle;
    if (!IsInYoshiMouth(this)) {
        if (mWithMeshClsn.IsOnGround())
            DropShadowRadHeight(mShadowModel, mAnmModel.mat4x3, mScale.x * KRB_SHADOW_RADIUS, FX32_CONST(30), KRB_SHADOW_ALPHA);
        else
            DropShadowRadHeight(mShadowModel, mAnmModel.mat4x3, mScale.x * KRB_SHADOW_RADIUS, FX32_CONST(150), KRB_SHADOW_ALPHA);
    }
    pos.x = 0;
    pos.z = 0;
    pos.y = FX32_CONST(108);
    pos.x += FX_SinIdx((u16)mAngle.y >> 4) * KRB_MOUTH_OFFSET;
    pos.z += FX_CosIdx((u16)mAngle.y >> 4) * KRB_MOUTH_OFFSET;
    UpdateCapPos(Vector3(pos), Vector3_16(rotation));
}

void daKrb_c::ActPause() {
    mHorzSpeed = 0;

    if (*(unsigned short *)&mWanderRerollTimer) {
        *(unsigned short *)(&mWanderRerollTimer) -= 1;
    }
    if (*(unsigned short *)&mWanderRerollTimer)
        return;
    mState = daKrb_c::STATE_WALK;
    mAnmModel.SetAnim((BCA_File *)gKuriboWalkAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
}

void daKrb_c::ActTumble() {
    Vector3 v;
    u16 h = mBounceCountdown;

    if (h == 0) {
        (&mMaterialChanger)->Advance();
        if ((&mAnmModel)->Finished() == 0)
            return;
        mFlags = mSavedParam;
        mState = daKrb_c::STATE_WALK;
        mAnmModel.SetAnim((BCA_File *)gKuriboWalkAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
        mTargetHorzSpeed = sWalkSpeedByType[mGoombaType];
        mWithMeshClsn.ClearLimMovFlag();
        {
            mPrevAngle.y = mAngle.y;
            mdCcAc_c.flags &= ~HIT_UNLISTED_20000;
        }
        dExtAnmMaterial_c::Prepare(*(BMD_File *)(gKuriboModelModelFile.filePtr), sKuriboTumbleMaterialAnimation);
        mMaterialChanger.SetFile(sKuriboTumbleMaterialAnimation, ANIM_PLAY_ONCE, FX32_ONE, 0);
        mMaterialChanger.currFrame = 0;
        return;
    }
    if (h <= KRB_ENTER_TUMBLE_BOUNCE_COUNTDOWN_FRAMES) {
        mBounceCountdown -= 1;
        if (mBounceCountdown == 0) {
            PayOutReward();
            SpawnCoin();
            RemoveSelf();
            v.x = 0;
            v.y = FX32_CONST(108);
            v.z = 0;
            ReleaseCap(v);
            mPos.x = mHomePos.x;
            mPos.y = mHomePos.y;
            mPos.z = mHomePos.z;
            RespawnIfHasCap();
        }
    }
    if (mWithMeshClsn.JustHitGround() != 0) {
        int a8;
        int cnt;
        if (mBounceCountdown > KRB_ACT_TUMBLE_BOUNCE_COUNTDOWN_FRAMES_LIMIT)
            mBounceCountdown = KRB_ACT_TUMBLE_BOUNCE_COUNTDOWN_FRAMES;
        a8 = mSpeed.y;
        cnt = mBounceCountdown;
        {
            int aa = a8 < 0 ? -a8 : a8;
            if (aa <= cnt * KRB_BOUNCE_STEP) {
                mSpeed.y = (cnt << 0xa) - mVertAccel;
            } else {
                mSpeed.y = FX_Div((a8 * -KRB_BOUNCE_REBOUND_PERCENT) / KRB_PERCENT, mFloorNormal.y);
            }
        }
        {
            mHorzSpeed >>= 1;
        }
        {
            int v98 = mHorzSpeed;
            int av = v98 < 0 ? -v98 : v98;
            if (av < FX32_CONST(5)) {
                if (v98 < 0)
                    mHorzSpeed = -FX32_CONST(5);
                else
                    mHorzSpeed = FX32_CONST(5);
            }
        }

        if (mBounceCount == 0) {
            PlayBank3SoundAtPosition(SND_TUMBLE_BOUNCE_FIRST, &mCamSpacePos);
        } else if (mBounceCount <= KRB_LATER_BOUNCES) {
            PlayBank3SoundAtPosition(SND_TUMBLE_BOUNCE_LATER, &mCamSpacePos);
        }
        mBounceCount += 1;
    } else {
        if (mWithMeshClsn.IsOnGround() != 0) {
            mWithMeshClsn.ClearLimMovFlag();
            mHorzSpeed = 0;
            mSpeed.y = 0;
            if (mBounceCountdown > KRB_ACT_TUMBLE_BOUNCE_COUNTDOWN_FRAMES_LIMIT)
                mBounceCountdown = KRB_ACT_TUMBLE_BOUNCE_COUNTDOWN_FRAMES;
        }
    }
    mEatenByYoshi = 1;
    if (SpawnParticlesIfHitOtherObj(mdCcAc_c) != 0) {
        void *a = dActor_c::FindWithID(mdCcAc_c.otherOwner);
        mDeathState = daKrb_c::DEATH_HIT_20000;
        KillByAttack((dActor_c *)a, &mWithMeshClsn);
        mAnmModel.SetAnim((BCA_File *)gKuriboRollingAnimationFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
        mdCcAc_c.flags |= DCC_DISABLED;
    }
    mEatenByYoshi = 0;
}

void daKrb_c::ActJump() {
    if (mWithMeshClsn.JustHitGround()) {
        switch (mGoombaType) {
        case GOOMBA_LARGE: HugeLandingDust(true); break;
        case GOOMBA_NORMAL: LandingDust(true); break;
        }
    }
    if (mWithMeshClsn.IsOnGround()) {
        mState = STATE_WALK;
        mdCcAc_c.flags &= ~DCC_CHAR_PROJECTILE;
    } else {
        ApproachLinear(mPrevAngle.y, mTargetAngleY, DEG(11.25));
    }
    mAngle.y = mPrevAngle.y;
}

void daKrb_c::ActAttackedMario() {
    int large;
    BeginJump();
    large = (actorID == ACTOR_KURIBO_L);
    if (large != 0) {
        mSpeed.y = FX_MUL(mSpeed.y, FX32_CONST(1.5));
    }
    mTargetAngleY = mInitAngleY;
    mMoveFlags &= ~daKrb_c::MOVE_AVOIDING;
    mAngle.y = mPrevAngle.y;
}

void daKrb_c::UpdateWalk() {
    short step = KRB_TURN_STEP_SLOW;
    ChooseTarget(FX32_CONST(1000));
    ApproachLinear(mHorzSpeed, mTargetHorzSpeed, KRB_WALK_HORZ_ACCEL);
    if (((Flags *)&mMoveFlags)->b0) {
        if (ApproachLinear(mPrevAngle.y, mInitAngleY, step)) {
            mMoveFlags &= ~daKrb_c::MOVE_AVOIDING;
            return;
        }
        {
            unsigned char *p = (&mMoveFlags);
            *p = (*p & ~daKrb_c::MOVE_AVOIDING) | daKrb_c::MOVE_AVOIDING;
        }
        return;
    }
    if (mUnstickTimer != 0) {
        if (mCapId < KRB_NO_CAP) {
            if (mTargetHorzSpeed <= sWalkSpeedByType[mGoombaType]) {
                BeginJump();
            } else {
                mAnmModel.SetAnim((BCA_File *)gKuriboRunAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
            }
            step = KRB_TURN_STEP_RUN;
            mTargetHorzSpeed = sRunSpeedByType[mGoombaType];
            mTargetAngleY = mInitAngleY;
        } else {
            mTargetHorzSpeed = sWalkSpeedByType[mGoombaType];
            mAnmModel.SetAnim((BCA_File *)gKuriboWalkAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
            mTargetAngleY = Vec3_HorzAngle(&mPos, &mHomePos);
            step = KRB_TURN_STEP_HOME;
        }
        ApproachLinear(mPrevAngle.y, mTargetAngleY, step);
        return;
    }
    if (mDistToPlayer >= KRB_NO_TARGET_DIST) {
        mTargetAngleY = mInitAngleY;
        mHeadingHoldTimer = KRB_LOST_TARGET_HOLD_FRAMES;
    }
    {
        int bit = AngleAwayFromWallOrCliff(mWithMeshClsn, mTargetAngleY);
        unsigned char *p = (&mMoveFlags);
        bit &= 1;
        *p = (*p & ~daKrb_c::MOVE_AVOIDING) | bit;
    }
    if (!((Flags *)&mMoveFlags)->b0) {
        if (mDistToPlayer < mChaseRadius ||
            (mCapId < KRB_NO_CAP && Vec3_Dist(&mPos, &mHomePos) > FX32_CONST(1000))) {
            if (mTargetHorzSpeed <= sWalkSpeedByType[mGoombaType]) {
                BeginJump();
            } else {
                mAnmModel.SetAnim((BCA_File *)gKuriboRunAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
            }
            if (mCapId >= KRB_NO_CAP || mUnstickTimer != KRB_UPDATE_WALK_UNSTICK_TIMER_FRAMES_LIMIT) {
                mTargetAngleY = mInitAngleY;
            } else {
                step = KRB_TURN_STEP_UNSTICK;
                mTargetAngleY = mInitAngleY;
            }
            mTargetHorzSpeed = sRunSpeedByType[mGoombaType];
        } else {
            mTargetHorzSpeed = sWalkSpeedByType[mGoombaType];
            mAnmModel.SetAnim((BCA_File *)gKuriboWalkAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);

            if (mHeadingHoldTimer != 0) {
                mHeadingHoldTimer--;
            } else if (((unsigned)RandomIntInternal(&gActorRng.value) >> 16) & KRB_WANDER_RAND_MASK) {
                mTargetAngleY =
                    mPrevAngle.y + (s16)((unsigned)RandomIntInternal(&gActorRng.value) >> 16);
                mHeadingHoldTimer = KRB_WANDER_HOLD_FRAMES;
            } else {
                mTargetAngleY = ((unsigned)RandomIntInternal(&gActorRng.value) >> 16);
                BeginJump();
            }
        }
    }
    if (mCapId >= KRB_NO_CAP) {
        if (mStuckTimer > KRB_UPDATE_WALK_STUCK_TIMER_FRAMES_LIMIT)
            mUnstickTimer = mStuckTimer;
    }
    ApproachLinear(mPrevAngle.y, mTargetAngleY, step);
}

void daKrb_c::UpdateMinionWalk() {
    daKuriKing_c *king;
    s32 dist;
    s32 flag;
    s16 ang;
    u32 rnd;
    s32 lvl;
    u32 id;

    id = mTargetUniqueID;
    if (id == 0) {
        mGoombaType = daKrb_c::GOOMBA_NORMAL;
        return;
    }
    king = (daKuriKing_c *)dActor_c::FindWithID(id);
    if (king == 0) {
        mGoombaType = daKrb_c::GOOMBA_NORMAL;
        return;
    }

    if (mTargetHorzSpeed == 0) {
        mAnmModel.SetAnim((BCA_File *)gKuriboWaitAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    } else {
        mAnmModel.SetAnim((BCA_File *)gKuriboWalkAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    }

    Vector3 targetPos = king->GoombaSpawnPos(mMinionIndex);

    if (ApproachAngle(&mPrevAngle.y, mInitAngleY, KRB_MINION_TURN_DIV, DEG(22.5), DEG(5.625)) == 0 &&
        mWithMeshClsn.IsOnGround() != 0) {
        Vec3_HorzDist(&mPos, &mHomePos);
        dist = Vec3_HorzDist(&mPos, &targetPos);

        if ((king->mState == KRB_KING_STATE_PLAYER_BEHIND && king->mWalkSpeed == 0) ||
            DecIfAbove0_Byte(&mFreeRoamTimer) != 0 || dist > FX32_CONST(1000)) {
            ang = HorzAngleToCPlayer();
            flag = 1;
            if (DistToCPlayer() < FX32_CONST(1000.0) && AngleDiff(ang, mAngle.y) < DEG(67.5)) {
                mInitAngleY = HorzAngleToCPlayer();
                mTargetAngleY = mInitAngleY;
                lvl = mGoombaType;
                if (mTargetHorzSpeed == sWalkSpeedByType[lvl]) {
                    mTargetHorzSpeed = sRunSpeedByType[lvl];
                }
                lvl = mGoombaType;
                if (mTargetHorzSpeed != sRunSpeedByType[lvl]) {
                    flag = 0;
                    mSpeed.y = sJumpSpeedByType[lvl];
                    mHorzSpeed = 0;
                    mTargetHorzSpeed = sRunSpeedByType[mGoombaType];
                }
                if (mWithMeshClsn.JustHitGround() != 0) {
                    LandingDust(1);
                }
            } else {
                if (DecIfAbove0_Short(reinterpret_cast<unsigned short *>(&mWanderRerollTimer)) ==
                    0) {
                    rnd = RandomIntInternal(&gActorRng.value);
                    mWanderRerollTimer = ((rnd >> 0x1b) + KRB_WANDER_REROLL_MIN_FRAMES);
                    mInitAngleY = (rnd >> 0x10);
                }
                mTargetHorzSpeed = 0;
            }
            if (flag != 0) {
                ApproachLinear(mHorzSpeed, mTargetHorzSpeed, KRB_WALK_HORZ_ACCEL);
            }
        } else {
            mInitAngleY = Vec3_HorzAngle(&mPos, &targetPos);
            if (Vec3_HorzDist(&mPos, &targetPos) < FX32_CONST(50)) {
                mTargetHorzSpeed = king->mGoombaTargetSpeed >> 2;
            } else if (Vec3_HorzDist(&mPos, &targetPos) < FX32_CONST(100)) {
                mTargetHorzSpeed = king->mGoombaTargetSpeed >> 1;
            } else if (Vec3_HorzDist(&mPos, &targetPos) < FX32_CONST(150)) {
                mTargetHorzSpeed = king->mGoombaTargetSpeed;
            } else {
                s32 idx = mGoombaType;
                s32 v = sRunSpeedByType[idx];
                mTargetHorzSpeed = v + king->mGoombaTargetSpeed;
            }
            ApproachAsymptoticMinStep(&mHorzSpeed, mTargetHorzSpeed, FX32_CONST(0.5), FX32_CONST(16), KRB_MINION_SPEED_DIV);
        }
    }

    if (mPos.y < mHomePos.y - FX32_CONST(1000)) {
        MarkForDestruction();
    }

    if (king->mState != KRB_KING_STATE_PLAYER_BEHIND)
        return;
    if (king->mWalkSpeed == 0)
        mFreeRoamTimer = KRB_UPDATE_MINION_WALK_FREE_ROAM_TIMER_FRAMES;
}

void daKrb_c::ActWalk() {
    if (mGoombaType == daKrb_c::GOOMBA_KING_MINION)
        UpdateMinionWalk();
    else
        UpdateWalk();
    mAngle.y = mPrevAngle.y;
}

int daKrb_c::OnAimedAtWithEgg()
{
    if (IsActorID(this, ACTOR_KURIBO))
        return FX32_CONST(65);
    if (IsActorID(this, ACTOR_KURIBO_L))
        return FX32_CONST(150);
    return FX32_CONST(20);
}

void daKrb_c::OnTurnIntoEgg(daPly_c &playerRef) {
    daPly_c *player = &playerRef;
    int b5;
    bool b4;

    if ((mCapId & KRB_CAP_ID_MASK) < KRB_NO_CAP || mRewardType == REWARD_SILVER_STAR_IF_CURRENT) {
        mPos.x = mHomePos.x;
        mPos.y = mHomePos.y;
        mPos.z = mHomePos.z;
        RespawnIfHasCap();
    }

    if (OnYoshiTryEat() == YOSHI_EAT_HOLD) {
        if (player->IsCollectingCap()) {
            if (mCoinType == COIN_PLAIN)
                GivePlayerCoins(*player, 1, 0);
            PayOutReward();
        } else {
            b5 = 0;
            b4 = b5;
            if (mCoinType == COIN_PLAIN)
                b5 = 1;
            if (mRewardType == REWARD_SILVER_STAR) {
                UntrackStar(mStarTracked);
                b4 = 1;
                dActor_c::Spawn(ACTOR_STARBASE, KRB_STAR_PARAM_MARKER, mHomePos, 0, mAreaId, -1);
                param1 = GetParam1() & KRB_PARAM1_PARAM_MASK;
            } else if (mRewardType == REWARD_SILVER_STAR_IF_CURRENT) {
                if (mStarID == gVsStarSpawnOrder[gNumVsStarsCollected]) {
                    UntrackStar(mStarTracked);
                    mRewardType = REWARD_SPENT;
                    b4 = 1;
                }
            }
            player->RegisterEggCoinCount(b5, b4, 0);
        }
    } else if (OnYoshiTryEat() == YOSHI_EAT_SWALLOW) {
        if (mCoinType == COIN_PLAIN)
            GivePlayerCoins(*player, 1, 0);
    }

    RemoveSelf();
}

int daKrb_c::CleanupResources() {
    int i;
    if (mGoombaType == GOOMBA_LARGE)
        UnloadBlueCoinModel();
    gKuriboModelModelFile.Release();
    for (i = 0; i < KRB_NUM_KURIBO_ANIMATION_FILES; ++i)
        sKuriboAnimationFiles[i]->Release();
    if ((unsigned char)(mRewardType + 0xff) <= 1)
        UnloadSilverStarAndNumber();
    UnloadCapModel();
    if (mGoombaType == GOOMBA_KING_MINION) {
        unsigned int id = mTargetUniqueID;
        if (id != 0) {
            daKuriKing_c *a = (daKuriKing_c *)dActor_c::FindWithID(id);
            if (a != 0) {
                unsigned char *p = (&a->mSpawnedCount);
                *p = *p - 1;
            }
        }
    }
    return 1;
}

void daKrb_c::OnPendingDestroy()
{
}

int daKrb_c::Render()
{
    int locked = (mFlags & MFLAG_YOSHI_MOUTH_B) != 0;
    if (locked || mIsDormant != 0) return 1;

    Vector3 backup = mScale;

    if (mDeathState == DEATH_STOMPED) {
        mScale.x = FX_MUL(mScale.x, sScaleByType[mGoombaType]);
        mScale.y = FX_MUL(mScale.y, sScaleByType[mGoombaType]);
        mScale.z = FX_MUL(mScale.z, sScaleByType[mGoombaType]);
    }

    mAnmModel.Render(&mScale);

    mScale = backup;
    mMaterialChanger.Update(mAnmModel.data);
    RenderCapModel(0);
    return 1;
}

int daKrb_c::Behavior() {
    Vector3 v1;
    Vector3 v2;
    int r;
    int st;

    TrackSilverStar();
    UpdateChaseRadius();
    r = GetCapState();
    if (r == 0)
        return 1;
    if (r == 1) {
        mFlags |= KRB_FLAGS_BASE;
        PoofDust();
    }
    if (mGoombaType != GOOMBA_KING_MINION && mState != STATE_TUMBLE && mEatenByYoshi == 0 &&
        mDeathState == DEATH_NONE && IsTooFarAwayFromPlayer(FX32_CONST(1500)) != 0)
    {
        RefreshCapOwnership();
        return 1;
    }

    if (mDeathState != DEATH_NONE) {
        r = UpdateKillByInvincibleChar(mWithMeshClsn, mAnmModel, KRB_KILL_MODE);
        if (r != 0) {
            if (r == KRB_KILL_RELEASES_CAP) {
                RemoveSelf();
                v1.x = 0;
                v1.y = FX32_CONST(108);
                v1.z = 0;
                ReleaseCap(v1);
                mPos.x = mHomePos.x;
                mPos.y = mHomePos.y;
                mPos.z = mHomePos.z;
                mAngle.x = 0;
                mAngle.y = 0;
                mAngle.z = 0;
                RespawnIfHasCap();
                PayOutReward();
            }
            return 1;
        }
        if (UpdateDeathState() == 0)
            UpdatePose();
        return 1;
    }

    if (UpdateYoshiEatAndHit() != 0)
        return 1;

    if (mState >= STATE_TUMBLE || (mGoombaType == GOOMBA_KING_MINION &&
                                   (int)mAnmModel.file == (int)gKuriboWaitAnimationFile.filePtr)) {
        mAnmModel.speed = FX32_ONE;
    } else {
        int v = FX_Div(mHorzSpeed, mScale.x * 2);
        if (v > FX32_CONST(3))
            v = FX32_CONST(3);
        mAnmModel.speed = v;
    }

    MakeVanishLuigiWork(mdCcAc_c);

    if (mState != STATE_JUMP) {
        PlayFootstepSound();
        (&mAnmModel)->Advance();
    }

    st = mState;
    (this->*sKrbStates[st])();

    {
        u16 *hp = (&mStateTimer);
        *hp += 1;
        if (st != mState)
            *hp = 0;
    }

    ReactToCollision();

    if (mCapId < KRB_NO_CAP)
        UpdatePos(0);
    else
        UpdatePos(&mdCcAc_c);

    if (mDeathState == DEATH_NONE && mState != STATE_JUMP && mState != STATE_TUMBLE) {
        if (IsGoingOffCliff(mWithMeshClsn, FX32_CONST(50), KRB_CLIFF_ANGLE_LIMIT, 0, 1, FX32_CONST(50)) != 0) {
            mPos.x = mSafePos.x;
            mPos.y = mSafePos.y;
            mPos.z = mSafePos.z;
        } else {
            mSafePos.x = mPos.x;
            mSafePos.y = mPos.y;
            mSafePos.z = mPos.z;
        }
    }

    {
        int lvl = mGoombaType;
        if (lvl == GOOMBA_SMALL) {
            UpdateWMClsn(mWithMeshClsn, 0);
        } else if (gCurrentSublevel == SUBLEVEL_BOMBHEI_MAP || gCurrentSublevel == SUBLEVEL_CLOCK_TOWER) {
            if (mTargetHorzSpeed == sWalkSpeedByType[lvl] && mDeathState != DEATH_HIT_20000)
                UpdateWMClsn(mWithMeshClsn, KRB_WMCLSN_FAST);
            else
                UpdateWMClsn(mWithMeshClsn, KRB_WMCLSN_NORMAL);
        } else {
            UpdateWMClsn(mWithMeshClsn, KRB_WMCLSN_NORMAL);
        }
    }

    CheckGroundSurface();
    (&mdCcAc_c)->Clear();
    if (mDeathState == DEATH_NONE)
        (&mdCcAc_c)->Update();
    UpdatePose();
    CheckHazardBelow();

    if (mState == STATE_WALK && !IsOffScreen(this)) {
        if (Vec3_Dist(&mPos, &mStuckCheckPos) < FX32_CONST(10)) {
            mStuckTimer += 1;
            if (mCapId < KRB_NO_CAP && mStuckTimer == KRB_UPDATE_WALK_STUCK_TIMER_FRAMES_LIMIT) {
                BeginJump();
                mUnstickTimer = KRB_BEHAVIOR_UNSTICK_TIMER_FRAMES;
            }
            if (mStuckTimer >= KRB_STUCK_PAYOUT_FRAMES && mUnstickTimer == KRB_BEHAVIOR_UNSTICK_TIMER_FRAMES_LIMIT) {
                PayOutReward();
                SpawnCoin();
                RemoveSelf();
                v2.x = 0;
                v2.y = FX32_CONST(108);
                v2.z = 0;
                ReleaseCap(v2);
                mPos.x = mHomePos.x;
                mPos.y = mHomePos.y;
                mPos.z = mHomePos.z;
                RespawnIfHasCap();
                return 1;
            }
        } else {
            mStuckTimer = 0;
            mStuckCheckPos.x = mPos.x;
            mStuckCheckPos.y = mPos.y;
            mStuckCheckPos.z = mPos.z;
        }
    } else if (mUnstickTimer == 0) {
        mStuckTimer = 0;
    }
    return 1;
}

int daKrb_c::InitResources() {
    int i;

    mRewardType = (param1 >> KRB_REWARD_TYPE_PARAM_SHIFT) & KRB_REWARD_TYPE_PARAM_MASK;
    mStarTracked = -1;
    mHadBank1Cap = (param1 >> KRB_HAD_BANK1_CAP_PARAM_SHIFT) & KRB_HAD_BANK1_CAP_PARAM_MASK;
    mStarID = (param1 >> KRB_STAR_ID_PARAM_SHIFT) & KRB_STAR_ID_PARAM_MASK;

    if (mRewardType == REWARD_SILVER_STAR) {
        mStarTracked = TrackStar(mStarID, 1);
        LoadSilverStarAndNumber();
    } else if (mRewardType == REWARD_SILVER_STAR_IF_CURRENT) {
        LoadSilverStarAndNumber();
    }

    dExtSimpleModel_c::LoadFile(gKuriboModelModelFile);
    for (i = 0; i < KRB_NUM_KURIBO_ANIMATION_FILES; i++)
        dExtFrameCtrl_c::LoadFile(*sKuriboAnimationFiles[i]);

    AddCap((unsigned char)(param1 & KRB_CAP_ID_MASK));

    if ((mCapId & KRB_CAP_ID_MASK) < KRB_NO_CAP)
        param1 = GetParam1() & KRB_PARAM1_2_PARAM_MASK;

    if (DestroyIfCapNotNeeded() == 0)
        return 0;

    if ((&mAnmModel)->SetFile((BMD_File *)(gKuriboModelModelFile.filePtr), 1, -1) == 0)
        return 0;

    if (mShadowModel.InitCylinder() == 0)
        return 0;

    dExtAnmMaterial_c::Prepare(*(BMD_File *)gKuriboModelModelFile.filePtr, sKuriboTumbleMaterialAnimation);
    mMaterialChanger.SetFile(sKuriboTumbleMaterialAnimation, ANIM_PLAY_ONCE, FX32_ONE, 0);

    mCoinType = COIN_PLAIN;

    {
        if (IsActorID(this, ACTOR_KURIBO_S)) {
            mGoombaType = GOOMBA_SMALL;
        } else {
            if (IsActorID(this, ACTOR_KURIBO)) {
                if (param1 == KURIBO_PARAM_KING_MINION_NO_COIN || param1 == KURIBO_PARAM_KING_MINION) {
                    mGoombaType = GOOMBA_KING_MINION;
                    mFlags &= ~MFLAG_CLIP_RENDER;
                    if (param1 == KURIBO_PARAM_KING_MINION_NO_COIN)
                        mCoinType = COIN_NONE;
                } else {
                    mGoombaType = GOOMBA_NORMAL;
                }
            } else {
                mGoombaType = GOOMBA_LARGE;
                LoadBlueCoinModel();
            }
        }
    }

    {
        int scale = sScaleByType[mGoombaType];
        mScale.x = scale;
        mScale.y = scale;
        mScale.z = scale;
    }
    mdCcAc_c.Init(this, mScale.x * KRB_CLSN_UNITS_PER_SCALE, sHitHeightByType[mGoombaType], DCC_ENEMY, KRB_VULN_FLAGS);

    if (mGoombaType == GOOMBA_LARGE)
        mdCcAc_c.vulnFlags &= ~HIT_YOSHI_TONGUE;

    mWithMeshClsn.Init(this, mScale.x * KRB_CLSN_UNITS_PER_SCALE, mScale.x * KRB_CLSN_UNITS_PER_SCALE, 0, 0);
    mWithMeshClsn.StartDetectingWater();

    mMoveFlags = 0;
    mState = STATE_WALK;
    mDeathState = DEATH_NONE;
    mClosestPlayer = 0;
    mDistToPlayer = KRB_DIST_NONE;
    mInitAngleY = mPrevAngle.y;
    mTargetHorzSpeed = sWalkSpeedByType[mGoombaType];
    mHeadingHoldTimer = 0;
    mTargetUniqueID = 0;
    mWanderRerollTimer = 0;
    mStuckTimer = 0;
    mStuckCheckPos.x = mPos.x;
    mStuckCheckPos.y = mPos.y;
    mStuckCheckPos.z = mPos.z;
    mUnstickTimer = 0;
    UpdateChaseRadius();

    mHomePos.x = mPos.x;
    mHomePos.y = mPos.y;
    mHomePos.z = mPos.z;
    mVertAccel = sGravityByType[mGoombaType];
    mTerminalVelocity = -FX32_CONST(50);
    mAnmModel.SetAnim((BCA_File *)gKuriboWalkAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);

    mBounceCount = 0;
    mSavedParam = param1;
    return 1;
}

int daKrb_c::OnYoshiTryEat()
{
    if (IsActorID(this, ACTOR_KURIBO))
        return YOSHI_EAT_HOLD;
    if (IsActorID(this, ACTOR_KURIBO_S))
        return YOSHI_EAT_SWALLOW;
    return YOSHI_EAT_NONE;
}

daKrb_c *daKrb_c_classInit_KURIBO_L() {
    return new daKrb_c();
}

daKrb_c *daKrb_c_classInit_KURIBO_S() {
    return new daKrb_c();
}

daKrb_c *daKrb_c_classInit_KURIBO() {
    return new daKrb_c();
}

SpawnInfo<daKrb_c> g_profile_KURIBO = {
    daKrb_c_classInit_KURIBO,
    0x00c8,
    0x0018,
    0x10000006,
    0x00032000,
    0x00046000,
    0x01000000,
    0x01000000,
};

SpawnInfo<daKrb_c> g_profile_KURIBO_S = {
    daKrb_c_classInit_KURIBO_S,
    0x00c9,
    0x0019,
    0x10000006,
    0x00032000,
    0x00046000,
    0x006a4000,
    0x00800000,
};

SpawnInfo<daKrb_c> g_profile_KURIBO_L = {
    daKrb_c_classInit_KURIBO_L,
    0x00ca,
    0x001a,
    0x10000006,
    0x00064000,
    0x000c8000,
    0x01000000,
    0x01000000,
};

ModelFile gKuriboModelModelFile(ASSET_KURIBO_MODEL_BMD);
ModelFile gKuriboLowModelModelFile(ASSET_KURIBO_LOW_MODEL_BMD);
AnimFile gKuriboWalkAnimationFile(ASSET_KURIBO_WALK_BCA);
AnimFile gKuriboRollingAnimationFile(ASSET_KURIBO_ROLLING_BCA);
AnimFile gKuriboStretchAnimationFile(ASSET_KURIBO_STRETCH_BCA);
AnimFile gKuriboUnbalanceAnimationFile(ASSET_KURIBO_UNBALANCE_BCA);
AnimFile gKuriboRecoverAnimationFile(ASSET_KURIBO_RECOVER_BCA);
AnimFile gKuriboWaitAnimationFile(ASSET_KURIBO_WAIT_BCA);
AnimFile gKuriboRunAnimationFile(ASSET_KURIBO_RUN_BCA);

StateHandler sKrbStates[5] = {
    &daKrb_c::ActWalk,
    &daKrb_c::ActAttackedMario,
    &daKrb_c::ActJump,
    &daKrb_c::ActTumble,
    &daKrb_c::ActPause,
};

SharedFilePtr *const sKuriboAnimationFiles[7] = {
    &gKuriboWalkAnimationFile,         &gKuriboRollingAnimationFile, &gKuriboStretchAnimationFile, &gKuriboUnbalanceAnimationFile,
    &gKuriboRecoverAnimationFile, &gKuriboWaitAnimationFile, &gKuriboRunAnimationFile,
};

char sKuriboMaterialName[12] = "kuribo_all";
extern const u8 sKuriboTumbleMaterialKeys[4] = {0x1f, 0x10, 0x00, 0x00};
extern const u8 sKuriboEatenMaterialKeys[20] = {
    0x00, 0x03, 0x0c, 0x16, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f,
    0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x1f, 0x10, 0x00, 0x00,
};
extern const BMAMaterialRecord sKuriboEatenMaterialRecord = {
    0xffff,
    0,
    (char *)sKuriboMaterialName,
    {
        {1, 1, 0},
        {1, 0, 4},
        {1, 0, 4},
        {1, 0, 0x11},
        {1, 0, 0x11},
        {1, 0, 0x11},
        {1, 0, 0},
        {1, 0, 0},
        {1, 0, 0},
        {1, 0, 0},
        {1, 0, 0},
        {1, 0, 0},
        {1, 0, 4},
    },
};
extern const BMAMaterialRecord sKuriboTumbleMaterialRecord = {
    0xffff,
    0,
    (char *)sKuriboMaterialName,
    {
        {1, 0, 0},
        {1, 0, 0},
        {1, 0, 0},
        {1, 0, 1},
        {1, 0, 1},
        {1, 0, 1},
        {1, 0, 2},
        {1, 0, 2},
        {1, 0, 2},
        {1, 0, 2},
        {1, 0, 2},
        {1, 0, 2},
        {1, 0, 0},
    },
};
BMA_File sKuriboEatenMaterialAnimation = {
    0x11, 0, (u8 *)sKuriboEatenMaterialKeys, 1, 0, (BMAMaterialRecord *)&sKuriboEatenMaterialRecord,
};
BMA_File sKuriboTumbleMaterialAnimation = {
    0x2, 0, (u8 *)sKuriboTumbleMaterialKeys, 1, 0, (BMAMaterialRecord *)&sKuriboTumbleMaterialRecord,
};

extern const u8 sHurtDamageByType[4] = {0, 1, 2, 1};
extern const int sHitHeightByType[4] = {0x28000, 0x64000, 0xe0000, 0x64000};
extern const int sDeathSoundByType[4] = {0x110, 0xd6, 0x111, 0xd6};
extern const int sWalkSpeedByType[4] = {0xaaa, 0x2000, 0x4aaa, 0x6000};
extern const int sGravityByType[4] = {-0xaaa, -0x2000, -0x4aaa, -0x2000};
extern const int sJumpSpeedByType[4] = {0x8000, 0x10000, 0x20000, 0x10000};
extern const int sScaleByType[4] = {0x555, 0x1000, 0x2555, 0x1000};
extern const int sRunSpeedByType[4] = {0xa800, 0x15000, 0x15000, 0x15000};
