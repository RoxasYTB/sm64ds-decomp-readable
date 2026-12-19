#ifndef DAPLY_C_H
#define DAPLY_C_H
#include "base_types.h"
#include "game/actor/game_actor.h"
#include "engine/model/model_shadow.h"
#include "engine/collision/hitbox_actor_position.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/model/model_animated.h"
#include "engine/model/model_texture_pattern.h"
#include "engine/model/model_material_anim.h"
#include "audio/sound_ids.h"

struct Vector3_16f;

struct dExtAnm2Model_c;
struct daShl_c;

enum PlayerCharacter {
    PLAYER_CHAR_MARIO = 0,
    PLAYER_CHAR_LUIGI = 1,
    PLAYER_CHAR_WARIO = 2,
    PLAYER_CHAR_YOSHI = 3
};

#define PLAYER_PARAM_CHAR_MASK 0xff

#define PLAYER_SF_ON_SLIPPERY_FLOOR  0x1
#define PLAYER_SF_MOUTHFUL           0x2
#define PLAYER_SF_CAMERA_ZOOM        0x4
#define PLAYER_SF_TELEPORT_REQUEST   0x8
#define PLAYER_SF_HIT_LEVEL_OBJECT   0x20
#define PLAYER_SF_TALK_PENDING       0x40
#define PLAYER_SF_ANIM_CHANGED       0x80
#define PLAYER_SF_JUMP_BUFFERED      0x100
#define PLAYER_SF_NO_WALL_SLIDE      0x200
#define PLAYER_SF_RELEASE_NO_CONTROL 0x400
#define PLAYER_SF_HELD_BY_MESSAGE    0x800
#define PLAYER_SF_FIRE_IN_MOUTH      0x1000

#define PLAYER_CLSN_GROUND    0x1
#define PLAYER_CLSN_WALL      0x2
#define PLAYER_CLSN_CEILING   0x4
#define PLAYER_CLSN_HEAD_BONK 0x8

#define HURT_KIND_MASK 7
#define HURT_KIND_SMALL 0
#define HURT_KIND_BIG 2
#define HURT_KIND_AIR 4
#define HURT_KIND_AIR_FROM_BEHIND 5
#define HURT_SOURCE_MASK 0xf0
#define HURT_SOURCE_EFFECT 0x10

#define SIGN_ANIM_WAIT        0
#define SIGN_ANIM_WALK        1
#define SIGN_ANIM_SQUAT_START 2
#define SIGN_ANIM_CRAWL_START 3

enum PlayerAnimFlags {
    PLAYER_ANIM_FLAG_LOOP = 0,
    PLAYER_ANIM_FLAG_ONCE = 0x40000000
};

enum PlayerAnimId {
    PLAYER_ANIM_ED_KISS_WAIT = 0x00,
    PLAYER_ANIM_ED_KISS_TO_POSE = 0x01,
    PLAYER_ANIM_E_DOWN = 0x02,
    PLAYER_ANIM_SHF_DIE = 0x03,
    PLAYER_ANIM_S_DIE = 0x04,
    PLAYER_ANIM_GAS_WAIT = 0x05,
    PLAYER_ANIM_GAS_DIE = 0x06,
    PLAYER_ANIM_FALL_DIE = 0x07,
    PLAYER_ANIM_LIE_END = 0x08,
    PLAYER_ANIM_LIE_WAIT = 0x09,
    PLAYER_ANIM_SLEEP_TO_LIE = 0x0a,
    PLAYER_ANIM_SLEEP_END = 0x0b,
    PLAYER_ANIM_SLEEP_WAIT = 0x0c,
    PLAYER_ANIM_SLEEP_START = 0x0d,
    PLAYER_ANIM_DAMAGE_START = 0x0e,
    PLAYER_ANIM_DAMAGE_WAIT = 0x0f,
    PLAYER_ANIM_RETURN_DOWN = 0x10,
    PLAYER_ANIM_E_SHOCK = 0x11,
    PLAYER_ANIM_SDOWN = 0x12,
    PLAYER_ANIM_BKDWN = 0x13,
    PLAYER_ANIM_SHFDN = 0x14,
    PLAYER_ANIM_JFDWN = 0x15,
    PLAYER_ANIM_FIREJMP = 0x16,
    PLAYER_ANIM_FJPEND = 0x17,
    PLAYER_ANIM_CARRY_LOST = 0x18,
    PLAYER_ANIM_STAR_GET = 0x19,
    PLAYER_ANIM_BROAD_JUMP = 0x1a,
    PLAYER_ANIM_BROAD_JUMP_END = 0x1b,
    PLAYER_ANIM_HANDSTAND_JUMP = 0x1c,
    PLAYER_ANIM_HANDSTAND_WAIT = 0x1d,
    PLAYER_ANIM_HANDSTAND_START = 0x1e,
    PLAYER_ANIM_HANDSTAND_END = 0x1f,
    PLAYER_ANIM_HANG_JUMP_UP = 0x20,
    PLAYER_ANIM_HANG_WAIT = 0x21,
    PLAYER_ANIM_HANG_START = 0x22,
    PLAYER_ANIM_HANG_UP = 0x23,
    PLAYER_ANIM_TREE_CLIMB = 0x24,
    PLAYER_ANIM_TREE_POSE = 0x25,
    PLAYER_ANIM_TREE_WAIT = 0x26,
    PLAYER_ANIM_TREE_START = 0x27,
    PLAYER_ANIM_WJMP = 0x28,
    PLAYER_ANIM_WSLD = 0x29,
    PLAYER_ANIM_BACK_JUMP = 0x2a,
    PLAYER_ANIM_BACK_JUMP_END = 0x2b,
    PLAYER_ANIM_SQUAT_WAIT = 0x2c,
    PLAYER_ANIM_SQUAT_START = 0x2d,
    PLAYER_ANIM_SQUAT_END = 0x2e,
    PLAYER_ANIM_CARRY_START = 0x2f,
    PLAYER_ANIM_CARRY_THROW = 0x30,
    PLAYER_ANIM_CARRY_POSE = 0x31,
    PLAYER_ANIM_CARRY_WALK = 0x32,
    PLAYER_ANIM_CARRY_WAIT = 0x33,
    PLAYER_ANIM_RIDE = 0x34,
    PLAYER_ANIM_RIDE_START = 0x35,
    PLAYER_ANIM_BRAKE = 0x36,
    PLAYER_ANIM_BREND = 0x37,
    PLAYER_ANIM_ATTACK1 = 0x38,
    PLAYER_ANIM_ATTACK2 = 0x39,
    PLAYER_ANIM_ATTACK3 = 0x3a,
    PLAYER_ANIM_HIPSR = 0x3b,
    PLAYER_ANIM_HIPAT = 0x3c,
    PLAYER_ANIM_HIPED = 0x3d,
    PLAYER_ANIM_LOST = 0x3e,
    PLAYER_ANIM_RUN = 0x3f,
    PLAYER_ANIM_SLDCT = 0x40,
    PLAYER_ANIM_SLIP = 0x41,
    PLAYER_ANIM_SLIPED = 0x42,
    PLAYER_ANIM_SLPBK = 0x43,
    PLAYER_ANIM_SLPLA = 0x44,
    PLAYER_ANIM_TRNED = 0x45,
    PLAYER_ANIM_TURN = 0x46,
    PLAYER_ANIM_WAIT = 0x47,
    PLAYER_ANIM_WALK = 0x48,
    PLAYER_ANIM_FLY_POSE = 0x49,
    PLAYER_ANIM_JUMP_TO_FLY = 0x4a,
    PLAYER_ANIM_ROLL_JUMP = 0x4b,
    PLAYER_ANIM_ROLL_JUMP_END = 0x4c,
    PLAYER_ANIM_TJMP1 = 0x4d,
    PLAYER_ANIM_TJMP2 = 0x4e,
    PLAYER_ANIM_2JMP1 = 0x4f,
    PLAYER_ANIM_2JMP2 = 0x50,
    PLAYER_ANIM_2JMPED = 0x51,
    PLAYER_ANIM_JMPED = 0x52,
    PLAYER_ANIM_JUMP = 0x53,
    PLAYER_ANIM_LAND = 0x54,
    PLAYER_ANIM_LAEND = 0x55,
    PLAYER_ANIM_ROLL = 0x56,
    PLAYER_ANIM_MONKEY_WAIT_L = 0x57,
    PLAYER_ANIM_MONKEY_WAIT_R = 0x58,
    PLAYER_ANIM_MONKEY_L_TO_R = 0x59,
    PLAYER_ANIM_MONKEY_R_TO_L = 0x5a,
    PLAYER_ANIM_MONKEY_START = 0x5b,
    PLAYER_ANIM_WALL_WALK_L = 0x5c,
    PLAYER_ANIM_WALL_WALK_R = 0x5d,
    PLAYER_ANIM_WALL_WAIT = 0x5e,
    PLAYER_ANIM_SPIN_JUMP = 0x5f,
    PLAYER_ANIM_SPIN_JUMP_END = 0x60,
    PLAYER_ANIM_SOFT_STEP = 0x61,
    PLAYER_ANIM_CRAWL_END = 0x62,
    PLAYER_ANIM_CRAWL = 0x63,
    PLAYER_ANIM_CRAWL_START = 0x64,
    PLAYER_ANIM_PUSH = 0x65,
    PLAYER_ANIM_SLIDING_KICK_END = 0x66,
    PLAYER_ANIM_SLIDING_KICK = 0x67,
    PLAYER_ANIM_ROLL_KICK = 0x68,
    PLAYER_ANIM_SFBDN = 0x69,
    PLAYER_ANIM_SFFDN = 0x6a,
    PLAYER_ANIM_PUTON_CAP = 0x6b,
    PLAYER_ANIM_Y_EAT = 0x6c,
    PLAYER_ANIM_Y_EAT_OUT = 0x6d,
    PLAYER_ANIM_Y_EAT_FAIL = 0x6e,
    PLAYER_ANIM_Y_EAT_SUCCESS = 0x6f,
    PLAYER_ANIM_Y_LAY_EGG = 0x70,
    PLAYER_ANIM_STRUGGLE = 0x71,
    PLAYER_ANIM_SHOOT_TO_FLY = 0x72,
    PLAYER_ANIM_SHOOT = 0x73,
    PLAYER_ANIM_SDROP_LEG = 0x74,
    PLAYER_ANIM_SDROP_LEG_WAIT = 0x75,
    PLAYER_ANIM_SDROP_LEG_END = 0x76,
    PLAYER_ANIM_SDROP_HIP_END = 0x77,
    PLAYER_ANIM_SDROP_HIP = 0x78,
    PLAYER_ANIM_SDROP_HIP_WAIT = 0x79,
    PLAYER_ANIM_SDROP_HEAD_END = 0x7a,
    PLAYER_ANIM_SDROP_HEAD_WAIT = 0x7b,
    PLAYER_ANIM_SDROP_HEAD = 0x7c,
    PLAYER_ANIM_SDROP_WAIT = 0x7d,
    PLAYER_ANIM_SDROP_WALK = 0x7e,
    PLAYER_ANIM_P_KOOPA_THROW = 0x7f,
    PLAYER_ANIM_P_KOOPA_H_WAIT = 0x80,
    PLAYER_ANIM_P_KOOPA_HOLD = 0x81,
    PLAYER_ANIM_FALL_SAND = 0x82,
    PLAYER_ANIM_SWIM_DIE = 0x83,
    PLAYER_ANIM_DROWN_DIE = 0x84,
    PLAYER_ANIM_RETURN_STAR = 0x85,
    PLAYER_ANIM_N_CARRY_START = 0x86,
    PLAYER_ANIM_N_CARRY_WAIT = 0x87,
    PLAYER_ANIM_N_CARRY_WALK = 0x88,
    PLAYER_ANIM_N_CARRY_POSE = 0x89,
    PLAYER_ANIM_N_CARRY_PUT = 0x8a,
    PLAYER_ANIM_N_CARRY_LOST = 0x8b,
    PLAYER_ANIM_DOOR_PUSH = 0x8c,
    PLAYER_ANIM_DOOR_PULL = 0x8d,
    PLAYER_ANIM_H_CARRY_START = 0x8e,
    PLAYER_ANIM_H_CARRY_WALK = 0x8f,
    PLAYER_ANIM_H_CARRY_WAIT = 0x90,
    PLAYER_ANIM_H_CARRY_THROW = 0x91,
    PLAYER_ANIM_STAR_OPEN = 0x92,
    PLAYER_ANIM_KEY_OPEN = 0x93,
    PLAYER_ANIM_KEY_GET = 0x94,
    PLAYER_ANIM_COLD_WAIT_START = 0x95,
    PLAYER_ANIM_COLD_WAIT = 0x96,
    PLAYER_ANIM_COLD_WAIT_END = 0x97,
    PLAYER_ANIM_PUTON_T_CAP = 0x98,
    PLAYER_ANIM_FIRST_CHANGE = 0x99,
    PLAYER_ANIM_SCALE_UP = 0x9a,
    PLAYER_ANIM_SU_JUMP_END = 0x9b,
    PLAYER_ANIM_SU_JUMP = 0x9c,
    PLAYER_ANIM_SU_WALK_END = 0x9d,
    PLAYER_ANIM_SU_WALK = 0x9e,
    PLAYER_ANIM_SU_WALK_START = 0x9f,
    PLAYER_ANIM_SU_WAIT = 0xa0,
    PLAYER_ANIM_SU_HIPED = 0xa1,
    PLAYER_ANIM_SU_HIPAT = 0xa2,
    PLAYER_ANIM_SU_HIPSR = 0xa3,
    PLAYER_ANIM_SU_RUN = 0xa4,
    PLAYER_ANIM_RETURN_NOCAP = 0xa5,
    PLAYER_ANIM_SWIM = 0xa6,
    PLAYER_ANIM_SWIM_IN = 0xa7,
    PLAYER_ANIM_SWIM_WAIT = 0xa8,
    PLAYER_ANIM_PADDLE1 = 0xa9,
    PLAYER_ANIM_PADDLE2 = 0xaa,
    PLAYER_ANIM_PADDLE_END = 0xab,
    PLAYER_ANIM_SWIM_STAR_GET = 0xac,
    PLAYER_ANIM_SWIM_DAMAGE = 0xad,
    PLAYER_ANIM_SWIM_ATTACK = 0xae,
    PLAYER_ANIM_SWIM_CARRY = 0xaf,
    PLAYER_ANIM_PADDLE_CARRY = 0xb0,
    PLAYER_ANIM_SWIM_THROW = 0xb1,
    PLAYER_ANIM_OP_GO = 0xb2,
    PLAYER_ANIM_OP_WAIT = 0xb3,
    PLAYER_ANIM_Y_OP_SIT_WAIT = 0xb4,
    PLAYER_ANIM_Y_OP_STAND_WAIT = 0xb5,
    PLAYER_ANIM_W_OP_POINT = 0xb6,
    PLAYER_ANIM_ED_WAIT = 0xb7,
    PLAYER_ANIM_ED_LOOK_LEFT = 0xb8,
    PLAYER_ANIM_ED_LOOK_LEFT_WAIT = 0xb9,
    PLAYER_ANIM_ED_LOOK_LEFT_END = 0xba,
    PLAYER_ANIM_ED_NOD = 0xbb,
    PLAYER_ANIM_ED_PUTUP_WAIT = 0xbc,
    PLAYER_ANIM_ED_CAP_OFF = 0xbd,
    PLAYER_ANIM_ED_CAP_OFF_WAIT = 0xbe,
    PLAYER_ANIM_ED_WAVE = 0xbf,
    PLAYER_ANIM_ED_FLY_START = 0xc0,
    PLAYER_ANIM_ED_FLY = 0xc1,
    PLAYER_ANIM_COUNT = 0xc2
};

enum PlayerNoControlKind {
    PLAYER_NOCTRL_STAR_EXIT = 0x00,
    PLAYER_NOCTRL_STAR_STAY = 0x01,
    PLAYER_NOCTRL_COLLECT = 0x02,
    PLAYER_NOCTRL_KEY_EXIT = 0x03,
    PLAYER_NOCTRL_FACE_CAMERA = 0x04,
    PLAYER_NOCTRL_WATCH_EVENT = 0x05,
    PLAYER_NOCTRL_WARP = 0x06,
    PLAYER_NOCTRL_ENTER_DOOR = 0x07,
    PLAYER_NOCTRL_CHANGE_CAP = 0x08,
    PLAYER_NOCTRL_BOO_CAGE = 0x09,
    PLAYER_NOCTRL_ENTER_STAR_DOOR = 0x0a,
    PLAYER_NOCTRL_UNLOCK_KEY_DOOR = 0x0b,
    PLAYER_NOCTRL_WAIT_BEFORE_WALK = 0x0c,
    PLAYER_NOCTRL_MEGA_GROW = 0x0d,
    PLAYER_NOCTRL_UNLOCK_STAR_DOOR = 0x0e,
    PLAYER_NOCTRL_PUT_CAP_BACK_ON = 0x0f,
    PLAYER_NOCTRL_CHARACTER_INTRO = 0x10,
    PLAYER_NOCTRL_WHITE_DOOR_STAR = 0x11,
    PLAYER_NOCTRL_HEAD_TRACK_TARGET = 0x12,
    PLAYER_NOCTRL_WAIT_FOR_BIG_DOOR = 0x13,
    PLAYER_NOCTRL_KIND_COUNT = 0x14
};

enum PlayerNoControlStep {
    PLAYER_NOCTRL_STEP_LAND = 0,
    PLAYER_NOCTRL_STEP_STAR_EXIT = 1,
    PLAYER_NOCTRL_STEP_COLLECT_END = 2,
    PLAYER_NOCTRL_STEP_STAND_AFTER_LANDING = 3,
    PLAYER_NOCTRL_STEP_HEAD_TURN = 4,
    PLAYER_NOCTRL_STEP_HEAD_TURN_END = 5,
    PLAYER_NOCTRL_STEP_STAND = 6,
    PLAYER_NOCTRL_STEP_ENTER_DOOR_PUSH = 7,
    PLAYER_NOCTRL_STEP_ENTER_DOOR_PULL = 8,
    PLAYER_NOCTRL_STEP_CHANGE_CAP = 9,
    PLAYER_NOCTRL_STEP_FIRST_CAP_EVENT = 10,
    PLAYER_NOCTRL_STEP_BOO_CAGE_RISE = 11,
    PLAYER_NOCTRL_STEP_BOO_CAGE_SHRINK = 12,
    PLAYER_NOCTRL_STEP_BOO_CAGE_FALL = 13,
    PLAYER_NOCTRL_STEP_WAIT_BEFORE_WALK = 14,
    PLAYER_NOCTRL_STEP_WALK_INTO_STAR_DOOR = 15,
    PLAYER_NOCTRL_STEP_UNLOCK_KEY_DOOR = 16,
    PLAYER_NOCTRL_STEP_MEGA_GROW = 17,
    PLAYER_NOCTRL_STEP_UNLOCK_STAR_DOOR = 18,
    PLAYER_NOCTRL_STEP_WAIT_FOR_BIG_DOOR = 19,
    PLAYER_NOCTRL_STEP_OPEN_MESSAGE = 20,
    PLAYER_NOCTRL_STEP_WAIT_MESSAGE = 21,
    PLAYER_NOCTRL_STEP_PUT_CAP_ON_LAND = 22,
    PLAYER_NOCTRL_STEP_PUT_CAP_ON = 23,
    PLAYER_NOCTRL_STEP_DOOR_REWARD = 24,
    PLAYER_NOCTRL_STEP_FIRST_CHANGE = 25,
    PLAYER_NOCTRL_STEP_HEAD_TRACK = 26
};

enum PlayerTalkStep {
    PLAYER_TALK_STEP_TURN = 0,
    PLAYER_TALK_STEP_OPEN_MESSAGE = 1,
    PLAYER_TALK_STEP_READ = 2,
    PLAYER_TALK_STEP_HELD_BY_ACTOR = 3,
    PLAYER_TALK_STEP_END = 4,
    PLAYER_TALK_STEP_END_DELAYED = 5,
    PLAYER_TALK_STEP_RELEASE = 6,
    PLAYER_TALK_STEP_RELEASE_DELAYED = 7,
    PLAYER_TALK_STEP_FADE_MUSIC = 8
};

enum PlayerWaitStep {
    PLAYER_WAIT_STEP_STAND = 0,
    PLAYER_WAIT_STEP_FALL_ASLEEP = 1,
    PLAYER_WAIT_STEP_ASLEEP = 2,
    PLAYER_WAIT_STEP_LIE_DOWN = 3,
    PLAYER_WAIT_STEP_LYING = 4,
    PLAYER_WAIT_STEP_SHIVER_START = 5,
    PLAYER_WAIT_STEP_SHIVER = 6,
    PLAYER_WAIT_STEP_TIRED_START = 7,
    PLAYER_WAIT_STEP_TIRED = 8,
    PLAYER_WAIT_STEP_END = 9,
    PLAYER_WAIT_STEP_IN_GAS = 10
};

enum PlayerSwimStep {
    PLAYER_SWIM_STEP_ENTER = 0,
    PLAYER_SWIM_STEP_IDLE = 1,
    PLAYER_SWIM_STEP_STROKE1 = 2,
    PLAYER_SWIM_STEP_KICK = 3,
    PLAYER_SWIM_STEP_STROKE2 = 4,
    PLAYER_SWIM_STEP_ATTACK_START = 5,
    PLAYER_SWIM_STEP_ATTACK = 6,
    PLAYER_SWIM_STEP_GRAB = 7,
    PLAYER_SWIM_STEP_CARRY = 8,
    PLAYER_SWIM_STEP_THROW = 9
};

enum PlayerYoshiPowerStep {
    PLAYER_YOSHI_STEP_TONGUE_OUT = 0,
    PLAYER_YOSHI_STEP_TONGUE_BACK = 1,
    PLAYER_YOSHI_STEP_TONGUE_REWIND = 2,
    PLAYER_YOSHI_STEP_SWALLOW = 3,
    PLAYER_YOSHI_STEP_SPIT = 4,
    PLAYER_YOSHI_STEP_BREATHE_FIRE = 5,
    PLAYER_YOSHI_STEP_THROW_EGG = 6
};

enum PlayerInYoshiMouthStep {
    PLAYER_MOUTH_STEP_EATEN = 0,
    PLAYER_MOUTH_STEP_HIDDEN = 1,
    PLAYER_MOUTH_STEP_SPAT_OUT = 2,
    PLAYER_MOUTH_STEP_IN_EGG = 3
};

enum PlayerBowserTailStep {
    PLAYER_KOOPA_STEP_GRAB = 0,
    PLAYER_KOOPA_STEP_SWING = 1,
    PLAYER_KOOPA_STEP_THROW = 2
};

enum PlayerClimbStep {
    PLAYER_CLIMB_STEP_GRAB = 0,
    PLAYER_CLIMB_STEP_HOLD = 1
};

struct daPly_c : dActor_c {
    struct State {
        int (daPly_c::*mInit)();
        int (daPly_c::*mMain)();
        int (daPly_c::*mCleanup)();
    };

    u8  pad_0d4[0x8];

    struct Models {
        dExtAnm2Model_c *mBodyModels[5];

        dExtAnmModel_c mAnmModel1;

        dExtSimpleModel_c *mHeadModels[8];

        dExtAnmModel_c mAnmModel2;

        dExtSimpleModel_c *mSleepBubbleModel;

        dExtAnmTexPat_c mTexSeqBody[4];
        dExtAnmMaterial_c mMatChanger[2];
        dExtAnmTexPat_c mTexSeqPlayer[2];

        int *mBodyTexParams[4];
        int *mHeadTexParams[8];
    } mModels;

    dExtShadowModel_c mShadowModel;

    dCcAcPos_c mdCcAcPos_c;

    dCcAcPos_c mAttackClsn;
    daShl_c *mRidingShell;
    dActor_c *mHeldObj;
    dActor_c *mGrabbedByActor;
    dActor_c *mObjInMouth;
    dActor_c *mAttachedActor;

    fBase_c *mTalkActor;

    dActor_c *mLineClsnActor;

    State *mState;

    State *mPrevState;

    State *mRequestedState;

    dCc_c *mClimbClsn;

    dBgCh_Actr mMeshClsn;

    Vector3 mSpawnPos;
    Vector3 mPreClsnPos;

    Vector3 mFloorNormal;

    Vector3 mWallNormal;

    Vector3 mSleepBubbleScale;

    Vector3 *mTrailPos;
    u8 *mTrailFlags;

    u16 mHeadBoneRot[3];
    u8 pad_586[0x2];
    dActor_c **mHeldObjQueue;

    union Matrix4x3 mHeldObjMatrix;

    union Matrix4x3 mShadowMatrix;

    union Matrix4x3 mHeadMatrix;

    s32 mVsYoshiMaterialParam;
    s32 mLoopingSoundHandle;
    s32 mSurfaceSoundHandle;
    s32 mParticle1;
    s32 mParticle2;
    s32 mParticle3;

    s32 mWaterMoveParticle;
    s32 mWaterStillParticle;
    u32 mCharFileBase;
    s32 mPrevVertSpeed;
    s32 mGroundY;

    s32 mProbedGroundY;

    s32 mWaterSurfaceY;

    s32 mToxicSurfaceY;

    s32 mTongueHitDist;

    s32 mFloorClass;
    s32 mFloorCameraBehavior;
    s32 mFloorViewID;
    s32 mSurfaceType;

    s32 mProbedSurfaceType;

    s32 mGroundSoundType;
    s32 mFloorPathID;
    s32 mHurtDamage;

    u32 mPowerupMusic;
    u32 mStateMusic;
    u32 mPlayingMusic;
    s32 mPeakY;
    s32 mAttachOffsetY;
    s32 mSinkDepth;

    s32 mModelOffsetY;
    s32 mModelOffsetZ;
    s16 mSpawnAngleY;

    s16 mFloorAngle;
    s16 mAngleYSpeed;

    s16 mAngleXSpeed;
    u16 mInvincibleTimer;
    u16 mPrevAreaId;
    u16 mStateTimer;
    u16 mStateWaitTimer;

    u16 mJumpComboTimer;
    u16 mPunchKickCooldown;

    u16 mStickGraceTimer;
    u16 mPowerupTimer;
    u16 mCrouchTimer;

    u16 mScaleAnimTimer;
    u16 mHoldHeavyTimer;

    u16 mClimbCooldown;
    u16 mWalkTimer;

    u16 mWaterRunTimer;
    u16 mQuicksandRunTimer;

    u16 mFireTimer;

    u16 mBalloonTimer;

    u16 mMegaTimer;

    u16 mQuicksandJumpTimer;
    u16 mMouthHoldTimer;
    u16 mTeleportTimer;

    u16 mAirDrainCounter;
    u16 mUnusedJumpWord;
    u16 mStateFlags;
    u16 mMegaKillCount;
    s16 mDesiredAngleY;
    s16 mPrevDesiredAngleY;
    s16 mPreClsnAngleY;
    u8  mPlayerNo;
    u8  mCharacter;
    u8  pad_6da[0x1];
    u8  mBodyModelId;
    u8  mPrevCharacter;
    u8  mHatCharacter;
    u8  mIsAirborne;
    u8  mLandSoundPlayed;

    u8 mIsBraking;
    u8  mJumpComboStage;
    u8  mPunchKickStep;
    u8  mStateStep;
    u8  mIsSlidingOnGround;
    u8  mStateWork;
    u8  mStatePhase;
    u8  mSlideStoppedTimer;
    u8  mTeleportId;
    u8  mClsnFlags;

    u8 mWaterRunLatch;
    u8 mQuicksandRunFlags;

    u8 mDetectWater;

    u8 mDashBoostTimer;

    u8  mUnusedYoshiPowerFlag;
    u8 pad_6ef[0x1];

    u16 mTurnRamp;

    u8 mScaleAnimStep;
    u8 mScaleAnimKind;

    u8 mFireBreaths;
    u8  mOpacity;
    u8  mIsControlDisabled;
    u8  mSwimMusicPushed;

    u8 mIsFire;
    u8  mIsMetal;

    u8 mDrawnIsMetal;
    u8  mIsVanish;
    u8  mPlayerTexFrame;
    u8  mIsBalloon;
    u8 mDrawnIsBalloon;
    u8  mHasWings;
    u8 mDrawnHasWings;
    u8 mDrawnHasNoCap;

    u8 mPowerupBlinkOn;
    u8  mIsMega;
    u8  mEggParams;
    u8  pad_705[0x1];
    u8  mIsUnderwater;
    u8  mIsInShallowWater;

    u8 mIsTakingDamage;
    u8  mIsNoControl;
    u8  mNoCtrlKind;
    u8  mIsOpeningBigDoor;
    u8  mStateArg;
    u8  mIsFallScreaming;
    u8  mSlideType;

    u8 mSnapToFloor;

    u8 mIsWalkPace;

    u8 mLevelEntryDone;
    u8  mIsInAirState;
    u8  mIsBodyClsnEnabled;
    u8  mUseAltBodyModel;
    u8  mUseFarCamera;

    u8 mSkipGroundUpdate;

    u8 mHideShadow;
    u8  mLoadedResourceFlags;
    s8  mKeyModelId;
    u8  mHasNoCap;
    u8  mJumpedFromQuicksand;

    u8 mGroundSubSoundActive;

    u8 mDamageTickTimer;

    u8 mEventId;
    u8 mEventStep;
    u8 mEventWait;
    u8  mSleepStage;

    u8 mRestoreMusicVolume;

    u8 mMuteSleepVoice;

    u8 mOwlFarCamera;

    u8 mPlayMusicAfterTalk;

    u8 mAttackClashed;

    u8 mAnimScriptId;
    u8 mAnimScriptStep;
    u8 pad_729[0x3];

    dActor_c *mCapActor;

    u8 mSplineKeyframe;
    u8 pad_731[0x3];
    s32 mSplineKeyframeFraction;
    s32 mSplineState;
    u16 mCapFlags;

    u16 mCapTimer;

    u16 mCapPaletteBlend;

    u8 mHeadRotMode;

    u8 mRootMotionMode;

    Vector3 mStateTarget;

    Vector3 mStateAnchor;

    s16 mSpineRot[3];

    s16 mHeadRot[3];

    static State ST_WAIT;
    static State ST_OWL;

    daPly_c();
    virtual ~daPly_c();
    virtual s32  InitResources();
    virtual s32  CleanupResources();
    virtual s32  Behavior();
    virtual s32  Render();
    virtual void OnPendingDestroy();
    virtual int  OnYoshiTryEat();       

    int Burn();
    int CanEnterDoor(const u8 door);
    int CanPause();
    int CanWarp();
    int DropActor();
    int FinishedAnim();
    int GetHealth();
    int GetHurtState();
    int GetTalkState();
    int HasFinishedTalking();
    int HasNoCap();
    int Heal(const int amt);
    int Hurt(const Vector3 &, const u32, const fx32, const u8, const u8, const u8);
    int IsAnim(const u32 a);
    int IsBeingShotOutOfCannon();
    int IsCollectingCap();
    int IsDiving();
    int IsEnteringLevel();
    int IsFrontSliding();
    int IsInAir();
    int IsInsideOfCannon();
    int IsOnShell();
    int IsOpeningDoorWithStar();

    int ChangeState(State &state);
    bool IsState(State &state);
    int IsStateEnteringLevel();
    int JumpIntoBooCage(Vector3 & v_);
    int LostGrabbedObject();
    int SetNoControlState(const u8 a_, const int b, const u8 c_);
    int Shock(const u32 j);

    int ShowMessage(fBase_c &a_, const u32 b, const Vector3 *v, const u8 d_, const u8 e_);
    int ShowMessage2(fBase_c &actor_, const u32 msg, const Vector3 *pos, const u8 d_, const u8 e_);
    int St_BackFlip_Init();
    int St_Balloon_Cleanup();
    int St_Balloon_Init();
    s32 St_Balloon_Main();
    int St_Bonk_Init();
    int St_Bonk_Main();
    int St_BowserEarthquake_Init();
    int St_BowserEarthquake_Main();
    int St_BurnFire_Init();
    int St_BurnFire_Main();
    int St_BurnLava_Init();
    int St_BurnLava_Main();
    int St_ButtSlide_Init();
    int St_ButtSlide_Main();
    int St_CameraZoom_Cleanup();
    int St_CameraZoom_Init();
    int St_CameraZoom_Main();
    int St_Cannon_Cleanup();
    int St_Cannon_Init();
    int St_Cannon_Main();
    int St_CeilingGrate_Init();
    int St_CeilingGrate_Main();

    int StartClimb(dCc_c *);
    int St_Climb_Cleanup();
    int St_Climb_Init();
    int St_Climb_Main();
    int St_Crawl_Init();
    int St_Crawl_Main();
    int St_CrazedCrate_Cleanup();
    int St_CrazedCrate_Init();
    int St_CrazedCrate_Main();
    int St_Crouch_Init();
    int St_Crouch_Main();
    int St_DeadHit_Init();
    int St_DeadHit_Main();
    int St_DeadPit_Init();
    int St_DeadPit_Main();
    int St_DebugFly_Init();
    int St_DebugFly_Main();
    int St_Dive_Init();
    int St_DizzyStars_Cleanup();
    int St_DizzyStars_Init();
    int St_DizzyStars_Main();
    int St_Electrocute_Init();
    int St_Electrocute_Main();
    int St_EndingFly_Init();
    int St_EndingFly_Main();
    int St_Fall_Init();
    int St_Fall_Main();
    int St_Fly_Init();
    int St_Fly_Main();
    int St_GrabBowserTail_Cleanup();
    int St_GrabBowserTail_Init();
    int St_GrabBowserTail_Main();
    int St_Grabbed_Cleanup();
    int St_Grabbed_Init();
    int St_Grabbed_Main();
    int St_GroundPound_Cleanup();
    int St_GroundPound_Init();
    int St_GroundPound_Main();
    int St_HeadstandJump_Init();
    int St_Headstand_Init();
    int St_Headstand_Main();
    int St_HoldHeavy_Init();
    int St_HoldHeavy_Main();
    int St_HoldLight_Cleanup();
    int St_HoldLight_Init();
    int St_HoldLight_Main();
    int St_HurtWater_Init();
    int St_HurtWater_Main();
    int St_Hurt_Cleanup();
    int St_Hurt_Init();
    int St_Hurt_Main();

    int St_InYoshiMouth_Cleanup();
    int St_InYoshiMouth_Init();
    int St_InYoshiMouth_Main();
    int St_JumpQuicksand_Init();
    int St_JumpQuicksand_Main();
    int St_Jump_Init();
    int St_Jump_Main();
    int St_Land_Init();
    int St_Land_Main();
    s32 St_Null_Cleanup();
    int St_Null_Init();
    s32 St_Null_Main();
    int St_LedgeGrab_Init();
    int St_LedgeGrab_Main();
    int St_LedgeHang_Cleanup();
    int St_LedgeHang_Init();
    int St_LedgeHang_Main();
    s32 St_LevelEnter_Cleanup();
    int St_LevelEnter_Init();
    int St_LevelEnter_Main();
    int St_LongJump_Init();
    int St_LongJump_Main();
    int St_MetalWaterGround_Init();
    int St_MetalWaterGround_Main();
    int St_MetalWaterWater_Init();
    int St_MetalWaterWater_Main();
    int St_NoControl_Cleanup();
    int St_NoControl_Init();
    int St_NoControl_Main();
    int St_OnWall_Init();
    int St_OnWall_Main();
    int St_OpeningWakeUp_Init();
    int St_OpeningWakeUp_Main();
    int St_Owl_Cleanup();
    int St_Owl_Init();
    int St_Owl_Main();
    int St_PunchKick_Init();
    int St_PunchKick_Main();
    int St_Respawn_Init();
    int St_Respawn_Main();
    int St_Shell_Cleanup();
    int St_Shell_Init();
    int St_Shell_Main();
    int St_SideFlip_Init();
    int St_SideFlip_Main();
    int St_SlideKickRecover_Init();
    int St_SlideKick_Init();
    int St_SlideKick_Main();
    int St_SlopeJump_Init();
    int St_SlopeJump_Main();
    int St_SmallLaunchUp_Init();
    int St_SmallLaunchUp_Main();
    int St_Spin_Cleanup();
    int St_Spin_Init();
    int St_Spin_Main();
    int St_Squish_Cleanup();
    int St_Squish_Init();
    int St_Squish_Main();
    int St_StomachSlide_Init();
    int St_StomachSlide_Main();
    int St_StuckInGround_Init();
    int St_StuckInGround_Main();
    int St_Swallow_Init();
    int St_Swallow_Main();
    int St_SweepKick_Init();
    int St_SweepKick_Main();
    int St_Swim_Cleanup();
    int St_Swim_Init();
    int St_Swim_Main();
    int St_SwingPlayer_Cleanup();
    int St_SwingPlayer_Init();
    int St_SwingPlayer_Main();
    int St_Talk_Cleanup();
    int St_Talk_Init();
    int St_Talk_Main();
    int St_Teleport_Init();
    int St_Teleport_Main();
    int St_Throw_Init();
    int St_Throw_Main();
    int St_Thrown_Cleanup();
    int St_Thrown_Init();
    int St_Thrown_Main();
    int St_TornadoSpin_Init();
    int St_TornadoSpin_Main();
    int St_TurnAround_Init();
    int St_TurnAround_Main();
    int St_WaitQuicksand_Init();
    int St_WaitQuicksand_Main();
    int St_Wait_Cleanup();
    int St_Wait_Init();
    int St_Wait_Main();
    int St_Walk_Init();
    int St_Walk_Main();
    int St_WallJump_Init();
    int St_WallJump_Main();
    int St_WallSlide_Init();
    int St_WallSlide_Main();
    int St_WaterJump_Init();
    int St_WindCarry_Init();
    int St_WindCarry_Main();
    int St_YoshiPower_Cleanup();
    int St_YoshiPower_Init();
    int St_YoshiPower_Main();
    int StartTalk(fBase_c &actor_, const bool b_);
    int TryEnterStarDoor(Vector3 &pos_, const s16 kind);
    int TryExitWhiteDoorWithStar();
    int TryGrab(dActor_c & actor_);
    int TryTalkToDoor(const u8 a);
    int TryTalkToKeyDoor();
    int ReleaseFromTalk(const u16 x);
    int CrushFromAbove(const u32 arg_);
    int IsInNoControlKind(const u8 h);
    int EndWatchEvent(const u8 a);
    int IsUnlockingKeyDoor();
    int GetCameraZoomState();
    u32 GetBodyModelID(u32 a, bool b_) const;
    void BlowAway(const s16 v);
    void Bounce(const fx32);
    void SpinBounce(const fx32);
    void EnterWhirlpool();
    int EnterTornado(dActor_c *);
    int EatenByBubba(dActor_c *);
    int EatenByYoshi(daPly_c *);
    int IsGroundPounding();
    dExtAnm2Model_c *GetBodyModel();
    void IncMegaKillCount();
    void InitBalloonMario();
    void InitFireYoshi();
    void InitMetalWario();
    void InitVanishLuigi();
    void InitWingFeathers(const bool b_);
    void OpenBigDoor();
    void PlayMammaMiaSound();
    void RegisterEggCoinCount(const u32 count, const bool b2, const bool b3);
    void SetAnim(const u32, const int, const fx32, const u16);
    void SetNewHatCharacter(const u32 p1, const u32 p2, const bool p3);
    void SetRealCharacter(const u32 chr_);
    void TurnOffToonShading(const u32 j);

    int Despawn(u8 *, const int, const int);
    int SetWalkSpeed(u8 *, const int, const int);
    int TurnToAngle(u8 *, const int, const int);
    void ChangeAnimScript(const u32);
    int SetAnimScript(u8 *, const int, const int);
    int KnockAway(u8 *, const int, const int);
    int GiveWingsCommand(u8 *, const int, const int);
    int PressButtons(u8 *, const int, const int);
    int PlayBank3Sound(u8 *, const int, const int);
    int PlayBank0Sound(u8 *, const int, const int);
    int PlayVoice(u8 *, const int, const int);
    int FallAsleepCommand(u8 *, const int, const int);
    int SetActorFlagsCommand(u8 *, const int, const int);
    int WalkToPos(u8 *, const int, const int);
    int SetPoseFromRecord(u8 *, const int, const int);
    int RunCommand(u8 *, const int, const int);

    void EndStateMusic(const u32);
    void StartStateMusic(const u32);
    void EndPowerupMusic(const u32);
    void StartPowerupMusic(const u32);

    void UpdateWalkAnim();
    int HideInYoshiMouth();
    int TryEnterBurnLavaState();
    int GetEggWobble(u8 *, u8 *);
    int IsInsideEgg();
    int CheckTongueHit();
    dActor_c *FindEatTarget();
    void ClearMouthObject();
    void ResetYoshiMouthAnim();
    int BlowOffCap();
    int DropStar();
    void UpdateDizzyStars();
    int ThrowHeldObj();
    void SetTongueAttackClsn();

    void SplineGetWeights(fx32 *);
    void ClearClimbCollider();
    void LeaveShellRide();
    void StartPaddleEnd();
    void StartSwimAttackAnim();
    void StartPaddleStroke2();
    void StartPaddleStroke1();
    void PlayLandingEffects();
    int TongueWallProbe();
    void StartHurtFallAnim();
    int DropHeldObj();
    void UpdateScaleAnim();
    int TryEnterCannonState();
    int TryEnterBigFallLanding();
    void PlayCharacterSound();

    void EndAllPowerups();
    void ReleaseHeldAndMouthObjs(const int);
    void ClearHeldObjQueue();
    void EndMega();
    void EndMetal();
    void EndVanish();
    void InitMega();
    void UpdateCharacterChange();
    int IsChangingCap();
    void StartCapChange();
    int CountMashInputs();
    int GetHeadModelID(const int, const int);
    void UpdateYoshiTrail();
    void SetVertSpeedByCharFactor(const fx32);
    void UpdatePosWithSurfaceForces(dCc_c *);
    int LoopEndlessStairs();
    void SpawnMegaFootstep();
    void SpawnGroundDust();
    void PlaySlideSoundAndDust();
    void SpawnMegaLandingPuff();
    int ApplyCurrentFlow();
    int UpdateQuicksand();
    int ApplyFloorPathPush(const int);
    int GetFloorClass();
    void BeginSliding(const u32);
    int ShouldBeginSliding();
    int IsFacingDownhill();
    int ApplySlopeAccel();
    int SnapToSlideGround();
    int UpdateSliding(const int);
    int FloorIsSlippery();
    int CheckWaterEntry(const int);
    int CheckGroundEvents();

    void UpdateGroundSubSound();
    void UpdateToxicDamage();
    void ProbeSurfaces();
    void SetFloorSurfaceInfo(const dBgPi &);
    int IsWallAhead(const int, const int);
    int TryEnterOnWall(const int);
    int TryEnterWallSlide(const int);
    void StartWallBonk(const int);
    int TryWallBonk(const int);
    int CheckWallHit();
    int SnapToFloor();
    void UpdateMeshCollision(const int);
    void ArmQuicksandRunTimer();
    void ArmWaterRunTimer();
    void UpdateGroundCollision();
    void CheckWarpRequest();
    void PlayLandingSoundOnce();
    int AnimSplinePoll(int *);
    void AnimSplineInit();
    void SpawnJumboStarFlyParticles(const Vector3 *);
    void JumboStarCutsceneFlying();
    int JumboStarCutsceneTakingOff();
    void JumboStarCutsceneFalling();
    void AdvanceCutsceneStep();
    int StartOpeningWait();
    int UpdateEvent();
    void StartEvent(const u32);
    int TryStartLevelEntryEvent();
    int TurnTowardStateTarget();
    void SpawnStuckInGroundParticles();
    int CheckDeathBarrier();
    void CheckFellOutOfWorld();
    int Die(const int);
    int CastVerticalLine(const int, const int, int *);
    int TryEnterSquishState();
    int GetCeilingHeight(const int);
    int TrySnapToGround();
    int CheckSquishGround();
    int TryEnterTeleportState();
    void UpdateLevelEnterShowKey();

    void LaunchLevelEnter();
    void UpdateLevelEnterFlyIn();
    void FinishLevelEnter();
    void UpdateLevelEnterLanding();
    void UpdateLevelEnterFall();
    int TryLoadReturnedKeyModel();
    void StartLevelEntry(const int);
    int TryNoControlSplash();
    void StartNoControlCamera();
    u8 UpdateHeadTrackTarget();
    int UpdateFirstChange();
    int UpdateDoorReward();
    int UpdateUnlockKeyDoor();
    int UpdateWalkIntoStarDoor();
    int UpdateWaitBeforeWalk();
    int UpdateUnlockStarDoor();
    int UpdateEnterDoor();
    int UpdateMegaGrow();
    int UpdateBooCageFall();
    int UpdateBooCageShrink();
    int UpdateBooCageRise();
    int UpdateNoControlHeadTurn();
    int WaitNoControlMessage();

    int OpenNoControlMessage();
    int UpdateFirstCapEvent();
    int UpdateCollectEnd();
    int UpdateStarExit();
    int WaitForNoControlLanding();
    void FloatToWaterSurface();
    void StartWaitForBigDoor();
    void StartHeadTrackTarget();
    void StartWhiteDoorReward();
    void StartCharacterIntro();
    void StartPutOnCap();
    void StartUnlockStarDoor();
    void StartMegaGrow();
    void StartUnlockKeyDoor();
    void StartWaitBeforeWalk();
    void StartEnterStarDoor();
    void StartBooCageJump();
    void StartChangeCap();
    void StartEnterDoor();
    void StartWarp();
    void StartWatchEvent();
    void StartNoControlFacingCamera();
    void ClearNoControl();
    void FinishDoorSequence();
    int IsWaterBelowSurface();
    void PlayBalloonBounceSound();
    int ReleaseOwl();
    int GrabOwl(dActor_c *, Vector3 *);

    int HasControl();
    void ApplyPendingHatCharacter();
    void ReleaseVsAnimFiles();
    void LoadVsAnimFiles();
    void SetSignAnim(const u32, const int, const fx32, const u16);
    void AdvanceAnims();
    int ScaleByStickMag(const int, const int);
    int ScaleGravityByCharFactor(const int);
    fx32 ScaleByCharFactor(const fx32);
    void AddClamped(int *, const int, const int);
    int GetSlopeDecel(const int);
    void SpawnCurrentFlowParticle(const Vector3_16f);
    int GetSlopeAngle(const int);
    void TiltToFloor(const int);
    int SnapToFloorAlongLine(Vector3 *, Vector3 *);
    int TryUnusedCancel();
    int ShowStarCountMessage();
    void DisableInteraction();
    int IsFallingOutOfLevel();
    void UpdateCameraMode();
    void TryEnterCameraZoomState();
    int TryEnterEndingFromZoom();
    void LookAtCamera();
    int PlayClimbStepSound();
    int PlayClimbSlideSound();
    void SpawnClimbSlideParticle();
    int PushApartClimbingPlayers();
    int TryFallOffClimb();
    void UpdateClimbTurn(const u16);
    void UpdateShellLean(const int);
    void SplitSpeedByPitch(const int, int *, int *);
    void StartSwimAttack();
    void UpdateSwimTilt();
    void UpdateSwimPitch();
    void UpdateSwimTurn();
    int TryEnterWaterJumpState();
    int UpdateSwimWaterSurface();
    void ClampSwimHeight();
    void SpawnWaterSurfaceEffect(const int);
    void SpawnWaterSplash();
    int GetWaterIdleVertSpeed();
    int IsHeadUnderwater();
    void UpdateWaterCamera();
    int UpdateSwimHealth();
    fx32 ScaleSwimSpeed(const fx32);
    int CheckCeilingHit();
    int GetCeilingGrateY();
    void UpdateCeilingGrateMove();
    void StopMoving();
    int HasLedgeWall();
    int CheckLedgeHangFall();
    int LineHitsActorCollider(Vector3 *, Vector3 *);
    int IsLedgeUnstable();
    int FindLedge(const int, const int);
    int TryGrabLedge();
    int TryGrabLedgeBehind();
    void DropFromLedge();
    int IsHangingFromLedge();
    int HasLowCeiling();
    int CheckCrouchJump();
    int TryCrouchAttack();
    void UpdateCarryWalkAnim(const u32);
    int HasSleepBubble();
    void FallAsleep();
    int CheckWaitCancels(const int);
    int CheckWakeUpInput();
    void UpdateSleepBubble();
    int UpdateWaitAnim();
    void TurnAround();
    int CheckGroundCancels(const int);
    int UpdateWalkingSpeed();
    void TiltBodyWalking(const int);
    void ClearBraking();
    void StartBraking();
    void UpdateRunDust();
    int UpdateGroundSpeed(const int, const int);
    int TryResumeMouthful();
    int AddToHeldObjQueue(dActor_c *);
    void SpawnEgg();
    int HasSwallowableMouthObj();
    int ReleaseMouthful();
    int TrySwallowPlayer(daPly_c *);
    int TakeIntoMouth(dActor_c *);
    void EndTongue(const int);
    void EndFire();
    void InitFire();
    void TryBecomeFireYoshi();
    int IsVulnerable();
    int TakePlayerAttack(daPly_c *, const u32);
    int IsOpenToAttackFrom(dActor_c *);
    int UpdatePlayerContact();
    void HandleAttackHit();
    int ClashAttacks(daPly_c *, daPly_c *);
    void UpdatePunchKickAttack(const int);
    void SpawnAttackHitEffect(Vector3 *);
    void PlayHurtVoice(const int);
    int TakeDamage(const int, const int);
    void CheckHurtLandFrame();
    void UpdateHurtKnockback();
    void ThrowSwungObj();
    int TryStartSwingPlayer();
    int DropHeldObject();
    int ReleaseHeldActor();
    int StartHolding(dActor_c *);
    void StartScaleAnim(const u8);
    void SetStomachSlideAttackClsn();
    void SetSlideKickAttackClsn();
    void SetSweepKickAttackClsn();
    void SetGroundPoundAttackClsn();
    void SetKickAttackClsn();
    void SetSecondPunchAttackClsn();
    void SetFirstPunchAttackClsn();
    void SetPunchAttackClsn();
    void SetAttackClsn(const Vector3 *, const fx32, const fx32, const u32, const u32);
    void UpdateSlideSteering();
    void TiltBodyButtSlide();
    int DeflectSlideOffWall();
    void StartPunchKickStep();
    int TryEnterDizzyStarsState();
    void FallOffClimb();
    void KnockOffClimbingPlayers();
    int BeginAttack();
    void UpdateBalloonWobble(s16 *, s16 *);
    void EndBalloon();
    int TryEnterWindCarry();
    void EndWings();
    int IsFlying();
    void SpawnLandingRunDust();
    int GetLandingAnim();
    int TryEnterCrazedCrateState(dActor_c *);
    void BounceOnCrazedCrate(const int);
    void UpdateYoshiFlutter();
    void PlayJumpSound(const int);
    int CheckAirCancels();
    void UpdateAirMovement(const int, const int);
    void ApplyQuicksandToJump();
    int TryQuicksandJump();
    int TryMegaJump();
    int TrySteepJump();
    int CheckFallDamage();
    void ShakeCameraOnWarioLanding();
    int WasState(void *);
    int UpdateGrabbedPose();
    void GetShadowSize(int *, int *);
    void UpdatePlayerMatrices();
    void UpdateBoneMatrices();
    int UpdateCarryHandPose();
    void PrepareDraw();
    void LoadModelsAndAnims();
    void LoadCharacterVoices();
    void InitBodyClsn();
    void UpdateBoneRotations();
    void ResetHeadAndSpineRot();

    void UpdateAnimScript();
    int IsSignAnim(unsigned int);
    void StartEndingFly();
    void StartWalk();
    void StartOpeningWakeUp();
    int SetTalkLookTarget(Vector3 *);
    int HitByBowserLanding(unsigned char);
    int IsStateNoControl();
    int TryStartCharacterIntro();
    int StartShellRide(daShl_c *);
    void UpdateMegaWaterSurfaceEffect();
    int StartSwimCarry();
    int IsHangingFromCeiling();
    void PlayYoshiWakeUpEffect();
    int TurnIntoYoshiEgg();
    int BeSpitOut();
    int IsHiddenInYoshiMouth();
    int TryGrabbedByWario(daPly_c *, int);
    void MarkHitLevelObject();
    int BounceOffPlayer();
    void BeThrown(int, int, short);
    int GrabbedBy(dActor_c *);
    int KnockBack(int, int, int);
    void SetFireBreathAttackClsn();
    int IsTornadoSpinning();
    int GetOwlGripState();
    void UpdateFlyMotion();
    int IsSpinning();
    void PlayLandVoice();
};

typedef char Player_size_must_be_0x768[sizeof(struct daPly_c) == 0x768 ? 1 : -1];
typedef char Player_Models_size_must_be_0x1d0[sizeof(daPly_c::Models) == 0x1d0 ? 1 : -1];
typedef char Player_State_size_must_be_0x18[sizeof(daPly_c::State) == 0x18 ? 1 : -1];

extern "C" daPly_c *daPly_c_classInit();

#endif
