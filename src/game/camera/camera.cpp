#include "game/cutscene/cutscene_script.h"
#include "game/camera/camera.h"
#include "game/cutscene/cutscene_camera_path.h"
#include "game/player/player_actor.h"
#include "engine/collision/terrain_query_ray.h"
#include "engine/collision/terrain_query_ground.h"
#include "engine/heap/memory_api.h"
#include "game/game_decls.h"
#include "engine/link/wireless_session.h"
#include "engine/particle/particle_decls.h"
#include "engine/collision/view_culling.h"
#include "msl/msl_core.h"
#include "engine/math/approach_helpers.h"
#include "game/player/player_controls.h"
#include "engine/input/controller_state.h"
#include "engine/path/path_cursor.h"
#include "engine/particle/particle_engine.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_vector.h"
#include "nitro/fx/fx_trigonometry.h"
#include "audio/sound_player.h"
#include "engine/render/sprite_oam.h"
#include "nitro/gx/gx_2d.h"
#include "nitro/gx/gx_3d_util.h"
#include "nitro/gx/gx_3d_immediate_commands.h"
#include "nitro/fx/fx_coprocessor.h"
#include "audio/sound_ids.h"
#include "game/stage/area_ids.h"

#define CAM_NUM_SCRIPT_OPS      39
#define CAM_SCRIPT_OP_BYTE      6
#define CAM_GRAND_STAR_FOLLOW_RATE 0x28

#define CAMMODE_FLAG_STAR_ZOOM  0x2
#define CAMMODE_FLAG_WALL_CHECK 0x8
#define CAMMODE_FLAG_KEEP_YAW   0x100
#define CAMMODE_FLAG_KEEP_HEIGHT 0x80
#define CAM_STAR_ZOOM_SCALE     0x14cc
#define CAM_PITCH_LIMIT         DEG(89.296875)
#define CAM_DIST_MIN_STEP       0x100
#define CAM_STICK_TURN_SCALE    0x200
#define CAM_STICK_STEP_MODE2    0x240
#define CAM_FX_ROUND            0x800
#define CAM_NUM_STAR_MARKERS    12
#define CAM_STAR_MARKER_RANGE_SQ 0x40000000LL
#define CAM_SPLINE_WINDOW       4
#define CAM_INPUT_SCALE_SLOW    0xa0

#define CAM_FOV_BLEND_RATE      0x88
#define CAM_ROLL_SHAKE_DECAY    0x10
#define CAM_VIEW_SCALE_SHIFT    3
#define CAM_VIEW_SCALE_ROUND    4
#define CAM_RETICLE_BLEND_BACK  (GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_BG2 | GX_WND_PLANEMASK_BG3 | GX_BLEND_PLANEMASK_BD)
#define CAM_RETICLE_EV_OBJ      0xc
#define CAM_RETICLE_EV_BACK     6
#define CAM_FOV_SHAKE_AMPLITUDE 0x360
#define CAM_SCALE_W_BOSS        0x10
#define CAM_VIEW_PARAM_NONE     0xff
#define CAM_HEIGHT_NONE         0x80000000
#define CAM_CEIL_NONE           0x7fffffff
#define CAMMODE_FLAG_KEEP_CHOSEN 0x4
#define CAMMODE_FLAG_USE_AREA   0x10
#define CAMMODE_FLAG_NO_FRAMING 0x20
#define CAMMODE_FLAG_FIXED_RATE 0x40
#define CAM_FLAG_FIXED_LIMIT_BITS 0xc00

#define CAM_MODE_UNDERWATER     0x00
#define CAM_MODE_WATER_SURFACE  0x01
#define CAM_MODE_CARRIED        0x02
#define CAM_MODE_SPIN           0x03
#define CAM_MODE_FLOAT          0x04
#define CAM_MODE_CLIMB_LOW      0x05
#define CAM_MODE_FLY            0x06
#define CAM_MODE_CLIMB          0x07
#define CAM_MODE_HEADSTAND      0x08
#define CAM_MODE_START          0x09
#define CAM_MODE_BEHIND_PLAYER  0x0a
#define CAM_MODE_SLIDE          0x10
#define CAM_MODE_NO_CONTROL     0x13
#define CAM_MODE_NO_CONTROL_END 0x14
#define CAM_MODE_ENTER_CANNON   0x17
#define CAM_MODE_INSIDE_CANNON  0x18
#define CAM_MODE_LOOK_AT_EXIT   0x1d
#define CAM_MODE_FOCUS_PLAYER   0x1f

#define VIEW_TYPE_RADIAL            0
#define VIEW_TYPE_RADIAL_FAR        1
#define VIEW_TYPE_8_DIRECTIONS      2
#define VIEW_TYPE_FRAME_POINT       3
#define VIEW_TYPE_FIXED             4
#define VIEW_TYPE_SPIRAL_STAIRS     5
#define VIEW_TYPE_PARALLEL_TRACKING 6
#define VIEW_TYPE_FIXED_POS         7
#define VIEW_ID_NONE       0x3f
#define CAM_BYTE_MASK      0xff
#define CAM_SCREEN_MAX_X   0xff
#define CAM_SCREEN_MAX_Y   0xbf
#define CAM_SCREEN_CENTER_X 0x80
#define CAM_SCREEN_CENTER_Y 0x60
#define CAM_TURN_ARROW_LEFT_X  0x14
#define CAM_TURN_ARROW_RIGHT_X 0xec
#define CAM_WALL_MAX_NORMAL_Y FX32_CONST(0.7071)
#define ENTRANCE_VIEW_NONE 0xf

#define CAM_AREA_FRAME        7
#define CAM_AREA_DEFAULT      8
#define CAM_AREA_8_DIRECTIONS 9

#define WEATHER_PTCL_SNOW       0x112
#define WEATHER_PTCL_RAIN       0xbc
#define WEATHER_PTCL_EX_WARIO_A 0x86
#define WEATHER_PTCL_EX_WARIO_B 0x87

#define DEMO_ACTOR_CAMERA_TARGET 0x13
#define CAM_ACTOR_ID_PLAYER      0xbf

extern dCamera_c::State sCameraDefaultState;
extern dCamera_c::State sCameraWaterSurfaceState;
extern dCamera_c::State sCameraUnderwaterState;
extern dCamera_c::State sCameraFlyState;
extern dCamera_c::State sCameraCarriedState;
extern dCamera_c::State sCameraSpinState;
extern dCamera_c::State sCameraFloatState;
extern dCamera_c::State sCameraClimbState;
extern dCamera_c::State sCameraSlideState;
extern dCamera_c::State sCameraCameraZoomState;
extern dCamera_c::State sCameraNoControlState;
extern dCamera_c::State sCameraEnterCannonState;
extern dCamera_c::State sCameraInsideCannonState;
extern dCamera_c::State sCameraLookTargetState;
extern dCamera_c::State sCameraBehindPlayerState;
extern dCamera_c::State sCameraLookAtExitState;
extern dCamera_c::State sCameraTalkState;
extern dCamera_c::State sCameraFocusPlayerState;
extern dCamera_c::State sCameraGrabBowserTailState;
extern Matrix4x3 gInvViewMtx;
extern unsigned int gNextActorUpdateMask;

extern void *sCameraUpVector;
extern void *sCameraUpVectorOverhead;
extern Vector3 sSnapPosOffset;
extern Vector3 sPlaceBehindPosOffset;
extern Vector3 sLookAtOffset;
struct CamMode;
extern struct CamMode sCameraModeWaterSurface;
extern struct CamMode sCameraModeClimbLow;
extern struct CamMode sCameraModeFloat;
extern struct CamMode sCameraModeDefault;
extern int sCameraModeForArea6;
extern int sCameraModeForAreaA;
extern int sCameraModeForAreaB;
extern int sCameraModeFrameTarget;
extern int sCameraModeForArea2;
extern struct CamMode sCameraModeHold;
extern struct CamMode sCameraModeRadial;
extern struct CamMode sCameraModeRadialFar;
extern struct CamMode sCameraModeSpiralStairs;
extern struct CamMode sCameraMode8Directions;
extern struct CamMode sCameraModeFixed;
extern struct CamMode sCameraModeParallelTracking;
extern u8 sCameraModeInsideCannon;
extern s8 gNextSublevel;
extern s32 gDebugSettings[];
extern u8 gNumViewObjs;
extern u8 gLevelClearScreenActive;
extern u8 gLocalPlayerId;
extern u8 gVsExitScreenActive;
extern u8 gGamePaused;
extern s8 gCurrentSublevel;
extern s32 gWaterHeight;
extern daPly_c *gPlayers[];
extern dClipper gClipper;
extern s32 gRunningKuppaScript;
extern Matrix4x3 gScratchMtx;
extern struct OamAttr sCannonReticleSprite;
extern OamAttr *gCameraTurnArrows[2];

extern "C" {
extern int Camera_EaseOutToward(void *cam, Vector3 *out, const Vector3 *target);
extern s32 ApproachAsymptoticMinStep(s32 *p, s32 tgt, s32 rate, s32 lim, s32 step);
}

extern int StartWithFarCamera();
extern "C" {
extern dCamera_c *dCamera_c_classInit();
}

extern struct ViewObj *GetViewObj(int idx);

extern "C" s16 Vec3_HorzAngle(const Vector3 *v0, const Vector3 *v1);
extern s16 Vec3_VertAngle(const Vector3 *v1, const Vector3 *v0);
extern "C" int Vec3_HorzDist(const Vector3 *a, const Vector3 *b);
extern "C" int Vec3_HorzLen(const Vector3 *v);
extern "C" {
int AngleDiff(int, int);
void ApproachAsymptotic(int *, int, int, int);
void Vec3_Cross(Vector3 *, Vector3 *, Vector3 *);
extern void Vec3_Add(VecFx32 *out, const VecFx32 *a, const VecFx32 *b);
extern void Vec3_Sub(Vector3 *out, const Vector3 *a, const Vector3 *b);
extern void Vec3_MulScalar(Vector3 *out, const Vector3 *in, int scale);
extern void Vec3_MulScalarInPlace(void *v, int s);
extern int *Vec3_LslInPlace(Vector3 *v, int sh);
extern int *Vec3_AsrInPlace(Vector3 *, int);
extern void Vec3_RotateYAndTranslate(Vector3 *out, const Vector3 *in, short angle,
                                     const Vector3 *src);
extern void MTX_MultVec43(void *dst, const Matrix4x3 *src, void *out);
}

extern "C" s32 Vec3_Dist(const VecFx32 *a, const VecFx32 *b);
extern "C" {
extern void Matrix4x3_FromRotationZ(void *m, int angle);
extern void MTX_Concat43(const Matrix4x3 *a, const Matrix4x3 *b, Matrix4x3 *out);
extern void MTX_Identity43_(Matrix4x3 *matrix);
}

typedef struct Entry3 {
    int a, b, c;
} Entry3;
extern Entry3 sFixedCameraLimits[];

#define CAM_DIST_UNLIMITED 0x07ffffff
#define CAM_DIST_NONE ((s32)0xf8000000)

typedef struct CamMode {
    s32 nearDist;
    s32 farDist;

    s32 minRiseSlope;
    s32 maxRiseSlope;

    s32 lookAtHeight;

    s32 lookAtDist;

    s32 followRise;
    s32 minDist;

    s32 posDist;
    s16 fovAngle;

    u16 flags;
} CamMode;
CamMode sCameraModes[32] = {
    {0x00000000, CAM_DIST_UNLIMITED, 0xfffff0f7, 0x00000f09, 0x00060000, 0x00000000, CAM_DIST_UNLIMITED, 0x000dfe60,
     0x00131d00, 0x105b, 0x00a2},
    {0x00000000, CAM_DIST_UNLIMITED, 0x00000fc2, 0x00000400, 0x00094780, 0x0001b4e0, CAM_DIST_UNLIMITED, 0x000dfe60,
     0x00131d00, 0x105b, 0x00a2},
    {0x00000000, 0x000aec00, 0x00000f21, 0x00000f21, 0x00024780, 0x0001b4e0, CAM_DIST_UNLIMITED, 0x00130000,
     0x00150000, 0x105b, 0x00a6},
    {CAM_DIST_NONE, 0x000aec00, 0x0000083e, 0x0000083e, 0x00002000, 0x00000000, 0x00000000, 0x00130000,
     0x00150000, 0x105b, 0x0006},
    {CAM_DIST_NONE, 0x000aec00, 0xfffffc21, 0x00000a49, 0x00002000, 0x00000000, CAM_DIST_UNLIMITED, 0x00150000,
     0x00170000, 0x105b, 0x008e},
    {CAM_DIST_UNLIMITED, 0x000aec00, 0xfffff5b7, 0x00000000, 0x00000000, 0xfffa8a00, CAM_DIST_UNLIMITED, 0x00130000,
     0x001c0000, 0x105b, 0x01e2},
    {0x00000000, CAM_DIST_UNLIMITED, 0x00000000, 0x00000800, 0x00024780, 0x0001b4e0, CAM_DIST_UNLIMITED, 0x00000000,
     0x00131d00, 0x11c7, 0x00a6},
    {CAM_DIST_UNLIMITED, 0x000aec00, 0x00000000, 0x00000000, 0x00000000, 0xfffa8a00, CAM_DIST_UNLIMITED, 0x00130000,
     0x00160000, 0x105b, 0x0162},
    {CAM_DIST_UNLIMITED, 0x000aec00, 0x00000000, 0x00000000, 0x00094780, 0x00057600, CAM_DIST_UNLIMITED, 0x00130000,
     0x00160000, 0x105b, 0x0162},
    {0x00000000, CAM_DIST_UNLIMITED, 0xfffff800, 0x00000800, 0x00094780, 0x0001b4e0, 0x00000000, 0x000dfe60,
     0xffece300, 0x105b, 0x0021},
    {0x00000000, 0x000aec00, 0xfffff800, 0x00000800, 0x00094780, 0x0001b4e0, 0x00000000, 0x000dfe60,
     0x00131d00, 0x105b, 0x001a},
    {CAM_DIST_NONE, 0x000aec00, 0xfffff800, 0x00000800, 0x00094780, 0x0001b4e0, 0x00000000, 0x000dfe60,
     0x00131d00, 0x105b, 0x001a},
    {0x00000000, CAM_DIST_UNLIMITED, 0x00000354, 0x00000800, 0x00094780, 0x0005b4e0, 0x00000000, 0x0013fe60,
     0x00161d00, 0x105b, 0x001a},
    {0x00000000, CAM_DIST_UNLIMITED, 0x00000600, 0x00000700, 0x00094780, 0x00070000, 0x00000000, 0x0016fe5f,
     0x0019ff62, 0x105b, 0x0012},
    {CAM_DIST_UNLIMITED, 0x000aec00, 0x00000354, 0x00000800, 0x00094780, 0x0003b4e0, 0x00000000, 0x000ffe60,
     0x00151d00, 0x105b, 0x011a},
    {CAM_DIST_UNLIMITED, 0x00050000, 0xfffffcf2, 0x0000030e, 0x00050000, 0x00002000, 0x00000000, 0x00070000,
     0x00080000, 0x105b, 0x0112},
    {0x00000000, CAM_DIST_UNLIMITED, 0xfffff800, 0x00000800, 0x00094780, 0x0001b4e0, 0x00000000, 0x000afe60,
     0x00101d00, 0x127d, 0x0012},
    {CAM_DIST_NONE, 0x000aec00, 0x00000800, 0x00000800, 0x00000000, 0x00000000, 0x00000000, 0x000dfe60,
     0x00131d00, 0x105b, 0x0012},
    {0x00000000, 0x00000000, 0xfffff800, 0x00000800, 0x00094780, 0x0001b4e0, 0x00000000, 0x000dfe60,
     0x00131d00, 0x105b, 0x0021},
    {CAM_DIST_NONE, CAM_DIST_NONE, 0x000002c7, 0x000002c7, 0x000b4780, 0x00000000, 0x00000000, CAM_DIST_NONE,
     0x00100000, 0x105b, 0x0061},
    {CAM_DIST_NONE, CAM_DIST_NONE, 0x000002c7, 0x000002c7, 0x000b4780, 0x00000000, 0x00000000, CAM_DIST_NONE,
     0x000c0000, 0x105b, 0x0061},
    {0x00000000, 0x000aec00, 0x00000a49, 0x00000a49, 0x00094780, 0x0001b4e0, 0x00000000, 0x00160000,
     0x00180000, 0x105b, 0x001a},
    {0x00000000, CAM_DIST_UNLIMITED, 0x00000400, 0x00000400, 0x00094780, 0x00090000, 0x00000000, 0x00160000,
     0x00180000, 0x105b, 0x0012},
    {CAM_DIST_NONE, CAM_DIST_NONE, 0x00000000, 0x00000000, 0x000a0000, 0x00000000, CAM_DIST_UNLIMITED, 0x00100000,
     0x00120000, 0x105b, 0x0061},
    {0x00000000, 0x00000000, 0xfffff800, 0x00000800, 0x00094780, 0x0001b4e0, 0x00000000, 0x000dfe60,
     0x00131d00, 0x105b, 0x0061},
    {CAM_DIST_NONE, 0x000aec00, 0x00000800, 0x00000800, 0x00094780, 0x0001b4e0, CAM_DIST_UNLIMITED, 0x000dfe60,
     0x00131d00, 0x105b, 0x0061},
    {CAM_DIST_NONE, 0x000aec00, 0xfffff800, 0x00000800, 0x00080000, 0x00030000, 0x00000000, 0x000dfe60,
     0x00131d00, 0x105b, 0x0011},
    {CAM_DIST_NONE, 0x000aec00, 0xfffff800, 0x00000800, 0x00080000, 0x00000000, 0x00000000, 0x000dfe60,
     0x00131d00, 0x105b, 0x0011},
    {CAM_DIST_NONE, 0x000aec00, 0xfffff800, 0x00000800, 0x00080000, 0x00000000, 0x00000000, 0x000dfe60,
     0x00131d00, 0x105b, 0x0011},
    {CAM_DIST_NONE, 0x000aec00, 0x00000800, 0x00000800, 0x00094780, 0x0001b4e0, 0x00000000, 0x000dfe60,
     0x00131d00, 0x105b, 0x0021},
    {CAM_DIST_NONE, 0x000aec00, 0x00000000, 0x00000100, 0x00078000, 0x00000000, 0x00000000, 0x00080000,
     0x000c0000, 0x105b, 0x0021},
    {CAM_DIST_NONE, CAM_DIST_NONE, 0x000002c7, 0x000002c7, 0x0007d000, 0x00000000, 0x00000000, CAM_DIST_NONE,
     0x00100000, 0x105b, 0x0061},
};

typedef struct CamViewObj {
    u8 type;
    u8 p1;
    s16 x, y, z;
    u8 pad_8[2];
    s16 angleY;
} CamViewObj;

struct CamPmfHost;
typedef int (CamPmfHost::*CamPmf)();
struct CamState {
    CamPmf enter;
    CamPmf exec;
};
struct CamPmfHost {
    char pad138[0x138];
    CamPmf *pp;
    char pad13c[0x154 - 0x13c];
    unsigned int flags;
};

struct dCamera_c::State {
    CamPmf enter;
    CamPmf exec;
};

enum Bool { FALSE, TRUE };
enum {
    CAM_FAR_SCALE = 0x1800,
    CAM_PROBE_RISE = 0x100000,
    CAM_TARGET_HEAD = 0x82500,
    CAM_MIN_ABOVE_TARGET = 0x25bc8,
    CAM_FRAMING_DIST = 0xdfe60,
    CAM_LOOK_PITCH_MAX = 0x1c00,
    CAM_NO_STEP_LIMIT = 0x7fffffff
};

enum {
    CAM_BUTTON_TURN_RIGHT = 0x100,
    CAM_BUTTON_TURN_LEFT = 0x200,
    CAM_BUTTON_TURN = CAM_BUTTON_TURN_LEFT | CAM_BUTTON_TURN_RIGHT,
    CAM_BUTTON_BEHIND = 0x4000
};

enum {
    CAM_FLAG_UNDERWATER = 0x1,
    CAM_FLAG_ZOOMED_OUT = 0x2,
    CAM_FLAG_SNAP_POS = 0x4,
    CAM_FLAG_SCRIPT_HOLD = 0x8,
    CAM_FLAG_STATE_LOCKED = 0x10,
    CAM_FLAG_TURN_LEFT = 0x20,
    CAM_FLAG_TURN_RIGHT = 0x40,
    CAM_FLAG_TURNING = CAM_FLAG_TURN_LEFT | CAM_FLAG_TURN_RIGHT,
    CAM_FLAG_KEEP_AREA = 0x400,
    CAM_FLAG_HOLD_MODE = 0x100,
    CAM_FLAG_WALL_STEEP = 0x200,
    CAM_FLAG_USER_TURN = 0x1000,
    CAM_FLAG_FOV_BLEND = 0x2000,
    CAM_FLAG_TALK_SAVED = 0x4000,
    CAM_FLAG_TALK_RESTORE = 0x8000,
    CAM_FLAG_SLOPE_LOW = 0x10000,
    CAM_FLAG_SLOPE_HIGH = 0x20000,
    CAM_FLAG_WALL_HIT = 0x40000,
    CAM_FLAG_WALL_REVERSE = 0x80000,
    CAM_FLAG_PER_FRAME = CAM_FLAG_SNAP_POS | CAM_FLAG_WALL_STEEP | CAM_FLAG_SLOPE_LOW |
                         CAM_FLAG_SLOPE_HIGH | CAM_FLAG_WALL_HIT
};

dCamera_c *dCamera_c_classInit() {
    return new dCamera_c;
}

int dCamera_c::InitResources()
{
    u32 i;
    for (i = 0; i < gNumViewObjs; i = (u8)(i + 1)) {
        CamViewObj *v = (CamViewObj *)GetViewObj(i);
        if (v->type == VIEW_TYPE_FIXED_POS) {
            s32 *p;
            s16 x, y, z;
            this->mFixedViewPos = ::operator new(sizeof(Vector3));
            x = v->x; z = v->z; y = v->y;
            p = (s32 *)this->mFixedViewPos;
            p[0] = x << 0xc;
            p[1] = y << 0xc;
            p[2] = z << 0xc;
        }
    }
    this->mFovBlend = 0;
    this->mTargetPlayer = gPlayers[gLocalPlayerId];
    ChangeArea(this->mTargetPlayer->mAreaId);
    this->mFramedActor = 0;
    this->mFocusActor = 0;
    ChangeState(&sCameraDefaultState);
    ResetCamera();
    if (StartWithFarCamera() != 0)
        ZoomOut(gLocalPlayerId);
    return this->Render();
}

static inline int IsKuppaScriptRunning() {
    return gRunningKuppaScript != 0;
}

static inline int IsPlayer(dActor_c *actor) {
    return actor->actorID == CAM_ACTOR_ID_PLAYER;
}

static inline int IsSnowWeatherLevel() {
    return gCurrentSublevel == SUBLEVEL_SNOW_MT || gCurrentSublevel == SUBLEVEL_SNOW_LAND;
}

static inline int IsRainWeatherLevel() {
    return gCurrentSublevel == SUBLEVEL_KAIZOKU_IRIE || gCurrentSublevel == SUBLEVEL_WATER_LAND || gCurrentSublevel == SUBLEVEL_WATER_CITY ||
           gCurrentSublevel == SUBLEVEL_SUISOU;
}

int dCamera_c::Behavior()
{
    Vector3 weatherPos;
    s32 flags;
    s32 weather;

    mPrevLookAt = lookAt;
    mPrevPos = pos;
    mFlags &= ~CAM_FLAG_USER_TURN;
    if (mAreaMode != &sCameraMode8Directions) {
        mFlags &= ~CAM_FLAG_TURNING;
    }
    flags = mFlags;
    if ((flags & CAM_FLAG_SCRIPT_HOLD) || IsKuppaScriptRunning()) {
        if (flags & (CAM_FLAG_TALK_SAVED | CAM_FLAG_TALK_RESTORE)) {
            mFlags &= ~(CAM_FLAG_TALK_SAVED | CAM_FLAG_TALK_RESTORE);
            ChangeState(&sCameraDefaultState);
        }
        mAngleY = Vec3_HorzAngle(&lookAt, &pos);
        mAngleX = Vec3_VertAngle(&lookAt, &pos);
        UpdateTargetPos();
    }

    if ((u8)(gVsExitScreenActive | (gGamePaused | gLevelClearScreenActive)) == 0 &&
        !(gNextActorUpdateMask & ACTOR_UPDATE_MASK_STAGE_ENDING)) {
        if (!IsKuppaScriptRunning()) {
            if (mFlags & CAM_FLAG_FOV_BLEND)
                ApproachAsymptotic(&mFovBlend, FX32_CONST(1), CAM_FOV_BLEND_RATE, CAM_NO_STEP_LIMIT);
            else
                ApproachAsymptotic(&mFovBlend, 0, CAM_FOV_BLEND_RATE, CAM_NO_STEP_LIMIT);
            UpdateState();
            if (mShakeY != 0) {
                ApproachLinear(mShakeY, 0, FX32_CONST(1));
                mShakeY = -mShakeY;
            }
            if (mRollShake != 0) {
                if (ApproachLinear2(mRollShake, 0, CAM_ROLL_SHAKE_DECAY) != 0) {
                    mRollShakePhase = 0;
                } else {
                    mRollShakePhase += DEG(67.5);
                }
            }
        }
        if (mFovShake != 0) {
            mFovShakePhase += mFovShakePhaseStep;
            ApproachLinear2(mFovShake, 0, mFovShakeDecay);
        }
        if (IsSnowWeatherLevel())
            weather = WEATHER_PTCL_SNOW;
        else if (IsRainWeatherLevel())
            weather = WEATHER_PTCL_RAIN;
        else if (gCurrentSublevel == SUBLEVEL_EX_WARIO)
            weather = WEATHER_PTCL_EX_WARIO_A;
        else
            weather = -1;
        if (weather >= 0) {
            MTX_MultVec43(&CAM_SPACE_CAM_POS_ASR_3, &gInvViewMtx, &weatherPos);
            Vec3_LslInPlace(&weatherPos, CAM_VIEW_SCALE_SHIFT);
            int flag;
            if (weather != WEATHER_PTCL_RAIN)
                flag = 1;
            else
                flag = IsUnderwater();
            mWeather = Particle::System::NewWeather(mWeather, weather, weatherPos.x, weatherPos.y,
                                                    weatherPos.z, 0, flag);
            if (weather == WEATHER_PTCL_EX_WARIO_A) {
                mWeather2 = Particle::System::NewWeather(mWeather2, WEATHER_PTCL_EX_WARIO_B, weatherPos.x,
                                                         weatherPos.y, weatherPos.z, 0, 1);
            }
        }
    }

    {
        if (IsPlayer(mTargetPlayer)) {
            daPly_c *player = (daPly_c *)mTargetPlayer;
            s32 waterLine = gWaterHeight - FX_SinIdx((u16)mAngleX >> 4) * 0x10;
            if (!(mFlags & CAM_FLAG_UNDERWATER)) {
                if (player->mIsUnderwater != 0 || player->mIsInShallowWater != 0) {
                    if (pos.y <= waterLine) {
                        mFlags |= CAM_FLAG_UNDERWATER;
                    }
                }
            } else if (pos.y > waterLine) {
                mFlags &= ~CAM_FLAG_UNDERWATER;
            }
        }
    }
    mFlags &= ~CAM_FLAG_PER_FRAME;
    if (mFocusActor != 0) {
        mFocusActor = 0;
        mFlags |= CAM_FLAG_SNAP_POS;
    }
    mFramedActor = 0;
    Link_SetLocalInputYaw((short)(mAngleY + mInputYawLag));
    ApproachLinear2(mInputYawLag, 0, DEG(5.625));
    return 1;
}

static inline void SetVec(Vector3 &v, s32 x, s32 y, s32 z) {
    v.x = x;
    v.y = y;
    v.z = z;
}

static inline void ToCameraUnits(Vector3 &v) {
    SetVec(v, (v.x + CAM_VIEW_SCALE_ROUND) >> CAM_VIEW_SCALE_SHIFT, (v.y + CAM_VIEW_SCALE_ROUND) >> CAM_VIEW_SCALE_SHIFT, (v.z + CAM_VIEW_SCALE_ROUND) >> CAM_VIEW_SCALE_SHIFT);
}

int dCamera_c::Render()
{
    Vector3 target;
    Vector3 eye;
    s16 fov;
    s16 roll;

    target = lookAt;
    eye = pos;
    fov = mFovAngle;
    roll = mAngleZ;

    if (Vec3_Dist(&target, &mPrevLookAt) < FX32_CONST(1.0) && Vec3_Dist(&eye, &mPrevPos) < FX32_CONST(1.0)) {
        target = mPrevLookAt;
        eye = mPrevPos;
    }

    if (!IsKuppaScriptRunning()) {
        s32 flags = mFlags;
        if (!(flags & CAM_FLAG_SCRIPT_HOLD)) {
            if ((u8 *)mMode == &sCameraModeInsideCannon) {
                OAM::Render(0, &sCannonReticleSprite, CAM_SCREEN_CENTER_X, CAM_SCREEN_CENTER_Y, -1, -1, FX32_ONE, FX32_ONE, 0, -1);
                G2_SetBlendAlpha(GX_WND_PLANEMASK_OBJ, CAM_RETICLE_BLEND_BACK, CAM_RETICLE_EV_OBJ, CAM_RETICLE_EV_BACK);
            } else {
                if (flags & CAM_FLAG_TURN_LEFT) {
                    OAM::Render(0, gCameraTurnArrows[0], CAM_TURN_ARROW_LEFT_X, CAM_SCREEN_CENTER_Y, -1, -1, FX32_ONE, FX32_ONE, 0,
                                -1);
                }
                if (mFlags & CAM_FLAG_TURN_RIGHT) {
                    OAM::Render(0, gCameraTurnArrows[1], CAM_TURN_ARROW_RIGHT_X, CAM_SCREEN_CENTER_Y, -1, -1, FX32_ONE, FX32_ONE, 0,
                                -1);
                }
            }
            s32 blend = mFovBlend;
            if (blend != FX32_ONE) {
                fov += (s16)FX_MUL(0xaaa  - fov, blend);
            }
            if (gLevelClearScreenActive == 0 && gVsExitScreenActive == 0 &&
                (u8)(gVsExitScreenActive | (gGamePaused | gLevelClearScreenActive)) != 0) {
                CalcPauseView(&target, &eye, &fov);
            }
        }
    }

    target.y += mShakeY;
    eye.y += mShakeY;

    s16 rollShake = mRollShake;
    if (rollShake != 0) {
        s16 sin = FX_SinIdx((u16)mRollShakePhase >> 4);
        roll += (s16)FX_MUL(rollShake, sin);
    }

    s16 fovShake = mFovShake;
    if (fovShake != 0) {
        s16 cos = FX_CosIdx((u16)mFovShakePhase >> 4);
        s32 scaled = FX_MUL(cos, CAM_FOV_SHAKE_AMPLITUDE);
        fov += (fovShake * scaled) << 4 >> 16;
    }

    SetFovAngle(fov);

    G3_ViewPort(mViewport[0], mViewport[1], mViewport[2], mViewport[3]);

    s32 scaleW;
    if (gCurrentSublevel == SUBLEVEL_KOOPA3_BOSS) {
        scaleW = CAM_SCALE_W_BOSS;
    } else {
        scaleW = gDebugSettings[0x44 / 4];
    }

    G3i_PerspectiveW_(FX_SinIdx((u16)fov >> 4), FX_CosIdx((u16)fov >> 4), mAspect, mNear, mFar,
                      scaleW, 1, 0);

    ToCameraUnits(target);
    ToCameraUnits(eye);

    void *up = &sCameraUpVector;
    if (Vec3_HorzDist(&target, &eye) == 0) {
        up = &sCameraUpVectorOverhead;
    }
    G3i_LookAt_(&eye, (Vector3 *)up, &target, 1, &viewMat);

    if (roll != 0) {
        Matrix4x3_FromRotationZ(&gScratchMtx, roll);
        MTX_Concat43(&viewMat, &gScratchMtx, &viewMat);
    }

    dView_c::Render();
    return 1;
}

void dCamera_c::OnPendingDestroy()
{
}

int dCamera_c::CleanupResources()
{
    void *owned = mFixedViewPos;
    if (owned) {
        if (owned)
            ::operator delete(owned);
    }
    return 1;
}

void dCamera_c::SetFovAngle(short arg) {
    int idx = (u16)arg >> 4;
    mInvSinFov = FX_Inv(FX_SinIdx(idx));
    mInvCosFov = FX_Inv(FX_CosIdx(idx));
    gClipper.SetProjection(mAspect, arg, mNear, mFar);
}

void dCamera_c::ShakeFromPoint(const Vector3 *point, int strength) {
    fx32 dist;
    fx32 offset;

    dist = Vec3_Dist(&pos, point);
    if (strength <= dist)
        return;

    offset = FX_MUL(FX_Div(strength, dist), FX32_CONST(9));

    if (offset <= mShakeY)
        return;

    if (offset > FX32_CONST(12))
        offset = FX32_CONST(12);

    mShakeY = offset;
}

void dCamera_c::SetFovShake(int amplitude, int decay, int shakeSpeed) {
    short current;

    current = mFovShake;
    if (amplitude > current) {
        mFovShake = amplitude;
        mFovShakeDecay = decay;
        mFovShakePhaseStep = shakeSpeed;
    }
}

void dCamera_c::StartRollShake() {
    mRollShake = DEG(2.109375);
}

int dCamera_c::IsUnderwater() const
{
    return mFlags & CAM_FLAG_UNDERWATER;
}

void dCamera_c::Warp(const Vector3 *offset) {
    VEC_Add(&lookAt, offset, &lookAt);
    VEC_Add(&pos, offset, &pos);
}

void dCamera_c::SetDefaultState(int playerID) {
    if (playerID != gLocalPlayerId)
        return;
    ChangeState(&sCameraDefaultState);
}

void dCamera_c::SetCameraZoomState(int playerID) {
    if (playerID != gLocalPlayerId)
        return;
    ChangeState(&sCameraCameraZoomState);
}

void dCamera_c::SetTalkState(u8 playerID) {
    if (playerID != gLocalPlayerId)
        return;
    ChangeState(&sCameraTalkState);
}

void dCamera_c::SetWaterSurfaceState(unsigned char playerID) {
    if (playerID != gLocalPlayerId)
        return;
    ChangeState(&sCameraWaterSurfaceState);
}

void dCamera_c::SetUnderwaterState(unsigned char playerID) {
    if (playerID == gLocalPlayerId)
        ChangeState(&sCameraUnderwaterState);
}

void dCamera_c::SetFlyState(unsigned char playerID) {
    if (playerID == gLocalPlayerId) {
        ChangeState(&sCameraFlyState);
    }
}

void dCamera_c::SetCarriedState(unsigned char playerID) {
    if (playerID != gLocalPlayerId)
        return;
    ChangeState(&sCameraCarriedState);
}

void dCamera_c::SetSpinState(unsigned char playerID) {
    if (playerID != gLocalPlayerId)
        return;
    ChangeState(&sCameraSpinState);
}

void dCamera_c::SetFloatState(unsigned char playerID) {
    if (playerID != gLocalPlayerId)
        return;
    ChangeState(&sCameraFloatState);
}

void dCamera_c::SetClimbLowState(int playerID) {
    if (playerID == gLocalPlayerId) {
        ChangeState(&sCameraClimbState);
        SetMode(CAM_MODE_CLIMB_LOW);
    }
}

void dCamera_c::SetClimbState(unsigned char playerID) {
    if (playerID != gLocalPlayerId)
        return;
    ChangeState(&sCameraClimbState);
}

void dCamera_c::SetHeadstandState(int playerID) {
    if (playerID != gLocalPlayerId)
        return;
    ChangeState(&sCameraClimbState);
    SetMode(CAM_MODE_HEADSTAND);
}

void dCamera_c::SetSlideState(unsigned char playerID) {
    if (playerID != gLocalPlayerId)
        return;
    ChangeState(&sCameraSlideState);
}

void dCamera_c::SetNoControlState(unsigned char playerID) {
    if (playerID != gLocalPlayerId)
        return;
    ChangeState(&sCameraNoControlState);
}

void dCamera_c::StartDanceCutscene(unsigned int playerID, int setting) {
    unsigned char localID = gLocalPlayerId;
    if (playerID == localID) {
        struct dActor_c *player;
        mOrbitTargetYaw = mAngleY;
        player = mTargetPlayer;
        player->mFlags |= ACTOR_UPDATE_MASK_KUPPA_SCRIPT;
        KuppaScript::StartDanceCutscene(setting);
    }
}

void dCamera_c::SetEnterCannonState(unsigned char playerID) {
    if (playerID != gLocalPlayerId)
        return;
    ChangeState(&sCameraEnterCannonState);
}

void dCamera_c::SetInsideCannonState(unsigned char playerID) {
    if (playerID != gLocalPlayerId)
        return;
    ChangeState(&sCameraInsideCannonState);
}

void dCamera_c::SetLookTargetState(unsigned char playerID, Vector3 *target) {
    unsigned char localID = gLocalPlayerId;
    if (playerID != localID)
        return;
    mLookTarget = target;
    ChangeState(&sCameraLookTargetState);
}

void dCamera_c::GoBehindPlayer(unsigned int j)
{
    int slot4, slot8, slotc;

    if (j != gLocalPlayerId)
        return;
    if (gNextSublevel >= 0)
        return;

    mFlags &= ~(CAM_FLAG_SCRIPT_HOLD | CAM_FLAG_HOLD_MODE | CAM_FLAG_KEEP_AREA);
    SetMode(CAM_MODE_BEHIND_PLAYER);
    mFlags |= CAM_FLAG_SNAP_POS;

    slot4 = (int)mMode;
    slotc = 0;
    ChooseAreaMode(&mTargetPlayer->mPos, &slot8, &slot4, &slotc);
    if (slot4 == (int)&sCameraModeFixed)
        return;
    if (slot4 == (int)&sCameraModeParallelTracking)
        return;
    ChangeState(&sCameraBehindPlayerState);
}

void dCamera_c::SnapToPlayer() {
    unsigned int lookAtDist;
    Vector3 lookAtOffset;
    unsigned int lookAtHeight;
    unsigned int posDist;
    Vector3 posOffset;

    mTargetPos = mTargetPlayer->mPos;

    lookAtDist = ScaleDistByFov(mMode->lookAtDist);

    lookAtOffset.x = sLookAtOffset.x;
    lookAtOffset.y = sLookAtOffset.y;
    lookAtOffset.z = lookAtDist;
    sLookAtOffset.z = lookAtDist;

    Vec3_RotateYAndTranslate(&lookAt, &mTargetPos, mTargetPlayer->mAngle.y, &lookAtOffset);

    lookAtHeight = ScaleHeightByFov(mMode->lookAtHeight);
    lookAt.y += lookAtHeight;

    posDist = ScaleDistByFov(mMode->posDist);

    sSnapPosOffset.z = posDist;
    posOffset.x = sSnapPosOffset.x;
    posOffset.y = sSnapPosOffset.y;
    posOffset.z = posDist;

    Vec3_RotateYAndTranslate(&pos, &lookAt, mTargetPlayer->mAngle.y, &posOffset);

    pos.y += (lookAtHeight - FX32_CONST(139));

    SetVec(mLookAtOffset, 0, 0xc3f9d, 0);

    ChangeArea(mTargetPlayer->mAreaId);
}

void dCamera_c::LookAtExit(dActor_c &actor)
{
    mLookTarget = &actor.mPos;
    mLookTargetPos = *mLookTarget;
    mTargetAngleY = -actor.mAngle.y;
    ChangeState(&sCameraLookAtExitState);
    mFlags |= CAM_FLAG_STATE_LOCKED;
}

void dCamera_c::SetFocusPlayerState(unsigned char playerID) {
    if (playerID != gLocalPlayerId)
        return;
    ChangeState(&sCameraFocusPlayerState);
}

void dCamera_c::SetGrabBowserTailState(unsigned char playerID) {
    if (playerID != gLocalPlayerId)
        return;
    ChangeState(&sCameraGrabBowserTailState);
}

int dCamera_c::ZoomOut(unsigned int playerID) {
    if (playerID == gLocalPlayerId) {
        unsigned short areaFlags = mAreaMode->flags;
        if (areaFlags & 1) {
            return 0;
        }
        mFlags |= CAM_FLAG_ZOOMED_OUT;
        Sound_PlayBank2_2D(NCS_SE_SYS_ZOOM_OUT);
    }
    return 1;
}

void dCamera_c::ZoomIn(unsigned char playerID) {
    if (playerID == gLocalPlayerId) {
        mFlags &= ~CAM_FLAG_ZOOMED_OUT;
        Sound_PlayBank2_2D(NCS_SE_SYS_ZOOM_IN);
    }
}

void dCamera_c::SetFlag_3()
{
    u32 *p = &mFlags;
    u32 v = *p | CAM_FLAG_SCRIPT_HOLD;
    *p = v;
    ((void (*)(u32))EndCannonViewWipe)(v);
}

void dCamera_c::ResetCamera() {
    mViewport[0] = 0;
    mViewport[1] = 0;
    mViewport[2] = CAM_SCREEN_MAX_X;
    mViewport[3] = CAM_SCREEN_MAX_Y;
    mAspect = 0x1555 ;
    mNear = FX32_CONST(1);
    mFar = FX32_CONST(5000);
    mAreaMode = &sCameraModeDefault;
    mViewObj = 0;
    if (param1 != ENTRANCE_VIEW_NONE) {
        CamViewObj *view;
        SetMode(CAM_MODE_BEHIND_PLAYER);
        mFovAngle = mMode->fovAngle;
        SetFovAngle(mFovAngle);
        PlaceBehindTargetPlayer();
        view = (CamViewObj *)GetViewObj(param1 & CAM_BYTE_MASK);
        SetVec(pos, view->x << 12, view->y << 12, view->z << 12);
        mBaseAngleY = view->angleY + DEG(180);
        return;
    }
    SetMode(CAM_MODE_START);
    mFovAngle = mMode->fovAngle;
    SetFovAngle(mFovAngle);
    PlaceBehindTargetPlayer();
}

void dCamera_c::PlaceBehindTargetPlayer() {
    Vector3 above;
    Vector3 lookAtOffset;
    Vector3 posOffset;
    u32 lookAtHeight;

    if (mTargetPlayer != 0) {
        mTargetPos = mTargetPlayer->mPos;

        {
            u32 lookAtDist = ScaleDistByFov(mMode->lookAtDist);
            lookAtOffset.z = lookAtDist;
            lookAtOffset.x = sLookAtOffset.x;
            lookAtOffset.y = sLookAtOffset.y;
            sLookAtOffset.z = lookAtDist;
        }
        Vec3_RotateYAndTranslate(&lookAt, &mTargetPos, mTargetPlayer->mAngle.y, &lookAtOffset);

        lookAtHeight = ScaleHeightByFov(mMode->lookAtHeight);
        lookAt.y += lookAtHeight;

        {
            u32 posDist = ScaleDistByFov(-mMode->posDist);
            posOffset.z = posDist;
            sPlaceBehindPosOffset.z = posDist;
            posOffset.x = sPlaceBehindPosOffset.x;
            posOffset.y = sPlaceBehindPosOffset.y;
        }
        Vec3_RotateYAndTranslate(&pos, &lookAt, mTargetPlayer->mAngle.y, &posOffset);

        dBgCh_Lin line;
        PrepareBgCh(line);
        SetVec(above, pos.x, pos.y + CAM_PROBE_RISE, pos.z);
        line.SetObjAndLine(pos, above, 0);
        if (line.DetectClsn() != 0) {
            above = line.GetClsnPos();
        }
        dBgCh_Gnd ground;
        PrepareBgCh(ground);
        ground.SetObjAndPos(above, 0);
        if (ground.DetectClsn() != 0) {
            pos.y = lookAtHeight + ground.clsnY;
        }
        pos.y += ScaleHeightByFov(0x3c286);
        {
            int diff;
            int base;
            int absDiff;
            base = lookAt.y;
            diff = pos.y - base;
            absDiff = (diff < 0) ? -diff : diff;
            if (absDiff > FX32_CONST(1000)) {
                if (diff < -FX32_CONST(1000)) diff = -FX32_CONST(1000);
                else if (diff > FX32_CONST(1000)) diff = FX32_CONST(1000);
                pos.y = base + diff;
            }
        }
        SetVec(mLookAtOffset, 0, ScaleHeightByFov(mMode->lookAtHeight), 0);
        UpdateAngles();
        ChangeArea(mTargetPlayer->mAreaId);
    }
    mFlags |= CAM_FLAG_SNAP_POS;
}

void dCamera_c::SetLookAt(const Vector3 & lookAt_)
{
    lookAt = lookAt_;
}

void dCamera_c::SetPos(const Vector3 & pos_)
{
    pos = pos_;
}

void dCamera_c::SaveCameraStateBeforeTalk()
{
    if (mFlags & CAM_FLAG_TALK_SAVED)
        return;
    savedLookAt = lookAt;
    savedPos = pos;
    mFlags |= CAM_FLAG_TALK_SAVED;
}

void dCamera_c::RestoreCameraStateAfterTalk() {
    int lookDone = Camera_EaseOutToward(this, &lookAt, &savedLookAt);
    int posDone = Camera_EaseOutToward(this, &pos, &savedPos);

    if (posDone != 0 && lookDone != 0) {
        mFlags &= ~CAM_FLAG_TALK_RESTORE;
    }

    mAngleY = Vec3_HorzAngle(&lookAt, &pos);
    mAngleX = Vec3_VertAngle(&lookAt, &pos);
}

int dCamera_c::ChangeState(State * state)
{
    if ((mFlags & CAM_FLAG_STATE_LOCKED) != 0)
        return 0;
    if (state != mState) {
        if (mState == &sCameraInsideCannonState) {
            EndCannonViewWipe();
            UpdateTargetPos();
        }
        mState = state;
        mTurningToTarget = 0;
    }
    return EnterState();
}

void dCamera_c::SetMode(int index) {
    mMode = (CamMode *)(index * sizeof(CamMode) + (int)&sCameraModes);
}

int dCamera_c::EnterState() {
    CamPmfHost *host = (CamPmfHost *)this;
    if (host->flags & CAM_FLAG_TALK_SAVED) {
        unsigned int &flags = host->flags;
        flags &= ~CAM_FLAG_TALK_SAVED;
        flags |= CAM_FLAG_TALK_RESTORE;
    }
    CamPmf *enterPmf = host->pp;
    if (*enterPmf == 0)
        return 1;
    return (host->**enterPmf)();
}

int dCamera_c::UpdateState() {
    CamPmfHost *host = (CamPmfHost *)this;
    int flags;
    int result;
    {
        CamMode *mode = mMode;
        ApproachLinear2(mFovAngle, mode->fovAngle, DEG(0.703125));
    }
    result = 1;
    flags = mFlags;
    if (flags & CAM_FLAG_SCRIPT_HOLD) {
        ;
    } else if (flags & CAM_FLAG_TALK_RESTORE) {
        RestoreCameraStateAfterTalk();
    } else {
        State *state = mState;
        if (state->exec != 0)
            result = (host->*state->exec)();
    }
    return result;
}

void dCamera_c::SetRiseSlopeFlag(unsigned char playerID, int clpsBehavior) {
    if (playerID != gLocalPlayerId)
        return;

    if (clpsBehavior == 0)
        mFlags |= CAM_FLAG_SLOPE_HIGH;
    else
        mFlags |= CAM_FLAG_SLOPE_LOW;
}

void dCamera_c::ApplyRiseSlopeFlags(s32 *minRise, s32 *maxRise) {
    unsigned int v = mFlags;
    if (v & CAM_FLAG_SLOPE_LOW) {
        *minRise = -FX32_CONST(0.1736);
        *maxRise = -FX32_CONST(0.1736);
        return;
    }
    if (v & CAM_FLAG_SLOPE_HIGH) {
        *minRise = FX32_CONST(0.819);
        *maxRise = FX32_CONST(0.819);
    }
}

int dCamera_c::ChooseAreaMode(Vector3 *pos, int *viewArg, int *modeArg, int *outFramed) {
    void **outView = (void **)viewArg;
    void **outMode = (void **)modeArg;
    Vector3 above;
    int floorY;
    int areaType;
    int viewId;
    daPly_c *target;
    daPly_c *player;
    int groundY;

    target = (daPly_c *)mTargetPlayer;
    player = 0;
    if (IsPlayer(target)) {
        groundY = target->mGroundY;
        if (groundY == CAM_HEIGHT_NONE)
            groundY = target->mPos.y;
        player = target;
    }

    if (player != 0 && gCurrentSublevel != SUBLEVEL_RAINBOW_CRUISE) {
        areaType = player->mFloorCameraBehavior & CAM_BYTE_MASK;
        viewId = player->mFloorViewID & CAM_BYTE_MASK;
        floorY = groundY;
    } else {
        dBgCh_Lin line;
        PrepareBgCh(line);
        SetVec(above, pos->x, pos->y + CAM_PROBE_RISE, pos->z);
        line.SetObjAndLine(*pos, above, 0);
        if (line.DetectClsn() != 0) {
            above = line.GetClsnPos();
        }
        dBgCh_Gnd ground;
        PrepareBgCh(ground);
        ground.SetObjAndPos(above, 0);
        if (ground.DetectClsn() == 0) {
            floorY = pos->y;
            areaType = 0;
            viewId = VIEW_ID_NONE;
        } else {
            floorY = ground.clsnY;
            areaType = ground.surface.clps.GetCameraBehavior() & CAM_BYTE_MASK;
            viewId = ground.surface.clps.GetViewID() & CAM_BYTE_MASK;
        }
    }

    if (areaType == 0 || (mFlags & CAM_FLAG_KEEP_AREA) != 0) {
        if (mMode->flags & CAMMODE_FLAG_USE_AREA) {
            if (mAreaMode)
                *outMode = mAreaMode;
            if (mViewObj)
                *outView = mViewObj;
        }
    } else {
        if (viewId != VIEW_ID_NONE)
            *outView = GetViewObj(viewId);
        if (ChooseModeForAreaType(areaType, *outView, pos, outMode, outFramed) == 0) {
            if ((u32)mMode <= (u32)&sCameraModeWaterSurface || *outMode == &sCameraModeFrameTarget) {
                if (*outView != 0 && ((CamViewObj *)*outView)->type == VIEW_TYPE_PARALLEL_TRACKING)
                    *outMode = &sCameraModeParallelTracking;
            }
        } else if (viewId != VIEW_ID_NONE) {
            int type = ((CamViewObj *)*outView)->type;
            if (type == VIEW_TYPE_FIXED) {
                *outMode = &sCameraModeFixed;
                if (((CamViewObj *)*outView)->p1 == 2) {
                    if (mAreaMode != *outMode)
                        mFlags |= CAM_FLAG_SNAP_POS;
                }
                groundY = floorY;
            } else if (type == VIEW_TYPE_PARALLEL_TRACKING) {
                *outMode = &sCameraModeParallelTracking;
            } else if ((mMode->flags & CAMMODE_FLAG_KEEP_CHOSEN) == 0) {
                if (type == VIEW_TYPE_RADIAL) {
                    if (*outMode == &sCameraModeFrameTarget && gCurrentSublevel == SUBLEVEL_EX_MARIO) {
                        mLookTargetPos = mTargetPos;
                    }
                    *outMode = &sCameraModeRadial;
                } else if (type == VIEW_TYPE_RADIAL_FAR) {
                    *outMode = &sCameraModeRadialFar;
                } else if (type == VIEW_TYPE_SPIRAL_STAIRS) {
                    *outMode = &sCameraModeSpiralStairs;
                }
            }
            mFlags &= ~CAM_FLAG_HOLD_MODE;
        }
        if (*outMode != &sCameraModeClimbLow)
            mAreaMode = (CamMode *)*outMode;
        if (*outMode != &sCameraMode8Directions) {
            if (*outView != 0 && ((CamViewObj *)*outView)->type != VIEW_TYPE_8_DIRECTIONS)
                mViewObj = *outView;
        }
    }

    return groundY;
}

int dCamera_c::ChooseModeForAreaType(int areaType, void *viewArg, Vector3 *pos, void **outMode,
                                     int *outFramed) {
    CamViewObj *view = (CamViewObj *)viewArg;
    CamMode *mode = mMode;
    Vector3 toFocus;
    Vector3 focus;
    int modeFlags = mode->flags;
    int locked;

    if ((modeFlags & CAMMODE_FLAG_NO_FRAMING) || (locked = mFlags & CAM_FLAG_HOLD_MODE) != 0)
        return 0;

    if (areaType == CAM_AREA_FRAME && (mFramedActor != 0 || (view != 0 && view->type == VIEW_TYPE_FRAME_POINT))) {
        *outFramed = 1;
        if (mFramedActor != 0) {
            mLookTargetPos = mFramedActor->mPos;
        } else {
            SetVec(mLookTargetPos, view->x << 12, view->y << 12, view->z << 12);
        }
        Vec3_Sub(&toFocus, &mLookTargetPos, pos);
        mFocusDist = VEC_Mag(&toFocus) >> 1;
        signed char level = gCurrentSublevel;
        int inLevel2d = level == SUBLEVEL_EX_MARIO;
        if (inLevel2d) {
            if (mFocusDist < FX32_CONST(256))
                mFocusDist = FX32_CONST(256);
            else if (mFocusDist > FX32_CONST(384))
                mFocusDist = FX32_CONST(384);
        } else if (mFocusDist < FX32_CONST(384)) {
            mFocusDist = FX32_CONST(384);
        }
        if (mFlags & CAM_FLAG_ZOOMED_OUT) {
            mFocusDist = FX_MUL(mFocusDist, CAM_FAR_SCALE);
        }
        if (level == SUBLEVEL_EX_LUIGI && mFocusDist > FX32_CONST(192)) {
            Vec3_MulScalarInPlace(&toFocus, FX_Div(FX32_CONST(192), mFocusDist << 1));
            Vec3_Add(&focus, pos, &toFocus);
            mLookTargetPos = focus;
            mFocusDist = FX32_CONST(192);
        } else {
            VEC_Add(&mLookTargetPos, pos, &mLookTargetPos);
            Vec3_AsrInPlace(&mLookTargetPos, 1);
        }
        *outMode = &sCameraModeFrameTarget;
        return inLevel2d;
    }

    if (modeFlags & CAMMODE_FLAG_KEEP_CHOSEN)
        return mode != &sCameraModeFloat;
    if (mode == &sCameraModeDefault) {
        if (locked)
            *outMode = &sCameraModeHold;
        else if (areaType == CAM_AREA_DEFAULT)
            *outMode = &sCameraModeDefault;
        else if (areaType == 6)
            *outMode = &sCameraModeForArea6;
        else if (areaType == 0xa)
            *outMode = &sCameraModeForAreaA;
        else if (areaType == 0xb)
            *outMode = &sCameraModeForAreaB;
        else if (areaType == CAM_AREA_8_DIRECTIONS)
            *outMode = &sCameraMode8Directions;
        else if (areaType == 2)
            *outMode = &sCameraModeForArea2;
    }
    return 1;
}

int dCamera_c::UpdateFollowLookAt(Vector3 *target, int baseY, char *modeArg, int speed) {
    Vector3 goal;
    Vector3 to;
    Vector3 from;
    Vector3 above;
    Vector3 delta;
    Vector3 offset;
    int groundY;
    int height;
    int horzDist;
    CamMode *mode = (CamMode *)modeArg;

    offset.z = ScaleDistByFov(mode->lookAtDist);
    sLookAtOffset.z = offset.z;
    offset.x = sLookAtOffset.x;
    offset.y = sLookAtOffset.y;
    Vec3_RotateYAndTranslate(&goal, target, mTargetPlayer->mAngle.y, &offset);
    dBgCh_Lin line;
    SetVec(to, goal.x, goal.y + FX32_CONST(50), goal.z);
    SetVec(from, target->x, target->y + FX32_CONST(50), target->z);
    PrepareBgCh(line);
    line.SetObjAndLine(from, to, 0);
    if (line.DetectClsn() != 0) {
        Vector3 hit = line.GetClsnPos();
        goal = hit;
    }
    SetVec(above, goal.x, goal.y + CAM_PROBE_RISE, goal.z);
    PrepareBgCh(line);
    line.SetObjAndLine(goal, above, 0);
    if (line.DetectClsn() != 0) {
        Vector3 hit = line.GetClsnPos();
        above = hit;
    }
    dBgCh_Gnd ground;
    PrepareBgCh(ground);
    ground.SetObjAndPos(above, 0);
    groundY = goal.y;
    if (ground.DetectClsn() != 0) {
        int rise;
        groundY = ground.clsnY;
        rise = groundY - goal.y;
        if (rise > 0) {
            if (rise > FX32_CONST(48))
                rise = FX32_CONST(48);
            goal.y += rise;
        }
    }
    VEC_Subtract(&goal, target, &goal);
    height = mode->lookAtHeight;
    if (mFlags & CAM_FLAG_SLOPE_HIGH) {
        height = FX_MUL(height, FX32_CONST(3));
    }
    goal.y += ScaleHeightByFov(height);
    horzDist = Vec3_HorzLen(&goal);
    Vector3 focus;
    Vec3_MulScalar(&focus, &mLookTargetPos, mFocusBlend);
    VEC_Add(&goal, &focus, &goal);
    if (mFlags & CAM_FLAG_SNAP_POS) {
        mLookAtOffset = goal;
    } else {
        int shrink = Vec3_HorzLen(&mLookAtOffset) - horzDist;
        if (mode->flags & CAMMODE_FLAG_FIXED_RATE) {
            speed = FX32_CONST(16);
        } else if (shrink > 0) {
            speed += FX_MUL(shrink, FX32_CONST(0.25));
        }
        Vec3_Sub(&delta, &goal, &mLookAtOffset);
        horzDist = Vec3_HorzLen(&delta);
        {
            int left = horzDist;
            int frac;
            if (horzDist != 0) {
                ApproachAsymptoticMinStep(&left, 0, 0x100, FX_MUL(speed, FX32_CONST(0.375)), FX32_CONST(1));
                frac = FX_Div(left, horzDist);
                mLookAtOffset.x = goal.x - FX_MUL(delta.x, frac);
                mLookAtOffset.z = goal.z - FX_MUL(delta.z, frac);
            }
        }
        mLookAtOffset.y = goal.y - FX_MUL(goal.y - mLookAtOffset.y, FX32_CONST(0.96875));
        if (mFlags & CAM_FLAG_KEEP_AREA) {
            return groundY;
        }
    }
    lookAt.x = target->x + mLookAtOffset.x;
    lookAt.z = target->z + mLookAtOffset.z;
    {
        int goalY = target->y + mLookAtOffset.y;
        int climb = goalY - lookAt.y;
        if (climb < (int)ScaleHeightByFov(mode->followRise)) {
            ApproachLinear(lookAt.y, goalY, FX32_CONST(100));
        } else {
            int drop = baseY - target->y;
            if (drop >= 0) {
                drop = 0;
            } else {
                int lim = ScaleHeightByFov(-FX32_CONST(240.625));
                if (drop < lim)
                    drop = lim;
            }
            if (drop + climb > 0) {
                lookAt.y = goalY - (climb - FX_MUL(drop + climb, FX32_CONST(0.375)));
            }
        }
    }
    return groundY;
}

dActor_c *KuppaScript::FindScriptPlayer(u32 character);
dActor_c *KuppaScript::FindDemoActor(u32 param1);

extern "C" s32 ApproachAngle(s16 *cur, s32 target, s32 div, s32 band, s32 step);
extern "C" {
extern unsigned short DecIfAbove0_Short(unsigned short *p);
extern void Matrix4x3_FromTranslation(Matrix4x3 *m, int x, int y, int z);
extern void Matrix4x3_ApplyInPlaceToRotationX(Matrix4x3 *m, short angle);
extern void Matrix4x3_ApplyInPlaceToRotationY(Matrix4x3 *m, short angle);

extern int NormalizeVec3IfNonZero(Vector3 *v);
extern long long Vec3_DistanceSquared(int *a, int *b);
}

extern void EvaluateCubicSpline(Vector3 *out, s32 t, Vector3 *p0, Vector3 *p1, Vector3 *p2,
                                Vector3 *p3);

extern void StartCannonViewWipe(void);
extern int Sound_PlayIfNotActive(int handle, int bank, int id, short arg);
extern void Camera_ApproachOrbitAroundTarget(dCamera_c *cam, int distTarget, int distStep, short vertTarget,
                          short vertDiv, short horzTarget, short horzDiv);
extern void StarDanceBoundYaw(dCamera_c *cam, short ang, int threshold);

extern dActor_c *STAR_MARKERS[12];
extern Matrix4x3 gScratchMtx;
extern u8 gLastCollectedStarId;

extern ControllerInput gControllerInputs[];
extern u8 gGameMode;
extern int sCamRiseHeightAndSlope[2];
extern int sCamZoomedOutRiseHeightAndSlope[2];
extern Vector3 sSpiralStairsOffset;
extern Vector3 sZoomTurnOffset;
extern Vector3 sTalkTurnOffset;
extern Vector3 sLookAtExitOffset;
extern Vector3 sFocusPlayerPosOffset;
extern Vector3 sGrandStarStartLookAtOffset;
extern Vector3 sGrandStarFlyLookAtGoal;
extern int sPauseViewBoundsBombHei[4];
extern int sPauseViewBoundsWaterCity[4];
extern struct CamMode sCameraModeClimb;
extern struct CamMode sCameraModeHeadstand;
extern struct CamMode sCameraModeSlide;
extern struct CamMode sCameraModeZoom;
extern struct CamMode sCameraModeGrabBowserTailTurn;
extern "C" void Vec3fSetDistAndAngle(Vector3 *res, const Vector3 *trans, int mag, short ang,
                                     short angY);
extern "C" void Vec3fGetDistAndAngle(const Vector3 *v0, const Vector3 *v1, int *outDist,
                                     short *outVertAng, short *outHorzAng);
void ApproachVec3fAsymptotic(Vector3 *self, const Vector3 *src, int stepX, int stepY, int stepZ);

void dCamera_c::Mode8DirectionsCamera(CamViewObj *view) {
    s32 behindHeld;
    s32 riseSlope;
    struct Vector3 vsrc;
    struct Vector3 vin;
    struct Vector3 vout;
    s32 *tbl;
    s32 height;

    mFlags |= CAM_FLAG_USER_TURN;

    behindHeld = gControllerInputs[gActivePlayerSlot].held & CAM_BUTTON_BEHIND;

    if (behindHeld != 0 || mRecentering != 0) {
        if (gControllerInputs[gActivePlayerSlot].pressed & CAM_BUTTON_BEHIND) {
            Sound_PlayBank2_2D(NCS_SE_SYS_CAMERA_CHANGE);
        }
        if (behindHeld != 0) {
            mBehindAngleY = (mTargetPlayer->mAngle.y + DEG(180));
        }
        mRecentering = (ApproachAngle(&mEasedAngleY, mBehindAngleY, 4, DEG(5.625), DEG(1.40625)) != 0);
        mBaseAngleOffset = (mEasedAngleY - mBaseAngleY);
        mBaseAngleOffset = ((mBaseAngleOffset + DEG(22.5)) & -DEG(45));
        mFlags |= CAM_FLAG_TURNING;
    } else {
        if (view != 0) {
            if (view->type == VIEW_TYPE_8_DIRECTIONS && view != mViewObj) {
                mBaseAngleY = (view->angleY + DEG(180));
                if (view->p1 == 0) {
                    mEasedAngleY = mBaseAngleY;
                    mFlags |= CAM_FLAG_SNAP_POS;
                }
                mBaseAngleOffset = 0;
                mViewObj = view;
            }
        } else {
            mViewObj = 0;
        }
        if (!(mFlags & CAM_FLAG_TURNING)) {
            s32 held;

            DecIfAbove0_Short(&mStateTimer);
            held = gControllerInputs[gActivePlayerSlot].held & CAM_BUTTON_TURN;
            if (held != 0) {
                s32 pressed = gControllerInputs[gActivePlayerSlot].pressed & CAM_BUTTON_TURN;
                if (pressed != 0) {
                    mTurnButtons = pressed;
                } else if (!(mTurnButtons & held)) {
                    pressed = held;
                    mTurnButtons = held;
                }
                if (pressed != 0 || mStateTimer == 0) {
                    u32 dir = mTurnButtons;
                    if (dir & CAM_BUTTON_TURN_LEFT) {
                        mBaseAngleOffset -= DEG(45);
                        mFlags |= CAM_FLAG_TURN_LEFT;
                    } else if (dir & CAM_BUTTON_TURN_RIGHT) {
                        mBaseAngleOffset += DEG(45);
                        mFlags |= CAM_FLAG_TURN_RIGHT;
                    }
                    mStateTimer = 20;
                }
            }
        }
        ApproachLinear(mEasedAngleY, (mBaseAngleY + mBaseAngleOffset), DEG(11.25));
    }

    tbl = (mFlags & CAM_FLAG_ZOOMED_OUT) ? sCamZoomedOutRiseHeightAndSlope : sCamRiseHeightAndSlope;
    riseSlope = tbl[1];
    ApplyRiseSlopeFlags(&riseSlope, &riseSlope);
    height = FX_MUL(tbl[0], riseSlope);
    vsrc.x = 0;
    vsrc.z = 0;
    vsrc.y = height;
    {
        s32 radius = tbl[0];
        vsrc.z = cstd::sqrt((s64)radius * radius - (s64)height * height);
    }
    SetVec(vin, mTargetPos.x, lookAt.y, mTargetPos.z);
    Vec3_RotateYAndTranslate(&vout, &vin, mEasedAngleY, &vsrc);
    if (mFlags & CAM_FLAG_SNAP_POS) {
        pos = vout;
    }
    ApproachAsymptoticMinStep(&pos.y, vout.y, 0x300, FX32_CONST(24), 0x100);
    vout.y = pos.y;
    if (ApproachLinear(pos, vout, behindHeld != 0 ? FX32_CONST(192) : FX32_CONST(64)) != 0 && behindHeld == 0) {
        mFlags &= ~CAM_FLAG_TURNING;
    }
    mAngleY = mEasedAngleY;
}

void dCamera_c::UpdateRadialCamera(CamViewObj *obj, int speed) {
    Vector3 v;
    s16 angle;
    u8 b0, b1;
    int step;
    int rate;

    SetVec(v, obj->x << 12, obj->y << 12, obj->z << 12);
    angle = Vec3_HorzAngle(&v, &lookAt);

    rate = 8;
    b0 = obj->type;
    if (b0 == 0) {
        b1 = obj->p1;
        if (b1 == CAM_VIEW_PARAM_NONE) {
            signed char zone = gCurrentSublevel;
            if (zone != SUBLEVEL_HIGH_MT && zone != SUBLEVEL_SNOW_MT && zone != SUBLEVEL_DESERT_LAND) {
                dBgCh_Lin rc;
                Vector3 lineB;
                PrepareBgCh(rc);
                lineB.y = lookAt.y;
                lineB.x = v.x;
                lineB.z = v.z;
                rc.SetObjAndLine(lookAt, lineB, 0);
                if (rc.DetectClsn() != 0) {
                    Vector3 normal;
                    s16 a2;
                    rc.surface.CopyNormalTo(normal);
                    a2 = cstd::atan2(normal.x, normal.z);
                    if (AngleDiff(a2, angle) < DEG(33.75))
                        angle = a2;
                }
            }
            step = DEG(45);
        } else {
            step = 0;
            rate = (gCurrentSublevel == SUBLEVEL_EX_MARIO) ? 0x12 : 0xf;
        }
    } else {
        step = DEG(146.25);
    }

    {
        dActor_c *ptr = mTargetPlayer;
        s16 target = ptr->mAngle.y;
        s16 diff = (angle - target);
        if (diff < 0) {
            angle -= step;
        } else {
            angle += step;
        }
    }

    {
        int fixmul = FX_MUL(speed, rate);
        ApproachLinear(mAngleY, angle, fixmul);
    }
}

void dCamera_c::UpdateFixedCamera(CamViewObj *obj, int floorY) {
    Vector3 viewPos;
    Vector3 v1;
    Vector3 v2;
    Vector3 v3;
    Vector3 v4;
    int idx;
    Entry3 *e;
    int len;
    int limit;
    int scale;
    int c;
    int sum;

    idx = obj->p1;
    if (idx == CAM_VIEW_PARAM_NONE)
        idx = 0;

    e = &sFixedCameraLimits[idx];
    SetVec(viewPos, obj->x << 12, obj->y << 12, obj->z << 12);

    dBgCh_Gnd ray;
    ray.SetObjAndPos(viewPos, 0);
    if (ray.DetectClsn() != 0) {
        viewPos.y -= ray.clsnY;
    }

    sum = floorY + viewPos.y;
    {
        int sz = mTargetPos.z;
        int sx = mTargetPos.x;
        int dz = sz - viewPos.z;
        int dx = sx - viewPos.x;
        int dy = sum - viewPos.y;
        v1.x = dx;
        v1.y = dy;
        v1.z = dz;
    }
    c = e->c;
    v2.y = sum;
    v2.x = viewPos.x + FX_MUL(v1.x, c);
    v2.z = viewPos.z + FX_MUL(v1.z, c);

    len = VEC_Mag(&v1);
    if (len < FX32_CONST(544)) {
        v2.y += FX32_CONST(544) - len;
    }

    Vec3_Sub(&v3, &v2, &lookAt);
    v1 = v3;
    len = VEC_Mag(&v1);

    limit = e->a;
    if (mFlags & CAM_FLAG_FIXED_LIMIT_BITS)
        limit = e->b;

    if (len > limit) {
        scale = FX_Div(limit, len);
        Vec3_MulScalarInPlace(&v1, scale);
        Vec3_Add(&v4, &lookAt, &v1);
        v2 = v4;
    }

    if (mFlags & CAM_FLAG_SNAP_POS) {
        pos = v2;
    } else {
        Camera_EaseOutToward(this, &pos, &v2);
    }

    mAngleY = Vec3_HorzAngle(&lookAt, &pos);
}

void dCamera_c::UpdateSpiralStairsCamera(CamViewObj *obj, int floorY) {
    Vector3 v0;
    Vector3 rotated;
    short angle1;
    short angle2;
    int diff;
    short newAngle;
    Vector3 pos;
    Vector3 base;
    int dx, dz;
    int hitY;
    int dist;
    int rem;
    int selfZ;
    int selfX;

    SetVec(v0, obj->x << 12, obj->y << 12, obj->z << 12);

    angle1 = Vec3_HorzAngle(&mTargetPos, &v0);
    angle2 = Vec3_HorzAngle(&this->pos, &v0);
    diff = (short)(angle2 - angle1);
    if (diff < -DEG(90))
        diff = -DEG(90);
    else if (diff > DEG(90))
        diff = DEG(90);
    newAngle = (angle1 + diff);

    base = sSpiralStairsOffset;
    Vec3_RotateYAndTranslate(&rotated, &v0, newAngle, &base);
    rotated.y = floorY;

    selfZ = lookAt.z;
    dz = rotated.z - selfZ;
    selfX = lookAt.x;
    dx = rotated.x - selfX;
    pos.y = floorY + FX32_CONST(256);

    pos.x = selfX + FX_MUL(dx, FX32_CONST(0.7));
    pos.z = selfZ + FX_MUL(dz, FX32_CONST(0.7));

    dBgCh_Gnd rg;
    PrepareBgCh(rg);
    rg.SetObjAndPos(pos, 0);
    if (rg.DetectClsn()) {
        hitY = rg.clsnY;
        rotated.y = hitY;
        if (hitY < floorY)
            rotated.y = floorY;
    }
    rotated.y = rotated.y + FX32_CONST(125);
    dist = Vec3_HorzDist(&this->pos, &mTargetPos);
    rem = FX32_CONST(256) - dist;
    if (rem > 0)
        rotated.y += rem;
    if (mFlags & CAM_FLAG_SNAP_POS) {
        this->pos = rotated;
    } else {
        Camera_EaseOutToward(this, &this->pos, &rotated);
    }

    mAngleY = Vec3_HorzAngle(&lookAt, &this->pos);
}

void dCamera_c::UpdateParallelTrackingCamera(CamViewObj *obj, int floorY) {
    PathPtr path;
    struct Vector3 node0;
    struct Vector3 node1;
    struct Vector3 dir;
    struct Vector3 toPos;
    struct Vector3 toTarget;
    struct Vector3 cross1;
    struct Vector3 side;
    int idx;
    int projSide;
    int projDir;
    int diff;
    int maxDelta;
    int negMax;
    int clamped;
    int segLen;
    struct Vector3 node2;
    struct Vector3 nextStep;
    struct Vector3 diffBack;
    int lenFwd;
    int lenBack;
    struct Vector3 diffFwd2;
    struct Vector3 prevNode;
    struct Vector3 diffPrev;
    int lenA;
    int lenB;
    struct Vector3 targetPos;
    struct Vector3 farPoint;
    struct Vector3 diffFar;
    struct Vector3 back;
    struct Vector3 farBack;
    struct Vector3 vecFwd2;
    struct Vector3 farFwd2;
    struct Vector3 farPrev;
    struct Vector3 diffFarPrev;
    struct Vector3 offset;
    int pullFactor;
    int sideScale;

    path.FromID(obj->p1);

    if (mFlags & CAM_FLAG_SNAP_POS) {
        mPathNode = 0;
    }
    idx = mPathNode + 1;

    path.GetNode(node0, mPathNode);
    path.GetNode(node1, idx);
    Vec3_Sub(&dir, &node1, &node0);
    segLen = VEC_Mag(&dir);
    NormalizeVec3IfNonZero(&dir);

    Vec3_Sub(&toPos, &lookAt, &node0);
    Vec3_Sub(&toTarget, &pos, &node0);
    Vec3_Cross(&cross1, &toPos, &dir);
    Vec3_Cross(&side, &dir, &cross1);
    NormalizeVec3IfNonZero(&side);

    projSide = VEC_DotProduct(&toPos, &side);
    projDir = VEC_DotProduct(&toPos, &dir);
    diff = projDir - VEC_DotProduct(&toTarget, &dir);

    if (path.GetUnk004() == CAM_VIEW_PARAM_NONE) {
        maxDelta = 0;
    } else {
        maxDelta = path.GetUnk004() << 12;
    }
    negMax = -maxDelta;
    if (diff < negMax) {
        clamped = negMax;
    } else {
        if (diff <= maxDelta)
            maxDelta = diff;
        clamped = maxDelta;
    }
    projDir -= clamped;

    if (idx + 1 < (int)path.NumNodes()) {
        path.GetNode(node2, idx + 1);
        Vec3_Sub(&nextStep, &node2, &node1);
        Vec3_MulScalarInPlace(&nextStep, FX_Div(FX32_CONST(400), VEC_Mag(&nextStep)));
        Vec3_Add(&farPoint, &node1, &nextStep);
        Vec3_Sub(&diffFar, &farPoint, &lookAt);
        nextStep = diffFar;

        Vec3_MulScalar(&back, &dir, -FX32_CONST(400));
        Vec3_Add(&farBack, &node1, &back);
        Vec3_Sub(&diffBack, &farBack, &lookAt);

        lenBack = VEC_Mag(&diffBack);
        lenFwd = VEC_Mag(&nextStep);
        if (lenFwd < lenBack) {
            mPathNode++;
        }
    } else if (path.Loops() != 0) {
        if (projDir > segLen)
            projDir = segLen;
    }

    if (mPathNode != 0 && mPathNode != idx) {
        Vec3_MulScalar(&vecFwd2, &dir, FX32_CONST(700));
        Vec3_Add(&farFwd2, &node0, &vecFwd2);
        Vec3_Sub(&diffFwd2, &farFwd2, &lookAt);

        path.GetNode(prevNode, mPathNode - 1);
        Vec3_Sub(&diffPrev, &prevNode, &node0);
        Vec3_MulScalarInPlace(&diffPrev, FX_Div(FX32_CONST(400), VEC_Mag(&diffPrev)));
        Vec3_Add(&farPrev, &node0, &diffPrev);
        Vec3_Sub(&diffFarPrev, &farPrev, &lookAt);
        diffPrev = diffFarPrev;

        lenA = VEC_Mag(&diffFwd2);
        lenB = VEC_Mag(&diffPrev);
        if (lenB < lenA) {
            mPathNode--;
        }
    } else if (path.Loops() != 0) {
        if (projDir < 0)
            projDir = 0;
    }

    Vec3_MulScalar(&offset, &dir, projDir);
    Vec3_Add(&targetPos, &node0, &offset);

    if (path.GetPullFactor() == CAM_VIEW_PARAM_NONE) {
        pullFactor = 0;
    } else {
        pullFactor = path.GetPullFactor() << 4;
    }

    if (gCurrentSublevel == SUBLEVEL_EX_LUIGI) {
        projSide = projSide - FX_MUL(mFocusDist, FX32_CONST(5));
        if (projSide < 0) {
            targetPos.y -= FX_MUL(projSide, FX32_CONST(0.25));
            projSide = 0;
        }
    } else {
        projSide = FX_MUL(projSide, pullFactor);
    }

    Vec3_MulScalarInPlace(&side, projSide);
    VEC_Add(&targetPos, &side, &targetPos);

    if (mFlags & CAM_FLAG_SNAP_POS) {
        pos = targetPos;
    } else {
        Camera_EaseOutToward(this, &pos, &targetPos);
    }

    mAngleY = Vec3_HorzAngle(&lookAt, &pos);
}

void dCamera_c::CalcPauseView(Vector3 *v1, Vector3 *v2, short *out) {
    Vector3 *f = (Vector3 *)mFixedViewPos;
    int *b;
    unsigned short ang;
    int y;
    int z;

    if (f == 0)
        return;

    b = 0;
    {
        signed char g = gCurrentSublevel;
        if (g == SUBLEVEL_BOMBHEI_MAP) {
            b = sPauseViewBoundsBombHei;
        } else if (g == SUBLEVEL_WATER_CITY) {
            if (mTargetPos.y < 0)
                return;
            b = sPauseViewBoundsWaterCity;
        }
    }

    z = f->z;
    y = f->y;
    y = y + mTargetPos.y;
    v1->x = f->x;
    v1->y = y >> 1;
    v1->z = z;
    ang = Vec3_HorzAngle(v1, &mTargetPos);

    v2->y = mTargetPos.y + 0x8f7690;
    v2->x = mTargetPos.x + FX_MUL(FX_SinIdx(ang >> 4), 0x15a6f80);
    v2->z = mTargetPos.z + FX_MUL(FX_CosIdx(ang >> 4), 0x15a6f80);

    if (b != 0) {
        {
            int lo = b[1];
            int hi = b[0];
            int x = v2->x;
            if (x >= lo) {
                if (x <= hi)
                    hi = x;
                lo = hi;
            }
            v2->x = lo;
        }
        {
            int lo = b[3];
            int hi = b[2];
            int x = v2->z;
            if (x >= lo) {
                if (x <= hi)
                    hi = x;
                lo = hi;
            }
            v2->z = lo;
        }
    }

    *out = 0xe38 ;
    gClipper.SetProjection(mAspect, *out, mNear, mFar);
    mFlags &= ~CAM_FLAG_UNDERWATER;
}

int dCamera_c::DefaultState_Init() {
    mMode = &sCameraModeDefault;
    return 1;
}

static inline int CheckMode(void) {
    return gGameMode == 1;
}

static inline s32 CollisionCeiling(dBgCh_Lin &line, s32 floorHeight) {
    Vector3 pos = line.GetClsnPos();
    s32 height = pos.y - FX32_CONST(128);
    if (height < floorHeight)
        height = floorHeight;
    return height;
}

static inline void SetCollisionPosition(dCamera_c *cam, dBgCh_Lin &line) {
    cam->mWallPos = line.GetClsnPos();
}

static inline void MoveCameraPosition(dCamera_c *cam, const Vector3 &offset) {
    Vector3 pos;
    Vec3_Add(&pos, &cam->lookAt, &offset);
    cam->pos = pos;
}

static inline s32 LimitCameraCeiling(dBgCh_Lin &line, Vector3 &endpoint, s32 ceiling) {
    Vector3 pos = line.GetClsnPos();
    endpoint.y = pos.y;
    if (ceiling > pos.y - FX32_CONST(128))
        ceiling = pos.y - FX32_CONST(128);
    return ceiling;
}

static inline s32 LimitMidpointCeiling(dBgCh_Lin &line, Vector3 &endpoint, s32 ceiling) {
    Vector3 pos = line.GetClsnPos();
    endpoint.y = pos.y - FX32_CONST(128);
    if (ceiling > endpoint.y)
        ceiling = endpoint.y;
    return ceiling;
}

s32 dCamera_c::UpdateDefaultCamera() {
    static s32 sPrevTurnInput;
    s32 lookAtGroundY;
    s32 nearDist;
    s32 farDist;
    s32 minY;
    s32 prevDist;
    u16 pitch;
    struct CamMode *mode;
    CamViewObj *view;
    s32 framing;
    s32 dist;
    s32 minRise;
    s32 maxRise;
    struct Vector3 targetMove;
    struct Vector3 offset;
    s32 r7;
    s32 r6;
    s32 sb;
    s32 r4;
    s16 sba;
    s32 r5;
    s32 fp;
    u32 goalY;
    struct CamMode *m;
    s32 t0;
    s32 turnInput;
    s16 diff;
    s32 ceil;

    if (mTargetPlayer == 0) {
        mAngleY = Vec3_HorzAngle(&lookAt, &pos);
    } else {
        mode = (mFlags & CAM_FLAG_HOLD_MODE) ? &sCameraModeHold : mMode;
        Vec3_Sub(&targetMove, &mTargetPlayer->mPos, &mTargetPos);
        mTargetPos = mTargetPlayer->mPos;
        r7 = Vec3_HorzLen(&targetMove);
        view = 0;
        framing = 0;
        if (mFocusActor != 0) {
            framing = 1;
            mFramedActor = 0;
            mLookTargetPos = mFocusActor->mPos;
            mFocusDist = CAM_FRAMING_DIST;
        }
        r6 = ChooseAreaMode(&mTargetPos, (int *)&view, (int *)&mode, &framing);
        r4 = 0;
        if (framing != 0) {
            r4 = FX32_ONE;
            VEC_Subtract(&mLookTargetPos, &mTargetPos, &mLookTargetPos);
        }
        ApproachAsymptoticMinStep(&mFocusBlend, r4, 0x100, 0x80, 0x10);

        fp = mode->flags;
        r4 = mode->minDist;
        r5 = mode->posDist;
        if ((fp & 1) == 0 && (mFlags & CAM_FLAG_ZOOMED_OUT) != 0) {
            r4 = FX_MUL(r4, CAM_FAR_SCALE);
            r5 = FX_MUL(r5, CAM_FAR_SCALE);
        }
        if (CheckMode() && (fp & CAMMODE_FLAG_STAR_ZOOM) != 0 && IsTargetNearStarMarker() != 0) {
            r4 = FX_MUL(r4, CAM_STAR_ZOOM_SCALE);
            r5 = FX_MUL(r5, CAM_STAR_ZOOM_SCALE);
        }
        if (mFlags & CAMERA_FLAG_MEGA) {
            r4 = FX_MUL(r4, CAM_FAR_SCALE);
            r5 = FX_MUL(r5, CAM_FAR_SCALE);
        }

        t0 = mFocusDist - r4;
        fp = ScaleDistByFov(r4 + FX_MUL(t0, mFocusBlend));
        if (framing != 0) {
            r4 = fp;
        } else {
            if (r5 < 0)
                r5 = -r5;
            r4 = ScaleDistByFov(r5);
        }
        lookAtGroundY = UpdateFollowLookAt(&mTargetPos, r6, (char *)mode, r7);
        turnInput =
            gControllerInputs[gActivePlayerSlot].pressed & (CAM_BUTTON_BEHIND | CAM_BUTTON_TURN);
        if (mFocusActor != 0) {
            mAngleY = Vec3_HorzAngle(&lookAt, &pos);
        } else if (mode == &sCameraMode8Directions) {
            Mode8DirectionsCamera(view);
            turnInput = 0;
        } else if (mode == &sCameraModeFixed) {
            UpdateFixedCamera(view, r6);
        } else if ((mFlags & CAM_FLAG_KEEP_AREA) == 0) {
            if (mode == &sCameraModeSpiralStairs) {
                UpdateSpiralStairsCamera(view, r6);
            } else if (mode == &sCameraModeParallelTracking) {
                UpdateParallelTrackingCamera(view, r6);
            } else {
                mFlags |= CAM_FLAG_USER_TURN;
                nearDist = ScaleDistByFov(mode->nearDist);
                farDist = ScaleDistByFov(mode->farDist);
                if (view != 0 && view->type == VIEW_TYPE_8_DIRECTIONS) {
                    if (view->p1 == 0) {
                        SetVec(pos, view->x << 12, view->y << 12, view->z << 12);
                    } else {
                        s16 a = (view->angleY + DEG(180));
                        if (mTargetAngleY != a) {
                            mTargetAngleY = a;
                            mTurningToTarget = 1;
                        }
                    }
                } else {
                    if (mTurningToTarget == 0) {
                        mTargetAngleY += DEG(180);
                    }
                }
                Vec3_Sub(&offset, &pos, &lookAt);
                dist = VEC_Mag(&offset);
                {
                    minY = CAM_HEIGHT_NONE;
                    Vector3 probe(mTargetPos.x, mTargetPos.y + FX32_CONST(1000), mTargetPos.z);
                    Vector3 wallFrom;
                    Vector3 wallNormal;
                    ceil = CAM_CEIL_NONE;
                    sb = mTargetPos.y + CAM_TARGET_HEAD;
                    {
                        dBgCh_Lin line;
                        PrepareBgCh(line);
                        line.SetObjAndLine(mTargetPos, probe, 0);
                        if (line.DetectClsn() != 0) {
                            ceil = CollisionCeiling(line, sb);
                        }
                        if ((mFlags & CAM_FLAG_HOLD_MODE) == 0 && (mode->flags & CAMMODE_FLAG_WALL_CHECK) != 0) {
                            SetVec(wallFrom, mTargetPos.x, sb, mTargetPos.z);
                            if (sb <= ceil) {
                                line.SetObjAndLine(wallFrom, pos, 0);
                                if (line.DetectClsn() != 0) {
                                    line.surface.CopyNormalTo(wallNormal);
                                    SetCollisionPosition(this, line);
                                    mWallNormal = wallNormal;
                                    t0 = wallNormal.y;
                                    if (t0 < 0)
                                        t0 = -t0;
                                    if (t0 > CAM_WALL_MAX_NORMAL_Y) {
                                        mFlags |= (CAM_FLAG_WALL_REVERSE | CAM_FLAG_WALL_STEEP);
                                    } else {
                                        Vector3 wallHit = line.GetClsnPos();
                                        sba = cstd::atan2(wallNormal.x, wallNormal.z) + DEG(180);
                                        diff = sba - mAngleY;
                                        sba += (diff < 0) ? DEG(90) : -DEG(90);
                                        if (mTurningToTarget != 0) {
                                            if (AngleDiff(sba, mTargetAngleY) >= DEG(90))
                                                sba = mTargetAngleY;
                                        }
                                        mTargetAngleY = sba;
                                        mTurningToTarget = 1;
                                        t0 = (s16)(mAngleY - mTargetAngleY);
                                        if (turnInput & CAM_BUTTON_TURN_LEFT)
                                            t0 = (s16)(-t0);
                                        if (t0 > 0)
                                            turnInput = 0;
                                        mFlags |= CAM_FLAG_WALL_HIT;
                                    }
                                }
                            }
                        }
                        Vector3 mid;
                        Vector3 midAbove;
                        if (turnInput != 0) {
                            if (turnInput & CAM_BUTTON_BEHIND)
                                Sound_PlayBank2_2D(NCS_SE_SYS_CAMERA_CHANGE);
                            mTurningToTarget = 0;
                        } else {
                            if (mTurningToTarget == 0) {
                                turnInput = gControllerInputs[gActivePlayerSlot].held &
                                            (CAM_BUTTON_BEHIND | CAM_BUTTON_TURN);
                            }
                        }
                        if (mFlags & CAM_FLAG_HOLD_MODE) {
                            if (dist > (s32)ScaleDistByFov(CAM_FRAMING_DIST))
                                mFlags &= ~CAM_FLAG_HOLD_MODE;
                        }

                        if (turnInput != 0 || mRecentering != 0 || mTurningToTarget != 0 ||
                            r7 <= nearDist || (sb = dist) < fp || sb <= farDist) {
                            sb = mAngleY;
                            mAngleY = Vec3_HorzAngle(&lookAt, &pos);
                            if (turnInput != 0 || mRecentering != 0) {
                                if ((turnInput & CAM_BUTTON_BEHIND) || mRecentering != 0) {
                                    if (turnInput != 0) {
                                        mBehindAngleY = mTargetPlayer->mAngle.y + DEG(180);
                                    }
                                    mRecentering = ApproachAngle(&mAngleY, mBehindAngleY, 4, DEG(11.25),
                                                                 DEG(5.625)) != 0;
                                    if (mRecentering != 0)
                                        mFlags |= CAM_FLAG_TURNING;
                                } else {
                                    if (turnInput & CAM_BUTTON_TURN_LEFT) {
                                        mAngleY -= DEG(5.625);
                                        mFlags |= CAM_FLAG_TURN_LEFT;
                                    } else {
                                        mAngleY += DEG(5.625);
                                        mFlags |= CAM_FLAG_TURN_RIGHT;
                                    }
                                }
                                turnInput = 0;
                            } else if (mTurningToTarget != 0) {
                                if (ApproachAngle(&mAngleY, mTargetAngleY, 0x10, DEG(2.8125), DEG(1.40625)) == 0)
                                    mTurningToTarget = 0;
                            } else {
                                m = mode;
                                if (m == &sCameraModeRadial || m == &sCameraModeRadialFar) {
                                    UpdateRadialCamera(view, r7);
                                } else if (framing == 0) {
                                    if (m == &sCameraModeSlide)
                                        t0 = mTargetPlayer->mPrevAngle.y;
                                    else
                                        t0 = mTargetPlayer->mAngle.y;
                                    t0 = (s16)(t0 + DEG(180));
                                    if (m == &sCameraModeGrabBowserTailTurn) {
                                        mAngleY = t0 + mBaseAngleOffset;
                                    } else if (dist <= farDist) {
                                        ApproachAngle(&mAngleY, t0, 0x14, DEG(8.4375), 0x28);
                                    } else if (m->flags & CAMMODE_FLAG_KEEP_YAW) {
                                        mAngleY = sb;
                                    } else if (r7 <= nearDist) {
                                        ApproachAngle(&mAngleY, t0, 0x14, DEG(0.55), 0x28);
                                    }
                                }
                            }

                            prevDist = dist;
                            if (dist > r4) {
                                if (r7 != 0 && mode == sCameraModes) {
                                    sb = cstd::atan2(targetMove.y, Vec3_HorzLen(&targetMove));
                                    if (sb < -CAM_PITCH_LIMIT)
                                        sb = -CAM_PITCH_LIMIT;
                                    else if (sb > CAM_PITCH_LIMIT)
                                        sb = CAM_PITCH_LIMIT;
                                    fp = Vec3_HorzLen(&offset);
                                    pitch = cstd::atan2(-offset.y, fp);
                                    ApproachAngle((s16 *)&pitch, sb, 0x20, DEG(11.25), 0);
                                    offset.y = FX_MUL(dist, -FX_SinIdx(pitch >> 4));
                                    t0 = FX_Div(FX_MUL(dist, FX_CosIdx(pitch >> 4)), fp);
                                    offset.x = FX_MUL(offset.x, t0);
                                    offset.z = FX_MUL(offset.z, t0);
                                }
                                ApproachAsymptoticMinStep(&dist, r4, FX32_CONST(0.25), r7 + FX32_CONST(32), CAM_DIST_MIN_STEP);
                                Vec3_MulScalarInPlace(&offset, FX_Div(dist, prevDist));
                            } else if (dist < fp) {
                                ApproachAsymptoticMinStep(&dist, fp, FX32_CONST(0.25), r7 + FX32_CONST(32), CAM_DIST_MIN_STEP);
                                {
                                    s64 distanceSq = dist;
                                    distanceSq *= dist;
                                    distanceSq -= (s64)offset.y * offset.y;
                                    r7 = cstd::sqrt(distanceSq);
                                }
                                t0 = FX_Div(r7, Vec3_HorzLen(&offset));
                                offset.x = FX_MUL(offset.x, t0);
                                offset.z = FX_MUL(offset.z, t0);
                                mInputYawLag -= mAngleY - sb;
                            }
                            t0 = Vec3_HorzLen(&offset);
                            if (t0 < FX32_CONST(1))
                                t0 = FX32_CONST(1);
                            offset.z = t0;
                            offset.x = 0;
                            Vec3_RotateYAndTranslate(&pos, &lookAt, mAngleY, &offset);
                        } else {
                            if (sb > r4) {
                                ApproachAsymptoticMinStep(&dist, r4, FX32_CONST(0.25), r7 + FX32_CONST(32), CAM_DIST_MIN_STEP);
                                Vec3_MulScalarInPlace(&offset, FX_Div(dist, sb));
                                MoveCameraPosition(this, offset);
                            }
                        }
                        if (KeepPosOutOfWalls() != 0) {
                            if (mFlags & CAM_FLAG_TURNING) {
                                turnInput = 1;
                                mFlags &= ~CAM_FLAG_TURNING;
                            }
                        }
                        SetVec(probe, pos.x, pos.y + CAM_PROBE_RISE, pos.z);
                        line.SetObjAndLine(pos, probe, 0);
                        if (line.DetectClsn() != 0) {
                            ceil = LimitCameraCeiling(line, probe, ceil);
                        }
                        Vec3_Add(&mid, &pos, &lookAt);
                        Vec3_AsrInPlace(&mid, 1);
                        SetVec(midAbove, mid.x, mid.y + CAM_PROBE_RISE, mid.z);
                        line.SetObjAndLine(mid, midAbove, 0);
                        if (line.DetectClsn() != 0) {
                            ceil = LimitMidpointCeiling(line, midAbove, ceil);
                        }
                        s32 y = mTargetPos.y;
                        dBgCh_Gnd ground;
                        ground.mProbeHeight = FX32_CONST(1500);
                        PrepareBgCh(ground);
                        ground.SetObjAndPos(probe, 0);
                        if (mode > sCameraModes)
                            ground.StartDetectingWater();
                        sb = (ground.DetectClsn() != 0) ? ground.clsnY : y;
                        if (mode == &sCameraModeWaterSurface) {
                            if (sb < gWaterHeight)
                                sb = gWaterHeight;
                            goalY = sb + FX32_CONST(100);
                        } else {
                            goalY = sb;
                            if (sb < r6)
                                goalY = r6;
                            goalY =
                                goalY + ScaleHeightByFov(
                                            (r6 - lookAtGroundY) +
                                            ((mFlags & CAM_FLAG_ZOOMED_OUT) ? FX32_CONST(488) : FX32_CONST(312)));
                            if (mode->flags & CAMMODE_FLAG_KEEP_HEIGHT) {
                                if (pos.y > (s32)goalY)
                                    goalY = pos.y;
                            }
                            minRise = mode->minRiseSlope;
                            maxRise = mode->maxRiseSlope;
                            ApplyRiseSlopeFlags(&minRise, &maxRise);
                            offset.y = goalY - lookAt.y;
                            if (mode == &sCameraModeFloat && targetMove.y < 0)
                                t0 = 0xa49;
                            else
                                t0 = minRise;
                            r6 = FX_MUL(dist, t0);
                            t0 = FX_MUL(dist, maxRise);
                            if (offset.y < r6)
                                goalY = lookAt.y + r6;
                            else if (offset.y > t0)
                                goalY = lookAt.y + t0;
                            if (gCurrentSublevel == SUBLEVEL_KOOPA2_BOSS) {
                                if (pos.y < sb + CAM_MIN_ABOVE_TARGET)
                                    pos.y = sb + CAM_MIN_ABOVE_TARGET;
                            }
                            if (ceil < sb + CAM_MIN_ABOVE_TARGET)
                                ceil = probe.y;
                            if (sb + CAM_MIN_ABOVE_TARGET > (s32)CAM_HEIGHT_NONE)
                                minY = sb + CAM_MIN_ABOVE_TARGET;
                        }
                        if (mode != &sCameraModeClimbLow && mode != &sCameraModeClimb &&
                            mode != &sCameraModeHeadstand) {
                            if ((s32)goalY < minY)
                                goalY = minY;
                            else if ((s32)goalY > ceil)
                                goalY = ceil;
                        }
                        ApproachAsymptoticMinStep(&pos.y, goalY, 0x300, FX32_CONST(20), 0x100);
                        mAngleY = Vec3_HorzAngle(&lookAt, &pos);
                    }
                }
            }
        }
        if (turnInput != 0) {
            if (sPrevTurnInput == 0)
                Sound_PlayBank2_2D(NCS_SE_SYS_BUZZER);
            sPrevTurnInput = turnInput;
        } else {
            sPrevTurnInput = 0;
            if (mFlags & CAM_FLAG_TURNING) {
                mTurnSound = Sound_PlayIfNotActive(mTurnSound, NCS_SEQARC_SYSTEM, NCS_SE_SYS_CAMERA_LV, 0);
            }
        }
    }
    mAngleX = Vec3_VertAngle(&lookAt, &pos);
    return 1;
}

int dCamera_c::WaterSurfaceState_Init() {
    SetMode(CAM_MODE_WATER_SURFACE);
    return 1;
}

int dCamera_c::UnderwaterState_Init() {
    this->SetMode(CAM_MODE_UNDERWATER);
    return 1;
}

int dCamera_c::FlyState_Init() {
    this->SetMode(CAM_MODE_FLY);
    return 1;
}

int dCamera_c::CarriedState_Init() {
    this->SetMode(CAM_MODE_CARRIED);
    return 1;
}

int dCamera_c::SpinState_Init() {
    this->SetMode(CAM_MODE_SPIN);
    return 1;
}

int dCamera_c::FloatState_Init() {
    this->SetMode(CAM_MODE_FLOAT);
    return 1;
}

int dCamera_c::ClimbState_Init() {
    this->SetMode(CAM_MODE_CLIMB);
    return 1;
}

int dCamera_c::SlideState_Init() {
    this->SetMode(CAM_MODE_SLIDE);
    return 1;
}

int dCamera_c::CameraZoomState_Init() {
    mMode = &sCameraModeZoom;
    mTurningToTarget = 1;
    mTargetAngleY = mTargetPlayer->mAngle.y + DEG(180);
    mFlags &= ~CAM_FLAG_HOLD_MODE;
    return 1;
}

int dCamera_c::CameraZoomState_Main() {
    Vector3 lookAtGoal;
    Vector3 delta;
    Vector3 src;

    src = sZoomTurnOffset;

    Vec3_RotateYAndTranslate(&lookAtGoal, &this->mTargetPlayer->mPos, this->mTargetPlayer->mAngle.y,
                             &src);

    if (this->mTurningToTarget != 0) {
        int arrived;

        Vec3_Sub(&delta, &this->mTargetPlayer->mPos, &this->mTargetPos);
        VEC_Add(&this->lookAt, &delta, &this->lookAt);
        VEC_Add(&this->pos, &delta, &this->pos);

        this->mTargetPos = this->mTargetPlayer->mPos;

        arrived = this->ApproachLookAtAndAngles(&lookAtGoal, this->mTargetAngleY, 0);
        if (arrived != 0)
            this->mTurningToTarget = 0;

        this->mLookAtOffset.x = 0;
        this->mLookAtOffset.z = 0;
    } else {
        s16 newAngle;
        s16 yawInput, pitchInput;
        s16 excess;
        int yawDelta;
        int clamped;
        s16 pitch;

        newAngle = this->mTargetPlayer->mAngle.y + DEG(180);
        this->mAngleY += newAngle - this->mTargetAngleY;
        this->mTargetAngleY = newAngle;

        this->lookAt = lookAtGoal;

        yawInput = gControllerInputs[gActivePlayerSlot].nx;
        this->mAngleY -= FX_MUL(yawInput, CAM_STICK_TURN_SCALE);

        yawDelta = (s16)(this->mAngleY - newAngle);
        if (yawDelta < -DEG(45)) {
            clamped = -DEG(45);
        } else {
            if (yawDelta > DEG(45)) {
                clamped = DEG(45);
            } else {
                clamped = yawDelta;
            }
        }
        excess = yawDelta - clamped;

        this->mTargetPlayer->mAngle.y += excess;
        this->mTargetAngleY += excess;

        pitchInput = gControllerInputs[gActivePlayerSlot].ny;
        this->mAngleX += FX_MUL(pitchInput, CAM_STICK_TURN_SCALE);

        pitch = this->mAngleX;
        if (pitch < -CAM_LOOK_PITCH_MAX) {
            pitch = -CAM_LOOK_PITCH_MAX;
        } else if (pitch > CAM_LOOK_PITCH_MAX) {
            pitch = CAM_LOOK_PITCH_MAX;
        }
        this->mAngleX = pitch;
    }

    this->ApproachDist(this->ScaleDistByFov(FX32_CONST(72)));
    this->mFlags |= CAM_FLAG_WALL_REVERSE;
    this->ClampPosAboveTarget();

    return 1;
}

int dCamera_c::TalkState_Init() {
    SaveCameraStateBeforeTalk();
    return CameraZoomState_Init();
}

int dCamera_c::TalkState_Main() {
    if (mTurningToTarget != 0) {
        Vector3 goal;
        Vector3 offset = sTalkTurnOffset;

        Vec3_RotateYAndTranslate(&goal, &mTargetPlayer->mPos, mTargetPlayer->mAngle.y, &offset);

        if (ApproachLookAtAndAngles(&goal, mTargetAngleY, 0) != 0) {
            mTurningToTarget = 0;
        }
    } else {
        s16 t1 = gControllerInputs[gActivePlayerSlot].nx;
        int scaled1 = FX_MUL(t1, CAM_STICK_TURN_SCALE);

        mAngleY -= scaled1;

        {
            s16 targetYaw = mTargetAngleY;
            s16 diff = (mAngleY - targetYaw);
            if (diff < -DEG(112.5))
                diff = -DEG(112.5);
            else if (diff > DEG(112.5))
                diff = DEG(112.5);
            mAngleY = (targetYaw + diff);
        }

        {
            s16 t2 = gControllerInputs[gActivePlayerSlot].ny;
            int scaled2 = FX_MUL(t2, CAM_STICK_TURN_SCALE);
            mAngleX += scaled2;
        }

        {
            s16 clamped = mAngleX;
            if (clamped < -CAM_LOOK_PITCH_MAX)
                clamped = -CAM_LOOK_PITCH_MAX;
            else if (clamped > CAM_LOOK_PITCH_MAX)
                clamped = CAM_LOOK_PITCH_MAX;
            mAngleX = clamped;
        }
    }

    {
        unsigned int dist = ScaleDistByFov(FX32_CONST(72));
        ApproachDist(dist);
    }
    ClampPosAboveTarget();
    return 1;
}

int dCamera_c::NoControlState_Init() {
    this->SetMode(CAM_MODE_NO_CONTROL);
    this->mStateTimer = 28;
    return 1;
}

void dCamera_c::NoControlState_Main() {
    if (DecIfAbove0_Short(&this->mStateTimer) == 0) {
        this->SetMode(CAM_MODE_NO_CONTROL_END);
    }
    this->UpdateDefaultCamera();
}

int dCamera_c::EnterCannonState_Init() {
    this->SetMode(CAM_MODE_ENTER_CANNON);
    return 1;
}

int dCamera_c::InsideCannonState_Init() {
    this->SetMode(CAM_MODE_INSIDE_CANNON);
    this->pos = this->mTargetPlayer->mPos;
    this->mBehindAngleY = this->mTargetPlayer->mAngle.y + DEG(180);
    this->mAngleY = this->mBehindAngleY;
    this->mTargetAngleY = 0;
    this->mAngleX = this->mTargetPlayer->mAngle.x;
    this->mInputScale = 0;
    return 1;
}

int dCamera_c::InsideCannonState_Main() {
    Vector3 v;
    int step;
    short prevTargetYaw, prevPitch;

    StartCannonViewWipe();
    this->UpdateInputScale();

    if (gControllerInputs[gActivePlayerSlot].mag != 0) {
        step = (gControllerInputs[gActivePlayerSlot].mode == 2) ? CAM_STICK_STEP_MODE2 : CAM_STICK_TURN_SCALE;
        prevTargetYaw = this->mTargetAngleY;
        {
            int a = this->GetScaledInputX();
            this->mTargetAngleY -= FX_MUL(step, a);
        }
        {
            int angle = this->mTargetAngleY;
            if (angle < -DEG(90))
                angle = -DEG(90);
            else if (angle > DEG(90))
                angle = DEG(90);
            this->mTargetAngleY = angle;
        }
        this->mAngleY = this->mBehindAngleY + this->mTargetAngleY;
        prevPitch = this->mAngleX;
        this->mAngleX += FX_MUL(step, this->GetScaledInputY());
        {
            int angle = this->mAngleX;
            if (angle < 0)
                angle = 0;
            else if (angle > DEG(79.997))
                angle = DEG(79.997);
            this->mAngleX = angle;
        }
        if (this->mTargetAngleY != prevTargetYaw || this->mAngleX != prevPitch) {
            this->mTurnSound = Sound_PlayIfNotActive(this->mTurnSound, NCS_SEQARC_SCENE, NCS_SE_SCL_THO_AIM, 0);
        }
    }

    SetVec(v, 0, 0, -FX32_CONST(640));
    Matrix4x3_FromTranslation(&gScratchMtx, this->pos.x, this->pos.y, this->pos.z);
    Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, this->mAngleY);
    Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, this->mAngleX);
    MTX_MultVec43(&v, &gScratchMtx, &this->lookAt);
    this->mTargetPlayer->mAngle.y = this->mAngleY - DEG(180);
    return 1;
}

int dCamera_c::LookAtExitState_Init() {
    this->SetMode(CAM_MODE_LOOK_AT_EXIT);
    return 1;
}

int dCamera_c::LookAtExitState_Main() {
    this->ApproachLookAtAndAngles(&this->mLookTargetPos, this->mTargetAngleY, 0);

    Vector3 goal;
    Vector3 offset = sLookAtExitOffset;

    Vec3_RotateYAndTranslate(&goal, this->mLookTarget, this->mTargetAngleY, &offset);

    ApproachLinear(this->mLookTargetPos, goal, FX32_CONST(8));

    this->ApproachDist(FX32_CONST(768.0));

    return 1;
}

int dCamera_c::FocusPlayerState_Init() {
    this->SetMode(CAM_MODE_FOCUS_PLAYER);
    Vector3 offset = sFocusPlayerPosOffset;
    Vec3_RotateYAndTranslate(&this->pos, &this->mTargetPos, this->mTargetPlayer->mAngle.y, &offset);
    return 1;
}

void dCamera_c::FocusPlayerState_Main() {
    this->mFocusActor = this->mTargetPlayer;
    this->mFlags |= CAM_FLAG_SNAP_POS;
    this->UpdateDefaultCamera();
}

int dCamera_c::ResetPathProgress() {
    this->mPathIndex = 0;
    this->mPathProgress = 0;
    return 1;
}

int dCamera_c::MoveAlongPaths() {
    int ok = 1;
    CutsceneSpline *posPath = this->mPosPath;

    if (posPath != 0) {
        ok = MovePointAlongSpline(&this->pos, &this->mPathIndex, &this->mPathProgress, posPath);
    }

    CutsceneSpline *lookAtPath = this->mLookAtPath;
    if (lookAtPath != 0) {
        if (MovePointAlongSpline(&this->lookAt, &this->mPathIndex, &this->mPathProgress,
                                 lookAtPath) == 0) {
            ok = 0;
        }
    }

    this->mAngleY = Vec3_HorzAngle(&this->lookAt, &this->pos);
    this->mAngleX = Vec3_VertAngle(&this->lookAt, &this->pos);

    this->UpdateTargetPos();
    return ok;
}

unsigned int dCamera_c::ScaleDistByFov(int x) {
    long long prod = x * (long long)mInvSinFov;
    long long sum = prod + CAM_FX_ROUND;
    unsigned int lo = sum;
    unsigned int hi = (sum >> 32);
    return (lo >> 12) | (hi << 20);
}

unsigned int dCamera_c::ScaleHeightByFov(int a) {
    unsigned long long prod = a * (unsigned long long)mInvCosFov;
    unsigned long long sum = prod + CAM_FX_ROUND;
    unsigned int lo = sum;
    unsigned int hi = (sum >> 32);
    return (lo >> 12) | (hi << 20);
}

int dCamera_c::IsTargetNearStarMarker() {
    int i;
    for (i = 0; i < CAM_NUM_STAR_MARKERS; i++) {
        dActor_c *marker = STAR_MARKERS[i];
        if (marker != 0) {
            if (Vec3_DistanceSquared(&mTargetPos.x, &marker->mPos.x) < CAM_STAR_MARKER_RANGE_SQ) {
                return 1;
            }
        }
    }
    return 0;
}

int Camera_EaseOutToward(void *cam, Vector3 *out, const Vector3 *target) {
    struct Vector3 offset;
    int len;
    int arrived;
    int remaining;
    Vec3_Sub(&offset, out, target);
    len = VEC_Mag(&offset);
    if (len == 0)
        return 1;
    remaining = len;
    arrived = ApproachAsymptoticMinStep(&remaining, 0, 0x200, FX32_CONST(64), FX32_CONST(8));
    Vec3_MulScalarInPlace(&offset, FX_Div(remaining, len));
    {
        struct Vector3 res;
        Vec3_Add(&res, target, &offset);
        *out = res;
    }
    return arrived == 0;
}

void dCamera_c::UpdateAngles() {
    mAngleY = Vec3_HorzAngle(&lookAt, &pos);
    mAngleX = Vec3_VertAngle(&lookAt, &pos);
}

int dCamera_c::ApproachLookAtAndAngles(Vector3 *target, int angleY, int angleX) {
    int moving;
    int angleMoving;
    moving = (Camera_EaseOutToward(this, &lookAt, target) != 1);
    UpdateAngles();
    angleMoving = ApproachAngle(&mAngleY, angleY, 8, DEG(90), DEG(0.703125));
    if (angleMoving != 0)
        moving = 1;
    angleMoving = ApproachAngle(&mAngleX, angleX, 8, DEG(90), DEG(0.703125));
    return (moving | angleMoving) == 0;
}

int dCamera_c::ApproachDist(int dist) {
    struct Vector3 v;
    int len;
    int r;
    Vec3_Sub(&v, &pos, &lookAt);
    len = VEC_Mag(&v);
    r = ApproachAsymptoticMinStep(&len, dist, 0x300, FX32_CONST(96), 0x200);
    SetVec(v, 0, 0, len);
    Matrix4x3_FromTranslation(&gScratchMtx, lookAt.x, lookAt.y, lookAt.z);
    Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, mAngleY);
    Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, mAngleX);
    MTX_MultVec43(&v, &gScratchMtx, &pos);
    return r == 0;
}

int dCamera_c::KeepPosOutOfWalls() {
    Vector3 v0;
    Vector3 dir1;
    Vector3 end1;
    Vector3 n1;
    Vector3 dir2;
    Vector3 end2;
    Vector3 n2;
    Vector3 diff;
    int vy;
    int vz;
    int vx;
    int scale;
    int len;
    int d;

    {
        dActor_c *p = mTargetPlayer;
        int b = p->actorID;
        b = b == CAM_ACTOR_ID_PLAYER;
        if (b != false) {
            if (((daPly_c *)p)->IsFallingOutOfLevel() != 0)
                return 0;
        }
    }

    scale = FX32_CONST(0.125);
    if (mFlags & (CAM_FLAG_WALL_HIT | CAM_FLAG_WALL_STEEP)) {
        SetVec(v0, mTargetPos.x, mTargetPos.y + CAM_TARGET_HEAD, mTargetPos.z);
        Vec3_Sub(&dir1, &pos, &v0);
        len = VEC_Mag(&dir1);
        if (len != 0) {
            Vec3_MulScalarInPlace(&dir1, FX_Div(FX32_CONST(256), len));
            Vec3_Add(&end1, &pos, &dir1);
            dBgCh_Lin rc1;
            PrepareBgCh(rc1);
            rc1.SetObjAndLine(end1, v0, 0);
            if (rc1.DetectClsn() != 0) {
                rc1.surface.CopyNormalTo(n1);
                if (VEC_DotProduct(&mWallNormal, &n1) > 0) {
                    mFlags &= ~CAM_FLAG_WALL_REVERSE;
                    return 0;
                }
                Vector3 cp1 = rc1.GetClsnPos();
                if (Vec3_Dist(&mWallPos, &cp1) < FX32_CONST(128)) {
                    mFlags &= ~CAM_FLAG_WALL_REVERSE;
                    return 0;
                }
                {
                    u32 f = mFlags;
                    if ((f & CAM_FLAG_WALL_HIT) && mTurningToTarget != 0 &&
                        !(f & (CAM_FLAG_WALL_REVERSE | CAM_FLAG_HOLD_MODE))) {
                        int a = cstd::atan2(n1.x, n1.z);
                        if (AngleDiff(a, cstd::atan2(mWallNormal.x, mWallNormal.z)) > DEG(135)) {
                            mTargetAngleY += DEG(180);
                            mFlags |= CAM_FLAG_WALL_REVERSE;
                        }
                    }
                }
            }
        }
        scale = FX32_CONST(1.0);
    }

    {
        u32 f = mFlags;
        if (f & (CAM_FLAG_WALL_REVERSE | CAM_FLAG_HOLD_MODE)) {
            SetVec(v0, mTargetPos.x,
                   (f & CAM_FLAG_HOLD_MODE) ? pos.y : CAM_TARGET_HEAD + mTargetPos.y, mTargetPos.z);
        } else {
            scale = FX32_CONST(1.0);
            v0 = mPrevPos;
        }
    }

    Vec3_Sub(&dir2, &pos, &v0);
    len = VEC_Mag(&dir2);
    if (len == 0) {
        mFlags &= ~CAM_FLAG_WALL_REVERSE;
        return 0;
    }
    Vec3_MulScalarInPlace(&dir2, FX_Div(FX32_CONST(96), len));
    Vec3_Add(&end2, &pos, &dir2);
    dBgCh_Lin rc2;
    PrepareBgCh(rc2);
    rc2.SetObjAndLine(v0, end2, 0);
    if (rc2.DetectClsn() == 0) {
        mFlags &= ~CAM_FLAG_WALL_REVERSE;
        return 0;
    }
    if (!(mFlags & (CAM_FLAG_WALL_REVERSE | CAM_FLAG_HOLD_MODE))) {
        int t;
        rc2.surface.CopyNormalTo(n2);
        t = n2.y;
        if (t < 0)
            t = -t;
        if (t > CAM_WALL_MAX_NORMAL_Y) {
            return 0;
        }
    }
    d = Vec3_Dist(&pos, &lookAt);
    Vec3_MulScalarInPlace(&dir2, scale);
    Vector3 cp2 = rc2.GetClsnPos();
    Vector3 np;
    Vec3_Sub(&np, &cp2, &dir2);
    pos = np;
    Vec3_Sub(&diff, &pos, &lookAt);
    if (VEC_Mag(&diff) >= d) {
        Vec3_MulScalarInPlace(&diff, FX_Div(d, VEC_Mag(&diff)));
        Vector3 cl;
        Vec3_Add(&cl, &lookAt, &diff);
        pos = cl;
    }
    if (mTurningToTarget != 0 || mRecentering != 0) {
        mTurningToTarget = 0;
        mRecentering = 0;
    }
    mFlags &= ~CAM_FLAG_WALL_REVERSE;
    return 1;
}

int MovePointAlongSpline(Vector3 *pos, s16 *segment, s32 *progress, CutsceneSpline *spline) {
    short *seg = segment;
    int *progPtr = progress;
    int idx;
    CutsceneSplinePoint *elem;
    CutsceneSpline *path = spline;
    int i;
    Vector3 v[CAM_SPLINE_WINDOW];
    int lo, hi;
    int prog;

    idx = *seg;
    if (idx + CAM_SPLINE_WINDOW - 1 >= path->numPoints) {
        return 1;
    }

    elem = path->points + idx;

    if (elem[0].index < 0 || elem[1].index < 0 || elem[2].index < 0) {
        return 1;
    }

    for (i = 0; i < CAM_SPLINE_WINDOW; i++) {
        SetVec(v[i], elem[i].x << 12, elem[i].y << 12, elem[i].z << 12);
    }

    EvaluateCubicSpline(pos, *progPtr, &v[0], &v[1], &v[2], &v[3]);

    lo = 0;
    hi = 0;
    if (elem[1].speed != 0) {
        lo = FX_Inv(elem[1].speed << 12);
    }
    if (elem[2].speed != 0) {
        hi = FX_Inv(elem[2].speed << 12);
    }

    {
        int speedGap = hi - lo;
        prog = *progPtr;
        *progPtr = lo + FX_MUL(speedGap, prog) + prog;
    }

    if (*progPtr >= FX32_ONE) {
        *seg = *seg + 1;
        *progPtr -= FX32_ONE;
    }

    return 0;
}

int dCamera_c::UpdateInputScale() {
    s16 dest = gControllerInputs[gActivePlayerSlot].mag;
    return ApproachLinear2(this->mInputScale, dest, dest != 0 ? CAM_INPUT_SCALE_SLOW : FX32_CONST(0.25));
}

short dCamera_c::GetScaledInputX() {
    short axis = gControllerInputs[gActivePlayerSlot].nx;
    short scale = this->mInputScale;
    return FX_MUL(axis, scale);
}

short dCamera_c::GetScaledInputY() {
    short axis = gControllerInputs[gActivePlayerSlot].ny;
    short scale = this->mInputScale;
    return FX_MUL(axis, scale);
}

void dCamera_c::UpdateTargetPos() {
    dActor_c *player;
    Vector3 offset;

    player = mTargetPlayer;
    if (player == 0) {
        return;
    }
    const Vector3 &playerPos = player->mPos;
    mTargetPos = playerPos;
    Vec3_Sub(&offset, &lookAt, &mTargetPos);
    mLookAtOffset = offset;
    mFocusBlend = 0;
}

void dCamera_c::ClampPosAboveTarget() {
    int limit = mTargetPos.y + CAM_MIN_ABOVE_TARGET;
    if (pos.y < limit) {
        pos.y = limit;
    }
}

void dCamera_c::PrepareBgCh(dBgCh &bgCh) {
    daPly_c *owner;
    enum Bool isType;
    bgCh.StopIgnoringVanishSurfaces();
    owner = (daPly_c *)mTargetPlayer;
    isType = (enum Bool)(owner->actorID == CAM_ACTOR_ID_PLAYER);
    if (isType && owner->mIsVanish != 0) {
        bgCh.StartIgnoringVanishSurfaces();
    }
    bgCh.EnableCameraMode();
}

typedef int (CamPmfHost::*CamScriptOp)(unsigned char *, int, int);

extern CamScriptOp sCamOp_SetLookAtFromRecord, sCamOp_SetPosFromRecord, sCamOp_SetLookAtAndPosFromRecord, sCamOp_SetFovFromRecord, sCamOp_ApproachFov,
    sCamOp_ExpandViewport, sCamOp_FollowPaths, sCamOp_ClampLookAtAboveScriptPlayer, sCamOp_SetLookAtBehindScriptPlayer, sCamOp_ApproachHeightsAboveDemoActor, sCamOp_SetLookAtAboveDemoActor,
    sCamOp_AddDemoActorHeightToPos, sCamOp_FollowPathsAboveDemoActor, sCamOp_SetScriptParam, sCamOp_ApproachScriptParam, sCamOp_ApproachLookAt, sCamOp_ApproachPos,
    sCamOp_CutsceneDanceFlyAwayStart, sCamOp_ApproachLookAtFromPlayer, sCamOp_FocusInFrontOfMario, sCamOp_ApproachOrbit, sCamOp_CutscenePanCvar9, sCamOp_RotateAndMoveVec3f,
    sCamOp_ApproachFovAngle, sCamOp_CutsceneDanceShakeFov, sCamOp_CutsceneDanceCloseupStart, sCamOp_CutsceneDanceCloseupFlyAbove, sCamOp_CutsceneKeyDanceJumpCvar, sCamOp_CutsceneGrandStarStart,
    sCamOp_CutsceneGrandStarFrontOfMario, sCamOp_CutsceneGrandStarFocusMario, sCamOp_CutsceneGrandStarMarioJump, sCamOp_CutsceneGrandStarAccelCvar2, sCamOp_CutsceneGrandStarApproachMario, sCamOp_CutsceneGrandStarMoveCvar2,
    sCamOp_CutsceneGrandStarFlyStart, sCamOp_CutsceneGrandStarFlyMoveToMario, sCamOp_CutsceneGrandStarFlyMarioOffscreen, sCamOp_CutsceneGrandStarFlyAppCvars;

int RunCameraCommand(dCamera_c *cam, u8 *command, int first, int last) {
    static CamScriptOp sScriptOps[CAM_NUM_SCRIPT_OPS] = {
        sCamOp_SetLookAtFromRecord, sCamOp_SetPosFromRecord, sCamOp_SetLookAtAndPosFromRecord, sCamOp_SetFovFromRecord, sCamOp_ApproachFov, sCamOp_ExpandViewport,
        sCamOp_FollowPaths, sCamOp_ClampLookAtAboveScriptPlayer, sCamOp_SetLookAtBehindScriptPlayer, sCamOp_ApproachHeightsAboveDemoActor, sCamOp_SetLookAtAboveDemoActor, sCamOp_AddDemoActorHeightToPos,
        sCamOp_FollowPathsAboveDemoActor, sCamOp_SetScriptParam, sCamOp_ApproachScriptParam, sCamOp_ApproachLookAt, sCamOp_ApproachPos, sCamOp_CutsceneDanceFlyAwayStart,
        sCamOp_ApproachLookAtFromPlayer, sCamOp_FocusInFrontOfMario, sCamOp_ApproachOrbit, sCamOp_CutscenePanCvar9, sCamOp_RotateAndMoveVec3f, sCamOp_ApproachFovAngle,
        sCamOp_CutsceneDanceShakeFov, sCamOp_CutsceneDanceCloseupStart, sCamOp_CutsceneDanceCloseupFlyAbove, sCamOp_CutsceneKeyDanceJumpCvar, sCamOp_CutsceneGrandStarStart, sCamOp_CutsceneGrandStarFrontOfMario,
        sCamOp_CutsceneGrandStarFocusMario, sCamOp_CutsceneGrandStarMarioJump, sCamOp_CutsceneGrandStarAccelCvar2, sCamOp_CutsceneGrandStarApproachMario, sCamOp_CutsceneGrandStarMoveCvar2, sCamOp_CutsceneGrandStarFlyStart,
        sCamOp_CutsceneGrandStarFlyMoveToMario, sCamOp_CutsceneGrandStarFlyMarioOffscreen, sCamOp_CutsceneGrandStarFlyAppCvars};
    return (((CamPmfHost *)cam)->*sScriptOps[command[CAM_SCRIPT_OP_BYTE]])(command + CAM_SCRIPT_OP_BYTE + 1, first, last);
}

int dCamera_c::SetLookAtFromRecord(u8 *data) {
    SetVec(this->lookAt, ReadUnalignedShort(data) << 12, ReadUnalignedShort(data + 2) << 12,
           ReadUnalignedShort(data + 4) << 12);
    return 1;
}

s32 dCamera_c::SetPosFromRecord(u8 *data, int a, int b) {
    SetVec(this->pos, ReadUnalignedShort(data) << 12, ReadUnalignedShort(data + 2) << 12,
           ReadUnalignedShort(data + 4) << 12);
    return 1;
}

int dCamera_c::SetLookAtAndPosFromRecord(u8 *data, int a, int b) {
    this->SetLookAtFromRecord(data);
    return this->SetPosFromRecord(data + 6, a, b);
}

int dCamera_c::SetFovFromRecord(u8 *data) {
    this->mFovAngle = ReadUnalignedUshort(data);
    return 1;
}

int dCamera_c::ApproachFov(u8 *data) {
    short v1 = ReadUnalignedShort(data);
    short v2 = ReadUnalignedShort(data + 2);
    ApproachLinear2(this->mFovAngle, v1, v2);
    return 1;
}

int dCamera_c::ExpandViewport(u8 *src, int lo, int hi) {
    fx32 slope = FX_Div((gKuppaScriptFrame - lo) << 12, (hi - lo) << 12);
    this->mViewport[0] = (FX_MUL((src[0] << 12), slope) >> 12);
    this->mViewport[1] = (FX_MUL((src[1] << 12), slope) >> 12);
    this->mViewport[2] = ((FX_MUL(((src[2] - 0xff) << 12), slope) >> 12) + 0xff);
    this->mViewport[3] = ((FX_MUL(((src[3] - 0xbf) << 12), slope) >> 12) + 0xbf);
    this->mAspect = FX_Div(((this->mViewport[2] - this->mViewport[0]) + 1) << 12,
                           ((this->mViewport[3] - this->mViewport[1]) + 1) << 12);
    return 1;
}

int dCamera_c::FollowPaths(u8 *src, int id) {
    if (id == gKuppaScriptFrame) {
        this->ResetPathProgress();
        this->mLookAtPath = (CutsceneSpline *)ReadUnalignedInt(src);
        this->mPosPath = (CutsceneSpline *)ReadUnalignedInt(src + 4);
    }
    this->MoveAlongPaths();
    return 1;
}

int dCamera_c::ClampLookAtAboveScriptPlayer(u8 *data, int first) {
    daPly_c *a;
    int diff, val, target;
    if (first == gKuppaScriptFrame)
        this->savedLookAt.y = FX32_CONST(400);
    a = (daPly_c *)KuppaScript::FindScriptPlayer(0);
    diff = a->mPos.y - a->mGroundY;
    val = FX_MUL(diff, 0x1199);
    target = a->mGroundY + FX32_CONST(80) + val;
    ApproachAsymptotic(&this->savedLookAt.y, target, 0xa3, CAM_NO_STEP_LIMIT);
    if (this->lookAt.y < this->savedLookAt.y)
        this->lookAt.y = this->savedLookAt.y;
    return 1;
}

int dCamera_c::SetLookAtBehindScriptPlayer() {
    dActor_c *a;
    int diff, absdiff, val;
    Vector3 v;

    a = KuppaScript::FindScriptPlayer(0);
    diff = a->mPos.y - this->pos.y;
    SetVec(v, 0, FX32_CONST(80), diff);
    absdiff = diff < 0 ? -diff : diff;
    val = FX_MUL(absdiff, -0x199);
    v.z = val;
    if (val > -FX32_CONST(100))
        v.z = -FX32_CONST(100);
    if (diff > -FX32_CONST(768))
        Vec3_RotateYAndTranslate(&this->lookAt, &a->mPos, a->mAngle.y, &v);
    return 1;
}

int dCamera_c::ApproachHeightsAboveDemoActor() {
    dActor_c *actor = KuppaScript::FindDemoActor(DEMO_ACTOR_CAMERA_TARGET);
    Vector3 *pos = &actor->mPos;
    int v1 = pos->y;
    ApproachAsymptotic(&this->pos.y, v1 + FX32_CONST(35), 0x51, CAM_NO_STEP_LIMIT);
    int v2 = pos->y;
    ApproachAsymptotic(&this->lookAt.y, v2 + FX32_CONST(125), 0x266, CAM_NO_STEP_LIMIT);
    return 1;
}

int dCamera_c::SetLookAtAboveDemoActor() {
    dActor_c *obj = KuppaScript::FindDemoActor(DEMO_ACTOR_CAMERA_TARGET);
    Vector3 *base = &obj->mPos;

    SetVec(this->lookAt, base->x, base->y + this->mScriptParam, base->z);
    return 1;
}

int dCamera_c::AddDemoActorHeightToPos() {
    dActor_c *a;
    int *dst;

    a = KuppaScript::FindDemoActor(DEMO_ACTOR_CAMERA_TARGET);
    dst = &this->pos.y;
    *dst = *dst + a->mPos.y;
    return 1;
}

int dCamera_c::FollowPathsAboveDemoActor() {
    fx32 y;
    dActor_c *obj;

    y = this->pos.y;
    this->MoveAlongPaths();
    obj = KuppaScript::FindDemoActor(DEMO_ACTOR_CAMERA_TARGET);
    ApproachAsymptotic(&y, this->pos.y + obj->mPos.y, 0x11e, CAM_NO_STEP_LIMIT);
    this->pos.y = y;
    return 1;
}

int dCamera_c::SetScriptParam(u8 *data) {
    this->mScriptParam = ReadUnalignedSignedInt(data);
    return 1;
}

int dCamera_c::ApproachScriptParam(u8 *data) {
    int v1 = ReadUnalignedSignedInt(data);
    int v2 = ReadUnalignedSignedInt(data + 4);
    ApproachLinear(this->mScriptParam, v1, v2);
    return 1;
}

static inline void ApproachVecAsymptotic(Vector3 &cur, const Vector3 &goal, const Vector3 &rate) {
    ApproachAsymptotic(&cur.x, goal.x, rate.x, CAM_NO_STEP_LIMIT);
    ApproachAsymptotic(&cur.y, goal.y, rate.y, CAM_NO_STEP_LIMIT);
    ApproachAsymptotic(&cur.z, goal.z, rate.z, CAM_NO_STEP_LIMIT);
}

int dCamera_c::ApproachLookAt(u8 *data) {
    Vector3 goal;
    Vector3 rate;
    SetVec(goal, ReadUnalignedShort(data) << 12, ReadUnalignedShort(data + 2) << 12,
           ReadUnalignedShort(data + 4) << 12);
    SetVec(rate, ReadUnalignedShort(data + 6), ReadUnalignedShort(data + 8),
           ReadUnalignedShort(data + 0xa));
    ApproachVecAsymptotic(this->lookAt, goal, rate);
    return 1;
}

int dCamera_c::ApproachPos(u8 *data) {
    Vector3 goal;
    Vector3 rate;
    SetVec(goal, ReadUnalignedShort(data) << 12, ReadUnalignedShort(data + 2) << 12,
           ReadUnalignedShort(data + 4) << 12);
    SetVec(rate, ReadUnalignedShort(data + 6), ReadUnalignedShort(data + 8),
           ReadUnalignedShort(data + 0xa));
    ApproachVecAsymptotic(this->pos, goal, rate);
    return 1;
}

int CutsceneDanceFlyAwayStart(dCamera_c *cam) {
    int lvl;
    void *p;
    cam->mOrbitTargetYaw = 0;
    cam->mPitchOffset = 0;
    cam->mYawOffset = 0;
    p = cam->mFixedViewPos;
    if (p != 0) {
        cam->mOrbitTargetYaw = Vec3_HorzAngle((const Vector3 *)p, &cam->pos);
    }
    lvl = SublevelToLevel(gCurrentSublevel);
    if (lvl == COURSE_SNOW_MT && gLastCollectedStarId == 4) {
        StarDanceBoundYaw(cam, DEG(120.9375), DEG(11.25));
    } else if (lvl == COURSE_HIGH_MT && gLastCollectedStarId == 2) {
        StarDanceBoundYaw(cam, 0, DEG(11.25));
    } else if (lvl == COURSE_SNOW_LAND && gLastCollectedStarId == 1) {
        StarDanceBoundYaw(cam, DEG(45), DEG(11.25));
    } else if (lvl == COURSE_RAINBOW_CRUISE && gLastCollectedStarId == 3) {
        StarDanceBoundYaw(cam, 0, DEG(11.25));
    }
    return 1;
}

void ApproachVec3fAsymptotic(Vector3 *self, const Vector3 *src, int stepX, int stepY, int stepZ) {
    ApproachAsymptotic(&self->x, src->x, stepX, CAM_NO_STEP_LIMIT);
    ApproachAsymptotic(&self->y, src->y, stepY, CAM_NO_STEP_LIMIT);
    ApproachAsymptotic(&self->z, src->z, stepZ, CAM_NO_STEP_LIMIT);
}

extern "C" void ApproachVec3fAsymptoticUniform(void *dest, const Vector3 *src, int step) {
    ApproachVec3fAsymptotic((Vector3 *)dest, src, step, step, step);
}

extern "C" void Vec3fGetDistAndAngle(const Vector3 *v0, const Vector3 *v1, int *outDist,
                                     short *outVertAng, short *outHorzAng) {
    *outDist = Vec3_Dist(v0, v1);
    *outVertAng = Vec3_VertAngle(v1, v0);
    *outHorzAng = Vec3_HorzAngle(v0, v1);
}

extern "C" void Vec3fSetDistAndAngle(Vector3 *res, const Vector3 *trans, fx32 mag, short ang,
                                     short angY) {
    Vector3 v;
    unsigned idx = (unsigned short)ang >> 4;

    v.x = 0;
    v.y = FX_MUL(mag, FX_SinIdx(idx));
    v.z = FX_MUL(mag, FX_CosIdx(idx));
    Vec3_RotateYAndTranslate(res, trans, angY, &v);
}

int dCamera_c::ApproachLookAtFromPlayer(u8 *data) {
    struct Vector3 v;
    int b;
    SetVec(v, ReadUnalignedShort(data) << 12, ReadUnalignedShort(data + 2) << 12,
           ReadUnalignedShort(data + 4) << 12);
    b = data[6] << 4;
    VEC_Add(&v, &this->mTargetPlayer->mPos, &v);
    ApproachVec3fAsymptoticUniform(&this->lookAt, &v, b);
    return 1;
}

int FocusInFrontOfMario(dCamera_c *cam, u8 *rec) {
    Vector3 v;
    Vector3 res;
    dActor_c *owner;
    int step;
    SetVec(v, ReadUnalignedShort(rec) << 12, ReadUnalignedShort(rec + 2) << 12,
           ReadUnalignedShort(rec + 4) << 12);
    step = rec[6] << 4;
    owner = cam->mTargetPlayer;
    Vec3_RotateYAndTranslate(&res, &owner->mPos, owner->mAngle.y + DEG(180), &v);
    ApproachVec3fAsymptoticUniform(&cam->lookAt, &res, step);
    return 1;
}

int dCamera_c::ApproachOrbit(u8 *data) {
    fx32 distTarget = ReadUnalignedShort(data) << 12;
    int distStep = data[2] << 4;
    short vertTarget = ReadUnalignedShort(data + 3);
    short vertDiv = data[5];
    short horzTarget = ReadUnalignedShort(data + 6);
    if (horzTarget == -1)
        horzTarget = this->mOrbitTargetYaw;
    Camera_ApproachOrbitAroundTarget(this, distTarget, distStep, vertTarget, vertDiv, horzTarget, data[8]);
    return 1;
}

int CutscenePanCvar9(dCamera_c *cam, u8 *data, int frame) {
    int dist;
    short vert, horz;
    if (frame == gKuppaScriptFrame) {
        cam->savedLookAt = cam->lookAt;
    }
    cam->mPitchOffset -= ReadUnalignedShort(data);
    cam->mYawOffset += ReadUnalignedShort(data + 2);
    Vec3fGetDistAndAngle(&cam->pos, &cam->savedLookAt, &dist, &vert, &horz);
    vert = (vert + cam->mPitchOffset);
    horz = (horz + cam->mYawOffset);
    Vec3fSetDistAndAngle(&cam->lookAt, &cam->pos, dist, vert, horz);
    return 1;
}

int RotateAndMoveVec3f(dCamera_c *cam, u8 *p) {
    Vector3 *v = &cam->mTargetPlayer->mPos;
    int dist;
    short vert;
    short horz;

    Vec3fGetDistAndAngle(v, &cam->pos, &dist, &vert, &horz);
    dist = ReadUnalignedSignedInt(p) + dist;
    vert = (ReadUnalignedShort(p + 4) + vert);
    horz = (ReadUnalignedShort(p + 6) + horz);
    Vec3fSetDistAndAngle(&cam->pos, v, dist, vert, horz);
    return 1;
}

int dCamera_c::ApproachFovAngle(u8 *data) {
    short v = ReadUnalignedShort(data);
    unsigned char b = data[2];
    ApproachAngle(&this->mFovAngle, v, b, DEG(90), 0);
    return 1;
}

int CutsceneDanceShakeFov(dCamera_c *cam, u8 *data) {
    int v1 = ReadUnalignedShort(data);
    int v2 = ReadUnalignedShort(data + 2);
    int v3 = ReadUnalignedShort(data + 4);
    cam->SetFovShake(v1, v2, v3);
    return 1;
}

int CutsceneDanceCloseupStart(dCamera_c *cam) {
    dCamera_c *camera = cam;
    int lvl = SublevelToLevel(gCurrentSublevel);

    if (lvl == COURSE_KAIZOKU && gLastCollectedStarId == 5) {
        StarDanceBoundYaw(camera, 0, DEG(90));
    } else if (lvl == COURSE_WATER_LAND && gLastCollectedStarId == 1) {
        StarDanceBoundYaw(camera, DEG(180), DEG(112.5));
    }

    return 1;
}

int CutsceneDanceCloseupFlyAbove(dCamera_c *cam) {
    short amt = DEG(33.75);
    int level = SublevelToLevel(gCurrentSublevel);
    if ((level == COURSE_SNOW_LAND && gLastCollectedStarId == 6) || (level == COURSE_CLOCK_TOWER && gLastCollectedStarId == 4))
        amt = DEG(11.25);
    Camera_ApproachOrbitAroundTarget(cam, FX32_CONST(800), 0xcc, amt, 0x10, cam->mOrbitTargetYaw, 8);
    return 1;
}

int CutsceneKeyDanceJumpCvar(dCamera_c *cam, u8 *rec) {
    Vector3 v;
    Vector3 w;
    dActor_c *owner;
    short angle;
    Vector3 *pos;

    SetVec(v, ReadUnalignedShort(rec) << 12, ReadUnalignedShort(rec + 2) << 12,
           ReadUnalignedShort(rec + 4) << 12);
    SetVec(w, ReadUnalignedShort(rec + 6) << 12, ReadUnalignedShort(rec + 8) << 12,
           ReadUnalignedShort(rec + 0xa) << 12);

    owner = cam->mTargetPlayer;
    pos = &owner->mPos;
    angle = owner->mAngle.y + DEG(180);
    Vec3_RotateYAndTranslate(&cam->lookAt, pos, angle, &v);
    Vec3_RotateYAndTranslate(&cam->pos, pos, angle, &w);
    return 1;
}

int CutsceneGrandStarStart(dCamera_c *cam) {
    Vector3 offset = sGrandStarStartLookAtOffset;

    short angle = cam->mTargetPlayer->mAngle.y;
    angle = (angle + DEG(180));

    Vec3_RotateYAndTranslate(&cam->savedLookAt, &cam->mTargetPlayer->mPos, angle, &offset);

    cam->savedLookAt.y = FX32_CONST(457);
    return 1;
}

int CutsceneGrandStarFrontOfMario(dCamera_c *cam) {
    int dist;
    short vertAng;
    short horzAng;

    Vec3fGetDistAndAngle(&cam->mTargetPlayer->mPos, &cam->savedLookAt, &dist, &vertAng, &horzAng);
    Camera_ApproachOrbitAroundTarget(cam, dist, 0x199, vertAng, 0x20, (horzAng + DEG(25.3125)), 0x14);
    return 1;
}

int CutsceneGrandStarFocusMario(dCamera_c *cam) {
    Vector3 *base = &cam->mTargetPlayer->mPos;
    Vector3 src;
    SetVec(src, base->x, FX32_CONST(407) + ((base->y - FX32_CONST(307)) >> 1), base->z);
    ApproachVec3fAsymptotic(&cam->lookAt, &src, FX32_CONST(0.5), 0xccc, FX32_CONST(0.5));
    return 1;
}

int CutsceneGrandStarMarioJump(dCamera_c *cam) {
    int yaw = cam->mTargetPlayer->mAngle.y;
    yaw += DEG(180);
    cam->mTargetAngleY = yaw;
    SetVec(cam->savedLookAt, 0, 0, 0);
    return 1;
}

int CutsceneGrandStarAccelCvar2(dCamera_c *cam) {
    ApproachLinear(cam->savedLookAt.z, -FX32_CONST(40), FX32_CONST(2));
    cam->savedLookAt.x = -FX32_CONST(5);
    return 1;
}

int CutsceneGrandStarApproachMario(dCamera_c *cam) {
    ApproachLinear(cam->savedLookAt.z, 0, FX32_CONST(2));

    cam->savedLookAt.x = 0;

    Vector3 *target = &cam->mTargetPlayer->mPos;

    ApproachAsymptotic(&cam->pos.x, target->x, CAM_GRAND_STAR_FOLLOW_RATE, CAM_NO_STEP_LIMIT);
    ApproachAsymptotic(&cam->pos.z, target->z, CAM_GRAND_STAR_FOLLOW_RATE, CAM_NO_STEP_LIMIT);

    return 1;
}

int CutsceneGrandStarMoveCvar2(dCamera_c *cam) {
    short angle = cam->mTargetAngleY;
    Vec3_RotateYAndTranslate(&cam->pos, &cam->pos, angle, &cam->savedLookAt);
    return 1;
}

int CutsceneGrandStarFlyStart(dCamera_c *cam) {
    SetVec(cam->savedLookAt, 0, 0, 0);
    SetVec(cam->savedPos, 0, cam->lookAt.y - cam->mTargetPlayer->mPos.y, 0);
    cam->mScriptParam = 0;
    cam->mRampSpeed = 0;

    return 1;
}

int CutsceneGrandStarFlyMoveToMario(dCamera_c *cam) {
    Vector3 offset = sGrandStarFlyLookAtGoal;

    ApproachVec3fAsymptoticUniform(&cam->savedLookAt, &offset, 0xcc);
    ApproachLinear(cam->savedPos.y, 0, FX32_CONST(2));
    ApproachLinear(cam->savedPos.z, -FX32_CONST(200), 0x6aaa);
    return 1;
}

int CutsceneGrandStarFlyMarioOffscreen(dCamera_c *cam) {
    ApproachLinear(cam->mRampSpeed, FX32_CONST(15), 0x199);
    ApproachLinear(cam->savedLookAt.x, FX32_CONST(2000), cam->mRampSpeed);
    ApproachLinear(cam->savedLookAt.y, FX32_CONST(1200), cam->mRampSpeed / 10);
    ApproachLinear(cam->savedLookAt.z, FX32_CONST(1000), cam->mRampSpeed / 10);
    ApproachLinear(cam->savedPos.x, 0, cam->mRampSpeed);
    ApproachLinear(cam->savedPos.y, FX32_CONST(1200), cam->mRampSpeed >> 1);
    ApproachLinear(cam->savedPos.z, FX32_CONST(1000), cam->mRampSpeed * 10 / 15);
    return 1;
}

extern CamPmf sCameraDefaultStateInit, sCameraDefaultStateMain, sCameraWaterSurfaceStateInit, sCameraWaterSurfaceStateMain, sCameraUnderwaterStateInit,
    sCameraUnderwaterStateMain, sCameraFlyStateInit, sCameraFlyStateMain, sCameraCarriedStateInit, sCameraCarriedStateMain, sCameraSpinStateInit,
    sCameraSpinStateMain, sCameraFloatStateInit, sCameraFloatStateMain, sCameraClimbStateInit, sCameraClimbStateMain, sCameraSlideStateInit,
    sCameraSlideStateMain, sCameraCameraZoomStateInit, sCameraCameraZoomStateMain, sCameraNoControlStateInit, sCameraNoControlStateMain, sCameraEnterCannonStateInit,
    sCameraEnterCannonStateMain, sCameraInsideCannonStateInit, sCameraInsideCannonStateMain, sCameraLookTargetStateInit, sCameraLookTargetStateMain, sCameraBehindPlayerStateInit,
    sCameraBehindPlayerStateMain, sCameraLookAtExitStateInit, sCameraLookAtExitStateMain, sCameraTalkStateInit, sCameraTalkStateMain, sCameraFocusPlayerStateInit,
    sCameraFocusPlayerStateMain, sCameraGrabBowserTailStateInit, sCameraGrabBowserTailStateMain;

dCamera_c::State sCameraDefaultState = {sCameraDefaultStateInit, sCameraDefaultStateMain};
dCamera_c::State sCameraWaterSurfaceState = {sCameraWaterSurfaceStateInit, sCameraWaterSurfaceStateMain};
dCamera_c::State sCameraUnderwaterState = {sCameraUnderwaterStateInit, sCameraUnderwaterStateMain};
dCamera_c::State sCameraFlyState = {sCameraFlyStateInit, sCameraFlyStateMain};
dCamera_c::State sCameraCarriedState = {sCameraCarriedStateInit, sCameraCarriedStateMain};
dCamera_c::State sCameraSpinState = {sCameraSpinStateInit, sCameraSpinStateMain};
dCamera_c::State sCameraFloatState = {sCameraFloatStateInit, sCameraFloatStateMain};
dCamera_c::State sCameraClimbState = {sCameraClimbStateInit, sCameraClimbStateMain};
dCamera_c::State sCameraSlideState = {sCameraSlideStateInit, sCameraSlideStateMain};
dCamera_c::State sCameraCameraZoomState = {sCameraCameraZoomStateInit, sCameraCameraZoomStateMain};
dCamera_c::State sCameraNoControlState = {sCameraNoControlStateInit, sCameraNoControlStateMain};
dCamera_c::State sCameraEnterCannonState = {sCameraEnterCannonStateInit, sCameraEnterCannonStateMain};
dCamera_c::State sCameraInsideCannonState = {sCameraInsideCannonStateInit, sCameraInsideCannonStateMain};
dCamera_c::State sCameraLookTargetState = {sCameraLookTargetStateInit, sCameraLookTargetStateMain};
dCamera_c::State sCameraBehindPlayerState = {sCameraBehindPlayerStateInit, sCameraBehindPlayerStateMain};
dCamera_c::State sCameraLookAtExitState = {sCameraLookAtExitStateInit, sCameraLookAtExitStateMain};
dCamera_c::State sCameraTalkState = {sCameraTalkStateInit, sCameraTalkStateMain};
dCamera_c::State sCameraFocusPlayerState = {sCameraFocusPlayerStateInit, sCameraFocusPlayerStateMain};
dCamera_c::State sCameraGrabBowserTailState = {sCameraGrabBowserTailStateInit, sCameraGrabBowserTailStateMain};
