#ifndef DENTOBJ_C_H
#define DENTOBJ_C_H
#include "base_types.h"

#define ENT_OBJ_PLAYER_SELECT 0
#define ENT_OBJ_RESULTS       1
#define ENT_OBJ_COURSE_SELECT 2

#ifdef __cplusplus

#include "game/framework/process_base.h"
#include "engine/particle/particle_effects.h"
#include "engine/model/model_simple.h"
#include "engine/model/model_animated.h"
#include "engine/model/model_blended.h"
#include "engine/model/model_texture_pattern.h"
#include "engine/model/model_shadow.h"
#include "game/scene/versus_entry_mesh.h"

struct UnknownVsPlayer {
    enum MovementState {
        MOVE_IDLE = 0,
        MOVE_TO_SLOT,
        MOVE_WAIT_FOR_EXIT,
        MOVE_TURN_TO_EXIT,
        MOVE_AT_EXIT,
        MOVE_RUN_OFF_STAGE,
        MOVE_FINISHED,
        MOVE_CHOOSE_POSE,
        MOVE_WAIT_FOR_POSE_SOUND,
        MOVE_POSE_PARTICLES
    };

    enum AnimationState {
        ANIM_NONE = 0,
        ANIM_WALK_SOUNDS,
        ANIM_WAIT_FOR_NEXT,
        ANIM_WAIT_FOR_IDLE,
        ANIM_SLOW_GAIT,
        ANIM_FAST_GAIT
    };

    dExtBlendAnmModel_c mModel;
    dExtAnmModel_c mAnimation;
    dExtAnmTexPat_c mTextureSequence;
    dExtShadowModel_c mShadow;
    s32 mMoveState;
    s32 mAnimState;
    Vector3 mPosition;
    Vector3 mTargetPos;
    Vector3 mExitPos;
    s32 mSpeed;
    s32 mMaxSpeed;
    s32 mVertSpeed;
    s32 mMaterialColor;               
    u32 mParticleHandle;
    s16 mAngleY;
    u8 mPlayerNo;
    u8 mInAir;
    u8 mFellOff;
    u8 mFellOffThisFrame;
    u8 mWaitTimer;
    u8 pad_157;

    UnknownVsPlayer();
    ~UnknownVsPlayer();

    void MoveToSlot();
    void MoveWaitForExit();
    void MoveTurnToExit();
    void MoveRunOffStage();
    void MoveChoosePose();
    void MoveWaitForPoseSound();
    void MovePoseParticles();
    void AnimWalkSounds();
    void AnimWaitForNext();
    void AnimWaitForIdle();
    void AnimSlowGait();
    void AnimFastGait();
    void MoveNone();
    void AnimNone();

    void GoToExit(int exitX);
    int PlaySelectAnim();
    void WalkToSlot(int targetX);
    int IsIdle();
    int StartIdle();

    int UpdateCamera(Vector3 *at, Vector3 *pos);
    void StartRunOffStage();
    int IsAtExit();
    void RestoreBoneTranslations();
    void Render();

    void Behavior();
    int Init(unsigned char kind, unsigned char playerNo, int x);
};

typedef char UnknownVsPlayer_size_must_be_0x158[sizeof(UnknownVsPlayer) == 0x158 ? 1 : -1];

struct dEntObj_c : dBase_c {
    enum SceneState { STATE_IDLE = 0, STATE_WAIT_FOR_EXIT, STATE_RUN_OFF_STAGE };

    dPa_c mParticle;
    dExtSimpleModel_c mModel;
    dExtAnmModel_c mAnmModel;
    UnknownVsPlayer mPlayers[4];
    EntryMesh mMesh;
    Vector3 mCamPos;
    Vector3 mCamTarget;
    u8 mAnimActive;
    u8 mState;
    u8 mFocusedPlayer;
    u8 mPlayerCount;
    u8 mSuspended;

    virtual ~dEntObj_c();
    virtual int InitResources();
    virtual int CleanupResources();
    virtual int Behavior();
    virtual int Render();

    void SendPlayersToExits();
    void StopSelectAnim();

    int PlaySelectAnimWhenIdle(int playerNo);
    void WalkPlayersToSlots();
    void SetMarkerPosition(int playerNo);
    int GetExitX(int playerNo);
    int GetStandingX(int playerNo);
    void SetCamera();
};

typedef char dEntObj_c_size_must_be_0xf48[sizeof(dEntObj_c) == 0xf48 ? 1 : -1];

#endif

#endif
