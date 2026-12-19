enum daKpa_c_AssetId {
    ASSET_KOOPA_DAMAGE_BCA = 0x035f,
    ASSET_KOOPA_DAMAGE2_ED_BCA = 0x0360,
    ASSET_KOOPA_DAMAGE2_ED_BTP = 0x0361,
    ASSET_KOOPA_DAMAGE2_ST_BCA = 0x0362,
    ASSET_KOOPA_DAMAGE2_ST_BTP = 0x0363,
    ASSET_KOOPA_DEAD_BCA = 0x0364,
    ASSET_KOOPA_DEAD_BTP = 0x0365,
    ASSET_KOOPA_DEAD_ED_BCA = 0x0366,
    ASSET_KOOPA_DEAD_ST_BCA = 0x0367,
    ASSET_KOOPA_DUSH_BCA = 0x0368,
    ASSET_KOOPA_DUSH_ED_BCA = 0x0369,
    ASSET_KOOPA_DUSH_ST_BCA = 0x036a,
    ASSET_KOOPA_FIRE_BCA = 0x036b,
    ASSET_KOOPA_FIRE2_BCA = 0x036c,
    ASSET_KOOPA_FIRE3_BCA = 0x036d,
    ASSET_KOOPA_FIRE3_ED_BCA = 0x036e,
    ASSET_KOOPA_FIRE3_ST_BCA = 0x036f,
    ASSET_KOOPA_FIRE_ED_BCA = 0x0370,
    ASSET_KOOPA_FIRE_ST_BCA = 0x0371,
    ASSET_KOOPA_HOLD_BCA = 0x0372,
    ASSET_KOOPA_HOLD_BTP = 0x0373,
    ASSET_KOOPA_HOLD_ST_BCA = 0x0374,
    ASSET_KOOPA_JUMP1_BCA = 0x0375,
    ASSET_KOOPA_JUMP2_BCA = 0x0376,
    ASSET_KOOPA_MODEL_BMD = 0x0377,
    ASSET_KOOPA_STAND_UP_BCA = 0x0378,
    ASSET_KOOPA_STRETCH_BCA = 0x0379,
    ASSET_KOOPA_THROW_BCA = 0x037a,
    ASSET_KOOPA_THROW_BTP = 0x037b,
    ASSET_KOOPA_VEXING_BCA = 0x037c,
    ASSET_KOOPA_WAIT_BTP = 0x037d,
    ASSET_KOOPA_WAIT1_BCA = 0x037e,
    ASSET_KOOPA_WALK_BCA = 0x037f,
    ASSET_KOOPA_WALK_ED_BCA = 0x0380,
    ASSET_KOOPA_WALK_ST_BCA = 0x0381
};

#include "game/game_common.h"
#include "game/actors/boss/bowser.h"
#include "game/actors/boss/bowser_tail.h"
#include "game/actor/spawn_params.h"
#include "game/actors/boss/bowser_fire.h"
#include "game/actors/boss/bowser_fire_sea_arena.h"
#include "game/actors/enemy/spike_bomb.h"
#include "game/player/player_actor.h"
#include "game/actors/item/key.h"
#include "base_types.h"
#include "game/game_decls.h"
#include "game/camera/camera.h"
#include "engine/collision/terrain_query_ground.h"
#include "game/actor/game_actor.h"
#include "engine/collision/terrain_query_actor.h"
#include "engine/file/shared_file_ref.h"
#include "engine/model/model_texture_pattern.h"
#include "engine/animation/frame_control.h"
#include "audio/sound_player.h"
#include "menu/message/message_screen.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "engine/math/approach_helpers.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/math/course_random.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"
#include "game/player/player_dialog_ids.h"

#define KPA_TURN_FROM_EDGE_FRAMES 0x3e
#define KPA_PTCL_DEFEAT_TWIRL 0x99
#define KPA_TWIRL_FADE_STEP 2
#define KPA_ENDING_FADE_STEP 4
#define KPA_BOUNCE_PERCENT 60

#define KPA_HURT_DAMAGE 2

#define KPA_ACT_COOLDOWN_TIMER_FRAMES_LIMIT 30
#define KPA_ACT_THROWN_TIMER_FRAMES_LIMIT 2
#define KPA_UPDATE_INTRO_CAMERA_CUTSCENE_TIMER_FRAMES_LIMIT 30

#define KPA_VARIANT_ID_PARAM_MASK 3

#define KPA_NUM_ANIMATION_FILES 28
#define KPA_NUM_TEXTURE_SEQUENCE_FILES 6
#define KPA_CHANCE_DIVISOR 10
#define KPA_VANISH_CHANCE_START 5
#define KPA_VANISH_CHANCE_REDUCED 3
#define KPA_HOLD_FRAMES 150
#define KPA_MAX_FIREBALL_SHOTS 3
#define KPA_HEALTH_FULL_SPEED 2
#define KPA_SOUND_BANK 3
#define KPA_TALK_CAMERA_FLAG_3 2
#define KPA_FOOT_A 1
#define KPA_FOOT_B 2
#define KPA_FOOT_B_JOINT 3
#define KPA_FOOT_A_JOINT 6
#define KPA_DIST_UNKNOWN 0x7fffffff
#define KPA_INTRO_MSG_OFFSET 0xc8
#define KPA_WALK_STEP_LOOK_DOWN 3
#define KPA_WALK_STEPS_SLOW_GAIT 2
#define KPA_BREATH_STEPS 5
#define KPA_FIRE_PERIOD 5
#define KPA_SKY_FIRE_START_FRAME 0xf
#define KPA_SKY_FIRE_END_FRAME 0x14
#define KPA_FIRE_ROW_SHIFT 10
#define KPA_FIRE_PARAM_AIMED 0x11
#define KPA_DAMAGE_FALL_STEPS 3
#define KPA_JUMP_RELEASE_FRAME 0x20
#define KPA_LOW_HEALTH 4
#define KPA_FLOOR_FIRE_FRAME 5
#define KPA_CHARGE_MAX_STEPS 0xa
#define KPA_CHARGE_MIN_STEPS 2
#define KPA_CHARGE_SETTLE_FRAMES_SKY 10
#define KPA_CHARGE_SETTLE_FRAMES 30
#define KPA_DAMAGE_WAIT_STEP 2
#define KPA_SWING_TO_THROW 70
#define KPA_SWING_RANGE 6000
#define KPA_FAST_THROW_SPEED 0x2d
#define KPA_FAST_THROW_BOOST 25
#define KPA_TILT_ROW_SHORTS 3
#define KPA_COND_FACING_MASK 0xff
#define KPA_FIRE_ST_ROW_FIRST_FRAME 0x31
#define KPA_FIRE_ROW_OFFSET 0xb
#define KPA_OPACITY_STEP 0x14

#define KPA_POS_SHIFT 3
#define KPA_OPACITY_FULL 0xff

#define BOWSER_TALK_STEP_START    0
#define BOWSER_TALK_STEP_MESSAGE  1
#define BOWSER_TALK_STEP_WAIT_END 2

#define HOLD_STEP_GRAB  0
#define HOLD_STEP_ANIM  1
#define HOLD_STEP_SWING 2

#define KPA_POLYGON_ID 0x16
#define KPA_TAIL_SPAWN_OFFSET 0x8c
#define KPA_SKY_FIRE_MOUTH_OFFSET 0xc8
#define KPA_FLOOR_FIRE_MOUTH_OFFSET 0xe8
#define KPA_INTRO_CAM_LOOK_OFFSET 0xc0
#define KPA_HELD_OFFSET 0xa0
#define KPA_ARENA_RADIUS 3800
#define KPA_FAINT_OPACITY 8
#define KPA_TOTAL_STARS 150
#define KPA_MSG_DEFEATED_DARK_WORLD 0xcd
#define KPA_MSG_DEFEATED_OTHER 0xcf
#define KPA_MSG_LAST_STAR 0xd1
#define KPA_MSG_LAST_STAR_ALL_STARS 0xd2
#define KPA_MAX_BOUNCE_EFFECTS 4

#define KPA_SHADOW_ALPHA 15

#define TELEPORT_STEP_FADE_OUT 0
#define TELEPORT_STEP_DASH 1
#define TELEPORT_STEP_FADE_IN 2

#define SKY_FIRE_STEP_START 0
#define SKY_FIRE_STEP_BREATHE 1
#define SKY_FIRE_STEP_END 2
#define SKY_FIRE_STEP_DONE 3

#define CHARGE_STEP_START 0
#define CHARGE_STEP_DASH 1
#define CHARGE_STEP_SETTLE 2
#define CHARGE_STEP_BRAKE 3

#define JUMP_ON_STEP_WAIT 0
#define JUMP_ON_STEP_JUMP 1
#define JUMP_ON_STEP_FALL 2
#define JUMP_ON_STEP_LAND 3

#define DEAD_STEP_FLY_BACK 0
#define DEAD_STEP_BOUNCE 1
#define DEAD_STEP_WAIT_FOR_MARIO 2
#define DEAD_STEP_STAGE_ENDING 3
#define DEAD_STEP_FINAL_STAGE_ENDING 10
#define DEAD_STEP_FINAL_DONE 11

#define BOWSER_FIGHT_DARK_WORLD 0
#define BOWSER_FIGHT_FIRE_SEA 1
#define BOWSER_FIGHT_SKY 2
#define BOWSER_FIGHT_VARIANT_UNUSED 3

#define INTRO_CAM_STEP_START 0
#define INTRO_CAM_STEP_WAIT_LANDED 1
#define INTRO_CAM_STEP_SWING 2
#define INTRO_CAM_STEP_LOOK_AT_BOWSER 3
#define INTRO_CAM_STEP_RELEASE 4

#define ANIM_DAMAGE 0
#define ANIM_DAMAGE2_ST 1
#define ANIM_DAMAGE2_ED 2
#define ANIM_DEAD 3
#define ANIM_DEAD_ED 4
#define ANIM_DEAD_ST 5
#define ANIM_FIRE 6
#define ANIM_FIRE_ED 7
#define ANIM_FIRE_ST 8
#define ANIM_HOLD 9
#define ANIM_HOLD_ST 10
#define ANIM_JUMP1 11
#define ANIM_JUMP2 12
#define ANIM_STAND_UP 13
#define ANIM_THROW 14
#define ANIM_VEXING 15
#define ANIM_WALK 17
#define ANIM_WALK_ED 18
#define ANIM_WALK_ST 19
#define ANIM_FIRE2 20
#define ANIM_FIRE3 21
#define ANIM_FIRE3_ST 22
#define ANIM_FIRE3_ED 23
#define ANIM_DUSH_ST 24
#define ANIM_DUSH 25
#define ANIM_DUSH_ED 26
#define ANIM_STRETCH 27

enum Bowser_State {
    BOWSER_STATE_IDLE = 0,
    BOWSER_STATE_THROWN =
        1,
    BOWSER_STATE_RECOVER =
        2,
    BOWSER_STATE_PLAY_ANIM_0F = 3,
    BOWSER_STATE_DEFEATED = 4,
    BOWSER_STATE_INTRO_WAIT = 5,
    BOWSER_STATE_INTRO = 6,
    BOWSER_STATE_CHARGE = 7,
    BOWSER_STATE_FIRE_BREATH = 8,
    BOWSER_STATE_FIREBALLS = 9,
    BOWSER_STATE_PLAY_ANIM_1B =
        0xa,
    BOWSER_STATE_TURN_IN_PLACE = 0xb,
    BOWSER_STATE_HURT_HOP =
        0xc,
    BOWSER_STATE_JUMP =
        0xd,
    BOWSER_STATE_TURN_TO_TARGET =
        0xe,
    BOWSER_STATE_ANIM_CHAIN = 0xf,
    BOWSER_STATE_VANISH_DASH = 0x10,
    BOWSER_STATE_HOP =
        0x11,
    BOWSER_STATE_WAIT_ANIM_END = 0x12,
    BOWSER_STATE_ARENA_TILT =
        0x13
};

enum Bowser_HoldState {
    BOWSER_HOLD_NONE = 0,
    BOWSER_HOLD_HELD = 1,
    BOWSER_HOLD_RELEASE_NOW = 2,
    BOWSER_HOLD_RELEASE_AFTER_ANIM =
        3
};

enum Bowser_CondFlag {
    BOWSER_COND_FACING_TARGET = 0x2,
    BOWSER_COND_FACING_CENTER = 0x4,
    BOWSER_COND_TARGET_NEAR = 0x8,
    BOWSER_COND_NEAR_CENTER = 0x10,
    BOWSER_COND_RECOVERING = 0x10000,

    BOWSER_COND_BREATHING = 0x20000
};

enum BowserTail_State {
    BOWSER_TAIL_FREE = 0,
    BOWSER_TAIL_COOLDOWN =
        1,
    BOWSER_TAIL_HOLDING = 2
};

enum BowserTail_Flag { BOWSER_TAIL_RELEASED = 0x400 };

enum Bowser_ActorID {
    BOWSER_ACTOR_KOOPA2BG = 0xa6,
    BOWSER_ACTOR_PLAYER = 0xbf,
    BOWSER_ACTOR_OBJ_MARIO_CAP = 0x10d,
    BOWSER_ACTOR_KOOPATAIL = 0x116,
    BOWSER_ACTOR_KOOPAFIRE = 0x118,
    BOWSER_ACTOR_FIRERING = 0x119,
    BOWSER_ACTOR_OBJ_KEY = 0x11a,
    BOWSER_ACTOR_LAST_STAR = 0x11b,
    BOWSER_ACTOR_KIRAI = 0x11c
};

enum Bowser_Sound {
    BOWSER_SND_FOOTFALL = 0xb0,
    BOWSER_SND_LEAP = 0xb1,
    BOWSER_SND_GRABBED = 0xb2,
    BOWSER_SND_B5 =
        0xb5,
    BOWSER_SND_LAND = 0xb6,
    BOWSER_SND_TALK_START = 0xb7,
    BOWSER_SND_VANISH = 0xb9,
    BOWSER_SND_SHRINK_LOOP = 0xba,
    BOWSER_SND_DEFEATED = 0xbb,
    BOWSER_SND_LAND_SOFT = 0xbd,
    BOWSER_SND_FIREBALL = 0x122,
    BOWSER_SND_FIRE_LOOP = 0x180
};

enum Bowser_CcFlag {
    BOWSER_CC_DISABLED = 0x1
};

enum Bowser_Anim {
    BOWSER_ANIM_IDLE = 0x10
};

typedef void (daKpa_c::*PMF)();

struct PmfEnt { PMF pmf; };

typedef void (daKpaTail_c::*KpaTailState)();
extern KpaTailState sBowserTailStateTable[];

extern "C" {
extern dCamera_c *gCamera;
extern int Camera_EaseOutToward(void *, void *, void *);
extern AnimFile gKoopaDeadStAnimationFile;
extern const unsigned char sHealthByVariant[];
extern PmfEnt sBowserHoldStateTable[];

extern PmfEnt sBowserStateTable[];
extern AnimFile gKoopaDamageAnimationFile;
extern AnimFile gKoopaDeadAnimationFile;
extern AnimFile gKoopaFire2AnimationFile;
extern AnimFile gKoopaFire3AnimationFile;
extern AnimFile gKoopaFire3StAnimationFile;
extern AnimFile gKoopaFireStAnimationFile;
extern AnimFile gKoopaFireAnimationFile;
extern AnimFile gKoopaFireEdAnimationFile;
extern s16 sIntroTalkMessages[];
extern void Sound_SetRange0(void);

extern SharedFilePtr *const sKoopaAnimationFiles[];
extern SharedFilePtr *const sKoopaTextureSequenceFiles[];
extern ModelFile gKoopaKeyModelFile;
extern ModelFile gKpaShwaveModelFile;
extern ModelFile sKoopaModelFile;
extern TexSeqFile gKoopaWaitTextureSequenceFile;
extern TexSeqFile gKoopaDamage2StTextureSequenceFile;
extern TexSeqFile gKoopaDamage2EdTextureSequenceFile;
extern TexSeqFile gKoopaDeadTextureSequenceFile;
extern TexSeqFile gKoopaThrowTextureSequenceFile;
extern TexSeqFile gKoopaHoldTextureSequenceFile;

extern AnimFile gKoopaWalkAnimationFile;
extern AnimFile gKoopaWalkEdAnimationFile;
extern AnimFile gKoopaDushStAnimationFile;
extern AnimFile gKoopaDushAnimationFile;
extern AnimFile gKoopaVexingAnimationFile;
extern AnimFile gKoopaStandUpAnimationFile;

extern const short sBowsertiltPlatformData[][3];
extern const unsigned char sStateKeepsOnStage[];
}
extern void PlayBank3SoundAtPosition(unsigned int id, const Vector3 *v);
void dBgCh_Actr_UpdateContinuousExceptSlot0_Veneer(dBgCh_Actr *self);
extern unsigned char NumStars(void);

#pragma defer_codegen off

daKpa_c::~daKpa_c()
{
}

daKpaTail_c::~daKpaTail_c()
{
}

#pragma defer_codegen on

daKpa_c *daKpa_c_classInit(void) {
    return new daKpa_c;
}

daKpaTail_c *daKpaTail_c_classInit(void) {
    return new daKpaTail_c;
}

extern "C" SpawnInfo<daKpa_c> g_profile_KOOPA = {
    daKpa_c_classInit, 0x0117, 0x008f, ACTOR_UPDATE_MASK_STAR_CUTSCENE, 0x00064000, 0x00064000, 0x01000000, 0x01000000};
extern "C" SpawnInfo<daKpaTail_c> g_profile_KOOPATAIL = {daKpaTail_c_classInit,
                                                         0x0116,
                                                         0x008e,
                                                         0x00000080,
                                                         0x00064000,
                                                         0x00064000,
                                                         0x01000000,
                                                         0x01000000};

int daKpaTail_c::InitResources()
{
    mdCcAc_c.Init(this, FX32_CONST(50), FX32_CONST(80), DCC_PLAYER_INTERACT, DCC_GRAB);
    return 1;
}

int daKpa_c::InitResources()
{
    int i;
    Vector3 pos;
    daKpaFire_c *fire;
    daKpaTail_c *tail;

    this->mAnmModel.SetFile(dExtSimpleModel_c::LoadFile(sKoopaModelFile), 1, KPA_POLYGON_ID);

    for (i = 0; i < KPA_NUM_ANIMATION_FILES; i++)
        dExtFrameCtrl_c::LoadFile(*sKoopaAnimationFiles[i]);

    for (i = 0; i < KPA_NUM_TEXTURE_SEQUENCE_FILES; i++)
        dExtAnmTexPat_c::LoadFile(*sKoopaTextureSequenceFiles[i]);

    dExtSimpleModel_c::LoadFile(gKpaShwaveModelFile);
    dExtSimpleModel_c::LoadFile(gKoopaKeyModelFile);

    if (this->mShadowModel.InitCylinder() == 0)
        return 0;

    InitAnimation(BOWSER_ANIM_IDLE, 0);

    dExtAnmTexPat_c::Prepare(*(BMD_File *)sKoopaModelFile.filePtr,
                             *(BTP_File *)gKoopaWaitTextureSequenceFile.filePtr);

    this->mTextureSequence.SetFile(*(BTP_File *)gKoopaWaitTextureSequenceFile.filePtr, ANIM_LOOP, FX32_ONE, 0);

    this->mTextureSequence.SetFlags(ANIM_PLAY_ONCE);

    pos.x = 0;
    pos.y = 0;
    pos.z = 0;
    this->mdCcAcPos_c.Init(this, pos, FX32_CONST(120), FX32_CONST(280), DCC_CHAR_PROJECTILE | DCC_ENEMY, 0);

    this->mHomePos = this->mPos;
    this->mVertAccel = -FX32_CONST(2);
    this->mTerminalVelocity = -FX32_CONST(60);
    this->mTargetPlayer = 0;
    this->mWithMeshClsn.Init(this, FX32_CONST(80), FX32_CONST(80), 0, 0);
    this->mWithMeshClsn.SetLimMovFlag();

    this->mState = BOWSER_STATE_IDLE;
    this->mVariantID = (char)(this->param1 & KPA_VARIANT_ID_PARAM_MASK);
    this->mChooseJumpOnly = (char)((this->param1 >> 2) & 1);
    this->mTimer = 0;
    this->mStep = 0;
    this->mDropsShadow = 1;
    this->mBounceOnLand = 0;
    this->mScale.x = FX32_ONE;
    this->mScale.y = FX32_ONE;
    this->mScale.z = FX32_ONE;
    this->mAnimSpeed = FX32_CONST(1.0);
    this->mSkipIdleRoll = 1;
    InitFightState();

    this->mTalkStep = 0;
    this->mCutsceneStep = INTRO_CAM_STEP_START;

    fire =
        (daKpaFire_c *)dActor_c::Spawn(BOWSER_ACTOR_KOOPAFIRE, 0, this->mPos, 0, this->mAreaId, -1);
    fire->mKpaUniqueID = this->uniqueID;

    tail =
        (daKpaTail_c *)dActor_c::Spawn(BOWSER_ACTOR_KOOPATAIL, 0, this->mPos, 0, this->mAreaId, -1);
    this->mTailUniqueID = tail->uniqueID;
    tail->mBowserUniqueID = this->uniqueID;
    this->mVanishChance = KPA_VANISH_CHANCE_START;
    this->mCapActorAlive = 0;
    this->mParticleHandle = 0;
    this->mFootfallLatch = 0;
    this->mSoundHandle = 0;
    this->mSoundID = 0;
    Sound_SetRange1();
    return 1;
}

int daKpaTail_c::Behavior()
{
    dActor_c* a = dActor_c::FindWithID(mBowserUniqueID);
    if (!a) return 1;

    s16 ang = a->mPrevAngle.y + DEG(180);
    Vector3 pos;
    const Vector3 &p = a->mPos;
    pos = p;
    mPos.x = pos.x + FX_SinIdx((u16)ang >> 4) * KPA_TAIL_SPAWN_OFFSET;
    mPos.y = pos.y;
    mPos.z = pos.z + FX_CosIdx((u16)ang >> 4) * KPA_TAIL_SPAWN_OFFSET;

    TailLoop();
    return 1;
}

int daKpa_c::Behavior()
{
    RandomIntInternal(&gActorRng.value);
    mTargetPlayer = ClosestPlayer();
    if (mTargetPlayer != 0) {
        mAngleToTarget = Vec3_HorzAngle(&mPos, &mTargetPlayer->mPos);
        mDistToTarget = Vec3_HorzDist(&mPos, &mTargetPlayer->mPos);
    } else {
        mAngleToTarget = mAngle.y;
        mDistToTarget = KPA_DIST_UNKNOWN;
    }
    BowserLoop();
    UpdateFootfalls();
    mPrevAngle.y = mAngle.y;
    mAnmModel.speed = mAnimSpeed;
    mAnmModel.Advance();
    UpdateModelMatrix();
    gCamera->mFramedActor = this;
    mdCcAcPos_c.Clear();
    Vector3 v;
    v.z = FX32_CONST(80);
    v.x = 0;
    v.y = 0;
    mdCcAcPos_c.SetPosRelativeToActor(v);
    mdCcAcPos_c.Update();
    if (mCapActorAlive != 0) {
        dActor_c* cap = dActor_c::FindWithActorID(BOWSER_ACTOR_OBJ_MARIO_CAP, 0);
        if (cap == 0) mCapActorAlive = 0;
    }
    return 1;
}

int daKpaTail_c::Render()
{
    return 1;
}

int daKpa_c::Render()
{
    if (mOpacity < KPA_FAINT_OPACITY) return 1;
    mTextureSequence.Advance();
    mTextureSequence.Update(mAnmModel.data);

    mAnmModel.Render(&mScale);
    return 1;
}

void daKpa_c::OnPendingDestroy()
{
}

int daKpaTail_c::CleanupResources()
{
    return 1;
}

int daKpa_c::CleanupResources()
{
    int i;
    sKoopaModelFile.Release();
    for (i = 0; i < KPA_NUM_ANIMATION_FILES; i++)
        sKoopaAnimationFiles[i]->Release();
    for (i = 0; i < KPA_NUM_TEXTURE_SEQUENCE_FILES; i++)
        sKoopaTextureSequenceFiles[i]->Release();
    gKpaShwaveModelFile.Release();
    gKoopaKeyModelFile.Release();
    Sound_SetRange0();
    return 1;
}

void daKpaTail_c::ActFree() {
    daKpa_c *bowser = (daKpa_c *)dActor_c::FindWithID(this->mBowserUniqueID);
    this->mdCcAc_c.flags &= ~BOWSER_CC_DISABLED;
    if (bowser->mState == BOWSER_STATE_ARENA_TILT) {
        bowser->SetTangible(1);
        return;
    }
    if (bowser->mState == BOWSER_STATE_DEFEATED) return;
    bowser->SetTangible(1);
    if (this->mdCcAc_c.otherOwner == 0) return;
    if (!(this->mdCcAc_c.hitFlags & DCC_GRAB)) return;
    daPly_c *player = static_cast<daPly_c *>(dActor_c::FindWithID(this->mdCcAc_c.otherOwner));
    if (!player) return;
    if (player->IsCollectingCap())
        return;
    if (!player->TryGrab(*this))
        return;

    s16 *ip = &bowser->mAngle.x;
    player->mAngle.x = ip[0];
    player->mAngle.y = ip[1];
    player->mAngle.z = ip[2];
    player->mPrevAngle.x = ip[0];
    player->mPrevAngle.y = ip[1];
    player->mPrevAngle.z = ip[2];
    this->mState = BOWSER_TAIL_HOLDING;
    this->mHeldPlayer = player;
    bowser->SetTangible(0);
    bowser->mHoldState = BOWSER_HOLD_HELD;
    bowser->mGrabbedPlayer = player;
    this->mHoldCountdown = KPA_HOLD_FRAMES;
}

void daKpaTail_c::ActCooldown() {
    if (this->mTimer > KPA_ACT_COOLDOWN_TIMER_FRAMES_LIMIT)
        this->mState = BOWSER_TAIL_FREE;
}

static inline int IsFlagSet(dActor_c *actor, u32 bit) {
    return (actor->mFlags & bit) != 0;
}

static inline int IsHoldingObject(daPly_c *player) {
    return player->mHeldObj != 0;
}

void daKpaTail_c::ActHolding() {
    daKpa_c *bowser;
    daPly_c *held;

    bowser = (daKpa_c *)dActor_c::FindWithID(this->mBowserUniqueID);
    if (bowser->mState == BOWSER_STATE_ARENA_TILT) {
        bowser->SetTangible(1);
        this->mState = BOWSER_TAIL_FREE;
    }

    if (IsFlagSet(this, BOWSER_TAIL_RELEASED)) {
        this->mState = BOWSER_TAIL_COOLDOWN;
        this->mHeldPlayer = 0;
        bowser->OnTailReleased();
        bowser->mHoldState = BOWSER_HOLD_RELEASE_NOW;
        return;
    }

    held = this->mHeldPlayer;
    if (held == 0) goto tail;

    if (!IsHoldingObject(held))
        goto do_drop;

    if (held->mAngleYSpeed != 0)
        goto set_default;
    if (this->mHoldCountdown == 0) goto tail;
    this->mHoldCountdown -= 1;
    if (this->mHoldCountdown != 0) goto tail;

do_drop:
    this->mState = BOWSER_TAIL_COOLDOWN;
    this->mHeldPlayer->DropActor();
    this->mHeldPlayer = 0;
    bowser->OnTailReleased();
    bowser->mHoldState = BOWSER_HOLD_RELEASE_AFTER_ANIM;
    goto tail;

set_default:
    this->mHoldCountdown = KPA_HOLD_FRAMES;

tail:
    this->mdCcAc_c.flags |= BOWSER_CC_DISABLED;
}

void daKpaTail_c::TailLoop() {
    daKpa_c *bowser = (daKpa_c *)dActor_c::FindWithID(this->mBowserUniqueID);
    int idx = this->mState;
    (this->*sBowserTailStateTable[idx])();
    if (bowser->mState == BOWSER_STATE_DEFEATED) {
        this->mdCcAc_c.flags |= BOWSER_CC_DISABLED;
    }
    this->mTimer++;
    if (idx != this->mState) {
        this->mTimer = 0;
    }
    this->mdCcAc_c.Clear();
    this->mdCcAc_c.Update();
}

void daKpa_c::SpawnShockwave() {
    struct Vector3 v;
    if (this->mVariantID != BOWSER_FIGHT_SKY) return;
    v.x = this->mPos.x;
    v.y = this->mPos.y;
    v.z = this->mPos.z;
    Earthquake(v, FX32_CONST(2000));
    dActor_c::Spawn(BOWSER_ACTOR_FIRERING, 0, mPos, 0, this->mAreaId, -1);
}

void daKpa_c::BounceEffects(u16 *counter) {
    if (this->mWithMeshClsn.JustHitGround() == 0)
        return;
    *counter = *counter + 1;
    if (*counter >= KPA_MAX_BOUNCE_EFFECTS)
        return;
    struct Vector3 v;
    v.x = this->mPos.x;
    v.y = this->mPos.y;
    v.z = this->mPos.z;
    this->LandingDustAt(v, 0);
    PlayBank3SoundAtPosition(BOWSER_SND_LAND_SOFT, &mCamSpacePos);
}

bool daKpa_c::Bowser_IsAnimAtLastFrame(){
    return mAnmModel.Finished() ||
           mAnmModel.WillHitFrame((unsigned short)(mAnmModel.GetFrameCount() - 1));
}

void daKpa_c::UpdateModelMatrix() {
    Matrix4x3 saved;
    Vector3 pos;
    Vector3 v;
    Vector3 v2;

    if (this->mWithMeshClsn.IsOnGround() != 0 && this->mHoldState == BOWSER_HOLD_NONE) {
        this->mAngle.x = GetPitchAlongHeading(&this->mGroundNormal, this->mAngle.y);
        this->mAngle.z = GetPitchAlongHeading(&this->mGroundNormal, (s16)(this->mAngle.y - DEG(90)));
    }
    Vec3_Asr(&v, &this->mPos, KPA_POS_SHIFT);
    Matrix4x3_FromTranslation(&gScratchMtx, v.x, v.y, v.z);
    Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, this->mAngle.y);
    Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, this->mAngle.x);
    Matrix4x3_ApplyInPlaceToRotationZ(&gScratchMtx, this->mAngle.z);
    this->mAnmModel.mat4x3 = gScratchMtx;
    this->mAnmModel.ApplyOpacity((unsigned char)(this->mOpacity >> 3), 1);
    saved = gScratchMtx;
    this->mFootPosB.x = 0;
    this->mFootPosB.y = 0;
    this->mFootPosB.z = 0;
    MTX_Concat43(&this->mAnmModel.data.transforms[KPA_FOOT_B_JOINT], &gScratchMtx, &gScratchMtx);
    this->mFootPosB.x = gScratchMtx.t.x;
    this->mFootPosB.y = gScratchMtx.t.y;
    this->mFootPosB.z = gScratchMtx.t.z;
    Vec3_LslInPlace(&this->mFootPosB, KPA_POS_SHIFT);
    this->mFootPosB.y = this->mPos.y;
    this->mFootPosA.x = 0;
    this->mFootPosA.y = 0;
    this->mFootPosA.z = 0;
    gScratchMtx = saved;
    MTX_Concat43(&this->mAnmModel.data.transforms[KPA_FOOT_A_JOINT], &gScratchMtx, &gScratchMtx);
    this->mFootPosA.x = gScratchMtx.t.x;
    this->mFootPosA.y = gScratchMtx.t.y;
    this->mFootPosA.z = gScratchMtx.t.z;
    Vec3_LslInPlace(&this->mFootPosA, KPA_POS_SHIFT);
    this->mFootPosA.y = this->mPos.y;
    if (this->mDropsShadow == 0)
        return;
    {
        dBgCh_Gnd rc;
        pos.x = this->mPos.x;
        pos.y = this->mPos.y;
        pos.z = this->mPos.z;
        pos.y = pos.y + FX32_CONST(50);
        rc.SetObjAndPos(pos, 0);
        if (rc.DetectClsn())
            pos.y = rc.clsnY;
        else
            pos.y = this->mPos.y;
        Vec3_Asr(&v2, &pos, KPA_POS_SHIFT);
        Matrix4x3_FromTranslation(&gScratchMtx, v2.x, v2.y, v2.z);
        this->mShadowMtx = gScratchMtx;
        DropShadowRadHeight(this->mShadowModel, this->mShadowMtx, FX32_CONST(320), FX32_CONST(100), KPA_SHADOW_ALPHA);
    }
}

int daKpa_c::SetAnimLookUpAndWalk() {
    InitAnimation(ANIM_WALK_ST, ANIM_PLAY_ONCE);
    int r = Bowser_IsAnimAtLastFrame();
    if (r != 0) {
        this->mHorzSpeed = FX32_CONST(3);
        return 1;
    }
    return 0;
}

int daKpa_c::SetAnimSlowGait() {
    InitAnimation(ANIM_WALK, 0);
    this->mHorzSpeed = FX32_CONST(3);
    return Bowser_IsAnimAtLastFrame();
}

int daKpa_c::SetAnimLookDownStopWalk() {
    InitAnimation(ANIM_WALK_ED, ANIM_PLAY_ONCE);
    this->mHorzSpeed = 0;
    return Bowser_IsAnimAtLastFrame();
}

void daKpa_c::RunIntroTalk() {
    daPly_c *player = this->mTargetPlayer;
    if (player == 0)
    {
        return;
    }
    switch (this->mTalkStep)
    {
        case BOWSER_TALK_STEP_START:
            if (player->StartTalk(*this, 1) == 0) {
                return;
            }
            this->mState = BOWSER_STATE_INTRO;
            this->mTalkStep++;
            return;

        case BOWSER_TALK_STEP_MESSAGE:
            if (player->GetTalkState() != PLAYER_TALK_STARTING) {
                return;
            }
            {
                int pos[3];
                int x;
                int y;
                int z;
                int y2;
                int scale;
                int msg;
                s16 *msgs;
                u16 ang;
                s16 sx;
                s16 sz;

                x = this->mPos.x;
                pos[0] = x;
                y = this->mPos.y;
                scale = KPA_INTRO_MSG_OFFSET;
                pos[1] = y;
                z = this->mPos.z;
                y2 = y + FX32_CONST(200);
                pos[2] = z;
                ang = this->mAngle.y;
                msgs = sIntroTalkMessages;
                sx = FX_SinIdx(ang >> 4);
                pos[0] = sx * scale + x;
                ang = this->mAngle.y;
                sz = FX_CosIdx(ang >> 4);
                pos[1] = y2;
                pos[2] = sz * scale + z;
                msg = msgs[this->mVariantID];
                if (this->mTargetPlayer->ShowMessage(
                        *this, msg, reinterpret_cast<const Vector3 *>(pos), 0, 0) == 0) {
                    return;
                }
            }
            this->mTalkStep++;
            PlayBank3SoundAtPosition(BOWSER_SND_TALK_START, &mCamSpacePos);
            return;

        case BOWSER_TALK_STEP_WAIT_END:
            if (player->GetTalkState() != (-1)) {
                return;
            }
            if ((this->mVariantID) == BOWSER_FIGHT_FIRE_SEA)
            {
                this->mState = BOWSER_STATE_JUMP;
            }
            else
            {
                this->mState = BOWSER_STATE_IDLE;
            }
            this->mTalkStep++;
            this->mCutsceneStep = INTRO_CAM_STEP_RELEASE;
            UpdateIntroCamera();
            return;
    }
}

void daKpa_c::ActWait() {
    UpdateIntroCamera();
    this->mHorzSpeed = 0;
    InitAnimation(BOWSER_ANIM_IDLE, 0);
    RunIntroTalk();
}

void daKpa_c::ActIntroWalk() {
    u8 step;
    UpdateIntroCamera();
    step = this->mStep;
    if (step == 0) {
        if (SetAnimLookUpAndWalk() == 0)
            return;
        this->mStep++;
        return;
    }
    if (step <= KPA_WALK_STEPS_SLOW_GAIT) {
        if (SetAnimSlowGait() == 0)
            return;
        this->mStep++;
        if (this->mVariantID == BOWSER_FIGHT_SKY) {
            this->mStep++;
        }
        return;
    }
    if (step == KPA_WALK_STEP_LOOK_DOWN) {
        if (SetAnimLookDownStopWalk() == 0)
            return;
        InitAnimation(BOWSER_ANIM_IDLE, 0);
        this->mStep++;
        return;
    }
    RunIntroTalk();
}

void daKpa_c::BitdwActions() {
    if (this->mPickToggle == 0) {
        if (this->mCondFlags & BOWSER_COND_FACING_TARGET) {
            if (this->mDistToTarget < FX32_CONST(1500))
                this->mState = BOWSER_STATE_ANIM_CHAIN;
            else
                this->mState = BOWSER_STATE_HOP;
        } else {
            this->mState = BOWSER_STATE_TURN_TO_TARGET;
        }
        this->mPickToggle++;
        this->mAnimSpeed = FX32_CONST(1.0);
    } else {
        this->mPickToggle = 0;
        if (this->mSkipIdleRoll == 0) {
            unsigned int v = (unsigned int)RandomIntInternal(&gActorRng.value) >> 0x10;
            if (v % KPA_CHANCE_DIVISOR == 0)
                this->mState = BOWSER_STATE_PLAY_ANIM_0F;
            else
                this->mState = BOWSER_STATE_TURN_TO_TARGET;
        } else {
            this->mSkipIdleRoll = 0;
            this->mState = BOWSER_STATE_TURN_TO_TARGET;
        }
    }
}

void daKpa_c::BitfsActions() {
    unsigned int m;

    if (this->mPickToggle == 0) {
        if ((this->mCondFlags & BOWSER_COND_FACING_TARGET) != 0) {
            if (this->DistToCPlayer() < FX32_CONST(1300)) {
                m = ((unsigned int)RandomIntInternal(&gActorRng.value) >> 0x10) % KPA_CHANCE_DIVISOR;
                if (m < this->mVanishChance) {
                    this->mState = BOWSER_STATE_VANISH_DASH;
                    if (this->mVanishChance > KPA_VANISH_CHANCE_REDUCED)
                        this->mVanishChance = KPA_VANISH_CHANCE_REDUCED;
                    else
                        this->mVanishChance = 1;
                } else {
                    this->mState = BOWSER_STATE_FIREBALLS;
                    this->mVanishChance = KPA_VANISH_CHANCE_START;
                }
            } else {
                this->mState = BOWSER_STATE_CHARGE;
                if (this->mDistToCenter > FX32_CONST(500) && this->mDistToCenter < FX32_CONST(1500)) {
                    m = ((unsigned int)RandomIntInternal(&gActorRng.value) >> 0x10) % KPA_CHANCE_DIVISOR;
                    if (m < 5)
                        this->mState = BOWSER_STATE_JUMP;
                }
            }
        } else {
            this->mState = BOWSER_STATE_TURN_TO_TARGET;
        }
        this->mPickToggle++;
    } else {
        this->mPickToggle = 0;
        this->mState = BOWSER_STATE_TURN_TO_TARGET;
    }
}

void daKpa_c::BitsActionList() {
    dActor_c *a = this;
    if (this->mCondFlags & BOWSER_COND_FACING_TARGET) {
        if (a->DistToCPlayer() < FX32_CONST(1000)) {
            if (((unsigned)RandomIntInternal(&gActorRng.value) >> 0x10) % KPA_CHANCE_DIVISOR < 4) {
                this->mState = BOWSER_STATE_FIREBALLS;
            } else if (((unsigned)RandomIntInternal(&gActorRng.value) >> 0x10) % KPA_CHANCE_DIVISOR < 8) {
                this->mState = BOWSER_STATE_FIRE_BREATH;
            } else {
                this->mState = BOWSER_STATE_ANIM_CHAIN;
            }
            this->mFireTimer = 0;
            this->mAnimSpeed = FX32_CONST(1.0);
        } else if (((unsigned)RandomIntInternal(&gActorRng.value) >> 0x10) % KPA_CHANCE_DIVISOR < 5) {
            this->mState = BOWSER_STATE_JUMP;
        } else {
            this->mState = BOWSER_STATE_CHARGE;
        }
    } else {
        this->mState = BOWSER_STATE_TURN_TO_TARGET;
    }
}

void daKpa_c::SetActBigJump() {
    this->mState = BOWSER_STATE_JUMP;
}

void daKpa_c::BitsActions() {
    if (this->mPickToggle == 0)
    {
        if (this->mChooseJumpOnly == 0)
        {
            BitsActionList();
        }
        else
        {
            SetActBigJump();
        }
        (this->mPickToggle)++;
        return;
    }
    this->mPickToggle = 0;
    this->mState = BOWSER_STATE_TURN_TO_TARGET;
}

void daKpa_c::ResetFallenOffStage() {
    int vy = this->mSpeed.y;
    if (vy >= 0) return;
    int thresh = this->mHomePos.y - FX32_CONST(300);
    int cur = this->mPos.y;
    if (cur >= thresh) return;
    this->mPos.z = 0;
    this->mPos.x = this->mPos.z;
    this->mPos.y = this->mHomePos.y + FX32_CONST(2000);
    this->mSpeed.y = 0;
    this->mHorzSpeed = 0;
}

void daKpa_c::ActIdle() {
    int done = Bowser_IsAnimAtLastFrame();
    if (done) {
        this->mState = BOWSER_STATE_IDLE;
    }
}

void daKpa_c::ActDefault() {
    this->mAirborne = 0;
    InitAnimation(BOWSER_ANIM_IDLE, 0);
    this->mSpinSpeed = 0;
    this->mHorzSpeed = 0;
    this->mSpeed.y = 0;
    if (this->mVariantID == BOWSER_FIGHT_DARK_WORLD)
        BitdwActions();
    else if (this->mVariantID == BOWSER_FIGHT_FIRE_SEA)
        BitfsActions();
    else
        BitsActions();
}

void daKpa_c::ActBreathFire() {
    this->mHorzSpeed = 0;
    if ((int)this->mAnmModel.file == (int)gKoopaFireStAnimationFile.filePtr) {
        if (this->mAnmModel.WillHitFrame(8 )) {
            PlayBank3SoundAtPosition(BOWSER_SND_B5, &mCamSpacePos);
        }
    }
    if (Bowser_IsAnimAtLastFrame() == 0) return;
    if ((int)this->mAnmModel.file == (int)gKoopaFireStAnimationFile.filePtr) {
        InitAnimation(ANIM_FIRE, ANIM_PLAY_ONCE);
        return;
    }
    if ((int)this->mAnmModel.file == (int)gKoopaFireAnimationFile.filePtr) {
        InitAnimation(ANIM_FIRE_ED, ANIM_PLAY_ONCE);
        return;
    }
    if ((int)this->mAnmModel.file == (int)gKoopaFireEdAnimationFile.filePtr) {
        this->mState = BOWSER_STATE_IDLE;
        return;
    }
    InitAnimation(ANIM_FIRE_ST, ANIM_PLAY_ONCE);
}

void daKpa_c::ActWalkToMario() {
    int angleDiff;
    short step;

    angleDiff = this->GetSubtraction(this->mAngle.y, this->mAngleToTarget);

    if (this->mVariantID == BOWSER_FIGHT_FIRE_SEA) {
        step = DEG(5.625);
    } else {
        int t = this->mHealth;
        if (t > KPA_HEALTH_FULL_SPEED) {
            step = DEG(5.625);
        } else if (t == KPA_HEALTH_FULL_SPEED) {
            step = DEG(4.21875);
        } else {
            step = DEG(2.8125);
        }
    }
    ApproachLinear(this->mAngle.y, this->mAngleToTarget, step);

    if (this->mStep == 0) {
        this->mStepCounter = 0;
        if (SetAnimLookUpAndWalk() == 0)
            return;
        (this->mStep)++;
        return;
    }
    if (this->mStep <= KPA_WALK_STEPS_SLOW_GAIT) {
        if (SetAnimSlowGait() == 0)
            return;
        (this->mStepCounter)++;
        if (this->mCondFlags & BOWSER_COND_BREATHING) {
            if (this->mStepCounter < KPA_BREATH_STEPS) return;
            this->mCondFlags &= ~BOWSER_COND_BREATHING;
            return;
        }
        if (angleDiff >= DEG(45))
            return;
        this->mAnmModel.currFrame = 0;
        (this->mStep)++;
        this->mStepCounter = 0;
        return;
    }
    if (SetAnimLookDownStopWalk() != 0)
        this->mState = BOWSER_STATE_IDLE;
}

void daKpa_c::ActTeleport() {
    this->mdCcAcPos_c.flags |= BOWSER_CC_DISABLED;
    switch (this->mStep)
    {
        case TELEPORT_STEP_FADE_OUT:
            this->mTargetOpacity = 0;
            this->mStepCounter = 0x1e;
            if ((this->mTimer) == 0)
            {
                PlayBank3SoundAtPosition(BOWSER_SND_VANISH, &mCamSpacePos);
            }
            if ((this->mOpacity) != 0)
            {
                return;
            }
            this->mStep++;
            this->mAngle.y = this->mAngleToTarget;
            return;

        case TELEPORT_STEP_DASH:
            {
                int endDash = 0;
                int sub;
                if (this->mStepCounter-- != 0)
                {
                    this->mHorzSpeed = FX32_CONST(100);
                }
                else
                {
                    endDash = 1;
                }
                sub = this->GetSubtraction(this->mAngle.y, this->mAngleToTarget);
                if (sub > DEG(90))
                {
                    if ((this->mDistToTarget) > FX32_CONST(500))
                    {
                        endDash = 1;
                    }
                }
                if (this->mWithMeshClsn.IsOnGround() == 0)
                {
                    this->mPos = this->mLastGroundPos;
                    endDash = 1;
                    this->mHorzSpeed = 0;
                }
                if (endDash == 0)
                {
                    return;
                }
                this->mStep = TELEPORT_STEP_FADE_IN;
                this->mAngle.y = this->mAngleToTarget;
                return;
            }

        case TELEPORT_STEP_FADE_IN:
            this->mHorzSpeed = 0;
            this->mTargetOpacity = KPA_OPACITY_FULL;
            if ((this->mOpacity) == KPA_OPACITY_FULL)
            {
                this->mState = BOWSER_STATE_IDLE;
                this->mdCcAcPos_c.flags &= ~BOWSER_CC_DISABLED;
            }
            return;

        default:
            return;
    }
}

void daKpa_c::ActSpitFireIntoSky() {
    if (mAnmModel.file == gKoopaFire3AnimationFile.filePtr ||
        (mAnmModel.file == gKoopaFire3StAnimationFile.filePtr &&
         (u16)((u32)mAnmModel.currFrame >> 12) > 0x2a )) {
        int frame = (u16)((u32)mAnmModel.currFrame >> 12);
        if (mSoundID != BOWSER_SND_FIRE_LOOP)
            mSoundHandle = 0;
        mSoundID = BOWSER_SND_FIRE_LOOP;
        mSoundHandle = Sound::PlayLong(mSoundHandle, KPA_SOUND_BANK, mSoundID, mCamSpacePos, 0);
        if (mFireTimer % KPA_FIRE_PERIOD == 0) {
            Vector3 pos = mPos;
            pos.x += FX_SinIdx((u16)mPrevAngle.y >> 4) * KPA_SKY_FIRE_MOUTH_OFFSET;
            pos.y += FX32_CONST(180);
            pos.z += FX_CosIdx((u16)mPrevAngle.y >> 4) * KPA_SKY_FIRE_MOUTH_OFFSET;
            if (frame >= KPA_SKY_FIRE_START_FRAME && frame < KPA_SKY_FIRE_END_FRAME) {
                dActor_c::Spawn(BOWSER_ACTOR_KOOPAFIRE,
                                ((u32)RandomIntInternal(&gActorRng.value) >> 16) % KPA_CHANCE_DIVISOR << KPA_FIRE_ROW_SHIFT |
                                    KPA_FIRE_PARAM_AIMED,
                                pos, &mPrevAngle, mAreaId, -1);
            } else {
                dActor_c::Spawn(BOWSER_ACTOR_KOOPAFIRE,
                                ((u32)RandomIntInternal(&gActorRng.value) >> 16) % KPA_CHANCE_DIVISOR << KPA_FIRE_ROW_SHIFT | 1,
                                pos, &mPrevAngle, mAreaId, -1);
            }
        }
        this->mFireTimer++;
    }
    this->mCondFlags |= BOWSER_COND_BREATHING;
    if (Bowser_IsAnimAtLastFrame() == 0)
    {
        return;
    }
    switch (this->mStep)
    {
        case SKY_FIRE_STEP_START:
            InitAnimation(ANIM_FIRE3_ST, ANIM_PLAY_ONCE);
            PlayBank3SoundAtPosition(BOWSER_SND_B5, &mCamSpacePos);
            this->mStep++;
            return;

        case SKY_FIRE_STEP_BREATHE:
            InitAnimation(ANIM_FIRE3, 0);
            this->mStep++;
            return;

        case SKY_FIRE_STEP_END:
            InitAnimation(ANIM_FIRE3_ED, ANIM_PLAY_ONCE);
            this->mStep++;
            return;

        case SKY_FIRE_STEP_DONE:
            this->mState = BOWSER_STATE_IDLE;
            this->mCondFlags &= ~BOWSER_COND_BREATHING;
            return;
    }
}

void daKpa_c::ActHitMine() {
    if (this->mTimer == 0) {
        this->mHorzSpeed = -FX32_CONST(28);
        this->mSpeed.y = FX32_CONST(80);
        this->mAngle.y = this->mAngleToCenter + DEG(180);
        this->mAirborne = 1;
        this->mAngle.x = -DEG(16.875);
        PlayBank3SoundAtPosition(BOWSER_SND_LEAP, &mCamSpacePos);
    } else {
        if ((u16)this->mAngle.x > DEG(16.875)) {
            this->mAngle.x -= DEG(16.875);
        } else {
            this->mAngle.x = 0;
        }
    }
    {
        u8 st = this->mStep;
        if (st == 0) {
            InitAnimation(ANIM_DAMAGE2_ST, ANIM_PLAY_ONCE);
            this->mStep++;
            this->mStepCounter = 0;
            return;
        }
        if (st == 1) {
            BounceEffects(&this->mStepCounter);
            if (this->mStepCounter == 1)
                InitAnimation(ANIM_DAMAGE2_ED, ANIM_PLAY_ONCE);
            if (this->mStepCounter < KPA_DAMAGE_FALL_STEPS) return;
            this->mSpeed.y = 0;
            this->mHorzSpeed = 0;
            this->mStep++;
            return;
        }
        if (st != KPA_DAMAGE_WAIT_STEP) return;
        if (Bowser_IsAnimAtLastFrame() != 0) {
            if (this->mHealth == 1) this->mState = BOWSER_STATE_PLAY_ANIM_0F;
            else this->mState = BOWSER_STATE_IDLE;
        }
        this->mAirborne = 0;
    }
}

int daKpa_c::SetAnimJump() {
    InitAnimation(ANIM_JUMP1, ANIM_PLAY_ONCE);
    int r = this->mAnmModel.WillHitFrame(KPA_JUMP_RELEASE_FRAME);
    if (r != 0) return 1;
    return 0;
}

int daKpa_c::BowserLand() {
    struct Vector3 v;
    bool b;
    if(this->mWithMeshClsn.IsOnGround()){
        this->mHorzSpeed = 0;
        this->mSpeed.y = 0;
        v.x = this->mPos.x;
        v.y = this->mPos.y;
        v.z = this->mPos.z;
        SpawnBossLandingDust(&v, 0);
        InitAnimation(ANIM_JUMP2, ANIM_PLAY_ONCE);
        PlayBank3SoundAtPosition(BOWSER_SND_LAND, &mCamSpacePos);
        if(this->mVariantID == BOWSER_FIGHT_DARK_WORLD){
            b = (this->mDistToTarget >= FX32_CONST(850));
            if (!this->mTargetPlayer->IsInAir())
                (this->mTargetPlayer)->HitByBowserLanding(b);
        }
        return 1;
    }
    return 0;
}

void daKpa_c::ShortSecondHop() {
    if (this->mVariantID != BOWSER_FIGHT_SKY) return;
    if (!(this->mCondFlags & BOWSER_COND_RECOVERING)) return;
    if (this->mDistToCenter > FX32_CONST(1000)) {
        this->mHorzSpeed = FX32_CONST(30);
    }
}

void daKpa_c::ActBigJump() {
    unsigned char st = this->mStep;
    Vector3 vec;

    if (st == 0) {
        if (SetAnimJump() == 0)
            return;
        if (this->mVariantID == BOWSER_FIGHT_SKY && (this->mCondFlags & BOWSER_COND_RECOVERING)) {
            this->mSpeed.y = FX32_CONST(40);
        } else {
            this->mSpeed.y = FX32_CONST(50);
        }
        PlayBank3SoundAtPosition(BOWSER_SND_LEAP, &mCamSpacePos);
        this->mStepCounter = 0;
        this->mHorzSpeed = 0;
        ShortSecondHop();
        if (this->mHorzSpeed == 0) {
            this->mPos.x = this->mLastGroundPos.x;
            this->mPos.z = this->mLastGroundPos.z;
        }
        (this->mStep)++;
        this->mAnimSpeed = FX32_CONST(1.0);
        return;
    }
    if (st == 1) {
        if (this->mVariantID == BOWSER_FIGHT_SKY && (this->mCondFlags & BOWSER_COND_RECOVERING)) {
            ResetFallenOffStage();
        }
        if (BowserLand() == 0) {
            if (this->mPos.y >= this->mLastGroundPos.y)
                return;
        }
        if (this->mSpeed.y != 0) {
            vec = this->mPos;
            SpawnBossLandingDust(&vec, 0);
            InitAnimation(ANIM_JUMP2, ANIM_PLAY_ONCE);
        }
        this->mCondFlags &= ~BOWSER_COND_RECOVERING;
        this->mHorzSpeed = 0;
        this->mSpeed.y = 0;
        this->mPos.y = this->mLastGroundPos.y;
        (this->mStep)++;
        SpawnShockwave();
        if (this->mVariantID == BOWSER_FIGHT_FIRE_SEA) {
            void* a;
            this->mState = BOWSER_STATE_ARENA_TILT;
            a = dActor_c::FindWithActorID(BOWSER_ACTOR_KOOPA2BG, 0);
            if (a != 0) {
                this->mArenaBgUniqueID = ((dActor_c *)a)->uniqueID;
            }
        }
        return;
    }
    if (Bowser_IsAnimAtLastFrame() != 0) {
        this->mState = BOWSER_STATE_IDLE;
    }
}

void daKpa_c::ActQuickJump() {
    unsigned char k = this->mStep;
    if (k == 0) {
        if (!SetAnimJump())
            return;
        this->mSpeed.y = FX32_CONST(50);
        this->mHorzSpeed = FX32_CONST(25);
        this->mStepCounter = 0;
        this->mStep++;
        PlayBank3SoundAtPosition(BOWSER_SND_LEAP, &mCamSpacePos);
    } else if (k == 1) {
        if (!BowserLand())
            return;
        this->mStep++;
    } else {
        if (Bowser_IsAnimAtLastFrame()) this->mState = BOWSER_STATE_IDLE;
    }
}

void daKpa_c::ActHitEdge() {
    this->mHorzSpeed = 0;
    if (this->mTimer == 0) {
        this->mStepCounter = 0;
    }
    InitAnimation(ANIM_STRETCH, ANIM_PLAY_ONCE);
    int r = Bowser_IsAnimAtLastFrame();
    if (r != 0) {
        this->mState = BOWSER_STATE_TURN_IN_PLACE;
    }
}

void daKpa_c::ActSpitFireOntoFloor() {
    if (this->mTimer == 0) {
        daPly_c *player = this->mTargetPlayer;
        if (player == 0 || player->GetHealth() > KPA_LOW_HEALTH) {
            u32 rnd = RandomIntInternal(&gActorRng.value);
            u32 hi = rnd >> 16;
            u32 m = hi % KPA_CHANCE_DIVISOR;
            this->mFireballShots = (char)((m % KPA_MAX_FIREBALL_SHOTS) + 1);
        } else {
            this->mFireballShots = KPA_MAX_FIREBALL_SHOTS;
        }
    }
    if ((int)this->mAnmModel.file == (int)gKoopaFire2AnimationFile.filePtr) {
        if (this->mAnmModel.WillHitFrame(KPA_FLOOR_FIRE_FRAME)) {
            Vector3 pos = mPos;
            Vector3_16 dir = mAngle;
            pos.x += FX_SinIdx((u16)dir.y >> 4) * KPA_FLOOR_FIRE_MOUTH_OFFSET;
            pos.y += FX32_CONST(88);
            pos.z += FX_CosIdx((u16)dir.y >> 4) * KPA_FLOOR_FIRE_MOUTH_OFFSET;
            dir.x = FX32_CONST(1);
            SpawnFireball(pos, &dir, FX32_CONST(30), FX32_CONST(10), 0);
            PlayBank3SoundAtPosition(BOWSER_SND_FIREBALL, &mCamSpacePos);
        }
    }
    if (Bowser_IsAnimAtLastFrame() != 0) {
        if ((int)this->mAnmModel.file == (int)gKoopaFire2AnimationFile.filePtr) {
            this->mStep++;
            if (this->mStep >= this->mFireballShots) {
                this->mState = BOWSER_STATE_IDLE;
            }
        } else {
            InitAnimation(ANIM_FIRE2, 0);
        }
        this->mAnmModel.currFrame = 0;
    }
}

int daKpa_c::TurnOnTimer(unsigned short minFrames, int turnStep) {
    int done;
    unsigned char step = this->mStep;
    if (step == 0) {
        InitAnimation(ANIM_WALK_ST, ANIM_PLAY_ONCE);
        if (Bowser_IsAnimAtLastFrame() != 0) {
            this->mStep++;
        }
    } else if (step == 1) {
        InitAnimation(ANIM_WALK_ED, ANIM_PLAY_ONCE);
        if (Bowser_IsAnimAtLastFrame() != 0) {
            this->mStep++;
        }
    } else {
        InitAnimation(BOWSER_ANIM_IDLE, 0);
    }
    done = 0;
    this->mHorzSpeed = 0;
    this->mAngle.y += turnStep;
    if (this->mTimer >= minFrames)
        done = 1;
    return done;
}

void daKpa_c::ActTurnFromEdge() {
    int finished = TurnOnTimer(KPA_TURN_FROM_EDGE_FRAMES, DEG(2.8125));
    if (finished != 0) {
        this->mState = BOWSER_STATE_IDLE;
    }
}

void daKpa_c::ActChargeMario() {
    if (this->mTimer == 0)
        this->mHorzSpeed = 0;

    switch (this->mStep) {
    case CHARGE_STEP_START:
        InitAnimation(ANIM_DUSH_ST, ANIM_PLAY_ONCE);
        this->mStepCounter = 0;
        if (Bowser_IsAnimAtLastFrame() != 0)
            this->mStep = CHARGE_STEP_DASH;
        break;
    case CHARGE_STEP_DASH:
        InitAnimation(ANIM_DUSH, 0);
        this->mHorzSpeed = FX32_CONST(42);
        if (Bowser_IsAnimAtLastFrame() != 0) {
            this->mStepCounter++;
            if (this->mStepCounter > KPA_CHARGE_MAX_STEPS)
                this->mStep = CHARGE_STEP_BRAKE;
            if (this->mStepCounter >= KPA_CHARGE_MIN_STEPS) {
                if (this->GetSubtraction(this->mAngleToTarget, this->mAngle.y) > DEG(45)) {
                    this->mStep = CHARGE_STEP_BRAKE;
                    this->mParticleHandle = 0;
                }
            }
        }
        ApproachLinear(this->mAngle.y, this->mAngleToTarget, DEG(2.8125));
        break;
    case CHARGE_STEP_BRAKE:
        this->mStepCounter = 0;
        InitAnimation(ANIM_DUSH_ED, ANIM_PLAY_ONCE);
        this->mParticleHandle =
            Particle::System::New(this->mParticleHandle, kPtclSlideDust, this->mPos.x,
                                  this->mPos.y + FX32_CONST(50), this->mPos.z, 0, 0);
        if (ApproachLinear(this->mHorzSpeed, 0, FX32_ONE) != 0)
            this->mStep = CHARGE_STEP_SETTLE;
        break;
    case CHARGE_STEP_SETTLE:
        this->mHorzSpeed = 0;
        if (Bowser_IsAnimAtLastFrame() != 0) {
            if (this->mVariantID == BOWSER_FIGHT_SKY)
                this->mTimer = KPA_CHARGE_SETTLE_FRAMES_SKY;
            else
                this->mTimer = KPA_CHARGE_SETTLE_FRAMES;
            if (this->mStepCounter > this->mTimer) {
                this->mState = BOWSER_STATE_IDLE;
                this->mAnimSpeed = FX32_CONST(1.0);
            }
            this->mStepCounter++;
        }
        break;
    default:
        break;
    }

    if (this->mWithMeshClsn.IsOnGround())
        return;
    this->mState = BOWSER_STATE_PLAY_ANIM_1B;
    this->mPos = this->mLastGroundPos;
    this->mHorzSpeed = 0;
}

int daKpa_c::CheckHitMine() {
    Vector3 v;
    dActor_c *closest = this->ClosestWithActorID(BOWSER_ACTOR_KIRAI);
    if (closest) {
        v.x = this->mPos.x;
        v.y = this->mPos.y;
        v.z = this->mPos.z;
        if (((daKirai_c *)closest)->IsInTriggerRange(&v)) {
            ((daKirai_c *)closest)->Explode();
            return 1;
        }
    }
    return 0;
}

void daKpa_c::ActThrown() {
    if (this->mTimer < KPA_ACT_THROWN_TIMER_FRAMES_LIMIT) {
        this->mStepCounter = 0;
    }

    int referenceY = this->mPos.y;
    if (this->mPos.y > this->mHomePos.y) {
        Vector3 v;
        dBgCh_Gnd rg;
        int base = this->mHomePos.y;
        int zz = this->mPos.z;
        int xx = this->mPos.x;
        int yy = base + FX32_CONST(150);
        v.x = xx;
        v.y = yy;
        v.z = zz;
        rg.SetObjAndPos(v, this);
        if (rg.DetectClsn() != 0) {
            int hy = rg.clsnY;
            if (hy >= this->mHomePos.y - FX32_CONST(100))
                referenceY = hy;
        }
    }

    if (this->mStep == 0) {
        InitAnimation(ANIM_HOLD, 0);

        int dy = this->mPos.y - referenceY;
        if (dy > FX32_CONST(200) || this->mDistToCenter > FX32_CONST(3500)) {
            if (this->mHorzSpeed >= FX32_CONST(30)) {
                ApproachLinear(this->mHorzSpeed, FX32_CONST(30), FX32_CONST(4));
            }
        }

        BounceEffects(&this->mStepCounter);

        if (this->mWithMeshClsn.IsOnGround() != 0) {
            if (this->mWithMeshClsn.JustHitGround() == 0) {
                this->mHorzSpeed = 0;
                this->mBounceOnLand = 0;
                this->mStep++;
                InitAnimation(ANIM_STAND_UP, ANIM_PLAY_ONCE);
            }
        }
    } else {
        if (Bowser_IsAnimAtLastFrame() != 0) {
            this->mState = BOWSER_STATE_IDLE;
        }
    }

    if (CheckHitMine() != 0) {
        this->mHealth--;
        if (this->mHealth <= 0) {
            this->mState = BOWSER_STATE_DEFEATED;
        } else {
            this->mState = BOWSER_STATE_HURT_HOP;
        }
    }
}

void daKpa_c::SetGoalInvisible() {
    this->mTargetOpacity = 0;
    if (this->mOpacity != 0) return;
    this->mHorzSpeed = 0;
    this->mSpeed.y = 0;
    this->mPos.y = this->mHomePos.y - FX32_CONST(1000);
    if (Vec3_HorzLen(&mPos) < FX32_CONST(3800))
        return;
    {
        Vector3 zero;
        int a;
        zero.x = 0;
        zero.y = 0;
        zero.z = 0;
        a = (unsigned short)Vec3_HorzAngle(&zero, &mPos) >> 4;
        this->mPos.x = FX_SinIdx(a) * KPA_ARENA_RADIUS;
        this->mPos.z = FX_CosIdx(a) * KPA_ARENA_RADIUS;
    }
}

void daKpa_c::ActJumpOntoStage() {
    Vector3 pos;
    int hit;
    int ground;

    ground = this->mHomePos.y - FX32_CONST(2000);
    hit = 0;
    if (this->mPos.y >= this->mHomePos.y) {
        dBgCh_Gnd rc;
        {
            int pz = this->mPos.z;
            int py = this->mHomePos.y + FX32_CONST(150);
            int px = this->mPos.x;
            pos.x = px;
            pos.y = py;
            pos.z = pz;
        }
        rc.SetObjAndPos(pos, this);
        if (rc.DetectClsn()) {
            ground = rc.clsnY;
            if (rc.GetClsnID() != -1)
                hit = 1;
        }
    }

    this->mCondFlags |= BOWSER_COND_RECOVERING;

    switch (this->mStep) {
    case JUMP_ON_STEP_WAIT:
    {
        if (this->mTimer == 0) {
            this->mAngle.z = 0;
            this->mAngle.x = this->mAngle.z;
        }
        this->mAngle.x += DEG(11.25);
        this->mAngle.z += DEG(11.25);
        if ((this->mAngle.x & 0xffff) == 0 )
            (this->mStep)++;
        SetGoalInvisible();
        return;
    }
    case JUMP_ON_STEP_JUMP:
        InitAnimation(ANIM_JUMP1, ANIM_PLAY_ONCE);
        if ((((u32)this->mAnmModel.currFrame << 4) >> 16) >= KPA_JUMP_RELEASE_FRAME) {
            this->mAngle.y = this->mAngleToCenter;
            this->mPrevAngle.y = this->mAngle.y;
            this->mSpeed.y = FX32_CONST(40);
            PlayBank3SoundAtPosition(BOWSER_SND_LEAP, &mCamSpacePos);
            this->mVertAccel = 0;
            this->mTargetOpacity = KPA_OPACITY_FULL;
            this->mStepCounter = 0;
            (this->mStep)++;
            return;
        }
        SetGoalInvisible();
        return;
    case JUMP_ON_STEP_FALL:
    {
        int thr;
        if (this->mVariantID == BOWSER_FIGHT_FIRE_SEA) thr = FX32_CONST(2300); else thr = FX32_CONST(2500);
        if (this->mPos.y >= this->mHomePos.y) {
            this->mVertAccel = -FX32_CONST(1.0);
            if (this->mDistToCenter < thr) {
                int d = ground - this->mHomePos.y;
                if (d < 0) d = -d;
                if (d < FX32_CONST(100))
                    ApproachLinear(this->mHorzSpeed, 0, FX32_CONST(5));
                else
                    ApproachLinear(this->mHorzSpeed, FX32_CONST(75), FX32_CONST(2));
            } else {
                ApproachLinear(this->mHorzSpeed, FX32_CONST(75), FX32_CONST(2));
            }
        }
        if (BowserLand()) {
            (this->mStep)++;
            if (hit == 0) {
                SpawnShockwave();
            } else {
                if (this->mVariantID == BOWSER_FIGHT_SKY) {
                    this->mState = BOWSER_STATE_JUMP;
                    this->mAnimSpeed = FX32_CONST(4);
                    this->mVertAccel = -FX32_CONST(2);
                }
            }
            if (this->mVariantID == BOWSER_FIGHT_FIRE_SEA) {
                dActor_c *r;
                this->mState = BOWSER_STATE_ARENA_TILT;
                r = dActor_c::FindWithActorID(BOWSER_ACTOR_KOOPA2BG, 0);
                if (r) this->mArenaBgUniqueID = r->uniqueID;
                this->mVertAccel = -FX32_CONST(2);
            }
        }
        ResetFallenOffStage();
        return;
    }
    case JUMP_ON_STEP_LAND:
        if (Bowser_IsAnimAtLastFrame() != 0) {
            this->mState = BOWSER_STATE_IDLE;
            this->mCondFlags &= ~BOWSER_COND_RECOVERING;
            this->mVertAccel = -FX32_CONST(2);
        }
        return;
    }
}

void daKpa_c::ActDance() {
    InitAnimation(ANIM_VEXING, 0);
    if (Bowser_IsAnimAtLastFrame() != 0) {
        this->mState = BOWSER_STATE_IDLE;
    }
}

void daKpa_c::SpawnCollectable() {
    Vector3 base = mPos;
    base.y += FX32_CONST(50);

    mdCcAcPos_c.flags |= BOWSER_CC_DISABLED;

    if (mVariantID == BOWSER_FIGHT_SKY) {
        Vector3 pos = mPos;
        pos.y += FX32_CONST(160);
        dActor_c::Spawn(BOWSER_ACTOR_LAST_STAR, 7 , pos, 0, mAreaId, -1);
    } else {
        Particle::System::NewSimple(kPtclBowserDefeatA, base.x, base.y, base.z);
        Particle::System::NewSimple(kPtclBowserDefeatB, base.x, base.y, base.z);
        daObjKey_c *key =
            (daObjKey_c *)dActor_c::Spawn(BOWSER_ACTOR_OBJ_KEY, mVariantID, mPos, 0, mAreaId, -1);
        key->mSpinSpeed = mSpinSpeed;
        PlayBank3SoundAtPosition(BOWSER_SND_DEFEATED, &mCamSpacePos);
    }
}

void daKpa_c::FlyBackDead() {
    InitAnimation(ANIM_DAMAGE, ANIM_PLAY_ONCE);
    if (this->mVariantID == BOWSER_FIGHT_SKY)
        this->mHorzSpeed = -FX32_CONST(28);
    else
        this->mHorzSpeed = -FX32_CONST(25);
    this->mSpeed.y = FX32_CONST(80);
    this->mVertAccel = -FX32_CONST(2);
    this->mAngle.y = (short)(this->mAngleToCenter + DEG(180));
    this->mStepCounter = 0;
    this->mStep += 1;
    this->mdCcAcPos_c.radius = FX32_CONST(180);
    PlayBank3SoundAtPosition(BOWSER_SND_LEAP, &mCamSpacePos);
}

void daKpa_c::DeadBounce() {
    this->mAirborne = 1;
    BounceEffects(&this->mStepCounter);
    if (this->mWithMeshClsn.JustHitGround()) {
        if ((int)this->mAnmModel.file == (int)gKoopaDamageAnimationFile.filePtr) {
            InitAnimation(ANIM_DEAD_ST, ANIM_PLAY_ONCE);
        }
        this->mHorzSpeed >>= 1;
    }
    if (this->mWithMeshClsn.IsOnGround()) {
        if (!this->mWithMeshClsn.JustHitGround()) {
            this->mHorzSpeed = 0;
            this->mStep++;
        }
    }
    LoopLayDownAnimation();
}

int daKpa_c::DeadWaitForMario() {
    int r = 0;
    LoopLayDownAnimation();
    if ((int)this->mAnmModel.file == (int)gKoopaDeadAnimationFile.filePtr) {
        if (this->mTargetPlayer != 0) {
            int *targetPos = &this->mTargetPlayer->mPos.x;
            struct Vector3 v;
            s16 ang;
            v.x = targetPos[0];
            v.y = targetPos[1];
            v.z = targetPos[2];
            ang = this->mTargetPlayer->mAngle.y;
            if (Vec3_HorzDist(&mPos, &v) < FX32_CONST(600)) {
                if (this->GetSubtraction(ang, this->mAngleToTarget) > DEG(135)) r = 1;
            }
        }
    }
    this->mStepCounter = 0;
    return r;
}

int daKpa_c::DeadTwirlUp() {
    int done = 0;
    Vector3 pos = mPos;
    pos.y += FX32_CONST(50);

    mParticleHandle = Particle::System::New(mParticleHandle, KPA_PTCL_DEFEAT_TWIRL, pos.x, pos.y, pos.z, 0, 0);

    if (this->mScale.x < 0xccc) {
        this->mSpinSpeed += 0x80;
    }

    if (this->mScale.x > 0x334) {
        this->mScale.x -= FX32_CONST(0.02);
        this->mScale.z -= FX32_CONST(0.02);
    } else {
        this->mScale.y -= 0x29;
        this->mSpeed.y = FX32_CONST(10);
        this->mVertAccel = 0;
    }

    if (this->mScale.y < FX32_CONST(0.5))
        done = 1;

    this->mAngle.y += this->mSpinSpeed;

    if (this->mOpacity > KPA_TWIRL_FADE_STEP) {
        this->mOpacity -= KPA_TWIRL_FADE_STEP;
    }

    if (done == 0) {
        if (this->mSoundID != BOWSER_SND_SHRINK_LOOP)
            this->mSoundHandle = 0;
        this->mSoundID = BOWSER_SND_SHRINK_LOOP;
        this->mSoundHandle =
            Sound::PlayLong(this->mSoundHandle, KPA_SOUND_BANK, this->mSoundID, this->mCamSpacePos, 0);
    }
    return done;
}

void daKpa_c::DeadHide() {
    int y = this->mPos.y;

    this->mPos.x = 0;
    this->mPos.y = y;
    this->mPos.z = 0;
    this->mScale.x = 0;
    this->mScale.y = 0;
    this->mScale.z = 0;
    this->mHorzSpeed = 0;
    this->mSpeed.y = 0;
    this->mVertAccel = 0;
    this->mDropsShadow = 0;
    this->mdCcAcPos_c.flags |= BOWSER_CC_DISABLED;
}

int daKpa_c::DeadDefaultStageEnding() {
    int ret = 0;
    u16 outer = this->mStepCounter;

    if (outer <= 1) {
        u8 inner;

        if (outer == 0) {
            this->mStepCounter++;
            this->mTalkStep = 0;
        }

        inner = this->mTalkStep;
        switch (inner) {
        case BOWSER_TALK_STEP_START:
            if (this->mTargetPlayer->StartTalk(*this, 1)) {
                Sound::ChangeMusicVolume(SOUND_VOLUME_DUCKED, FX32_CONST(21.4));
                this->mTalkStep++;
            }
            break;

        case BOWSER_TALK_STEP_MESSAGE:
            if (this->mTargetPlayer->GetTalkState() == PLAYER_TALK_STARTING) {
                int msg = (this->mVariantID == BOWSER_FIGHT_DARK_WORLD) ? KPA_MSG_DEFEATED_DARK_WORLD : KPA_MSG_DEFEATED_OTHER;
                if (this->mTargetPlayer->ShowMessage(*this, msg, &mPos, 0, KPA_TALK_CAMERA_FLAG_3))
                    this->mTalkStep++;
            }
            break;

        case BOWSER_TALK_STEP_WAIT_END:
            if (this->mTargetPlayer->GetTalkState() == PLAYER_TALK_NONE) {
                this->mStepCounter++;
                this->mTalkStep++;
                InitAnimation(ANIM_DEAD_ED, ANIM_PLAY_ONCE);
                Sound::StopLoadedMusic_Layer1(MUSIC_FADE_FRAMES);
                Sound::ChangeMusicVolume(SOUND_VOLUME_MAX, FX32_CONST(7.1333));
            }
            break;
        }
    } else {
        if (DeadTwirlUp()) {
            DeadHide();
            SpawnCollectable();
            ret = 1;
        }
    }

    return ret;
}

int daKpa_c::DeadFinalStageEnding() {
    int ret = 0;
    unsigned short mode = this->mStepCounter;
    Vector3 pos;

    if (mode <= 1) {
        if (mode == 0) {
            this->mStepCounter++;
            this->mTalkStep = 0;
        }

        switch (this->mTalkStep) {
        case BOWSER_TALK_STEP_START:
            if (this->mTargetPlayer->StartTalk(*this, 1))
                this->mTalkStep++;
            break;

        case BOWSER_TALK_STEP_MESSAGE:
            if (this->mTargetPlayer->GetTalkState() == PLAYER_TALK_STARTING) {
                unsigned m = (NumStars() != KPA_TOTAL_STARS) ? KPA_MSG_LAST_STAR : KPA_MSG_LAST_STAR_ALL_STARS;
                if (this->mTargetPlayer->ShowMessage(*this, m, &mPos, 0, KPA_TALK_CAMERA_FLAG_3)) {
                    this->mTalkStep++;
                    Message::PrepareTalk();
                }
            }
            break;

        case BOWSER_TALK_STEP_WAIT_END:
            if (this->mTargetPlayer->GetTalkState() == PLAYER_TALK_NONE) {
                Sound::StopLoadedMusic_Layer1(MUSIC_FADE_FRAMES);
                SpawnCollectable();
                this->mStepCounter++;
                this->mTalkStep++;
                InitAnimation(ANIM_DEAD_ED, ANIM_PLAY_ONCE);
            }
            break;
        }
    } else {
        if (this->mOpacity > KPA_ENDING_FADE_STEP) {
            this->mOpacity -= KPA_ENDING_FADE_STEP;
            pos = mPos;
            pos.y += FX32_CONST(50);
            mParticleHandle =
                Particle::System::New(mParticleHandle, KPA_PTCL_DEFEAT_TWIRL, pos.x, pos.y, pos.z, 0, 0);
        } else {
            DeadHide();
            ret = 1;
        }
    }

    return ret;
}

void daKpa_c::ActDead() {
    switch (this->mStep) {
    case DEAD_STEP_FLY_BACK:
        FlyBackDead();
        break;
    case DEAD_STEP_BOUNCE:
        DeadBounce();
        break;
    case DEAD_STEP_WAIT_FOR_MARIO:
        if (DeadWaitForMario() == 0)
            break;
        this->mStepCounter = 0;
        if (this->mVariantID == BOWSER_FIGHT_SKY) { this->mStep = DEAD_STEP_FINAL_STAGE_ENDING; break; }
        this->mStep++;
        break;
    case DEAD_STEP_STAGE_ENDING:
        if (DeadDefaultStageEnding() == 0)
            break;
        this->mStep++;
        break;
    case DEAD_STEP_FINAL_STAGE_ENDING:
        if (DeadFinalStageEnding() != 0)
            this->mStep++;
        break;
    case DEAD_STEP_FINAL_DONE: break;
    }
}

void daKpa_c::TiltPlatform(int tiltSpeed) {
    daKpa2Bg_c *arena = (daKpa2Bg_c *)dActor_c::FindWithID(this->mArenaBgUniqueID);
    if (arena == 0)
        return;
    s16 angle = mAngleToCenter + DEG(180);
    arena->mAngleXSpeed = (tiltSpeed * FX_CosIdx((u16)angle >> 4)) >> 12;
    arena->mAngleZSpeed = (tiltSpeed * -FX_SinIdx((u16)angle >> 4)) >> 12;
}

void daKpa_c::ActTiltLavaPlatform() {
    daKpa2Bg_c *found;
    int i;
    int flag;
    const short *p;
    this->mSpeed.y = this->mTerminalVelocity;
    found = (daKpa2Bg_c*)dActor_c::FindWithID(this->mArenaBgUniqueID);
    if (found == 0) { this->mState = BOWSER_STATE_IDLE; return; }
    p = sBowsertiltPlatformData[0];
    i = 0;
    flag = 1;
    while (p[2] != 0) {
        int timer = this->mTimer;
        if (timer < p[2]) {
            short a = sBowsertiltPlatformData[i][0];
            short b = sBowsertiltPlatformData[i][1];
            int v;
            if (a > 0) {
                v = (short)(b * (sBowsertiltPlatformData[i][2] - 1 - timer));
            } else {
                i -= 1;
                v = (short)(b * (timer - sBowsertiltPlatformData[i][2]));
            }
            TiltPlatform(v);
            if (v != 0 && (this->mTimer & 1)) {
                found->PlayTiltSound();
            }
            flag = 0; break;
        }
        p += KPA_TILT_ROW_SHORTS;
        i += 1;
    }
    if (flag != 0) {
        short *q = &found->mAngle.x;
        this->mState = BOWSER_STATE_IDLE;
        found->mAngleXSpeed = 0;
        found->mAngleYSpeed = 0;
        found->mAngleZSpeed = 0;
        q[0] = 0; q[1] = 0; q[2] = 0;
        this->mSpeed.y = 0;
    }
}

int daKpa_c::CheckFallenOffStage() {
    int state = this->mState;
    if (state != BOWSER_STATE_RECOVER && state != BOWSER_STATE_ARENA_TILT) {
        if (this->mPos.y < this->mHomePos.y - FX32_CONST(1000))
            return 1;
        this->mWithMeshClsn.IsOnGround();
    }
    return 0;
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == BOWSER_ACTOR_PLAYER;
}

void daKpa_c::FreeUpdate() {
    this->mHoldStep = 0;
    u32 id;
    if (this->mState != BOWSER_STATE_DEFEATED && (id = this->mdCcAcPos_c.otherOwner) != 0) {
        daPly_c *f = static_cast<daPly_c *>(dActor_c::FindWithID(id));
        if (f != 0) {
            if (IsPlayerActor(f)) {
                Vector3 v;
                v.x = this->mPos.x;
                v.y = this->mPos.y;
                v.z = this->mPos.z;
                f->Hurt(v, KPA_HURT_DAMAGE, FX32_CONST(8), 1, 0, 1);
            }
        }
    }

    s32 idx = this->mState;
    (this->*sBowserStateTable[idx].pmf)();

    this->mTimer++;
    if (this->mState != idx) {
        this->mStep = 0;
        this->mTimer = 0;
    }

    this->UpdatePos(&this->mdCcAcPos_c);

    if (this->mVariantID == BOWSER_FIGHT_FIRE_SEA)
        dBgCh_Actr_UpdateContinuousExceptSlot0_Veneer(&this->mWithMeshClsn);
    else
        dBgCh_Actr_UpdateContinuous_Veneer(&this->mWithMeshClsn);

    if (this->mWithMeshClsn.IsOnGround()) {
        void* fr = this->mWithMeshClsn.GetFloorResult();
        ((dBgPi *)fr)->surface.CopyNormalTo(this->mGroundNormal);
        this->mLastGroundPos = this->mPos;
        if (this->mBounceOnLand != 0 && this->mWithMeshClsn.JustHitGround()) {
            this->mSpeed.y = (this->mSpeed.y * -KPA_BOUNCE_PERCENT) / 100;
            if (this->mSpeed.y >= FX32_CONST(20))
                this->mSpeed.y = FX32_CONST(20);
        } else if (this->mGroundNormal.y != 0) {
            this->mSpeed.y = -(FX_Div(FX_MUL(this->mGroundNormal.x, this->mSpeed.x) +
                                          FX_MUL(this->mGroundNormal.z, this->mSpeed.z),
                                      this->mGroundNormal.y) +
                               FX32_CONST(8));
        }
    }

    if (sStateKeepsOnStage[idx] != 0) {
        if (!this->mWithMeshClsn.IsOnGround()) {
            mPos = mLastGroundPos;
            mPos.x += FX_SinIdx((u16)mAngleToCenter >> 4) << 3;
            mPos.z += FX_CosIdx((u16)mAngleToCenter >> 4) << 3;
        } else {
            this->mLastGroundPos = this->mPos;
        }
    }

    if (CheckFallenOffStage() == 0)
        return;
    this->mState = BOWSER_STATE_RECOVER;
    this->mStep = 0;
    this->mTimer = 0;
}

void daKpa_c::HeldUpdate() {
    int v;
    short a;
    this->mCondFlags &= ~BOWSER_COND_BREATHING;

    switch (this->mHoldStep) {
    case HOLD_STEP_GRAB:
        this->mdCcAcPos_c.flags |= BOWSER_CC_DISABLED;
        PlayBank3SoundAtPosition(BOWSER_SND_GRABBED, &mCamSpacePos);
        this->mState = BOWSER_STATE_THROWN;
        InitAnimation(ANIM_HOLD_ST, 0);
        this->mAnimSpeed = FX32_CONST(1.0);
        (this->mHoldStep)++;
        break;
    case HOLD_STEP_ANIM:
        if (Bowser_IsAnimAtLastFrame()) {
            InitAnimation(ANIM_HOLD, 0);
            (this->mHoldStep)++;
        }
        break;
    case HOLD_STEP_SWING:
        break;
    }

    this->mSwingSpeed = this->mGrabbedPlayer->mAngleYSpeed;
    v = this->mSwingSpeed;
    a = this->mGrabbedPlayer->mAngle.y;
    if (v < 0) {
        v = -v;
    }
    this->mAngle.x = -v;
    this->mAngle.y = a;

    mPos = mGrabbedPlayer->mPos;
    mPos.x += FX_SinIdx((u16)a >> 4) * KPA_HELD_OFFSET;
    mPos.y += FX32_CONST(24) - FX_SinIdx((u16)mAngle.x >> 4) * KPA_HELD_OFFSET;
    mPos.z += FX_CosIdx((u16)a >> 4) * KPA_HELD_OFFSET;
}

void daKpa_c::ThrownDroppedUpdate() {
    int v;
    daKpaTail_c *tail;

    InitAnimation(ANIM_THROW, ANIM_PLAY_ONCE);
    if (this->mHoldState == BOWSER_HOLD_RELEASE_AFTER_ANIM) {
        if (Bowser_IsAnimAtLastFrame() == 0)
            return;
    }
    this->mHoldStep = 0;
    this->mHoldState = BOWSER_HOLD_NONE;
    this->mdCcAcPos_c.flags &= ~BOWSER_CC_DISABLED;
    this->mState = BOWSER_STATE_THROWN;
    v = this->mSwingSpeed;
    if (v < 0)
        v = -v;
    v = v * KPA_SWING_TO_THROW / KPA_SWING_RANGE;
    if (v > KPA_FAST_THROW_SPEED)
        v = v * KPA_FAST_THROW_BOOST / KPA_CHANCE_DIVISOR;
    this->mHorzSpeed = v * FX_CosIdx((u16)mAngle.x >> 4);
    this->mSpeed.y = -v * FX_SinIdx((u16)mAngle.x >> 4);
    tail = (daKpaTail_c *)dActor_c::FindWithID(this->mTailUniqueID);
    if (tail != 0) {
        tail->mState = BOWSER_TAIL_COOLDOWN;
        tail->mTimer = 0;
    }
    this->mAngle.x = 0;
    this->mTimer = 0;
    this->mStep = 0;
    this->mWithMeshClsn.ClearGroundFlag();
}

void daKpa_c::BowserLoop() {
    Vector3 zero;
    zero.x = 0;
    zero.y = 0;
    zero.z = 0;
    this->mDistToCenter = Vec3_HorzDist(&this->mPos, &zero);
    this->mAngleToCenter = Vec3_HorzAngle(&this->mPos, &zero);

    int toTarget = this->GetSubtraction(this->mAngle.y, this->mAngleToTarget);
    int toCenter = this->GetSubtraction(this->mAngle.y, this->mAngleToCenter);

    this->mCondFlags &= ~KPA_COND_FACING_MASK;
    if (toTarget < DEG(45))
        this->mCondFlags |= BOWSER_COND_FACING_TARGET;
    if (toCenter < DEG(78.75))
        this->mCondFlags |= BOWSER_COND_FACING_CENTER;
    if (this->mDistToCenter < FX32_CONST(1000))
        this->mCondFlags |= BOWSER_COND_NEAR_CENTER;
    if (this->mDistToTarget < FX32_CONST(850))
        this->mCondFlags |= BOWSER_COND_TARGET_NEAR;

    (this->*sBowserHoldStateTable[this->mHoldState].pmf)();

    if (this->mState == BOWSER_STATE_DEFEATED) return;

    unsigned char cur = this->mOpacity;
    unsigned char target = this->mTargetOpacity;
    if (target == cur) return;
    if (target > cur) {
        int v = cur + KPA_OPACITY_STEP;
        if (v >= KPA_OPACITY_FULL) {
            this->mOpacity = KPA_OPACITY_FULL;
            return;
        }
        this->mOpacity += KPA_OPACITY_STEP;
        return;
    }
    {
        int v = cur - KPA_OPACITY_STEP;
        if (v <= 0) {
            this->mOpacity = 0;
        } else {
            this->mOpacity -= KPA_OPACITY_STEP;
        }
    }
}

void daKpa_c::InitFightState() {
    this->mPickToggle = 1;
    this->mOpacity = KPA_OPACITY_FULL;
    this->mTargetOpacity = KPA_OPACITY_FULL;
    if (this->mVariantID == BOWSER_FIGHT_VARIANT_UNUSED) this->mVariantID = BOWSER_FIGHT_DARK_WORLD;
    this->mHealth = sHealthByVariant[this->mVariantID];
    this->mState = BOWSER_STATE_INTRO_WAIT;
    this->mHoldState = BOWSER_HOLD_NONE;
    this->mUnusedWord = 0;
    this->mAirborne = 0;
}

void daKpa_c::OnTailReleased() {
    this->mBounceOnLand = 1;
    this->mGrabbedPlayer = 0;
}

void daKpa_c::SetTangible(int enable) {
    if (enable)
        this->mdCcAcPos_c.flags &= ~BOWSER_CC_DISABLED;
    else
        this->mdCcAcPos_c.flags |= BOWSER_CC_DISABLED;
}

void daKpa_c::LoopLayDownAnimation() {
    int finished = this->mAnmModel.Finished();
    if (!finished) return;
    if ((int)this->mAnmModel.file != (int)gKoopaDeadStAnimationFile.filePtr)
        return;
    InitAnimation(ANIM_DEAD, 0);
}

int daKpa_c::UpdateIntroCamera() {
    dCamera_c *cam = gCamera;
    daPly_c *player = this->ClosestPlayer();
    struct Vector3 sp;
    struct Vector3* pv;
    int dist;
    int v;
    int k;
    int d;

    if (player == 0)
        return 1;

    switch (this->mCutsceneStep) {
    case INTRO_CAM_STEP_START:
        cam->SetFlag_3();
        pv = &((dActor_c *)player)->mPos;
        sp = *pv;
        sp.y = this->mPos.y;
        cam->SetLookAt(sp);
        this->mCamLookAt = sp;
        dist = Vec3_HorzDist(&mPos, &sp);
        k = (unsigned short)(short)(Vec3_HorzAngle(&mPos, &sp) - DEG(45)) >> 4;
        v = FX_MUL(dist, FX32_CONST(0.625));
        this->mCamPos.x = this->mPos.x + FX_MUL(v, FX_SinIdx(k));
        this->mCamPos.y = this->mPos.y + FX32_CONST(200);
        this->mCamPos.z = this->mPos.z + FX_MUL(v, FX_CosIdx(k));
        cam->SetPos(this->mCamPos);
        this->mCutsceneStep++;
        break;
    case INTRO_CAM_STEP_WAIT_LANDED:
        Camera_EaseOutToward(cam, &cam->lookAt, &this->mCamLookAt);
        if (player->IsInAir() != 0)
            this->mCutsceneTimer = 0;
        else
            this->mCutsceneTimer++;
        if (this->mCutsceneTimer > KPA_UPDATE_INTRO_CAMERA_CUTSCENE_TIMER_FRAMES_LIMIT)
            this->mCutsceneStep++;
        break;
    case INTRO_CAM_STEP_SWING:
        pv = &((dActor_c *)player)->mPos;
        sp = *pv;
        dist = Vec3_HorzDist(&mPos, &sp);
        d = FX_MUL(dist, FX32_CONST(0.375));
        if (d < FX32_CONST(500))
            d = FX32_CONST(500);
        k = (unsigned short)(short)(Vec3_HorzAngle(&mPos, &sp) - DEG(22.5)) >> 4;
        sp.x = this->mPos.x + FX_MUL(d, FX_SinIdx(k));
        sp.z = this->mPos.z + FX_MUL(d, FX_CosIdx(k));
        ApproachLinear(this->mCamPos.x, sp.x, FX32_CONST(4));
        ApproachLinear(this->mCamPos.z, sp.z, FX32_CONST(4));
        ApproachLinear(this->mCamLookAt.x, this->mPos.x, FX32_CONST(30));
        ApproachLinear(this->mCamLookAt.z, this->mPos.z, FX32_CONST(30));
        Camera_EaseOutToward(cam, &cam->pos, &this->mCamPos);
        if (Camera_EaseOutToward(cam, &cam->lookAt, &this->mCamLookAt) != 0)
            this->mCutsceneStep++;
        break;
    case INTRO_CAM_STEP_LOOK_AT_BOWSER: {
        int ty, tz, tx;
        tz = FX_CosIdx((u16)this->mAngle.y >> 4) * KPA_INTRO_CAM_LOOK_OFFSET + this->mPos.z;
        ty = this->mPos.y + FX32_CONST(250);
        tx = FX_SinIdx((u16)this->mAngle.y >> 4) * KPA_INTRO_CAM_LOOK_OFFSET + this->mPos.x;
        sp.x = tx;
        sp.y = ty;
        sp.z = tz;
    }
        ApproachLinear(this->mCamLookAt.x, sp.x, FX32_CONST(10));
        ApproachLinear(this->mCamLookAt.y, sp.y, FX32_CONST(10));
        ApproachLinear(this->mCamLookAt.z, sp.z, FX32_CONST(10));
        if (Camera_EaseOutToward(cam, &cam->lookAt, &this->mCamLookAt) != 0)
            return 1;
        break;
    case INTRO_CAM_STEP_RELEASE:
        cam->mFlags &= ~CAMERA_FLAG_SCRIPT_HOLD;
        break;
    default:
        break;
    }
    return 0;
}

void daKpa_c::InitAnimation(int idx, int animFlags) {
    this->mAnmModel.SetAnim((BCA_File *)(sKoopaAnimationFiles[idx]->filePtr), animFlags, FX32_ONE, 0);
    switch (idx) {
    case ANIM_DAMAGE2_ST:
        dExtAnmTexPat_c::Prepare(*(BMD_File *)sKoopaModelFile.filePtr,
                                 *(BTP_File *)gKoopaDamage2StTextureSequenceFile.filePtr);
        this->mTextureSequence.SetFile(*(BTP_File *)gKoopaDamage2StTextureSequenceFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
        this->mTextureSequence.SetFlags(ANIM_PLAY_ONCE);
        return;
    case ANIM_DAMAGE2_ED:
        dExtAnmTexPat_c::Prepare(*(BMD_File *)sKoopaModelFile.filePtr,
                                 *(BTP_File *)gKoopaDamage2EdTextureSequenceFile.filePtr);
        this->mTextureSequence.SetFile(*(BTP_File *)gKoopaDamage2EdTextureSequenceFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
        this->mTextureSequence.SetFlags(ANIM_PLAY_ONCE);
        return;
    case ANIM_DEAD:
    case ANIM_DEAD_ST:
        dExtAnmTexPat_c::Prepare(*(BMD_File *)sKoopaModelFile.filePtr,
                                 *(BTP_File *)gKoopaDeadTextureSequenceFile.filePtr);
        this->mTextureSequence.SetFile(*(BTP_File *)gKoopaDeadTextureSequenceFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
        this->mTextureSequence.SetFlags(ANIM_LOOP);
        return;
    case ANIM_THROW:
        dExtAnmTexPat_c::Prepare(*(BMD_File *)sKoopaModelFile.filePtr,
                                 *(BTP_File *)gKoopaThrowTextureSequenceFile.filePtr);
        this->mTextureSequence.SetFile(*(BTP_File *)gKoopaThrowTextureSequenceFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
        this->mTextureSequence.SetFlags(ANIM_LOOP);
        return;
    case ANIM_HOLD_ST:
        dExtAnmTexPat_c::Prepare(*(BMD_File *)sKoopaModelFile.filePtr,
                                 *(BTP_File *)gKoopaHoldTextureSequenceFile.filePtr);
        this->mTextureSequence.SetFile(*(BTP_File *)gKoopaHoldTextureSequenceFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
        this->mTextureSequence.SetFlags(ANIM_PLAY_ONCE);
        return;
    case ANIM_DAMAGE:
    default:
        dExtAnmTexPat_c::Prepare(*(BMD_File *)sKoopaModelFile.filePtr,
                                 *(BTP_File *)gKoopaWaitTextureSequenceFile.filePtr);
        this->mTextureSequence.SetFile(*(BTP_File *)gKoopaWaitTextureSequenceFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
        this->mTextureSequence.SetFlags(ANIM_LOOP);
        return;
    }
}

int daKpa_c::GetMouthFireRow() {
    int anim = (int)this->mAnmModel.file;
    if (anim == (int)gKoopaFireStAnimationFile.filePtr) {
        unsigned int frame = ((unsigned int)this->mAnmModel.currFrame << 4) >> 0x10;
        if (frame >= KPA_FIRE_ST_ROW_FIRST_FRAME) return frame - KPA_FIRE_ST_ROW_FIRST_FRAME;
    }
    if (anim == (int)gKoopaFireAnimationFile.filePtr) {
        return (((unsigned int)this->mAnmModel.currFrame << 4) >> 0x10) + KPA_FIRE_ROW_OFFSET;
    }
    return -1;
}

void daKpa_c::UpdateFootfalls() {
    int n = (unsigned short)((unsigned)this->mAnmModel.currFrame >> 12);
    int wasInWindow = this->mFootfallLatch != 0;
    int anim = (int)this->mAnmModel.file;
    int foot = 0;
    this->mFootfallLatch = 0;

    if (anim == (int)gKoopaWalkAnimationFile.filePtr) {
        if (n >= 0x14 && n <= 0x17)
            foot = KPA_FOOT_B;
        else if (n == 0x29 || n < 2)
            foot = 1;
    } else if (anim == (int)gKoopaWalkEdAnimationFile.filePtr) {
        if (n >= 0xf && n <= 0x12)
            foot = KPA_FOOT_B;
    } else if (anim == (int)gKoopaDushStAnimationFile.filePtr) {
        if (n >= 0x1c)
            foot = 1;
    } else if (anim == (int)gKoopaDushAnimationFile.filePtr) {
        if (n >= 6 && n <= 9)
            foot = KPA_FOOT_B;
        else if (n >= 0xf)
            foot = 1;
    } else if (anim == (int)gKoopaVexingAnimationFile.filePtr) {
        if (n >= 0x10 && n <= 0x13)
            foot = 1;
        else if (n >= 0x1e && n <= 0x21)
            foot = KPA_FOOT_B;
        else if (n >= 0x2d && n <= 0x30)
            foot = 1;
    } else if (anim == (int)gKoopaStandUpAnimationFile.filePtr) {
        if (n >= 0xa && n <= 0xd)
            foot = 1;
        else if (n >= 0x18 && n <= 0x1b)
            foot = KPA_FOOT_B;
    }

    if (foot == 0)
        return;
    this->mFootfallLatch = 1;
    if (wasInWindow != 0)
        return;

    if (foot == 1) {
        Vector3 dust = this->mFootPosA;
        this->HugeLandingDustAt(dust, 0);
    } else {
        Vector3 dust = this->mFootPosB;
        this->HugeLandingDustAt(dust, 0);
    }
    Sound::Play(NCS_SEQARC_SCENE, BOWSER_SND_FOOTFALL, this->mCamSpacePos);
    {
        Vector3 quake;
        quake.x = this->mPos.x;
        quake.y = this->mPos.y;
        quake.z = this->mPos.z;
        Earthquake(quake, FX32_CONST(800));
    }
}

ModelFile sKoopaModelFile(ASSET_KOOPA_MODEL_BMD);
AnimFile gKoopaDamageAnimationFile(ASSET_KOOPA_DAMAGE_BCA);
AnimFile gKoopaDamage2StAnimationFile(ASSET_KOOPA_DAMAGE2_ST_BCA);
AnimFile gKoopaDamage2EdAnimationFile(ASSET_KOOPA_DAMAGE2_ED_BCA);
AnimFile gKoopaDeadAnimationFile(ASSET_KOOPA_DEAD_BCA);
AnimFile gKoopaDeadEdAnimationFile(ASSET_KOOPA_DEAD_ED_BCA);
AnimFile gKoopaDeadStAnimationFile(ASSET_KOOPA_DEAD_ST_BCA);
AnimFile gKoopaFireAnimationFile(ASSET_KOOPA_FIRE_BCA);
AnimFile gKoopaFireEdAnimationFile(ASSET_KOOPA_FIRE_ED_BCA);
AnimFile gKoopaFireStAnimationFile(ASSET_KOOPA_FIRE_ST_BCA);
AnimFile gKoopaHoldAnimationFile(ASSET_KOOPA_HOLD_BCA);
AnimFile gKoopaHoldStAnimationFile(ASSET_KOOPA_HOLD_ST_BCA);
AnimFile gKoopaJump1AnimationFile(ASSET_KOOPA_JUMP1_BCA);
AnimFile gKoopaJump2AnimationFile(ASSET_KOOPA_JUMP2_BCA);
AnimFile gKoopaStandUpAnimationFile(ASSET_KOOPA_STAND_UP_BCA);
AnimFile gKoopaThrowAnimationFile(ASSET_KOOPA_THROW_BCA);
AnimFile gKoopaVexingAnimationFile(ASSET_KOOPA_VEXING_BCA);
AnimFile gKoopaWait1AnimationFile(ASSET_KOOPA_WAIT1_BCA);
AnimFile gKoopaWalkAnimationFile(ASSET_KOOPA_WALK_BCA);
AnimFile gKoopaWalkEdAnimationFile(ASSET_KOOPA_WALK_ED_BCA);
AnimFile gKoopaWalkStAnimationFile(ASSET_KOOPA_WALK_ST_BCA);
AnimFile gKoopaFire2AnimationFile(ASSET_KOOPA_FIRE2_BCA);
AnimFile gKoopaFire3AnimationFile(ASSET_KOOPA_FIRE3_BCA);
AnimFile gKoopaFire3StAnimationFile(ASSET_KOOPA_FIRE3_ST_BCA);
AnimFile gKoopaFire3EdAnimationFile(ASSET_KOOPA_FIRE3_ED_BCA);
AnimFile gKoopaDushStAnimationFile(ASSET_KOOPA_DUSH_ST_BCA);
AnimFile gKoopaDushAnimationFile(ASSET_KOOPA_DUSH_BCA);
AnimFile gKoopaDushEdAnimationFile(ASSET_KOOPA_DUSH_ED_BCA);
AnimFile gKoopaStretchAnimationFile(ASSET_KOOPA_STRETCH_BCA);
TexSeqFile gKoopaDamage2StTextureSequenceFile(ASSET_KOOPA_DAMAGE2_ST_BTP);
TexSeqFile gKoopaDamage2EdTextureSequenceFile(ASSET_KOOPA_DAMAGE2_ED_BTP);
TexSeqFile gKoopaDeadTextureSequenceFile(ASSET_KOOPA_DEAD_BTP);
TexSeqFile gKoopaThrowTextureSequenceFile(ASSET_KOOPA_THROW_BTP);
TexSeqFile gKoopaWaitTextureSequenceFile(ASSET_KOOPA_WAIT_BTP);
TexSeqFile gKoopaHoldTextureSequenceFile(ASSET_KOOPA_HOLD_BTP);

extern "C" {
extern const unsigned char sHealthByVariant[] = {1, 1, 3, 0};

extern const unsigned char sStateKeepsOnStage[] = {1, 0, 0, 1, 0, 0, 0, 1, 1, 1,
                                                    1, 1, 0, 0, 1, 1, 1, 0, 1, 1};
extern SharedFilePtr *const sKoopaTextureSequenceFiles[] = {
    &gKoopaDamage2StTextureSequenceFile, &gKoopaDamage2EdTextureSequenceFile, &gKoopaDeadTextureSequenceFile,
    &gKoopaThrowTextureSequenceFile, &gKoopaWaitTextureSequenceFile, &gKoopaHoldTextureSequenceFile};

extern const short sBowsertiltPlatformData[][3] = {
    {1, 10, 40},    {0, 0, 74},    {-1, -10, 114}, {1, -20, 134}, {-1, 20, 154},   {1, 40, 164},
    {-1, -40, 174}, {1, -80, 179}, {-1, 80, 184},  {1, 160, 186}, {-1, -160, 186}, {1, 0, 0},
};
extern SharedFilePtr *const sKoopaAnimationFiles[] = {
    &gKoopaDamageAnimationFile, &gKoopaDamage2StAnimationFile, &gKoopaDamage2EdAnimationFile, &gKoopaDeadAnimationFile,
    &gKoopaDeadEdAnimationFile, &gKoopaDeadStAnimationFile, &gKoopaFireAnimationFile, &gKoopaFireEdAnimationFile,
    &gKoopaFireStAnimationFile, &gKoopaHoldAnimationFile, &gKoopaHoldStAnimationFile, &gKoopaJump1AnimationFile,
    &gKoopaJump2AnimationFile, &gKoopaStandUpAnimationFile, &gKoopaThrowAnimationFile, &gKoopaVexingAnimationFile,
    &gKoopaWait1AnimationFile, &gKoopaWalkAnimationFile, &gKoopaWalkEdAnimationFile, &gKoopaWalkStAnimationFile,
    &gKoopaFire2AnimationFile, &gKoopaFire3AnimationFile, &gKoopaFire3StAnimationFile, &gKoopaFire3EdAnimationFile,
    &gKoopaDushStAnimationFile, &gKoopaDushAnimationFile, &gKoopaDushEdAnimationFile, &gKoopaStretchAnimationFile};
s16 sIntroTalkMessages[] = {0x00cc, 0x00ce, 0x00d0, 0};
}

PmfEnt sBowserHoldStateTable[4] = {
    {&daKpa_c::FreeUpdate},
    {&daKpa_c::HeldUpdate},
    {&daKpa_c::ThrownDroppedUpdate},
    {&daKpa_c::ThrownDroppedUpdate}
};
PmfEnt sBowserStateTable[20] = {
    {&daKpa_c::ActDefault},
    {&daKpa_c::ActThrown},
    {&daKpa_c::ActJumpOntoStage},
    {&daKpa_c::ActDance},
    {&daKpa_c::ActDead},
    {&daKpa_c::ActWait},
    {&daKpa_c::ActIntroWalk},
    {&daKpa_c::ActChargeMario},
    {&daKpa_c::ActSpitFireIntoSky},
    {&daKpa_c::ActSpitFireOntoFloor},
    {&daKpa_c::ActHitEdge},
    {&daKpa_c::ActTurnFromEdge},
    {&daKpa_c::ActHitMine},
    {&daKpa_c::ActBigJump},
    {&daKpa_c::ActWalkToMario},
    {&daKpa_c::ActBreathFire},
    {&daKpa_c::ActTeleport},
    {&daKpa_c::ActQuickJump},
    {&daKpa_c::ActIdle},
    {&daKpa_c::ActTiltLavaPlatform}
};
KpaTailState sBowserTailStateTable[3] = {
    &daKpaTail_c::ActFree,
    &daKpaTail_c::ActCooldown,
    &daKpaTail_c::ActHolding
};
