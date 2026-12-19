enum Eyerok_AssetId {
    ASSET_IWANTE_KCL = 0x0332,
    ASSET_IWANTE_CLOSE_L_BTP = 0x0333,
    ASSET_IWANTE_CLOSE_R_BTP = 0x0334,
    ASSET_IWANTE_DAMAGE_L_BCA = 0x0335,
    ASSET_IWANTE_DAMAGE_R_BCA = 0x0336,
    ASSET_IWANTE_DEAD_L_BCA = 0x0337,
    ASSET_IWANTE_DEAD_R_BCA = 0x0338,
    ASSET_IWANTE_DUMMY_BMD = 0x0339,
    ASSET_IWANTE_LHAND_BMD = 0x033a,
    ASSET_IWANTE_MOVE_L_KCL = 0x033b,
    ASSET_IWANTE_MOVE_R_KCL = 0x033c,
    ASSET_IWANTE_OPEN_L_BTP = 0x033d,
    ASSET_IWANTE_OPEN_R_BTP = 0x033e,
    ASSET_IWANTE_RHAND_BMD = 0x033f,
    ASSET_IWANTE_WAIT_END_L_BCA = 0x0340,
    ASSET_IWANTE_WAIT_END_R_BCA = 0x0341,
    ASSET_IWANTE_WAIT_L_BCA = 0x0342,
    ASSET_IWANTE_WAIT_L_KCL = 0x0343,
    ASSET_IWANTE_WAIT_R_BCA = 0x0344,
    ASSET_IWANTE_WAIT_R_KCL = 0x0345,
    ASSET_IWANTE_WAKE_UP_L_BCA = 0x0346,
    ASSET_IWANTE_WAKE_UP_R_BCA = 0x0347
};

#pragma defer_codegen off

#include "game/actors/boss/eyerok.h"
#include "base_types.h"
#include "engine/collision/terrain_world.h"
#include "game/game_common.h"
#include "menu/message/message_decls.h"
#include "engine/file/shared_file_ref.h"
#include "engine/model/model_texture_pattern.h"
#include "game/player/player_actor.h"
#include "menu/message/message_screen.h"
#include "game/camera/camera.h"
#include "audio/sound_player.h"
#include "engine/math/approach_helpers.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "nitro/fx/fx_types.h"
#include "engine/math/course_random.h"
#include "engine/math/matrix_stack.h"
#include "engine/math/calc.h"
#include "audio/sound_ids.h"

#define IWANTE_STAR_MARKER_TYPE 2
#define IWANTE_STAR_SPAWN_HOW 4
#define IWANTE_HIT_DEFEATED 2
#define IWANTE_FOLLOW_ENTERED_WAIT 3
#define IWANTE_TURN_DIV 2
#define IWANTE_BLINK_WAIT_RAND_MASK 0xf
#define IWANTE_BLINK_WAIT_MIN_FRAMES 50
#define IWANTE_DEFEAT_STOP_FRAME 12
#define IWANTE_BOTH_HANDS_DEFEATED IWANTE_NUM_HANDS
#define IWANTE_HOP_WAIT_FRAMES 0xf
#define IWANTE_HOP_COUNT 3
#define IWANTE_HITTABLE_WAIT_FRAMES 0x14
#define IWANTE_DUST_Z_CENTER 0x7e
#define IWANTE_DUST_Z_RAND_MASK 0x3f
#define IWANTE_DUST_SIDE_RAND_MASK 3
#define IWANTE_DUST_SIDE_STEP 0x28
#define IWANTE_DUST_RISE_PER_PUFF 10
#define IWANTE_DUST_BASE_HEIGHT 0x23
#define IWANTE_DEATH_DUST_RAND_MASK 7
#define IWANTE_DEATH_DUST_STEP 0x1e
#define IWANTE_DEATH_DUST_CENTER 0x69

#define IWANTE_FLAGS_BASE 0x10000000

#define IWANTE_UPDATE_TEXTURE_PATTERN_TEX_TIMER_FRAMES 8
#define IWANTE_HAND_PATTERN6_EXECUTE_TIMER1_FRAMES 0x24
#define IWANTE_BODY_PATTERN_RUNNING_EXECUTE_TIMER2_FRAMES 0x64
#define IWANTE_BODY_PATTERN5_ENTER_TIMER1_FRAMES 30
#define IWANTE_BODY_PATTERN4_EXECUTE_TIMER2_FRAMES 0x1e
#define IWANTE_BODY_PATTERN4_ENTER_TIMER1_FRAMES 30
#define IWANTE_BODY_DECISION_EXECUTE_TIMER2_FRAMES 0x64
#define IWANTE_INIT_RESOURCES_TIMER2_FRAMES 0x64

#define IWANTE_PART_IDX_PARAM_MASK 0xFF
#define IWANTE_STAR_ID_PARAM_SHIFT 0xC
#define IWANTE_STAR_ID_PARAM_MASK 0xF

#define IWANTE_NUM_DUST_PUFFS 20
#define IWANTE_HORZ_ACCEL_STEP_MAX 0x2710

#define IWANTE_BLEND_FRAMES 4

#define IWANTE_CLSN_SCALE 0x199

#define IWANTE_POS_SHIFT 3

#define IWANTE_SHADOW_ALPHA 15

#define IWANTE_NUM_HANDS 2
#define IWANTE_SPECIAL_PATTERN_PICKS 3
#define IWANTE_HAND_HIT_POINTS 3
#define IWANTE_PART_IDX_UNSET 0xFF
#define IWANTE_ARENA_X_EXTENT 800
#define IWANTE_ARENA_X_EXTENT_HAND_2 900
#define IWANTE_ARENA_X_WIDEN 80
#define IWANTE_ARENA_Z_MIN (-FX32_CONST(3841))
#define IWANTE_ARENA_Z_MAX (-FX32_CONST(1850))
#define IWANTE_ARENA_Z_WIDEN FX32_CONST(140)
#define IWANTE_FLAGS_STEP 0x2000000
#define IWANTE_ARRIVE_WAIT_FRAMES 10
#define IWANTE_LATE_HAND_WAIT_FRAMES 0x12
#define IWANTE_NEAR_PLAYER_WAIT_FRAMES 0x24
#define IWANTE_ACCEL_STEP_SLOW 0x1a
#define IWANTE_ACCEL_STEP_FAST 0x130
#define IWANTE_DUST_PARTICLE_A 0x13a
#define IWANTE_DUST_PARTICLE_B 0x13b
#define IWANTE_DUST_CYCLE_FRAMES 38

#define P9_STEP_LOWER 0
#define P9_STEP_AIM 1
#define P9_STEP_HIT 2
#define P9_STEP_RESTORE_COLLISION 3
#define P9_STEP_RETURN 4
#define P9_STEP_WAIT_PHASE_END 5

#define P8_STEP_PICK_TARGET 0
#define P8_STEP_FLY 1
#define P8_STEP_CLOSE_IN 2
#define P8_STEP_HOP 3
#define P8_STEP_WAIT_OTHER_HAND 4
#define P8_STEP_WAIT_PHASE_END 5

#define P7_STEP_PICK_TARGET 0
#define P7_STEP_FLY 1
#define P7_STEP_DESCEND 2
#define P7_STEP_SIDEWAYS_RUN 3
#define P7_STEP_WAIT_HITTABLE 4
#define P7_STEP_HIT 5
#define P7_STEP_RESTORE 6
#define P7_STEP_RETURN 7
#define P7_STEP_WAIT_PHASE_END 8

#define P6_STEP_PICK_TARGET 0
#define P6_STEP_WALK 1
#define P6_STEP_SIDEWAYS_RUN 2
#define P6_STEP_WAIT_HITTABLE 3
#define P6_STEP_HIT 4
#define P6_STEP_RESTORE 5
#define P6_STEP_RETURN 6
#define P6_STEP_WAIT_PHASE_END 7

#define P5_STEP_HOP 0
#define P5_STEP_LAND 1
#define P5_STEP_WAIT_HITTABLE 2
#define P5_STEP_HIT 3
#define P5_STEP_RESTORE 4
#define P5_STEP_WAIT_PHASE_END 5

#define P4_STEP_HOP 0
#define P4_STEP_LAND 1

#define MFLAG_OFF_SCREEN 0x8

enum {
    ACTOR_IWANTE = 176,
    ACTOR_PLAYER = 191
};

enum {
    PART_MAIN = 0,
    PART_HAND_1 = 1,
    PART_HAND_2 = 2,
    HANDS_BOTH = 3
};

enum {
    PHASE_DORMANT = 1,
    PHASE_RISE = 2,
    PHASE_REST = 3,
    PATTERN_4 = 4,
    PATTERN_5 = 5,
    PATTERN_6 = 6,
    PATTERN_7 = 7,
    PATTERN_8 = 8,
    PATTERN_9 = 9
};

enum {
    HIT_MEGA = 0x10,
    HIT_SPIN_OR_GROUND_POUND = 0x20,
    HIT_PUNCH = 0x40,
    HIT_KICK = 0x80,
    HIT_BREAKDANCE = 0x100,
    HIT_SLIDE_KICK = 0x200,
    HIT_DIVE = 0x400,
    HIT_EGG = 0x2000,
    HIT_FIRE = 0x40000,
    HIT_HAND_VULNERABLE = 0x427e0
};

enum {
    SE_ANIM_FRAME_0 = 0x140,
    SE_HAND_HIT = 0x141,
    SE_HAND_DEFEATED = 0x142,
    SE_LANDING = 0x143,
    SE_START_MOVING =
        0x144,
    SE_TALK_STARTED = 0x145,
    SE_DEFEAT_POOF = 0x146
};

enum {
    MSG_BEFORE_FIGHT = 0xb8,
    MSG_AFTER_FIGHT = 0xb9
};

typedef int (daIwante_c::*EyerokPMF)();

struct EyerokState { EyerokPMF enter; EyerokPMF run; };
struct CLPS_Block;

extern ClsnFile gIwanteMoveRCollisionFile;
extern ClsnFile gIwanteWaitLCollisionFile;
extern ClsnFile gIwanteCollisionFile;
extern TexSeqFile gIwanteOpenLTextureSequenceFile;
extern ClsnFile gIwanteWaitRCollisionFile;
extern TexSeqFile gIwanteCloseLTextureSequenceFile;
extern AnimFile gIwanteWaitRAnimationFile;
extern ModelFile gIwanteRhandModelFile;
extern AnimFile gIwanteWaitEndLAnimationFile;
extern AnimFile gIwanteDamageLAnimationFile;
extern AnimFile gIwanteWaitLAnimationFile;
extern ModelFile gIwanteDummyModelFile;
extern AnimFile gIwanteWakeUpLAnimationFile;
extern AnimFile gIwanteWakeUpRAnimationFile;
extern AnimFile gIwanteDamageRAnimationFile;
extern AnimFile gIwanteDeadRAnimationFile;
extern AnimFile gIwanteWaitEndRAnimationFile;
extern TexSeqFile gIwanteOpenRTextureSequenceFile;
extern AnimFile gIwanteDeadLAnimationFile;
extern ClsnFile gIwanteMoveLCollisionFile;
extern ModelFile gIwanteLhandModelFile;
extern TexSeqFile gIwanteCloseRTextureSequenceFile;

extern unsigned char sPattern8Hands;
extern unsigned char sFightPhase;

extern unsigned char sCompletionCount;

extern unsigned char sHandsReady;

extern unsigned char sPickedHandToggle;

unsigned char sHandsAlive = HANDS_BOTH;

int sSpecialPatternThreshold = 1;

extern int sHandHitVolumeOffset[];

extern EyerokState sBodyPattern5State;
extern EyerokState sBodyPattern6State;
extern EyerokState sHandPattern7State;
extern EyerokState sBodyPattern7State;
extern EyerokState sBodyPattern8State;
extern EyerokState sHandPattern8State;
extern EyerokState sBodyPattern9State;
extern EyerokState sBodyPatternRunningState;
extern EyerokState sHandPattern9State;
extern EyerokState sHandRiseState;
extern EyerokState sHandWaitingState;
extern EyerokState sHandDefeatState;
extern EyerokState sHandPattern4State;
extern EyerokState sBodyDormantState;
extern EyerokState sBodyTalkState;
extern EyerokState sHandPattern5State;
extern EyerokState sBodyDecisionState;
extern EyerokState sBodyPattern4State;
extern EyerokState sHandPattern6State;

extern CLPS_Block sIwanteClps2;
extern CLPS_Block sIwanteClps1;
extern CLPS_Block sIwanteClps4;
extern CLPS_Block sIwanteClps0;
extern CLPS_Block sIwanteClps3;

extern dCamera_c *gCamera;

extern "C" int AngleDiff(int a, int b);
extern "C" int ApproachAngle(s16 *angle, s16 target, int a, int b, int max);
extern "C" int Camera_EaseOutToward(void *cam, void *out, void *target);
extern "C" void Sound_SetRange0(void);
extern "C" void Sound_SetRange4(void);
void PlayBank3SoundAtPosition(unsigned int a, const Vector3 *p);

extern "C" void hold_d_a_iwante(void *self, void *kcl, void *mtx, int fix, short s, void *clps);

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

static inline int IsOffScreen(dActor_c *actor) {
    return (actor->mFlags & MFLAG_OFF_SCREEN) != 0;
}

daIwante_c::~daIwante_c() {}

int daIwante_c::CheckAttacked() {
    daPly_c *actor;
    int flags;
    int hit;
    unsigned int id;

    id = mdCcAcPos_c.otherOwner;
    if (id != 0) {
        actor = static_cast<daPly_c *>(dActor_c::FindWithID(id));
        if (actor == 0)
            return 0;

        if (AngleDiff(mAngle.y, HorzAngleToCPlayer()) >= DEG(90))
            return 0;

        hit = 0;
        flags = mdCcAcPos_c.hitFlags;
        if (IsPlayerActor(actor)) {
            if (actor->mIsMetal == 1) {
                (mHitPoints)--;
                hit = 1;
            }
            if (flags & HIT_MEGA) {
                (mHitPoints)--;
                if (mHitPoints <= 0)
                    actor->IncMegaKillCount();
                hit = 1;
            }
        }

        if (hit == 0) {
            if (flags & HIT_HAND_VULNERABLE) {
                if (flags & HIT_PUNCH) {
                    if (actor->param1 == PLAYER_CHAR_WARIO)
                        (mHitPoints)--;
                }
                if (flags & HIT_FIRE)
                    mDustCounter = 1;
                (mHitPoints)--;
                hit = 1;
            }
        }

        if (hit != 0) {
            if (mHitPoints > 0) {
                if (mPartIdx == PART_HAND_2) {
                    mBlendAnmModel.SetAnim(*(BCA_File *)gIwanteDamageLAnimationFile.filePtr, IWANTE_BLEND_FRAMES, ANIM_PLAY_ONCE,
                                           FX32_ONE, 0);
                    mTextureSequence.SetFile(*(BTP_File *)gIwanteCloseLTextureSequenceFile.filePtr, ANIM_PLAY_ONCE,
                                             FX32_ONE, 0);
                } else {
                    mBlendAnmModel.SetAnim(*(BCA_File *)gIwanteDamageRAnimationFile.filePtr, IWANTE_BLEND_FRAMES, ANIM_PLAY_ONCE,
                                           FX32_ONE, 0);
                    mTextureSequence.SetFile(*(BTP_File *)gIwanteCloseRTextureSequenceFile.filePtr, ANIM_PLAY_ONCE,
                                             FX32_ONE, 0);
                }
                PlayBank3SoundAtPosition(SE_HAND_HIT, &mCamSpacePos);
                return 1;
            }

            {
                u8 x = sCompletionCount;
                u8 y = sHandsAlive;
                int side = mPartIdx;
                sHandsAlive = (u8)(y ^ side);
                sCompletionCount = (u8)(x + 1);
                sSpecialPatternThreshold = -IWANTE_SPECIAL_PATTERN_PICKS;
            }
            PlayBank3SoundAtPosition(SE_HAND_DEFEATED, &mCamSpacePos);
            SetState(&sHandDefeatState);
            return IWANTE_HIT_DEFEATED;
        }
    }
    return 0;
}

void daIwante_c::SetRestHitVolume() {
    mdCcAcPos_c.flags |= DCC_CHAR_MOVEMENT;
    mdCcAcPos_c.radius = FX32_CONST(100);
    mdCcAcPos_c.height = FX32_CONST(100);
    sHandHitVolumeOffset[0] = 0;
    sHandHitVolumeOffset[1] = FX32_CONST(32);
    sHandHitVolumeOffset[2] = -FX32_CONST(16);
}

void daIwante_c::SetPoundHitVolume() {
    mdCcAcPos_c.flags &= ~DCC_CHAR_MOVEMENT;
    mdCcAcPos_c.radius = FX32_CONST(156);
    mdCcAcPos_c.height = FX32_CONST(356);
    if (mPartIdx == PART_HAND_2)
        sHandHitVolumeOffset[0] = FX32_CONST(85);
    else
        sHandHitVolumeOffset[0] = -FX32_CONST(85);
    sHandHitVolumeOffset[1] = -FX32_CONST(192);
    sHandHitVolumeOffset[2] = FX32_CONST(128);
}

void daIwante_c::UpdateTexturePattern() {
    DecIfAbove0_Short(&mTexTimer);
    if (mTexTimer != 0)
        return;
    if (mTexPhase == 0) {
        if (mPartIdx == PART_HAND_2)
            mTextureSequence.SetFile(*(BTP_File *)gIwanteOpenLTextureSequenceFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE,
                                     0);
        else
            mTextureSequence.SetFile(*(BTP_File *)gIwanteOpenRTextureSequenceFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE,
                                     0);
        mTexTimer = (((unsigned int)RandomIntInternal(&gActorRng.value) >> 8) & IWANTE_BLINK_WAIT_RAND_MASK) * 2 + IWANTE_BLINK_WAIT_MIN_FRAMES;
    } else {
        if (mPartIdx == PART_HAND_2)
            mTextureSequence.SetFile(*(BTP_File *)gIwanteCloseLTextureSequenceFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE,
                                     0);
        else
            mTextureSequence.SetFile(*(BTP_File *)gIwanteCloseRTextureSequenceFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE,
                                     0);
        mTexTimer = IWANTE_UPDATE_TEXTURE_PATTERN_TEX_TIMER_FRAMES;
    }
    mTexPhase ^= 1;
}

void daIwante_c::BeginVulnerable() {
    if (mStateWork1 != 0) return;
    if ((unsigned short)(mBlendAnmModel.currFrame >> 0xc) != 0)
        return;
    mdCcAcPos_c.vulnFlags |= HIT_HAND_VULNERABLE | HIT_MEGA;
    mFlags = IWANTE_FLAGS_BASE;
    mdCcAcPos_c.flags |= DCC_CHAR_MOVEMENT;
    if (mPartIdx == PART_HAND_2) {
        mBlendAnmModel.SetAnim(*(BCA_File *)gIwanteWaitLAnimationFile.filePtr, IWANTE_BLEND_FRAMES, ANIM_LOOP, FX32_ONE, 0);
    } else {
        mBlendAnmModel.SetAnim(*(BCA_File *)gIwanteWaitRAnimationFile.filePtr, IWANTE_BLEND_FRAMES, ANIM_LOOP, FX32_ONE, 0);
    }
    mStateWork1 = 1;
}

void daIwante_c::EndVulnerable() {
    if (mPartIdx == PART_HAND_2) {
        mBlendAnmModel.SetAnim(*(BCA_File *)gIwanteWaitEndLAnimationFile.filePtr, IWANTE_BLEND_FRAMES, ANIM_PLAY_ONCE, FX32_ONE, 0);
        mTextureSequence.SetFile(*(BTP_File *)gIwanteCloseLTextureSequenceFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    } else {
        mBlendAnmModel.SetAnim(*(BCA_File *)gIwanteWaitEndRAnimationFile.filePtr, IWANTE_BLEND_FRAMES, ANIM_PLAY_ONCE, FX32_ONE, 0);
        mTextureSequence.SetFile(*(BTP_File *)gIwanteCloseRTextureSequenceFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    }
    mBlendAnmModel.speed = FX32_ONE;
    {
        u32 *p = &mdCcAcPos_c.vulnFlags;
        *p = *p & (~(HIT_HAND_VULNERABLE | HIT_MEGA) | HIT_SPIN_OR_GROUND_POUND);
        mFlags = 0;
    }
}

void daIwante_c::SetLoweredPose() {
    if (mPartIdx == PART_HAND_2) {
        mBlendAnmModel.SetAnim(*(BCA_File *)gIwanteWaitEndLAnimationFile.filePtr, IWANTE_BLEND_FRAMES, ANIM_PLAY_ONCE, FX32_ONE, 0);
        mTextureSequence.SetFile(*(BTP_File *)gIwanteOpenLTextureSequenceFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    } else {
        mBlendAnmModel.SetAnim(*(BCA_File *)gIwanteWaitEndRAnimationFile.filePtr, IWANTE_BLEND_FRAMES, ANIM_PLAY_ONCE, FX32_ONE, 0);
        mTextureSequence.SetFile(*(BTP_File *)gIwanteOpenRTextureSequenceFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    }

    if (mMeshCollider2.IsEnabled() != 0)
        mMeshCollider2.Disable();

    if (mPartIdx == PART_HAND_1) {
        mMeshCollider2.SetFile((KCL_File *)(gIwanteWaitRCollisionFile.filePtr), mClsnMat2, IWANTE_CLSN_SCALE,
                               mAngle.y, sIwanteClps0);
    } else {
        mMeshCollider2.SetFile((KCL_File *)(gIwanteWaitLCollisionFile.filePtr), mClsnMat2, IWANTE_CLSN_SCALE,
                               mAngle.y, sIwanteClps1);
    }

    mMeshCollider2.SetBeforeClsnCallback(&dBgW::UpdatePosWithTransform);
    mMeshCollider2.SetStoodOnCallback(&StoodOnCallback);
    mMeshCollider2.SetFilterByMoveDir();
    mMeshCollider2.Enable(this);

    {
        int n = mBlendAnmModel.GetFrameCount();
        mBlendAnmModel.currFrame = ((unsigned int)((n - 1) << 0x10)) >> 4;
        mBlendAnmModel.speed = -FX32_ONE;
    }
}

int daIwante_c::WaitForHandsReady() {
    if (mSubState == 0) {
        if (sHandsReady != HANDS_BOTH) return 0;
        mSubState = 1;
        sHandsReady = 0;
    }
    return 1;
}

int daIwante_c::FollowPhase() {
    unsigned char m;
    if (mVertAccel != 0) return 0;
    m = sFightPhase;
    if (m == PHASE_REST) {
        if (mState != &sHandWaitingState) {
            SetState(&sHandWaitingState);
            return IWANTE_FOLLOW_ENTERED_WAIT;
        }
    }
    if ((unsigned char)(m + 0xfc) <= 5
        && mState == &sHandWaitingState) {
        if (m == PATTERN_4) {
            SetState(&sHandPattern4State);
            return sFightPhase;
        }
        if (m == PATTERN_5) {
            SetState(&sHandPattern5State);
            return sFightPhase;
        }
        if (m == PATTERN_6) {
            SetState(&sHandPattern6State);
            return sFightPhase;
        }
        if (m == PATTERN_7) {
            SetState(&sHandPattern7State);
            return sFightPhase;
        }
        if (m == PATTERN_8) {
            SetState(&sHandPattern8State);
            return sFightPhase;
        }
        if (m == PATTERN_9) {
            SetState(&sHandPattern9State);
            return sFightPhase;
        }
    }
    return 0;
}

int daIwante_c::GetPlayerDepthBand() {
    daPly_c *p = ClosestPlayer();
    Vector3 playerPos = p->mPos;
    int z = playerPos.z;
    if (z < -FX32_CONST(3154))
        return -FX32_CONST(3154);
    if (z < -FX32_CONST(2896))
        return -FX32_CONST(2896);
    if (z >= -FX32_CONST(2664))
        return 0;
    return -FX32_CONST(2664);
}

void daIwante_c::PoundGround(int strength) {
    gCamera->ShakeFromPoint(&mPos, strength);
    Vector3 saved = mPos;
    if (mPartIdx == PART_HAND_1)
        mPos.x -= FX32_CONST(128);
    else
        mPos.x += FX32_CONST(128);
    mPos.z += FX32_CONST(128);
    HugeLandingDust(true);
    PlayBank3SoundAtPosition(SE_LANDING, &mCamSpacePos);
    mPos = saved;
}

int daIwante_c::ClampToArena() {
    int b1 = IWANTE_ARENA_X_EXTENT;
    int lo = -IWANTE_ARENA_X_EXTENT;
    int ip = mPartIdx;
    if (ip == PART_HAND_2) { b1 = IWANTE_ARENA_X_EXTENT_HAND_2; lo = -IWANTE_ARENA_X_EXTENT_HAND_2; }
    unsigned char flag = sHandsAlive;
    int v = mPos.x;
    if (flag != HANDS_BOTH) lo -= IWANTE_ARENA_X_WIDEN;
    lo = lo << 0xc;
    if (v < lo) {
        mPos.x = lo;
        mHorzSpeed = 0;
        return 1;
    }
    b1 = IWANTE_ARENA_X_EXTENT;
    if (ip == PART_HAND_1) b1 = IWANTE_ARENA_X_EXTENT_HAND_2;
    if (flag != HANDS_BOTH) b1 += IWANTE_ARENA_X_WIDEN;
    b1 = b1 << 0xc;
    if (v > b1) {
        mPos.x = b1;
        mHorzSpeed = 0;
        return 1;
    }
    int z = mPos.z;
    int n = IWANTE_ARENA_Z_MIN;
    if (z < n) {
        mPos.z = n;
        mHorzSpeed = 0;
        return 1;
    }
    n = IWANTE_ARENA_Z_MAX;
    if (flag != HANDS_BOTH) n += IWANTE_ARENA_Z_WIDEN;
    if (z > n) {
        mPos.z = n;
        mHorzSpeed = 0;
        return 1;
    }
    return 0;
}

int daIwante_c::HandDefeatExecute() {
    if (((unsigned int)(mBlendAnmModel.currFrame << 4) >> 0x10) > IWANTE_DEFEAT_STOP_FRAME) {
        mHorzSpeed = 0;
    }
    if (mBlendAnmModel.Finished() != 0) {
        Particle::System::NewSimple(kPtclEyerokDefeatA, mPos.x, mPos.y, mPos.z);
        Particle::System::NewSimple(kPtclEyerokDefeatB, mPos.x, mPos.y, mPos.z);
        {
            Vector3 v;
            v.x = mPos.x;
            v.y = mPos.y;
            v.z = mPos.z;
            TriplePoofDustAt(v);
        }
        PlayBank3SoundAtPosition(SE_DEFEAT_POOF, &mCamSpacePos);
        MarkForDestruction();
    }
    return 1;
}

int daIwante_c::HandDefeatEnter() {
    mStateWork0 = 0;
    mStateWork1 = 0;
    mTimer1 = 0;
    mSubState = 0;
    mHorzSpeed = -FX32_CONST(10);
    if (mPartIdx == PART_HAND_2) {
        mBlendAnmModel.SetAnim(*(BCA_File *)gIwanteDeadLAnimationFile.filePtr, IWANTE_BLEND_FRAMES, ANIM_PLAY_ONCE, FX32_ONE, 0);
    } else {
        mBlendAnmModel.SetAnim(*(BCA_File *)gIwanteDeadRAnimationFile.filePtr, IWANTE_BLEND_FRAMES, ANIM_PLAY_ONCE, FX32_ONE, 0);
    }
    return 1;
}

int daIwante_c::HandPattern9Execute() {
    Vector3 in, out;
    s16 ang;
    int r;

    switch (mSubState) {
    case P9_STEP_LOWER:
        SetLoweredPose();
        mSubState = P9_STEP_AIM;
        break;

    case P9_STEP_AIM:
        if (mStateWork1 == 0) {
            daPly_c *p = ClosestPlayer();
            if (p != 0) {
                Vector3 *pp = &p->mPos;
                mTargetPos.x = pp->x;
                mTargetPos.y = pp->y;
                mTargetPos.z = pp->z;

                in.x = 0;
                in.y = 0;
                in.z = 0;
                out.x = 0;
                out.y = 0;
                out.z = 0;
                in.z = FX32_CONST(1000);

                ang = Vec3_HorzAngle(&mPos, &mTargetPos);
                Matrix4x3_FromRotationY(&gScratchMtx, ang);
                MTX_MultVec43(&in, &gScratchMtx, &out);

                mTargetPos.x += out.x;
                mTargetPos.z += out.z;
            }

            if ((unsigned short)(mBlendAnmModel.currFrame >> 0xc) == 0)
                PlayBank3SoundAtPosition(SE_ANIM_FRAME_0, &mCamSpacePos);

            if ((unsigned short)(mBlendAnmModel.currFrame >> 0xc) == 0) {
                BeginVulnerable();
                PlayBank3SoundAtPosition(SE_START_MOVING, &mCamSpacePos);
            }

            ang = Vec3_HorzAngle(&mPos, &mTargetPos);
            ApproachAngle(&mAngle.y, ang, IWANTE_TURN_DIV, DEG(5.625), DEG(2.8125));
        }

        if (mStateWork1 == 1) {
            r = CheckAttacked();
            if (r != 0) {
                if (r == 1)
                    mSubState = P9_STEP_HIT;
                break;
            }
            Vec3_ApproachHorz(&mPos, &mTargetPos, FX32_CONST(55));
            if (ClampToArena() == 1 || Vec3_HorzDist(&mPos, &mTargetPos) <= FX32_CONST(55)) {
                EndVulnerable();
                mSubState = P9_STEP_RESTORE_COLLISION;
            }
        }
        break;

    case P9_STEP_RESTORE_COLLISION:
        if (mBlendAnmModel.Finished() != 0) {
            if (mMeshCollider2.IsEnabled() != 0)
                mMeshCollider2.Disable();
            if (mPartIdx == PART_HAND_1)
                mMeshCollider2.SetFile((KCL_File *)(gIwanteMoveRCollisionFile.filePtr), mClsnMat2, IWANTE_CLSN_SCALE,
                                       mAngle.y, sIwanteClps2);
            else
                mMeshCollider2.SetFile((KCL_File *)(gIwanteMoveLCollisionFile.filePtr), mClsnMat2, IWANTE_CLSN_SCALE,
                                       mAngle.y, sIwanteClps3);
            mMeshCollider2.SetBeforeClsnCallback(&dBgW::UpdatePosWithTransform);
            mMeshCollider2.SetStoodOnCallback(&StoodOnCallback);
            mMeshCollider2.SetFilterByMoveDir();
            mMeshCollider2.Enable(this);
            mSubState = P9_STEP_RETURN;
        }
        break;

    case P9_STEP_HIT:
        if (mBlendAnmModel.Finished() != 0) {
            EndVulnerable();
            mSubState = P9_STEP_RESTORE_COLLISION;
        }
        break;

    case P9_STEP_RETURN:
        SetRestHitVolume();
        ApproachAngle(&mAngle.y, 0, IWANTE_TURN_DIV, DEG(5.625), DEG(2.8125));
        Vec3_ApproachHorz(&mPos, &mRestPos, FX32_CONST(55));
        if (Vec3_HorzDist(&mPos, &mRestPos) <= FX32_CONST(55)) {
            mPos.x = mRestPos.x;
            mPos.y = mRestPos.y;
            mPos.z = mRestPos.z;
            sCompletionCount = IWANTE_BOTH_HANDS_DEFEATED;
            mAngle.y = 0;
            mSubState = P9_STEP_WAIT_PHASE_END;
        }
        break;

    case P9_STEP_WAIT_PHASE_END:
        if (sFightPhase != PATTERN_9)
            SetState(&sHandWaitingState);
        break;
    }
    return 1;
}

int daIwante_c::HandPattern9Enter() {
    mStateWork0 = 0;
    mStateWork1 = 0;
    mTimer1 = 0;
    mSubState = P9_STEP_LOWER;
    return 1;
}

int daIwante_c::HandPattern8Execute() {
    switch (mSubState) {
    case P8_STEP_PICK_TARGET: {
        daPly_c *p = ClosestPlayer();
        if (p == 0)
            break;
        {
            Vector3 *pp = &p->mPos;
            mTargetPos.x = pp->x;
            mTargetPos.y = pp->y;
            mTargetPos.z = pp->z;
        }
        mTargetPos.z -= FX32_CONST(200);
        if (mTargetPos.z < -FX32_CONST(3154)) {
            mTargetPos.z = -FX32_CONST(3154);
        } else if (mTargetPos.z > -FX32_CONST(1850)) {
            mTargetPos.z = -FX32_CONST(1850);
        }
        if (sHandsReady == PART_HAND_1) {
            mPrevAngle.y = -DEG(90);
            mTargetPos.x = FX32_CONST(820);
            if (mPartIdx == PART_HAND_1) {
                mTargetPos.x -= FX32_CONST(242);
            }
        } else {
            mPrevAngle.y = DEG(90);
            mTargetPos.x = -FX32_CONST(370);
            if (mPartIdx == PART_HAND_1) {
                mTargetPos.x -= FX32_CONST(242);
            }
        }
        PlayBank3SoundAtPosition(SE_START_MOVING, &mCamSpacePos);
        mTargetPos.y = mRestPos.y + FX32_CONST(450);
        mSubState = P8_STEP_FLY;
        break;
    }
    case P8_STEP_FLY:
        ApproachLinear(mPos, mTargetPos, FX32_CONST(40));
        if (Vec3_Dist(&mPos, &mTargetPos) > FX32_CONST(40))
            break;
        mPos.x = mTargetPos.x;
        mPos.y = mTargetPos.y;
        mPos.z = mTargetPos.z;
        sPattern8Hands |= mPartIdx;
        if (sPattern8Hands != HANDS_BOTH)
            break;
        mTimer1 = IWANTE_ARRIVE_WAIT_FRAMES;
        if (sHandsReady == PART_HAND_1) {
            if (mPartIdx == PART_HAND_2)
                mTimer1 = IWANTE_LATE_HAND_WAIT_FRAMES;
        } else {
            if (mPartIdx == PART_HAND_1)
                mTimer1 = IWANTE_LATE_HAND_WAIT_FRAMES;
        }
        mTargetPos.y = mRestPos.y + FX32_CONST(26);
        mSubState = P8_STEP_CLOSE_IN;
        break;
    case P8_STEP_CLOSE_IN:
        if (mTimer1 != 0)
            break;
        ApproachLinear(mPos, mTargetPos, FX32_CONST(50));
        if (Vec3_Dist(&mPos, &mTargetPos) > FX32_CONST(50))
            break;
        mPos.x = mTargetPos.x;
        mPos.y = mTargetPos.y;
        mPos.z = mTargetPos.z;
        PoundGround(FX32_CONST(2000));
        mTimer1 = IWANTE_HOP_WAIT_FRAMES;
        mSubState = P8_STEP_HOP;
        break;
    case P8_STEP_HOP: {
        unsigned short st = mTimer1;
        if (st != 0) {
            if (st != 1)
                break;
            mSpeed.y = FX32_CONST(124);
            mVertAccel = -FX32_CONST(20);
            mHorzSpeed = FX32_CONST(30);
            mFlags = IWANTE_FLAGS_STEP;
            break;
        }
        if (mVertAccel == 0)
            break;
        if (mRestPos.y < mPos.y)
            break;
        mPos.y = mRestPos.y;
        mSpeed.y = 0;
        mVertAccel = 0;
        mHorzSpeed = 0;
        PoundGround(FX32_CONST(2000));
        mTimer1 = IWANTE_HOP_WAIT_FRAMES;
        mStateWork0 += 1;
        if (mStateWork0 < IWANTE_HOP_COUNT)
            mSubState = P8_STEP_HOP;
        else
            mSubState = P8_STEP_WAIT_OTHER_HAND;
        break;
    }
    case P8_STEP_WAIT_OTHER_HAND:
        if (mTimer1 == 1) {
            sPattern8Hands ^= mPartIdx;
        }
        if (sPattern8Hands != 0)
            break;
        Vec3_ApproachHorz(&mPos, &mRestPos, FX32_CONST(40));
        if (Vec3_HorzDist(&mPos, &mRestPos) > FX32_CONST(40))
            break;
        sHandsReady = 0;
        mPos.x = mRestPos.x;
        mPos.y = mRestPos.y;
        mPos.z = mRestPos.z;
        sCompletionCount += 1;
        mSubState = P8_STEP_WAIT_PHASE_END;
        break;
    case P8_STEP_WAIT_PHASE_END:
        if (sFightPhase == PATTERN_8)
            break;
        mFlags = 0;
        SetState(&sHandWaitingState);
        break;
    }
    return 1;
}

int daIwante_c::HandPattern8Enter() {
    mStateWork0 = 0;
    mStateWork1 = 0;
    mTimer1 = 0;
    sPattern8Hands = 0;
    mSubState = P8_STEP_PICK_TARGET;
    return 1;
}

int daIwante_c::HandPattern7Execute() {
    Vector3 v;

    switch (mSubState) {
    case P7_STEP_PICK_TARGET:
        if (sHandsReady == mPartIdx) {
            daPly_c *p = ClosestPlayer();
            if (p != 0) {
                Vector3 *pp = &p->mPos;
                mTargetPos.x = pp->x;
                mTargetPos.y = pp->y;
                mTargetPos.z = pp->z;
                mTargetPos.z -= FX32_CONST(200);
                if (mPartIdx == PART_HAND_1)
                    mTargetPos.x += FX32_CONST(88);
                else
                    mTargetPos.x -= FX32_CONST(88);
                if (mTargetPos.z < -FX32_CONST(3154))
                    mTargetPos.z = -FX32_CONST(3154);
                else if (mTargetPos.z > -FX32_CONST(1850))
                    mTargetPos.z = -FX32_CONST(1850);
            }
            PlayBank3SoundAtPosition(SE_START_MOVING, &mCamSpacePos);
            mTargetPos.y = mRestPos.y + FX32_CONST(450);
            mSubState = P7_STEP_FLY;
        } else if (mTimer1 == 0) {
            SetLoweredPose();
            mSubState = P7_STEP_WAIT_HITTABLE;
        }
        break;
    case P7_STEP_FLY:
        ApproachLinear(mPos, mTargetPos, FX32_CONST(40));
        if (Vec3_Dist(&mPos, &mTargetPos) <= FX32_CONST(40)) {
            mTimer1 = IWANTE_ARRIVE_WAIT_FRAMES;
            mFlags = IWANTE_FLAGS_STEP;
            mPos.x = mTargetPos.x;
            mPos.y = mTargetPos.y;
            mPos.z = mTargetPos.z;
            mTargetPos.y = mRestPos.y;
            mSubState = P7_STEP_DESCEND;
        }
        break;
    case P7_STEP_DESCEND:
        if (mTimer1 == 0)
            ApproachLinear(mPos, mTargetPos, FX32_CONST(50));
        if (Vec3_Dist(&mPos, &mTargetPos) <= FX32_CONST(50)) {
            PoundGround(FX32_CONST(2000));
            mPos.x = mTargetPos.x;
            mPos.y = mTargetPos.y;
            mPos.z = mTargetPos.z;
            mTimer1 = IWANTE_ARRIVE_WAIT_FRAMES;
            mSubState = P7_STEP_RETURN;
            if (GetPlayerDepthBand() == 0) {
                daPly_c *p = ClosestPlayer();
                if (p != 0) {
                    Vector3 *pp = &p->mPos;
                    v.x = pp->x;
                    v.y = pp->y;
                    v.z = pp->z;
                    mTimer1 = IWANTE_NEAR_PLAYER_WAIT_FRAMES;
                    if (Vec3_HorzDist(&mPos, &v) < FX32_CONST(1024)) {
                        if (v.x < mPos.x)
                            mPrevAngle.y = -DEG(90);
                        else
                            mPrevAngle.y = DEG(90);
                        mHorzAccelStep = 0;
                        mHorzSpeed = 0;
                        mSubState = P7_STEP_SIDEWAYS_RUN;
                    }
                }
            }
        }
        break;
    case P7_STEP_SIDEWAYS_RUN:
        if (mHorzAccelStep < IWANTE_HORZ_ACCEL_STEP_MAX) {
            if (mTimer1 != 0)
                mHorzAccelStep += IWANTE_ACCEL_STEP_SLOW;
            else
                mHorzAccelStep += IWANTE_ACCEL_STEP_FAST;
        }
        ApproachLinear(mHorzSpeed, FX32_CONST(600), mHorzAccelStep);
        if (ClampToArena() == 1) {
            mHorzSpeed = 0;
            mPrevAngle.y = 0;
            mSubState = P7_STEP_RETURN;
        }
        break;
    case P7_STEP_WAIT_HITTABLE:
        BeginVulnerable();
        if ((unsigned short)(mBlendAnmModel.currFrame >> 0xc) == 0)
            PlayBank3SoundAtPosition(SE_ANIM_FRAME_0, &mCamSpacePos);
        if (mStateWork1 == 1) {
            int r = CheckAttacked();
            UpdateTexturePattern();
            if (r != 0) {
                if (r == 1)
                    mSubState = P7_STEP_HIT;
                break;
            }
        }
        if (sCompletionCount != 0) {
            EndVulnerable();
            mSubState = P7_STEP_RESTORE;
        }
        break;
    case P7_STEP_HIT:
        if (mBlendAnmModel.Finished() != 0) {
            EndVulnerable();
            mSubState = P7_STEP_RESTORE;
        }
        break;
    case P7_STEP_RESTORE:
        if (mBlendAnmModel.Finished() != 0) {
            SetRestHitVolume();
            if (mMeshCollider2.IsEnabled() != 0)
                mMeshCollider2.Disable();
            if (mPartIdx == PART_HAND_1)
                mMeshCollider2.SetFile((KCL_File *)(gIwanteMoveRCollisionFile.filePtr), mClsnMat2, IWANTE_CLSN_SCALE,
                                       mAngle.y, sIwanteClps2);
            else
                mMeshCollider2.SetFile((KCL_File *)(gIwanteMoveLCollisionFile.filePtr), mClsnMat2, IWANTE_CLSN_SCALE,
                                       mAngle.y, sIwanteClps3);
            mMeshCollider2.SetBeforeClsnCallback(&dBgW::UpdatePosWithTransform);
            mMeshCollider2.SetStoodOnCallback(&StoodOnCallback);
            mMeshCollider2.SetFilterByMoveDir();
            mMeshCollider2.Enable(this);
            sCompletionCount += 1;
            mSubState = P7_STEP_WAIT_PHASE_END;
        }
        break;
    case P7_STEP_RETURN:
        if (mTimer1 == 0) {
            Vec3_ApproachHorz(&mPos, &mRestPos, FX32_CONST(40));
            if (Vec3_HorzDist(&mPos, &mRestPos) <= FX32_CONST(40)) {
                sHandsReady ^= mPartIdx;
                mPos.x = mRestPos.x;
                mPos.y = mRestPos.y;
                mPos.z = mRestPos.z;
                sCompletionCount += 1;
                if (sHandsAlive != HANDS_BOTH)
                    sCompletionCount += 1;
                mSubState = P7_STEP_WAIT_PHASE_END;
            }
        }
        break;
    case P7_STEP_WAIT_PHASE_END:
        if (sFightPhase != PATTERN_7) {
            mFlags = 0;
            SetState(&sHandWaitingState);
        }
        break;
    }
    return 1;
}

int daIwante_c::HandPattern7Enter() {
    mStateWork0 = 0;
    mStateWork1 = 0;
    mTimer1 = 0;
    mSubState = P7_STEP_PICK_TARGET;
    return 1;
}

int daIwante_c::HandPattern6Execute() {
    Vector3 v;

    switch (mSubState) {
    case P6_STEP_PICK_TARGET:
        if (sHandsReady == mPartIdx) {
            daPly_c *p = ClosestPlayer();
            if (p != 0) {
                Vector3 *pp = &p->mPos;
                mTargetPos.x = pp->x;
                mTargetPos.y = pp->y;
                mTargetPos.z = pp->z;
                mTargetPos.z -= FX32_CONST(200);
                if (mTargetPos.z < -FX32_CONST(3154))
                    mTargetPos.z = -FX32_CONST(3154);
                else if (mTargetPos.z > -FX32_CONST(1850))
                    mTargetPos.z = -FX32_CONST(1850);
            }
            if (mTargetPos.z > -FX32_CONST(2664)) {
                if (mTargetPos.x < 0) {
                    if (mPartIdx == PART_HAND_1)
                        mTargetPos.x += FX32_CONST(450);
                    else
                        mTargetPos.x += FX32_CONST(300);
                } else {
                    if (mPartIdx == PART_HAND_1)
                        mTargetPos.x -= FX32_CONST(300);
                    else
                        mTargetPos.x -= FX32_CONST(450);
                }
            }
            PlayBank3SoundAtPosition(SE_START_MOVING, &mCamSpacePos);
            mSubState = P6_STEP_WALK;
        } else if (mTimer1 == 0) {
            SetLoweredPose();
            mSubState = P6_STEP_WAIT_HITTABLE;
        }
        break;
    case P6_STEP_WALK:
        Vec3_ApproachHorz(&mPos, &mTargetPos, FX32_CONST(40));
        if (Vec3_HorzDist(&mPos, &mTargetPos) <= FX32_CONST(40)) {
            mSubState = P6_STEP_RETURN;
            if (GetPlayerDepthBand() == 0) {
                daPly_c *p = ClosestPlayer();
                if (p != 0) {
                    Vector3 *pp = &p->mPos;
                    v.x = pp->x;
                    v.y = pp->y;
                    v.z = pp->z;
                    mTimer1 = IWANTE_HAND_PATTERN6_EXECUTE_TIMER1_FRAMES;
                    if (Vec3_HorzDist(&mPos, &v) < FX32_CONST(1024)) {
                        if (v.x < mPos.x)
                            mPrevAngle.y = -DEG(90);
                        else
                            mPrevAngle.y = DEG(90);
                        mHorzAccelStep = 0;
                        mHorzSpeed = 0;
                        mSubState = P6_STEP_SIDEWAYS_RUN;
                    }
                }
            }
        }
        break;
    case P6_STEP_SIDEWAYS_RUN:
        if (mHorzAccelStep < IWANTE_HORZ_ACCEL_STEP_MAX) {
            if (mTimer1 != 0)
                mHorzAccelStep += IWANTE_ACCEL_STEP_SLOW;
            else
                mHorzAccelStep += IWANTE_ACCEL_STEP_FAST;
        }
        ApproachLinear(mHorzSpeed, FX32_CONST(600), mHorzAccelStep);
        if (ClampToArena() == 1) {
            mHorzSpeed = 0;
            mPrevAngle.y = 0;
            mSubState = P6_STEP_RETURN;
        }
        break;
    case P6_STEP_WAIT_HITTABLE:
        BeginVulnerable();
        if ((unsigned short)(mBlendAnmModel.currFrame >> 0xc) == 0)
            PlayBank3SoundAtPosition(SE_ANIM_FRAME_0, &mCamSpacePos);
        if (mStateWork1 == 1) {
            int r = CheckAttacked();
            UpdateTexturePattern();
            if (r != 0) {
                if (r == 1)
                    mSubState = P6_STEP_HIT;
                break;
            }
        }
        if (sCompletionCount != 0) {
            EndVulnerable();
            mSubState = P6_STEP_RESTORE;
        }
        break;
    case P6_STEP_HIT:
        if (mBlendAnmModel.Finished() != 0) {
            EndVulnerable();
            mSubState = P6_STEP_RESTORE;
        }
        break;
    case P6_STEP_RESTORE:
        if (mBlendAnmModel.Finished() != 0) {
            SetRestHitVolume();
            if (mMeshCollider2.IsEnabled() != 0)
                mMeshCollider2.Disable();
            if (mPartIdx == PART_HAND_1)
                mMeshCollider2.SetFile((KCL_File *)(gIwanteMoveRCollisionFile.filePtr), mClsnMat2, IWANTE_CLSN_SCALE,
                                       mAngle.y, sIwanteClps2);
            else
                mMeshCollider2.SetFile((KCL_File *)(gIwanteMoveLCollisionFile.filePtr), mClsnMat2, IWANTE_CLSN_SCALE,
                                       mAngle.y, sIwanteClps3);
            mMeshCollider2.SetBeforeClsnCallback(&dBgW::UpdatePosWithTransform);
            mMeshCollider2.SetStoodOnCallback(&StoodOnCallback);
            mMeshCollider2.SetFilterByMoveDir();
            mMeshCollider2.Enable(this);
            sCompletionCount += 1;
            mSubState = P6_STEP_WAIT_PHASE_END;
        }
        break;
    case P6_STEP_RETURN:
        Vec3_ApproachHorz(&mPos, &mRestPos, FX32_CONST(40));
        if (Vec3_HorzDist(&mPos, &mRestPos) <= FX32_CONST(40)) {
            sHandsReady ^= mPartIdx;
            mPos.x = mRestPos.x;
            mPos.y = mRestPos.y;
            mPos.z = mRestPos.z;
            sCompletionCount += 1;
            if (sHandsAlive != HANDS_BOTH)
                sCompletionCount += 1;
            mSubState = P6_STEP_WAIT_PHASE_END;
        }
        break;
    case P6_STEP_WAIT_PHASE_END:
        if (sFightPhase != PATTERN_6)
            SetState(&sHandWaitingState);
        break;
    }
    return 1;
}

int daIwante_c::HandPattern6Enter() {
    mStateWork0 = 0;
    mStateWork1 = 0;
    mTimer1 = 0;
    mSubState = P6_STEP_PICK_TARGET;
    return 1;
}

int daIwante_c::HandPattern5Execute() {
    switch (mSubState) {
    case P5_STEP_HOP:
        if (mTimer1 != 0)
            break;
        if (sHandsReady == mPartIdx) {
            mVertAccel = -FX32_CONST(10);
            mSpeed.y = FX32_CONST(100);
            mFlags = IWANTE_FLAGS_STEP;
            mSubState = P5_STEP_LAND;
        } else {
            SetLoweredPose();
            mSubState = P5_STEP_WAIT_HITTABLE;
        }
        break;

    case P5_STEP_LAND:
        if (mVertAccel == 0)
            break;
        if (mRestPos.y < mPos.y)
            break;
        mPos.y = mRestPos.y;
        mSpeed.y = 0;
        mVertAccel = 0;
        PoundGround(FX32_CONST(2000));
        sCompletionCount += 1;
        if (sHandsAlive != HANDS_BOTH)
            sCompletionCount += 1;
        mSubState = P5_STEP_WAIT_PHASE_END;
        break;

    case P5_STEP_WAIT_HITTABLE:
        if (mStateWork1 == 1) {
            if (sCompletionCount != 0) {
                if (mStateWork0 > IWANTE_HITTABLE_WAIT_FRAMES) {
                    mStateWork0 = 0;
                    EndVulnerable();
                    mSubState = P5_STEP_RESTORE;
                    break;
                }
                mStateWork0 += 1;
            }
        }

        if ((unsigned short)(mBlendAnmModel.currFrame >> 0xc) == 0) {
            PlayBank3SoundAtPosition(SE_ANIM_FRAME_0, &mCamSpacePos);
        }

        BeginVulnerable();

        if (mStateWork1 != 1)
            break;

        UpdateTexturePattern();
        {
            int r = CheckAttacked();
            if (r == 0)
                break;
            if (r == 1) {
                mSubState = P5_STEP_HIT;
            }
        }
        break;

    case P5_STEP_HIT:
        if (mBlendAnmModel.Finished() == 0)
            break;
        EndVulnerable();
        mSubState = P5_STEP_RESTORE;
        break;

    case P5_STEP_RESTORE:
        if (mBlendAnmModel.Finished() == 0)
            break;
        SetRestHitVolume();
        if (mMeshCollider2.IsEnabled() != 0)
            mMeshCollider2.Disable();

        if (mPartIdx == PART_HAND_1) {
            mMeshCollider2.SetFile((KCL_File *)(gIwanteMoveRCollisionFile.filePtr), mClsnMat2, IWANTE_CLSN_SCALE,
                                   mAngle.y, sIwanteClps2);
        } else {
            mMeshCollider2.SetFile((KCL_File *)(gIwanteMoveLCollisionFile.filePtr), mClsnMat2, IWANTE_CLSN_SCALE,
                                   mAngle.y, sIwanteClps3);
        }

        mMeshCollider2.SetBeforeClsnCallback(&dBgW::UpdatePosWithTransform);
        mMeshCollider2.SetStoodOnCallback(&StoodOnCallback);
        mMeshCollider2.SetFilterByMoveDir();
        mMeshCollider2.Enable(this);

        sCompletionCount += 1;
        mSubState = P5_STEP_WAIT_PHASE_END;
        break;

    case P5_STEP_WAIT_PHASE_END:
        if (sFightPhase == PATTERN_5)
            break;
        mFlags = 0;
        SetState(&sHandWaitingState);
        break;
    }

    return 1;
}

int daIwante_c::HandPattern5Enter() {
    mStateWork0 = 0;
    mStateWork1 = 0;
    mTimer1 = 0;
    mSubState = P5_STEP_HOP;
    return 1;
}

int daIwante_c::HandPattern4Execute() {
    if (FollowPhase() != 0 && FollowPhase() != PATTERN_4) {
        mFlags = 0;
        SetRestHitVolume();
        return 1;
    }
    SetPoundHitVolume();
    switch (mSubState) {
    case P4_STEP_HOP:
        if (sHandsReady == mPartIdx) {
            mVertAccel = -FX32_CONST(20);
            mSpeed.y = FX32_CONST(100);
            mSubState++;
        }
        break;
    case P4_STEP_LAND:
        if (mVertAccel != 0) {
            if (mRestPos.y >= mPos.y) {
                mPos.y = mRestPos.y;
                mSpeed.y = 0;
                mVertAccel = 0;
                PoundGround(FX32_CONST(2000));
                if ((sHandsReady & mPartIdx) != 0)
                    sHandsReady ^= mPartIdx;
                mSubState = P4_STEP_HOP;
            }
        }
        break;
    }
    return 1;
}

int daIwante_c::HandPattern4Enter() {
    mStateWork0 = 0;
    mStateWork1 = 0;
    mTimer1 = 0;
    mSubState = P4_STEP_HOP;
    return 1;
}

int daIwante_c::HandWaitingExecute() {
    int r = FollowPhase();
    if (r != 0) {
        sHandsReady ^= mPartIdx;
        if (sHandsAlive != HANDS_BOTH) {
            sHandsReady |= HANDS_BOTH;
        }
    }
    return 1;
}

int daIwante_c::HandWaitingEnter() {
    mStateWork0 = 0;
    mStateWork1 = 0;
    mTimer1 = 0;
    mSubState = 0;
    return 1;
}

int daIwante_c::HandRiseExecute() {
    if (mStateWork0 == 0) {
        if (sFightPhase == PHASE_RISE) {
            mBlendAnmModel.speed = FX32_ONE;
            if (mPartIdx == PART_HAND_1) {
                mSpeed.y = FX32_CONST(45);
                mVertAccel = -FX32_CONST(2);
            } else {
                mSpeed.y = FX32_CONST(10);
                mVertAccel = -FX32_CONST(0.5);
            }
            mStateWork0 = 1;
            PlayBank3SoundAtPosition(SE_START_MOVING, &mCamSpacePos);
        }
        return 1;
    }

    Vec3_ApproachHorz(&mPos, &mRestPos, FX32_CONST(20));
    if (mVertAccel != 0) {
        int v = mRestPos.y;
        if (v >= mPos.y) {
            mPos.y = v;
            mSpeed.y = 0;
            mVertAccel = 0;
            PoundGround(FX32_CONST(2000));
        }
    }

    if (mVertAccel == 0 && Vec3_HorzDist(&mPos, &mRestPos) <= FX32_CONST(20) &&
        mBlendAnmModel.Finished()) {
        mMeshCollider2.Enable(this);
        sHandsReady |= mPartIdx;
        SetState(&sHandWaitingState);
    }
    return 1;
}

int daIwante_c::HandRiseEnter() {
    if (mPartIdx == PART_HAND_2) {
        mBlendAnmModel.SetAnim(*(BCA_File *)gIwanteWakeUpLAnimationFile.filePtr, IWANTE_BLEND_FRAMES, ANIM_PLAY_ONCE, FX32_ONE, 0);
        mTextureSequence.SetFile(*(BTP_File *)gIwanteCloseLTextureSequenceFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    } else {
        mBlendAnmModel.SetAnim(*(BCA_File *)gIwanteWakeUpRAnimationFile.filePtr, IWANTE_BLEND_FRAMES, ANIM_PLAY_ONCE, FX32_ONE, 0);
        mTextureSequence.SetFile(*(BTP_File *)gIwanteCloseRTextureSequenceFile.filePtr, ANIM_PLAY_ONCE, FX32_ONE, 0);
    }
    mBlendAnmModel.speed = 0;
    mStateWork0 = 0;
    mStateWork1 = 0;
    return 1;
}

int daIwante_c::BodyPatternRunningExecute() {
    if (sHandsAlive == 0) {
        mTimer2 = IWANTE_BODY_PATTERN_RUNNING_EXECUTE_TIMER2_FRAMES;
        SetState(&sBodyTalkState);
        return 1;
    }
    if (sCompletionCount >= IWANTE_NUM_HANDS) {
        sFightPhase = PHASE_REST;
        SetState(&sBodyDecisionState);
    }
    return 1;
}

int daIwante_c::BodyPatternRunningEnter() {
    mStateWork0 = 0;
    mStateWork1 = 0;
    mTimer1 = 0;
    mSubState = 0;
    return 1;
}

s32 daIwante_c::BodyPattern9Execute() {
    s32 r = WaitForHandsReady();
    if (r == 0) {
        return 1;
    }
    mPickCount = 0;
    sPickedHandToggle = 0;
    SetState(&sBodyPatternRunningState);
    return 1;
}

int daIwante_c::BodyPattern9Enter() {
    mStateWork0 = 0;
    mStateWork1 = 0;
    mTimer1 = 0;
    mSubState = 0;
    return 1;
}

int daIwante_c::BodyPattern8Execute() {
    if (WaitForHandsReady() == 0)
        return 1;
    if ((((unsigned int)RandomIntInternal(&gActorRng.value) >> 0x1f) & 1) == 0)
        sHandsReady = PART_HAND_2;
    else
        sHandsReady = PART_HAND_1;
    mPickCount = 0;
    SetState(&sBodyPatternRunningState);
    return 1;
}

int daIwante_c::BodyPattern8Enter() {
    mStateWork0 = 0;
    mStateWork1 = 0;
    mTimer1 = 0;
    mSubState = 0;
    return 1;
}

s32 daIwante_c::BodyPattern7Execute() {
    s32 r = WaitForHandsReady();
    if (r == 0) return 1;
    if (sHandsAlive == HANDS_BOTH) {
        if (!(sPickedHandToggle & 1)) sHandsReady = PART_HAND_2;
        else sHandsReady = PART_HAND_1;
    } else {
        sHandsReady = sHandsAlive;
    }
    mPickCount += 1;
    sPickedHandToggle += 1;
    sPickedHandToggle &= 1;
    SetState(&sBodyPatternRunningState);
    return 1;
}

int daIwante_c::BodyPattern7Enter() {
    mStateWork0 = 0;
    mStateWork1 = 0;
    mTimer1 = 0;
    mSubState = 0;
    return 1;
}

s32 daIwante_c::BodyPattern6Execute() {
    s32 r = WaitForHandsReady();
    if (r == 0) return 1;
    if (sHandsAlive == HANDS_BOTH) {
        if (!(sPickedHandToggle & 1)) sHandsReady = PART_HAND_2;
        else sHandsReady = PART_HAND_1;
    } else {
        sHandsReady = sHandsAlive;
    }
    mPickCount += 1;
    sPickedHandToggle += 1;
    sPickedHandToggle &= 1;
    SetState(&sBodyPatternRunningState);
    return 1;
}

int daIwante_c::BodyPattern6Enter() {
    mStateWork0 = 0;
    mStateWork1 = 0;
    mTimer1 = 0;
    mSubState = 0;
    return 1;
}

s32 daIwante_c::BodyPattern5Execute() {
    s32 r = WaitForHandsReady();
    if (r == 0) return 1;
    if (sHandsAlive == HANDS_BOTH) {
        if (!(sPickedHandToggle & 1)) sHandsReady = PART_HAND_2;
        else sHandsReady = PART_HAND_1;
    } else {
        sHandsReady = sHandsAlive;
    }
    mPickCount += 1;
    sPickedHandToggle += 1;
    sPickedHandToggle &= 1;
    SetState(&sBodyPatternRunningState);
    return 1;
}

int daIwante_c::BodyPattern5Enter() {
    mStateWork0 = 0;
    mStateWork1 = 0;
    mTimer1 = IWANTE_BODY_PATTERN5_ENTER_TIMER1_FRAMES;
    mSubState = 0;
    return 1;
}

int daIwante_c::BodyPattern4Execute() {
    if (WaitForHandsReady() == 0)
        return 1;
    if (mTimer1 == 0) {
        if (GetPlayerDepthBand() != -FX32_CONST(3154)) {
            if (sHandsReady == 0) {
                sFightPhase = PHASE_REST;
                mTimer2 = IWANTE_BODY_PATTERN4_EXECUTE_TIMER2_FRAMES;
                SetState(&sBodyDecisionState);
            }
            return 1;
        }
    }
    if (sHandsReady == 0) {
        if (sHandsAlive == HANDS_BOTH) {
            if (mStateWork0 == 0)
                sHandsReady = PART_HAND_1;
            else
                sHandsReady = PART_HAND_2;
        } else {
            sHandsReady = sHandsAlive;
        }
        mStateWork0 += 1;
        mStateWork0 &= 1;
    }
    return 1;
}

int daIwante_c::BodyPattern4Enter() {
    mStateWork0 = 0;
    mStateWork1 = 0;
    mTimer1 = IWANTE_BODY_PATTERN4_ENTER_TIMER1_FRAMES;
    mSubState = 0;
    return 1;
}

int daIwante_c::BodyDecisionExecute() {
    daPly_c *p = ClosestPlayer();
    int coinFlip;
    int v;

    if (sHandsAlive == 0) {
        mTimer2 = IWANTE_BODY_DECISION_EXECUTE_TIMER2_FRAMES;
        SetState(&sBodyTalkState);
        return 1;
    }

    if (p == 0 || mTimer2 != 0)
        return 1;

    coinFlip = ((unsigned int)RandomIntInternal(&gActorRng.value) >> 31) & 1;

    sCompletionCount = 0;
    sHandsReady = 0;
    v = GetPlayerDepthBand();
    if (v == -FX32_CONST(3154)) {
        sFightPhase = PATTERN_4;
        SetState(&sBodyPattern4State);
        return 1;
    }

    if (mPickCount > sSpecialPatternThreshold + IWANTE_SPECIAL_PATTERN_PICKS) {
        if (sHandsAlive == HANDS_BOTH) {
            sSpecialPatternThreshold++;
            sSpecialPatternThreshold &= 1;
            sFightPhase = PATTERN_8;
            SetState(&sBodyPattern8State);
        } else {
            sSpecialPatternThreshold = -IWANTE_SPECIAL_PATTERN_PICKS;
            sFightPhase = PATTERN_9;
            SetState(&sBodyPattern9State);
        }
        return 1;
    }

    v = GetPlayerDepthBand();
    if (v == -FX32_CONST(2896)) {
        sFightPhase = PATTERN_5;
        SetState(&sBodyPattern5State);
        return 1;
    }

    if (coinFlip == 0) {
        sFightPhase = PATTERN_7;
        SetState(&sBodyPattern7State);
    } else {
        sFightPhase = PATTERN_6;
        SetState(&sBodyPattern6State);
    }
    return 1;
}

int daIwante_c::BodyDecisionEnter() {
    mStateWork0 = 0;
    mStateWork1 = 0;
    mTimer1 = 0;
    mSubState = 0;
    return 1;
}

int daIwante_c::BodyTalkExecute() {
    struct Vector3 v1, v2, in, out, star;
    dCamera_c* cam;
    int msgid;

    if (mTimer2) return 1;

    cam = gCamera;
    if (mSubState == 0) {
        cam->SetFlag_3();
        mTalkPlayer = ClosestPlayer();
        if (mTalkPlayer != 0)
            mTalkPlayer->SetNoControlState(PLAYER_NOCTRL_WATCH_EVENT, -1, 0);
        mSubState = 1;
    } else {
        v1.x = mPos.x;
        v1.y = mPos.y;
        v1.z = mPos.z;
        v2.x = mPos.x;
        v2.y = mPos.y;
        v2.z = mPos.z;
        v1.y += FX32_CONST(256);
        v2.x += FX32_CONST(16);
        v2.y += FX32_CONST(256);
        v2.z += FX32_CONST(1380);
        Camera_EaseOutToward(cam, &cam->lookAt, &v1);
        Camera_EaseOutToward(cam, &cam->pos, &v2);
    }

    if (sHandsAlive == HANDS_BOTH) {
        if (sHandsReady != HANDS_BOTH) return 1;
    }

    if (mStateWork1 == 0) {
        if (mTalkPlayer != 0) {
            in.x = 0; in.y = 0; in.z = 0;
            out.x = 0; out.y = 0; out.z = 0;
            in.y = FX32_CONST(50);
            in.z = -FX32_CONST(50);

            Matrix4x3_FromRotationY(&gScratchMtx, 0);
            MTX_MultVec43(&in, &gScratchMtx, &out);

            out.x += mPos.x;
            out.y += mPos.y;
            out.z += mPos.z;

            msgid = MSG_BEFORE_FIGHT;
            if (sHandsAlive == 0) {
                msgid = MSG_AFTER_FIGHT;
                Sound::ChangeMusicVolume(SOUND_VOLUME_DUCKED, FX32_CONST(21.4));
            }

            mTalkPlayer->mStateFlags |= PLAYER_SF_RELEASE_NO_CONTROL;
            Message::PrepareTalk();
            if (mTalkPlayer->ShowMessage(*this, msgid, &out, 0, 0) == 1) {
                mStateWork1 = 1;
                PlayBank3SoundAtPosition(SE_TALK_STARTED, &mCamSpacePos);
            }
        }
    } else {
        if (mTalkPlayer != 0) {
            if (mTalkPlayer->GetTalkState() < 0) {
                cam->mFlags &= ~CAMERA_FLAG_SCRIPT_HOLD;
                Message::EndTalk();
                if (sHandsAlive == HANDS_BOTH) {
                    Sound::LoadAndSetMusic_Layer3(NCS_BGM_BOSS);
                    Sound_SetRange4();
                    SetState(&sBodyDecisionState);
                } else {
                    Sound::ChangeMusicVolume(SOUND_VOLUME_MAX, FX32_CONST(21.4));
                    Sound::StopLoadedMusic_Layer3();
                    Sound_SetRange0();
                    star.x = 0;
                    star.y = -FX32_CONST(1500);
                    star.z = -FX32_CONST(3660);
                    UntrackAndSpawnStar(mStarTracked, mStarId, star, IWANTE_STAR_SPAWN_HOW);
                    MarkForDestruction();
                }
            }
        }
    }
    return 1;
}

int daIwante_c::BodyTalkEnter() {
    if (mMeshCollider2.IsEnabled() != 0) {
        mMeshCollider2.Disable();
    }
    mStateWork0 = 0;
    mStateWork1 = 0;
    mTimer1 = 0;
    mSubState = 0;
    return 1;
}

int daIwante_c::BodyDormantExecute() {
    daPly_c *p = ClosestPlayer();
    if (p != 0) {
        const Vector3 *pos = &p->mPos;
        Vector3 playerPos = *pos;
        if (playerPos.y < -FX32_CONST(768)) {
            if (!IsOffScreen(this) && playerPos.z < -FX32_CONST(3440))
                sCompletionCount += 1;
        }
    }
    if (sCompletionCount > IWANTE_NUM_HANDS) {
        sCompletionCount = 0;
        sFightPhase = PHASE_RISE;
        SetState(&sBodyTalkState);
    }
    return 1;
}

int daIwante_c::BodyDormantEnter() {
    return 1;
}

int daIwante_c::SetState(void *pv) {
    mState = (EyerokState *)pv;
    if (mState->enter == 0)
        return 1;
    return (this->*mState->enter)();
}

void daIwante_c::UpdateCollisionMatrix() {
    Matrix4x3_FromRotationY(&mClsnMat2, mAngle.y);
    mClsnMat2.t.x = mPos.x;
    mClsnMat2.t.y = mPos.y;
    mClsnMat2.t.z = mPos.z;
    mMeshCollider2.Transform(mClsnMat2, mAngle.y);
}

void daIwante_c::UpdateModelMatrices() {
    Vector3 v;
    Vec3_Asr(&v, &mPos, IWANTE_POS_SHIFT);
    Matrix4x3_FromTranslation(&gScratchMtx, v.x, v.y, v.z);
    Matrix4x3_ApplyInPlaceToRotationXYZExt(&gScratchMtx, mAngle.x, mAngle.y, mAngle.z);
    if (mPartIdx == PART_MAIN)
        mModel2.mat4x3 = gScratchMtx;
    else
        mBlendAnmModel.mat4x3 = gScratchMtx;
    if (mPartIdx == PART_MAIN)
        return;
    if (mRestPos.y >= mPos.y)
        return;
    {
        int d;
        if (mPartIdx == PART_HAND_2)
            d = FX32_CONST(100);
        else
            d = -FX32_CONST(100);
        Matrix4x3_FromTranslation(&gScratchMtx, (mPos.x + d) >> 3, (mPos.y - FX32_CONST(8)) >> 3,
                                  (mPos.z + FX32_CONST(160)) >> 3);
    }
    mShadowMtx = gScratchMtx;
    DropShadowRadHeight(mShadowModel, mShadowMtx, FX32_CONST(320), FX32_CONST(600), IWANTE_SHADOW_ALPHA);
}

int daIwante_c::CleanupResources() {
    if (mMeshCollider2.IsEnabled())
        mMeshCollider2.Disable();
    if (mPartIdx == PART_MAIN) {
        gIwanteDummyModelFile.Release();
        gIwanteRhandModelFile.Release();
        gIwanteLhandModelFile.Release();
        gIwanteCloseRTextureSequenceFile.Release();
        gIwanteOpenRTextureSequenceFile.Release();
        gIwanteCloseLTextureSequenceFile.Release();
        gIwanteOpenLTextureSequenceFile.Release();
        gIwanteDamageLAnimationFile.Release();
        gIwanteDamageRAnimationFile.Release();
        gIwanteDeadLAnimationFile.Release();
        gIwanteDeadRAnimationFile.Release();
        gIwanteWaitEndLAnimationFile.Release();
        gIwanteWaitEndRAnimationFile.Release();
        gIwanteWaitLAnimationFile.Release();
        gIwanteWaitRAnimationFile.Release();
        gIwanteWakeUpLAnimationFile.Release();
        gIwanteWakeUpRAnimationFile.Release();
        gIwanteCollisionFile.Release();
        gIwanteMoveLCollisionFile.Release();
        gIwanteMoveRCollisionFile.Release();
        gIwanteWaitLCollisionFile.Release();
        gIwanteWaitRCollisionFile.Release();
    }
    return 1;
}

void daIwante_c::OnPendingDestroy() {}

int daIwante_c::Render() {
    if (mPartIdx == PART_MAIN) {
        if (sFightPhase == PHASE_DORMANT) {
            mModel2.Render(0);
        }
        return 1;
    }
    if (sFightPhase == PHASE_DORMANT) return 1;
    mTextureSequence.dExtAnmTexPat_c::Update(mBlendAnmModel.data);
    mBlendAnmModel.Render(0);
    return 1;
}

static inline u32 NewDust(u32 handle, u32 id, const Vector3 &pos) {
    return Particle::System::New(handle, id, pos.x, pos.y, pos.z, 0, 0);
}

int daIwante_c::Behavior() {
    DecIfAbove0_Short(&mTimer1);
    DecIfAbove0_Short(&mTimer2);

    if (mState->run)
        (this->*mState->run)();

    if (mDustCounter != 0) {
        if ((mDustCounter & 1) == 0) {
            int rnd = RandomIntInternal(&gActorRng.value);
            int idx = mDustCounter >> 1;
            Vector3 vin;
            Vector3 vout;
            mDustPos[idx].x = mPos.x;
            mDustPos[idx].y = mPos.y;
            mDustPos[idx].z = mPos.z;
            vin.x = 0;
            vin.y = 0;
            vin.z = 0;
            vout.x = 0;
            vout.y = 0;
            vout.z = 0;
            if (mState != &sHandDefeatState) {
                if (mAngle.y != 0) {
                    vin.z = (IWANTE_DUST_Z_CENTER - (((rnd >> 8) & IWANTE_DUST_Z_RAND_MASK) << 2)) << 12;
                    Matrix4x3_FromRotationY(&gScratchMtx, (s16)(mAngle.y - DEG(90)));
                    MTX_MultVec43(&vin, &gScratchMtx, &vout);
                    mDustPos[idx].x += vout.x;
                    mDustPos[idx].z += vout.z;
                } else {
                    if (((rnd >> 16) & 1) == 0)
                        mDustPos[idx].x += (((rnd >> 8) & IWANTE_DUST_SIDE_RAND_MASK) * IWANTE_DUST_SIDE_STEP) << 12;
                    else
                        mDustPos[idx].x -= (((rnd >> 8) & IWANTE_DUST_SIDE_RAND_MASK) * IWANTE_DUST_SIDE_STEP) << 12;
                    mDustPos[idx].z += FX32_CONST(25);
                }
                mDustPos[idx].y += ((mDustCounter * IWANTE_DUST_RISE_PER_PUFF) + IWANTE_DUST_BASE_HEIGHT) << 12;
            } else {
                if (mAngle.y != 0) {
                    vin.z = (IWANTE_DUST_Z_CENTER - (((rnd >> 8) & IWANTE_DUST_Z_RAND_MASK) << 2)) << 12;
                    Matrix4x3_FromRotationY(&gScratchMtx, (s16)(mAngle.y - DEG(90)));
                    MTX_MultVec43(&vin, &gScratchMtx, &vout);
                    mDustPos[idx].x += vout.x;
                    mDustPos[idx].z += vout.z;
                } else {
                    int a = ((rnd >> 24) & IWANTE_DEATH_DUST_RAND_MASK) * IWANTE_DEATH_DUST_STEP;
                    int b = ((rnd >> 16) & IWANTE_DEATH_DUST_RAND_MASK) * IWANTE_DEATH_DUST_STEP;
                    mDustPos[idx].z -= FX32_CONST(100);
                    mDustPos[idx].x += (IWANTE_DEATH_DUST_CENTER - a) << 12;
                    mDustPos[idx].z += (IWANTE_DEATH_DUST_CENTER - b) << 12;
                }
                mDustPos[idx].y += FX32_CONST(150);
            }
        }

        for (int i = 0; i < IWANTE_NUM_DUST_PUFFS; i++) {
            if (mDustPos[i].x != 0 || mDustPos[i].y != 0 || mDustPos[i].z != 0) {
                mDustParticle1[i] = NewDust(mDustParticle1[i], IWANTE_DUST_PARTICLE_A, mDustPos[i]);
                mDustParticle2[i] = NewDust(mDustParticle2[i], IWANTE_DUST_PARTICLE_B, mDustPos[i]);
            }
        }

        mDustCounter++;
        if (mDustCounter > IWANTE_DUST_CYCLE_FRAMES) {
            mDustCounter = 0;
            for (int j = 0; j < IWANTE_NUM_DUST_PUFFS; j++) {
                mDustPos[j].x = 0;
                mDustPos[j].y = 0;
                mDustPos[j].z = 0;
            }
        }
    }

    if (mPartIdx == PART_MAIN) {
        UpdateModelMatrices();
        if (mMeshCollider2.IsEnabled() != 0)
            UpdateCollisionMatrix();
        return 1;
    }

    {
        mRestPos.y = mSpawnPos.y + FX32_CONST(8);
        UpdatePos(0);
        mdCcAcPos_c.pos.x = mPos.x;
        mdCcAcPos_c.pos.y = mPos.y;
        mdCcAcPos_c.pos.z = mPos.z;
        Vector3 vrel(sHandHitVolumeOffset[0], sHandHitVolumeOffset[1], sHandHitVolumeOffset[2]);
        mdCcAcPos_c.SetPosRelativeToActor(vrel);
        UpdateModelMatrices();
        if (mMeshCollider2.IsEnabled() != 0)
            UpdateCollisionMatrix();
        mdCcAcPos_c.Clear();
        mdCcAcPos_c.dCc_c::Update();
        mBlendAnmModel.Advance();
        mTextureSequence.Advance();
    }
    return 1;
}

int daIwante_c::InitResources() {
    Vector3 v;
    Vector3 w;

    mPartIdx = param1 & IWANTE_PART_IDX_PARAM_MASK;
    if (mPartIdx == IWANTE_PART_IDX_UNSET)
        mPartIdx = 0;
    mStarId = (param1 >> IWANTE_STAR_ID_PARAM_SHIFT) & IWANTE_STAR_ID_PARAM_MASK;
    mStarTracked = TrackStar(mStarId, IWANTE_STAR_MARKER_TYPE);
    if (mPartIdx > PART_HAND_2)
        mPartIdx = 0;

    switch (mPartIdx) {
    case 0:
        mModel2.SetFile(dExtSimpleModel_c::LoadFile(gIwanteDummyModelFile), 1, -1);
        dExtSimpleModel_c::LoadFile(gIwanteRhandModelFile);
        dExtSimpleModel_c::LoadFile(gIwanteLhandModelFile);
        dExtAnmTexPat_c::LoadFile(gIwanteCloseRTextureSequenceFile);
        dExtAnmTexPat_c::LoadFile(gIwanteOpenRTextureSequenceFile);
        dExtAnmTexPat_c::LoadFile(gIwanteCloseLTextureSequenceFile);
        dExtAnmTexPat_c::LoadFile(gIwanteOpenLTextureSequenceFile);
        dExtFrameCtrl_c::LoadFile(gIwanteDamageLAnimationFile);
        dExtFrameCtrl_c::LoadFile(gIwanteDamageRAnimationFile);
        dExtFrameCtrl_c::LoadFile(gIwanteDeadLAnimationFile);
        dExtFrameCtrl_c::LoadFile(gIwanteDeadRAnimationFile);
        dExtFrameCtrl_c::LoadFile(gIwanteWaitEndLAnimationFile);
        dExtFrameCtrl_c::LoadFile(gIwanteWaitEndRAnimationFile);
        dExtFrameCtrl_c::LoadFile(gIwanteWaitLAnimationFile);
        dExtFrameCtrl_c::LoadFile(gIwanteWaitRAnimationFile);
        dExtFrameCtrl_c::LoadFile(gIwanteWakeUpLAnimationFile);
        dExtFrameCtrl_c::LoadFile(gIwanteWakeUpRAnimationFile);
        dBgW_Kc::LoadFile(gIwanteCollisionFile);
        dBgW_Kc::LoadFile(gIwanteMoveLCollisionFile);
        dBgW_Kc::LoadFile(gIwanteMoveRCollisionFile);
        dBgW_Kc::LoadFile(gIwanteWaitLCollisionFile);
        dBgW_Kc::LoadFile(gIwanteWaitRCollisionFile);
        break;
    case 1:
        if (mBlendAnmModel.SetFile((BMD_File *)gIwanteRhandModelFile.filePtr, 1, -1) == 0)
            return 0;
        dExtAnmTexPat_c::Prepare(*(BMD_File *)gIwanteRhandModelFile.filePtr,
                                 *(BTP_File *)gIwanteCloseRTextureSequenceFile.filePtr);
        dExtAnmTexPat_c::Prepare(*(BMD_File *)gIwanteRhandModelFile.filePtr,
                                 *(BTP_File *)gIwanteOpenRTextureSequenceFile.filePtr);
        break;
    case PART_HAND_2:
        if (mBlendAnmModel.SetFile((BMD_File *)gIwanteLhandModelFile.filePtr, 1, -1) == 0)
            return 0;
        dExtAnmTexPat_c::Prepare(*(BMD_File *)gIwanteLhandModelFile.filePtr,
                                 *(BTP_File *)gIwanteCloseLTextureSequenceFile.filePtr);
        dExtAnmTexPat_c::Prepare(*(BMD_File *)gIwanteLhandModelFile.filePtr,
                                 *(BTP_File *)gIwanteOpenLTextureSequenceFile.filePtr);
        break;
    }

    if (mPartIdx != PART_MAIN) {
        mShadowModel.InitCylinder();
        w.x = sHandHitVolumeOffset[0];
        w.y = sHandHitVolumeOffset[1];
        w.z = sHandHitVolumeOffset[2];
        mdCcAcPos_c.Init(this, w, FX32_CONST(100), FX32_CONST(100), DCC_CHAR_MOVEMENT | DCC_ENEMY, 0);
    }

    for (int i = 0; i < IWANTE_NUM_DUST_PUFFS; i++) {
        mDustPos[i].x = 0;
        mDustPos[i].y = 0;
        mDustPos[i].z = 0;
    }

    mTerminalVelocity = -FX32_CONST(100);
    mHandUniqueID1 = 0;
    mHandUniqueID2 = 0;

    if (mPartIdx == PART_MAIN) {
        dActor_c *r;
        mPos.z -= FX32_CONST(124);
        mRestPos.x = mPos.x;
        mRestPos.y = mPos.y;
        mRestPos.z = mPos.z;
        v.x = mPos.x;
        v.y = mPos.y;
        v.z = mPos.z;
        v.x += FX32_CONST(403);
        r = dActor_c::Spawn(ACTOR_IWANTE, 1, v, 0, mAreaId, -1);
        if (r != 0)
            mHandUniqueID1 = r->uniqueID;
        v.x = mPos.x;
        v.x -= FX32_CONST(396);
        r = dActor_c::Spawn(ACTOR_IWANTE, PART_HAND_2, v, 0, mAreaId, -1);
        if (r != 0)
            mHandUniqueID2 = r->uniqueID;
        sPickedHandToggle = 0;
        sCompletionCount = 0;
        sHandsReady = 0;
        sSpecialPatternThreshold = 1;
        sFightPhase = PHASE_DORMANT;
        sHandsAlive = HANDS_BOTH;
        mMeshCollider2.SetFile((KCL_File *)(gIwanteCollisionFile.filePtr), mClsnMat2, IWANTE_CLSN_SCALE,
                               mAngle.y, sIwanteClps4);
        mMeshCollider2.SetBeforeClsnCallback(&dBgW::UpdatePosWithTransform);
        mMeshCollider2.SetStoodOnCallback(&StoodOnCallback);
        mMeshCollider2.Enable(this);
        mTimer2 = IWANTE_INIT_RESOURCES_TIMER2_FRAMES;
        SetState(&sBodyDormantState);
    } else {
        mRestPos.x = mPos.x;
        mRestPos.y = mPos.y;
        mRestPos.z = mPos.z;
        mSpawnPos.x = mPos.x;
        mSpawnPos.y = mPos.y;
        mSpawnPos.z = mPos.z;
        if (mPartIdx == PART_HAND_1) {
            mMeshCollider2.SetFile((KCL_File *)(gIwanteMoveRCollisionFile.filePtr), mClsnMat2, IWANTE_CLSN_SCALE,
                                   mAngle.y, sIwanteClps2);
            mRestPos.x -= FX32_CONST(799);
        } else {
            mMeshCollider2.SetFile((KCL_File *)(gIwanteMoveLCollisionFile.filePtr), mClsnMat2, IWANTE_CLSN_SCALE,
                                   mAngle.y, sIwanteClps3);
            mRestPos.x += FX32_CONST(799);
        }
        mMeshCollider2.SetBeforeClsnCallback(&dBgW::UpdatePosWithTransform);
        mMeshCollider2.SetStoodOnCallback(&StoodOnCallback);
        mMeshCollider2.SetFilterByMoveDir();
        mRestPos.z -= FX32_CONST(50);
        mHitPoints = IWANTE_HAND_HIT_POINTS;
        sPattern8Hands = 0;
        SetState(&sHandRiseState);
    }
    return 1;
}

int daIwante_c::OnAimedAtWithEgg() {
    return FX32_CONST(40);
}

extern unsigned char sCompletionCount;

void daIwante_c::OnStoodOn(dActor_c *other) {
    if (sFightPhase != PHASE_DORMANT)
        return;
    if (other == 0)
        return;
    daPly_c *player = ClosestPlayer();
    if (player == 0)
        return;
    Vector3 playerPos = player->mPos;
    if (playerPos.z < -FX32_CONST(3193))
        sCompletionCount++;
}

#pragma long_calls on
void daIwante_c::StoodOnCallback(dBgW *collider, dActor_c *owner, dActor_c *other) {
    static_cast<daIwante_c *>(owner)->OnStoodOn(other);
}
#pragma long_calls off

daIwante_c *daIwante_c_classInit(void) {
    return new daIwante_c();
}

extern EyerokPMF sHandPattern4ExecutePmf;
extern EyerokPMF sHandWaitingExecutePmf;
extern EyerokPMF sBodyPatternRunningExecutePmf;
extern EyerokPMF sHandPattern9ExecutePmf;
extern EyerokPMF sHandRiseExecutePmf;
extern EyerokPMF sHandDefeatEnterPmf;
extern EyerokPMF sHandPattern8ExecutePmf;
extern EyerokPMF sHandPattern8EnterPmf;
extern EyerokPMF sBodyPattern8ExecutePmf;
extern EyerokPMF sHandPattern4EnterPmf;
extern EyerokPMF sBodyPatternRunningEnterPmf;
extern EyerokPMF sHandRiseEnterPmf;
extern EyerokPMF sBodyDormantExecutePmf;
extern EyerokPMF sBodyDormantEnterPmf;
extern EyerokPMF sBodyPattern6ExecutePmf;
extern EyerokPMF sHandPattern5EnterPmf;
extern EyerokPMF sBodyTalkExecutePmf;
extern EyerokPMF sBodyPattern7ExecutePmf;
extern EyerokPMF sHandDefeatExecutePmf;
extern EyerokPMF sHandWaitingEnterPmf;
extern EyerokPMF sBodyPattern7EnterPmf;
extern EyerokPMF sHandPattern5ExecutePmf;
extern EyerokPMF sHandPattern9EnterPmf;
extern EyerokPMF sBodyPattern9ExecutePmf;
extern EyerokPMF sBodyPattern9EnterPmf;
extern EyerokPMF sBodyDecisionEnterPmf;
extern EyerokPMF sBodyPattern8EnterPmf;
extern EyerokPMF sHandPattern7ExecutePmf;
extern EyerokPMF sBodyPattern6EnterPmf;
extern EyerokPMF sHandPattern7EnterPmf;
extern EyerokPMF sBodyPattern5ExecutePmf;
extern EyerokPMF sBodyDecisionExecutePmf;
extern EyerokPMF sHandPattern6EnterPmf;
extern EyerokPMF sBodyPattern4EnterPmf;
extern EyerokPMF sBodyPattern4ExecutePmf;
extern EyerokPMF sHandPattern6ExecutePmf;
extern EyerokPMF sBodyPattern5EnterPmf;
extern EyerokPMF sBodyTalkEnterPmf;

ModelFile gIwanteLhandModelFile(ASSET_IWANTE_LHAND_BMD);
ModelFile gIwanteRhandModelFile(ASSET_IWANTE_RHAND_BMD);
ModelFile gIwanteDummyModelFile(ASSET_IWANTE_DUMMY_BMD);
AnimFile gIwanteDamageLAnimationFile(ASSET_IWANTE_DAMAGE_L_BCA);
AnimFile gIwanteDamageRAnimationFile(ASSET_IWANTE_DAMAGE_R_BCA);
AnimFile gIwanteDeadLAnimationFile(ASSET_IWANTE_DEAD_L_BCA);
AnimFile gIwanteDeadRAnimationFile(ASSET_IWANTE_DEAD_R_BCA);
AnimFile gIwanteWaitEndLAnimationFile(ASSET_IWANTE_WAIT_END_L_BCA);
AnimFile gIwanteWaitEndRAnimationFile(ASSET_IWANTE_WAIT_END_R_BCA);
AnimFile gIwanteWaitLAnimationFile(ASSET_IWANTE_WAIT_L_BCA);
AnimFile gIwanteWaitRAnimationFile(ASSET_IWANTE_WAIT_R_BCA);
AnimFile gIwanteWakeUpLAnimationFile(ASSET_IWANTE_WAKE_UP_L_BCA);
AnimFile gIwanteWakeUpRAnimationFile(ASSET_IWANTE_WAKE_UP_R_BCA);
TexSeqFile gIwanteCloseLTextureSequenceFile(ASSET_IWANTE_CLOSE_L_BTP);
TexSeqFile gIwanteCloseRTextureSequenceFile(ASSET_IWANTE_CLOSE_R_BTP);
TexSeqFile gIwanteOpenLTextureSequenceFile(ASSET_IWANTE_OPEN_L_BTP);
TexSeqFile gIwanteOpenRTextureSequenceFile(ASSET_IWANTE_OPEN_R_BTP);
ClsnFile gIwanteCollisionFile(ASSET_IWANTE_KCL);
ClsnFile gIwanteMoveLCollisionFile(ASSET_IWANTE_MOVE_L_KCL);
ClsnFile gIwanteMoveRCollisionFile(ASSET_IWANTE_MOVE_R_KCL);
ClsnFile gIwanteWaitLCollisionFile(ASSET_IWANTE_WAIT_L_KCL);
ClsnFile gIwanteWaitRCollisionFile(ASSET_IWANTE_WAIT_R_KCL);

EyerokState sBodyDormantState = { sBodyDormantEnterPmf, sBodyDormantExecutePmf };
EyerokState sBodyTalkState = { sBodyTalkEnterPmf, sBodyTalkExecutePmf };
EyerokState sBodyDecisionState = { sBodyDecisionEnterPmf, sBodyDecisionExecutePmf };
EyerokState sBodyPattern4State = { sBodyPattern4EnterPmf, sBodyPattern4ExecutePmf };
EyerokState sBodyPattern5State = { sBodyPattern5EnterPmf, sBodyPattern5ExecutePmf };
EyerokState sBodyPattern6State = { sBodyPattern6EnterPmf, sBodyPattern6ExecutePmf };
EyerokState sBodyPattern7State = { sBodyPattern7EnterPmf, sBodyPattern7ExecutePmf };
EyerokState sBodyPattern8State = { sBodyPattern8EnterPmf, sBodyPattern8ExecutePmf };
EyerokState sBodyPattern9State = { sBodyPattern9EnterPmf, sBodyPattern9ExecutePmf };
EyerokState sBodyPatternRunningState = { sBodyPatternRunningEnterPmf, sBodyPatternRunningExecutePmf };
EyerokState sHandRiseState = { sHandRiseEnterPmf, sHandRiseExecutePmf };
EyerokState sHandWaitingState = { sHandWaitingEnterPmf, sHandWaitingExecutePmf };
EyerokState sHandPattern4State = { sHandPattern4EnterPmf, sHandPattern4ExecutePmf };
EyerokState sHandPattern5State = { sHandPattern5EnterPmf, sHandPattern5ExecutePmf };
EyerokState sHandPattern6State = { sHandPattern6EnterPmf, sHandPattern6ExecutePmf };
EyerokState sHandPattern7State = { sHandPattern7EnterPmf, sHandPattern7ExecutePmf };
EyerokState sHandPattern8State = { sHandPattern8EnterPmf, sHandPattern8ExecutePmf };
EyerokState sHandPattern9State = { sHandPattern9EnterPmf, sHandPattern9ExecutePmf };
EyerokState sHandDefeatState = { sHandDefeatEnterPmf, sHandDefeatExecutePmf };
