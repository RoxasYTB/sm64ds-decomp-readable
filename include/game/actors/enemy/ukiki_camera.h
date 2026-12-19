#ifndef DVIEW_C_H
#define DVIEW_C_H

#include "game/framework/process_base.h"
#include "engine/math/matrix_types.h"

struct dView_c : dBase_c {
    Matrix4x3 viewMat;

    dView_c();
    virtual ~dView_c() {}
    virtual s32 Render();
};

typedef char dView_c_size_must_be_0x80[sizeof(dView_c) == 0x80 ? 1 : -1];

#endif

#ifndef DCAMERA_C_H
#define DCAMERA_C_H
#include "game/camera/view_base.h"

struct dActor_c;
struct CamMode;
struct CamViewObj;
struct dBgCh;
struct CutsceneSpline;

struct dCamera_c : dView_c {
    struct State;

    Vector3 lookAt;
    Vector3 pos;

    Vector3 mTargetPos;
    Vector3 mLookAtOffset;

    Vector3 savedLookAt;
    Vector3 savedPos;

    Vector3 mPrevLookAt;
    Vector3 mPrevPos;

    Vector3 mWallPos;
    Vector3 mWallNormal;

    s32 mAspect;
    s32 mNear;
    s32 mFar;

    s32 mInvSinFov;
    s32 mInvCosFov;
    u8 mViewport[4];

    dActor_c *mTargetPlayer;

    dActor_c *mFramedActor;

    dActor_c *mFocusActor;

    Vector3 *mLookTarget;
    Vector3 mLookTargetPos;

    s32 mFocusDist;
    s32 mFocusBlend;

    s32 mShakeY;

    struct State *mState;

    struct CamMode *mMode;

    struct CamMode *mAreaMode;

    void *mViewObj;
    void *mFixedViewPos;

    CutsceneSpline *mLookAtPath;
    CutsceneSpline *mPosPath;

    u32 mFlags;

    s32 mTurnSound;

    u32 mWeather;
    u32 mWeather2;

    u32 mTurnButtons;

    s32 mFovBlend;

    s32 mPathProgress;

    s32 mScriptParam;

    s32 mRampSpeed;

    s16 mAngleZ;
    s16 mFovAngle;

    s16 mAngleY;
    s16 mAngleX;

    s16 mEasedAngleY;
    s16 mBaseAngleY;
    s16 mBaseAngleOffset;

    s16 mTargetAngleY;

    s16 mInputYawLag;

    s16 mRollShakePhase;

    s16 mRollShake;
    s16 mFovShake;

    s16 mFovShakeDecay;
    s16 mFovShakePhase;
    s16 mFovShakePhaseStep;

    u16 mStateTimer;
    s16 mPathIndex;

    s16 mOrbitTargetYaw;

    s16 mInputScale;

    s16 mBehindAngleY;
    u16 mRecentering;

    s16 mPitchOffset;
    s16 mYawOffset;

    u8 mTurningToTarget;

    u8 mPathNode;
    dCamera_c();
    virtual ~dCamera_c();

    virtual s32 InitResources();
    virtual s32 CleanupResources();
    virtual s32 Behavior();
    virtual s32 Render();
    virtual void OnPendingDestroy();

    int ChangeState(State *state);
    void GoBehindPlayer(u32 playerID);
    int IsUnderwater() const;
    void SaveCameraStateBeforeTalk();
    void LookAtExit(dActor_c &actor);
    void SetFlag_3();
    void SetLookAt(const Vector3 &lookAt_);
    void SetPos(const Vector3 &pos_);

    void SetDefaultState(int);
    void SetCameraZoomState(int);
    void SetTalkState(u8);
    void SetWaterSurfaceState(unsigned char);
    void SetUnderwaterState(unsigned char);
    void SetFlyState(unsigned char);
    void SetCarriedState(unsigned char);
    void SetSpinState(unsigned char);
    void SetFloatState(unsigned char);
    void SetClimbLowState(int);
    void SetClimbState(unsigned char);
    void SetHeadstandState(int);
    void SetSlideState(unsigned char);
    void SetNoControlState(unsigned char);
    void SetEnterCannonState(unsigned char);
    void SetInsideCannonState(unsigned char);
    void SetLookTargetState(unsigned char, Vector3 *);
    void SetFocusPlayerState(unsigned char);
    void SetGrabBowserTailState(unsigned char);

    void PrepareBgCh(dBgCh &);
    void ClampPosAboveTarget();
    void UpdateTargetPos();
    int KeepPosOutOfWalls();
    int ApproachDist(int);
    int ApproachLookAtAndAngles(Vector3 *, int, int);
    void UpdateAngles();
    int IsTargetNearStarMarker();
    unsigned int ScaleHeightByFov(int);
    unsigned int ScaleDistByFov(int);
    int TalkState_Main();
    int TalkState_Init();
    int CameraZoomState_Init();
    int WaterSurfaceState_Init();
    s32 UpdateDefaultCamera();
    int DefaultState_Init();
    void CalcPauseView(Vector3 *, Vector3 *, short *);
    void UpdateParallelTrackingCamera(CamViewObj *, int);
    void UpdateSpiralStairsCamera(CamViewObj *, int);
    void UpdateFixedCamera(CamViewObj *, int);
    void UpdateRadialCamera(CamViewObj *, int);
    void Mode8DirectionsCamera(CamViewObj *);
    int UpdateFollowLookAt(Vector3 *, int, char *, int);
    int ChooseModeForAreaType(int, void *, Vector3 *, void **, int *);
    int ChooseAreaMode(Vector3 *, int *, int *, int *);
    void ApplyRiseSlopeFlags(s32 *, s32 *);
    int UpdateState();
    int EnterState();
    void SetMode(int);
    void RestoreCameraStateAfterTalk();
    void PlaceBehindTargetPlayer();
    void ResetCamera();
    void SetRiseSlopeFlag(unsigned char, int);
    void ZoomIn(unsigned char);
    int ZoomOut(unsigned int);
    void SnapToPlayer();
    void StartDanceCutscene(unsigned int, int);
    void Warp(const Vector3 *);
    void StartRollShake();
    void ShakeFromPoint(const Vector3 *, int);
    void SetFovAngle(short);
    void SetFovShake(int, int, int);
};

typedef char Camera_size_must_be_0x1a8[sizeof(struct dCamera_c) == 0x1a8 ? 1 : -1];

#endif
