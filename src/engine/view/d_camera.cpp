//cpp
/* dCamera_c, the main camera, with its states and script ops.
 *
 * Its RTTI and vtable are _ZTS9dCamera_c, _ZTI9dCamera_c and
 * _ZTV9dCamera_c. ChangeState's mangling names the
 * nested State. The D1/D0 pair is its own TU
 * (src/engine/view/d_camera_dtor.cpp), outside this run.
 *
 * Below UpdateFollowLookAt sit the follow modes, states and script ops
 * (CutsceneGrandStarFlyMarioOffscreen..Mode8DirectionsCamera). They share this file's .data block
 * (the script-op member-function constants, the
 * mode records and the offset triples) and the controller records
 * (gControllerInputs) with UpdateFollowLookAt and up.
 *
 * leftovers:
 * - The func_0200* handlers whose names are not recovered keep their
 *   addresses. The ones the header declares are dCamera_c members; the rest
 *   stay free functions because they are reached as 8-byte member-function
 *   pointers: the script ops through the ROM .data constants named
 *   sCamOp_<target>, the state entries and ticks through the
 *   sCamera<State>Init/Main constants copied into the nineteen State
 *   records. Those records name their symbol,
 *   so making one a method is a config/arm9/symbols.txt + relocs.txt re-key
 *   rather than a body edit; it is left for a separate pass.
 * - The PMF class is the CamPmfHost shadow below: it exists only to give
 *   `int (Host::*)()` a class for those .data words.
 * - UpdateDefaultCamera keeps r4..r7, fp and sb: each holds several unrelated
 *   values in turn, and that reuse is what places them in registers.
 * - The mode records are still compared by address; the SetMode numbers are
 *   their indices in the table.
 * - The state table (sCameraDefaultState and on) is nineteen dCamera_c::State
 *   records defined at the bottom of this file; __sinit_d_camera.cpp copies their PMFs.
 * - CleanupResources keeps both null checks. The second is the inlined
 *   deleting destructor.
 */
#include "KuppaScript.h"
#include "dCamera_c.h"
#include "CutsceneSpline.h"
#include "daPly_c.h"
#include "dBgCh_Lin.h"
#include "dBgCh_Gnd.h"
#include "Memory.h"
#include "decl_common.h"
#include "decl_Particle.h"
#include "dClipper.h"
#include "cstd.h"
#include "math/Approach.h"
#include "PlayerInput.h"
#include "private/controller_input.h"
#include "PathPtr.h"
#include "Particle__System.h"
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_vec.h"
#include "nitro/fx/fx_trig.h"
#include "Sound.h"
#include "OAM.h"
#include "nitro/gx/g2.h"
#include "nitro/gx/g3_util.h"
#include "nitro/gx/g3imm_cmd.h"
#include "nitro/fx/fx_cp.h"
#include "sound_data.h"
#include "Sublevel.h"

#define CAM_NUM_SCRIPT_OPS      39    /* the entries of sScriptOps, indexed by the command byte */
#define CAM_SCRIPT_OP_BYTE      6     /* RunCameraCommand: the script op index is byte 6 of the command, its operands start at byte 7 */
#define CAM_GRAND_STAR_FOLLOW_RATE 0x28 /* pos.x and pos.z close 0x28/4096 of their gap to the player per frame */

#define CAMMODE_FLAG_STAR_ZOOM  0x2   /* minDist and posDist grow by CAM_STAR_ZOOM_SCALE near a star marker */
#define CAMMODE_FLAG_WALL_CHECK 0x8   /* UpdateDefaultCamera also sweeps the line from the target to pos for walls */
#define CAMMODE_FLAG_KEEP_YAW   0x100 /* UpdateDefaultCamera leaves mAngleY as it was this frame */
#define CAMMODE_FLAG_KEEP_HEIGHT 0x80 /* UpdateDefaultCamera never lowers the goal height below pos.y */
#define CAM_STAR_ZOOM_SCALE     0x14cc /* 1.2998 in fx32: the distance multiplier near a star marker */
#define CAM_PITCH_LIMIT         DEG(89.296875) /* the target motion pitch is clamped to +-this */
#define CAM_DIST_MIN_STEP       0x100 /* the smallest per-frame step of the distance approaches */
#define CAM_STICK_TURN_SCALE    0x200 /* stick axis * this / 4096 = angle added per frame */
#define CAM_STICK_STEP_MODE2    0x240 /* the same step with the controller in mode 2 */
#define CAM_FX_ROUND            0x800 /* half of 1 << 12: rounds the >> 12 of the FOV scaling to nearest */
#define CAM_NUM_STAR_MARKERS    12    /* the entries of STAR_MARKERS */
#define CAM_STAR_MARKER_RANGE_SQ 0x40000000LL /* (0x8000 raw fx32 = 8 units) squared */
#define CAM_SPLINE_WINDOW       4     /* a cutscene spline segment is cubic over four consecutive points */
#define CAM_INPUT_SCALE_SLOW    0xa0  /* mInputScale step while the stick is held */

#define CAM_FOV_BLEND_RATE      0x88  /* mFovBlend closes 0x88/4096 of its gap to 0 or 1.0 each frame */
#define CAM_ROLL_SHAKE_DECAY    0x10  /* mRollShake (an angle) shrinks by this per frame */
#define CAM_VIEW_SCALE_SHIFT    3     /* the view matrix is built at 1/8 of world scale */
#define CAM_VIEW_SCALE_ROUND    4     /* half of 1 << CAM_VIEW_SCALE_SHIFT: rounds the shift to nearest */
#define CAM_RETICLE_BLEND_BACK  (GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_BG2 | GX_WND_PLANEMASK_BG3 | GX_BLEND_PLANEMASK_BD)
#define CAM_RETICLE_EV_OBJ      0xc   /* cannon reticle sprite weight, sixteenths */
#define CAM_RETICLE_EV_BACK     6     /* backdrop weight under the reticle, sixteenths */
#define CAM_FOV_SHAKE_AMPLITUDE 0x360 /* mFovShake is scaled by cos(phase) * this/4096 */
#define CAM_SCALE_W_BOSS        0x10  /* G3i_PerspectiveW_ scaleW in the Bowser fight arena (SUBLEVEL_KOOPA3_BOSS) */
#define CAM_VIEW_PARAM_NONE     0xff  /* a view object or path byte of 0xff means "not set" */
#define CAM_HEIGHT_NONE         0x80000000 /* the lowest height: no floor found / floor not limited */
#define CAM_CEIL_NONE           0x7fffffff /* the highest height: no ceiling found */
#define CAMMODE_FLAG_KEEP_CHOSEN 0x4  /* ChooseModeForAreaType returns early, ChooseAreaMode keeps the record it chose */
#define CAMMODE_FLAG_USE_AREA   0x10  /* ChooseAreaMode falls back to mAreaMode and mViewObj */
#define CAMMODE_FLAG_NO_FRAMING 0x20  /* ChooseModeForAreaType skips its framing */
#define CAMMODE_FLAG_FIXED_RATE 0x40  /* UpdateFollowLookAt uses a fixed look-at speed */
#define CAM_FLAG_FIXED_LIMIT_BITS 0xc00 /* mFlags 0x400|0x800: sFixedCameraLimits uses its second distance */

/* The mode records SetMode picks from sCameraModes, named by the state or the
   call that sets them. */
#define CAM_MODE_UNDERWATER     0x00
#define CAM_MODE_WATER_SURFACE  0x01
#define CAM_MODE_CARRIED        0x02
#define CAM_MODE_SPIN           0x03
#define CAM_MODE_FLOAT          0x04
#define CAM_MODE_CLIMB_LOW      0x05
#define CAM_MODE_FLY            0x06
#define CAM_MODE_CLIMB          0x07
#define CAM_MODE_HEADSTAND      0x08
#define CAM_MODE_START          0x09 /* ResetCamera without an entrance view */
#define CAM_MODE_BEHIND_PLAYER  0x0a
#define CAM_MODE_SLIDE          0x10
#define CAM_MODE_NO_CONTROL     0x13
#define CAM_MODE_NO_CONTROL_END 0x14
#define CAM_MODE_ENTER_CANNON   0x17
#define CAM_MODE_INSIDE_CANNON  0x18
#define CAM_MODE_LOOK_AT_EXIT   0x1d
#define CAM_MODE_FOCUS_PLAYER   0x1f

/* CamViewObj::type, named by the mode record ChooseAreaMode picks for it. */
#define VIEW_TYPE_RADIAL            0
#define VIEW_TYPE_RADIAL_FAR        1
#define VIEW_TYPE_8_DIRECTIONS      2
#define VIEW_TYPE_FRAME_POINT       3 /* a point the camera frames with the player */
#define VIEW_TYPE_FIXED             4
#define VIEW_TYPE_SPIRAL_STAIRS     5
#define VIEW_TYPE_PARALLEL_TRACKING 6
#define VIEW_TYPE_FIXED_POS         7 /* InitResources copies it to mFixedViewPos */
#define VIEW_ID_NONE       0x3f /* the CLPS view id of a floor without one */
#define CAM_BYTE_MASK      0xff /* a CLPS camera-behaviour or view id is one byte */
#define CAM_SCREEN_MAX_X   0xff /* last pixel column of a DS screen */
#define CAM_SCREEN_MAX_Y   0xbf /* last pixel row of a DS screen */
#define CAM_SCREEN_CENTER_X 0x80
#define CAM_SCREEN_CENTER_Y 0x60
#define CAM_TURN_ARROW_LEFT_X  0x14 /* x of the left turn arrow, px */
#define CAM_TURN_ARROW_RIGHT_X 0xec /* x of the right turn arrow, px */
/* |normal.y| above this (45 degrees) is a floor or a ceiling, not a wall */
#define CAM_WALL_MAX_NORMAL_Y FX32_CONST(0.7071)
#define ENTRANCE_VIEW_NONE 0xf

/* The CLPS camera behaviour of the floor (ChooseModeForAreaType). */
#define CAM_AREA_FRAME        7
#define CAM_AREA_DEFAULT      8
#define CAM_AREA_8_DIRECTIONS 9

/* The weather effects Behavior keeps around the camera. */
#define WEATHER_PTCL_SNOW       0x112 /* kPtclSnowfall */
#define WEATHER_PTCL_RAIN       0xbc
#define WEATHER_PTCL_EX_WARIO_A 0x86
#define WEATHER_PTCL_EX_WARIO_B 0x87

/* The demo actor (param1) the cutscene script ops follow. */
#define DEMO_ACTOR_CAMERA_TARGET 0x13
#define CAM_ACTOR_ID_PLAYER      0xbf /* PROFILE_PLAYER (ProfileId.h), the player actors' actorID */

/* Defined at the bottom of this file; every use here only takes the address. */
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
/* Siblings below UpdateFollowLookAt (defined at the end of the file). */
extern int Camera_EaseOutToward(void *cam, Vector3 *out, const Vector3 *target);
extern s32 ApproachAsymptoticMinStep(s32 *p, s32 tgt, s32 rate, s32 lim, s32 step);
}

extern int StartWithFarCamera();
extern "C" {
/* Actor-table factory; the registry row names the bare symbol. */
extern dCamera_c *dCamera_c_classInit();
}

extern struct ViewObj *GetViewObj(int idx);

/* local extern: CalcLib.h clashes with this TU's C Vec3_HorzLen (int) and Vec3_MulScalarInPlace (void *) */
extern "C" s16 Vec3_HorzAngle(const Vector3 *v0, const Vector3 *v1);
extern s16 Vec3_VertAngle(const Vector3 *v1, const Vector3 *v0);
/* local extern: CalcLib.h clashes with this TU's C Vec3_HorzLen (int) and Vec3_MulScalarInPlace (void *) */
extern "C" int Vec3_HorzDist(const Vector3 *a, const Vector3 *b);
/* local extern: CalcLib.h clashes with this TU's C Vec3_HorzLen (int) and Vec3_MulScalarInPlace (void *) */
extern "C" int Vec3_HorzLen(const Vector3 *v);
extern "C" {
extern void Vec3_Add(VecFx32 *out, const VecFx32 *a, const VecFx32 *b);
extern void Vec3_Sub(Vector3 *out, const Vector3 *a, const Vector3 *b);
extern void Vec3_MulScalar(Vector3 *out, const Vector3 *in, int scale);
extern void Vec3_MulScalarInPlace(void *v, int s);
extern int *Vec3_LslInPlace(Vector3 *v, int sh);
extern int *Vec3_AsrInPlace(Vector3 *, int);
/* local extern: CalcLib.h clashes with this TU's C Vec3_HorzLen (int) and Vec3_MulScalarInPlace (void *) */
extern void Vec3_RotateYAndTranslate(Vector3 *out, const Vector3 *in, short angle,
                                     const Vector3 *src);
extern void MTX_MultVec43(void *dst, const Matrix4x3 *src, void *out);
}

/* local extern: CalcLib.h clashes with this TU's C Vec3_HorzLen (int) and Vec3_MulScalarInPlace (void *) */
extern "C" s32 Vec3_Dist(const VecFx32 *a, const VecFx32 *b);
extern "C" {
/* local extern: including math/MtxStack.h renumbers this TU's function-local
   statics (sScriptOps, sPrevTurnInput), whose numbered names symbols.txt
   records, so its matrix routines stay declared here. */
extern void Matrix4x3_FromRotationZ(void *m, int angle);
extern void MTX_Concat43(const Matrix4x3 *a, const Matrix4x3 *b, Matrix4x3 *out);
extern void MTX_Identity43_(Matrix4x3 *matrix);
}

/* Camera-side records used by the follow handlers. Ground and line queries
   use the real dBgCh_Gnd and dBgCh_Lin classes above. */
typedef struct Entry3 {
    int a, b, c;
} Entry3; /* sFixedCameraLimits: max distance, max distance with mFlags 0xc00, fraction */
extern Entry3 sFixedCameraLimits[];
/* The largest and smallest fx32 distances, 32768.0 and -32768.0: a mode record
   field that is never reached. */
#define CAM_DIST_UNLIMITED 0x07ffffff
#define CAM_DIST_NONE ((s32)0xf8000000)
/* The 0x28-byte mode record dCamera_c::mMode and mAreaMode point at, entry N
   of the table (SetMode). UpdateDefaultCamera calls it CamMode.
   Only the fields this file reads are named. */
typedef struct CamMode {
    /* UpdateDefaultCamera: below nearDist (ScaleDistByFov-scaled) of horizontal
       travel the camera turns toward the player's facing; within farDist of
       lookAt it swings faster. */
    s32 nearDist; /* 0x00 */
    s32 farDist;  /* 0x04 */
    /* The least and greatest rise of pos over lookAt per unit of distance
       (UpdateDefaultCamera, adjusted by ApplyRiseSlopeFlags). */
    s32 minRiseSlope; /* 0x08 */
    s32 maxRiseSlope; /* 0x0c */
    /* Scaled by ScaleHeightByFov and added to the target's y to place lookAt;
       UpdateFollowLookAt triples it while mFlags 0x20000 is set. */
    s32 lookAtHeight; /* 0x10 */
    /* Scaled by ScaleDistByFov; the z of the offset that, turned by the
       player's yaw, places lookAt from the target. */
    s32 lookAtDist; /* 0x14 */
    /* UpdateFollowLookAt moves lookAt.y linearly toward its goal while the rise
       is below this (ScaleHeightByFov-scaled), and lets it lag otherwise. */
    s32 followRise; /* 0x18 */
    /* The orbit distance UpdateDefaultCamera keeps pos beyond. */
    s32 minDist; /* 0x1c */
    /* The z of the offset that places pos from lookAt (SnapToPlayer,
       PlaceBehindTargetPlayer). */
    s32 posDist; /* 0x20 */
    /* UpdateState eases mFovAngle toward it. */
    s16 fovAngle; /* 0x24 */
    /* Mode flags. 0x4: ChooseModeForAreaType returns early and ChooseAreaMode keeps
       the record it chose; 0x10: ChooseAreaMode falls back to mAreaMode and
       mViewObj; 0x20: ChooseModeForAreaType skips its framing; 0x40: UpdateFollowLookAt
       uses the fixed rate 0x10000. ZoomOut refuses the far start while
       mAreaMode's bit 0 is set. */
    u16 flags; /* 0x26 */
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
/* GetViewObj record. type 2 gives the camera a yaw (angleY); p1 is a
   per-type parameter (a path id, a row of sFixedCameraLimits, or zero to jump
   straight to the view). */
typedef struct CamViewObj {
    u8 type;     /* 0x0 */
    u8 p1;       /* 0x1 */
    s16 x, y, z; /* 0x2 */
    u8 pad_8[2];
    s16 angleY; /* 0xa */
} CamViewObj;
/* The state objects carry member-function pointers back into the camera at
   +0 and +8; EnterState/UpdateState dispatch them through this shadow,
   which exists only to give the pointer-to-member a class. */
struct CamPmfHost;
typedef int (CamPmfHost::*CamPmf)();
struct CamState {
    CamPmf enter;
    CamPmf exec;
};
struct CamPmfHost {
    char pad138[0x138];
    CamPmf *pp;                     /* camera +0x138 == mState */
    char pad13c[0x154 - 0x13c];
    unsigned int flags;             /* camera +0x154 == mFlags */
};

/* A camera state: two CamPmf (enter at +0, execute at +8), plain-copied
   from the .data member-function constants (sCameraDefaultState and on, below). */
struct dCamera_c::State {
    CamPmf enter;
    CamPmf exec;
};

enum Bool { FALSE, TRUE };
/* Distances and limits that recur below, in fx32 unless noted. */
enum {
    CAM_FAR_SCALE = 0x1800,         /* 1.5: the zoomed-out follow distances */
    CAM_PROBE_RISE = 0x100000,      /* how far above a point the ceiling probes reach */
    CAM_TARGET_HEAD = 0x82500,      /* above the target's feet, where the wall checks start */
    CAM_MIN_ABOVE_TARGET = 0x25bc8, /* pos never sits lower than this over the floor it follows */
    CAM_FRAMING_DIST = 0xdfe60,     /* follow distance while an actor is being framed */
    CAM_LOOK_PITCH_MAX = 0x1c00,    /* angle units: the look-around pitch limit either way */
    CAM_NO_STEP_LIMIT = 0x7fffffff  /* ApproachAsymptotic's step cap, when there is none */
};
/* The controller-record bits the camera reads: the two turn buttons and the
   one that swings the camera round behind the player. */
enum {
    CAM_BUTTON_TURN_RIGHT = 0x100,
    CAM_BUTTON_TURN_LEFT = 0x200,
    CAM_BUTTON_TURN = CAM_BUTTON_TURN_LEFT | CAM_BUTTON_TURN_RIGHT,
    CAM_BUTTON_BEHIND = 0x4000
};
/* mFlags bits. The ones without a name here (0x80, 0x400, 0x800) are only
   read in this file, so nothing says what sets them. */
enum {
    CAM_FLAG_UNDERWATER = 0x1,    /* pos is below the water line (IsUnderwater) */
    CAM_FLAG_ZOOMED_OUT = 0x2,    /* the far view: follow distances grow by half */
    CAM_FLAG_SNAP_POS = 0x4,      /* place pos on its goal this frame instead of easing */
    CAM_FLAG_SCRIPT_HOLD = 0x8,   /* an actor holds the camera; treated like a running script */
    CAM_FLAG_STATE_LOCKED = 0x10, /* ChangeState refuses */
    CAM_FLAG_TURN_LEFT = 0x20,    /* turning; Render draws the matching arrow */
    CAM_FLAG_TURN_RIGHT = 0x40,
    CAM_FLAG_TURNING = CAM_FLAG_TURN_LEFT | CAM_FLAG_TURN_RIGHT,
    CAM_FLAG_KEEP_AREA = 0x400,   /* no setter in this file: ChooseAreaMode keeps the current area mode while it is up */
    CAM_FLAG_HOLD_MODE = 0x100,   /* keep following with sCameraModeHold until the player gets away */
    CAM_FLAG_WALL_STEEP = 0x200,  /* the wall between player and camera faces along the view */
    CAM_FLAG_USER_TURN = 0x1000,  /* this frame's mode takes the turn buttons (the HUD reads it) */
    CAM_FLAG_FOV_BLEND = 0x2000,  /* ease mFovBlend up to 1.0 rather than back to 0 */
    CAM_FLAG_TALK_SAVED = 0x4000, /* SaveCameraStateBeforeTalk has run */
    CAM_FLAG_TALK_RESTORE = 0x8000,  /* easing back to the saved view */
    CAM_FLAG_SLOPE_LOW = 0x10000,    /* floor asks for the low rise slope (SetRiseSlopeFlag) */
    CAM_FLAG_SLOPE_HIGH = 0x20000,   /* ...or the high one, with a tripled lookAt height */
    CAM_FLAG_WALL_HIT = 0x40000,     /* this frame's wall was hit at a glancing angle */
    CAM_FLAG_WALL_REVERSE = 0x80000, /* swinging round to the other side of a wall */
    /* Behavior clears these every frame. */
    CAM_FLAG_PER_FRAME = CAM_FLAG_SNAP_POS | CAM_FLAG_WALL_STEEP | CAM_FLAG_SLOPE_LOW |
                         CAM_FLAG_SLOPE_HIGH | CAM_FLAG_WALL_HIT
};

/* Allocation factory. new dCamera_c is the fBase constructor, the dBase and
 * dView vtables, the view-matrix clear, and the dCamera vtable. */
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

/* Actor 0xbf is PLAYER. */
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

/* Per-frame update: remember last frame's eye and target, run the camera state
 * and decay the shakes (unless a Kuppa script is driving the camera), keep the
 * level's weather particles around the eye, and track whether the eye has gone
 * below the water line. */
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

/* fx32 world position to the 1/8 scale the view matrix is built at, rounded.
 * The arguments are evaluated right to left, so z is computed first. */
static inline void ToCameraUnits(Vector3 &v) {
    SetVec(v, (v.x + CAM_VIEW_SCALE_ROUND) >> CAM_VIEW_SCALE_SHIFT, (v.y + CAM_VIEW_SCALE_ROUND) >> CAM_VIEW_SCALE_SHIFT, (v.z + CAM_VIEW_SCALE_ROUND) >> CAM_VIEW_SCALE_SHIFT);
}

/* Builds this frame's view: last frame's eye and target when the camera barely
 * moved (no sub-unit jitter), the FOV blend and fixed-view override, the
 * vertical, roll and FOV shakes, then the projection and the look-at matrix. */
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
                fov += (s16)FX_MUL(0xaaa /* 15 degrees of fov (65536 / 24) */ - fov, blend);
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
        scaleW = gDebugSettings[0x44 / 4]; // 0x44 / 4: word 17 of gDebugSettings, the debug scaleW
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

/* No-op override; the camera does nothing extra when flagged for destruction. */
void dCamera_c::OnPendingDestroy()
{
}

/* Frees the owned fixed-view-position record at 0x148 and reports success.
 * The doubled null check is the ROM's own guard followed by the inlined
 * deleting-destructor's, giving two consecutive `cmp r0,#0; beq`. */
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

/* Shake from a point (landings, bonks, ground pounds, boss steps): if the
 * point is within strength of pos, raise mShakeY to strength/distance scaled
 * by 0x9000, clamped to 0xc000.
 * Super Mario 64's set_pitch_shake_from_point is the likely counterpart: a
 * shake from a point that only reaches the camera within a maximum distance,
 * and only ever raises the current shake. The bodies differ, so the address
 * name stays. Here strength is that distance and the amount grows as the
 * point comes closer; there is no magnitude, decay or phase step, and the
 * shake is mShakeY's vertical offset rather than a pitch magnitude. */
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

/* Super Mario 64's set_fov_shake: a stronger shake replaces the current one
 * together with its decay and phase step; a weaker one is ignored. */
void dCamera_c::SetFovShake(int amplitude, int decay, int shakeSpeed) {
    short current;

    current = mFovShake;
    if (amplitude > current) {
        mFovShake = amplitude;
        mFovShakeDecay = decay;
        mFovShakePhaseStep = shakeSpeed;
    }
}

/* Starts the roll shake (mRollShake 0x180). Super Mario 64's
 * set_camera_roll_shake is the candidate, but that takes a magnitude, decay
 * and phase step and only raises the shake; this one sets a fixed magnitude
 * unconditionally, so the address name stays. */
void dCamera_c::StartRollShake() {
    mRollShake = DEG(2.109375);
}

/* Returns the under-water bit of mFlags MASKED, not normalised to 0/1 -- the
 * ROM's `and r0,r0,#1` is the whole body. */
int dCamera_c::IsUnderwater() const
{
    return mFlags & CAM_FLAG_UNDERWATER;
}

/* Moves lookAt and pos by the same offset. Its one caller is the endless
 * stairs warp, where Super Mario 64 calls warp_camera. That one also moves
 * Lakitu's goal and transition points and Mario's water level; dCamera_c
 * has none of those, so here the same operation is just these two adds. */
void dCamera_c::Warp(const Vector3 *offset) {
    VEC_Add(&lookAt, offset, &lookAt);
    VEC_Add(&pos, offset, &pos);
}

/* Requests from the player and the actors around it. Each one is for the
   local player's camera only, and most do nothing but switch state. */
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

/* Enters sCameraTalkState, whose init saves the camera for the talk
 * (SaveCameraStateBeforeTalk); sole caller is daPly_c::St_Talk_Main (talk variant 1). */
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

/* Called by daPly_c::St_TornadoSpin_Init, St_Owl_Init and St_Owl_Main, while
   the tornado or the owl carries the player. */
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

/* Called by daPly_c::St_Balloon_Init and St_WindCarry_Init, when the player
   floats up as balloon Mario or on an updraft. */
void dCamera_c::SetFloatState(unsigned char playerID) {
    if (playerID != gLocalPlayerId)
        return;
    ChangeState(&sCameraFloatState);
}

/* Called by daPly_c::St_Climb_Main while the player is below 0.7 of an
   unflagged pole's height: the climb state, but mode 5. */
void dCamera_c::SetClimbLowState(int playerID) {
    if (playerID == gLocalPlayerId) {
        ChangeState(&sCameraClimbState);
        SetMode(CAM_MODE_CLIMB_LOW);
    }
}

/* Called by daPly_c::St_Climb_Main on a pole flagged 0x1000000, or once the
   player is 0.7 of the way up. */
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

/* Enters sCameraNoControlState; sole caller is daPly_c::StartNoControlCamera, for every
 * no-control kind except the dance cutscenes. */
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

/* Stores the look target and enters sCameraLookTargetState, the follow state whose main aims at
 * the midpoint to mLookTarget. Callers are daPly_c::St_Talk_Main (variant 0, target
 * mStateTarget) and, with target 0 for the plain follow, daPly_c::UpdateEvent,
 * daPly_c::St_Owl_Main and daPly_c::UpdateCollectEnd. */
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

/* Put the camera behind the target player at once: lookAt ahead of the
   player by the mode's distance and height, pos behind lookAt, mLookAtOffset
   cleared, then take the camera area the player stands in (ChangeArea).
   Sole caller is daPly_c::St_Teleport_Main. */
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

    SetVec(mLookAtOffset, 0, 0xc3f9d, 0); // y of mLookAtOffset: 0xc3f9d = 195.98 units above the target, set before the area change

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

/* Enters sCameraFocusPlayerState, whose main sets mFocusActor to the target player; sole caller
 * is the daPly_c no-control step that stands the player still (StartCharacterIntro). */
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

/* Zoom out to the far view (sound 7). Refused, with 0, where the area's mode
   has flag 1. */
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

/* ...and back in to the near view (sound 6). */
void dCamera_c::ZoomIn(unsigned char playerID) {
    if (playerID == gLocalPlayerId) {
        mFlags &= ~CAM_FLAG_ZOOMED_OUT;
        Sound_PlayBank2_2D(NCS_SE_SYS_ZOOM_IN);
    }
}

/* Take the camera away from Behavior, as a running script does. The actor
   that asked gives it back by clearing the bit. */
void dCamera_c::SetFlag_3()
{
    /* Kept (#821 r83): `mFlags |= ...` and the value-local forms drop the
       ROM's separate `add r1,r0,#0x154` for the flags' address. */
    u32 *p = &mFlags;
    u32 v = *p | CAM_FLAG_SCRIPT_HOLD;
    *p = v;
    ((void (*)(u32))EndCannonViewWipe)(v);
}

/* Set the camera up when it is created (InitResources) or the player respawns
   (daPly_c::St_Respawn_Init): the viewport, aspect, near and far take their
   start values. With param1 0xf it starts in mode 9 behind the player; any
   other param1 names a view object, and the camera starts in mode 10 at that
   object's position, facing the way it faces. */
void dCamera_c::ResetCamera() {
    mViewport[0] = 0;
    mViewport[1] = 0;
    mViewport[2] = CAM_SCREEN_MAX_X;
    mViewport[3] = CAM_SCREEN_MAX_Y;
    mAspect = 0x1555 /* 4:3, the DS screen */;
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

/* Put the camera behind the target player with no easing, as SnapToPlayer
   does: lookAt the mode's lookAtDist ahead of him, pos posDist behind lookAt
   along his facing, but under the ceiling, the mode's height over the floor
   below it, and within FX32_CONST(1000) of lookAt's height. ResetCamera and
   GoBehindPlayerState_Init call it. */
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
        pos.y += ScaleHeightByFov(0x3c286); // 0x3c286: height of pos above the floor (ScaleHeightByFov-scaled), fx32 = 60.16 units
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

/* Remember the view before a talk moves it. Only the first call counts
   until the restore has finished. */
void dCamera_c::SaveCameraStateBeforeTalk()
{
    if (mFlags & CAM_FLAG_TALK_SAVED)
        return;
    savedLookAt = lookAt;
    savedPos = pos;
    mFlags |= CAM_FLAG_TALK_SAVED;
}

/* The other half of SaveCameraStateBeforeTalk: once EnterState has turned
   the save flag 0x4000 into 0x8000, UpdateState calls this every frame to ease
   lookAt and pos back to the saved pair, clearing 0x8000 when both arrive. */
void dCamera_c::RestoreCameraStateAfterTalk() {
    int lookDone = Camera_EaseOutToward(this, &lookAt, &savedLookAt);
    int posDone = Camera_EaseOutToward(this, &pos, &savedPos);

    if (posDone != 0 && lookDone != 0) {
        mFlags &= ~CAM_FLAG_TALK_RESTORE;
    }

    mAngleY = Vec3_HorzAngle(&lookAt, &pos);
    mAngleX = Vec3_VertAngle(&lookAt, &pos);
}

/* Swaps the state object; the PNS_5StateE mangling is the evidence for the
 * nested State. Flag 0x10 vetoes; a genuine change tears down the outgoing
 * state only when it is the one at sCameraInsideCannonState; the tail dispatch runs
 * regardless. */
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

/* Point mMode at record `index` of the mode table. */
void dCamera_c::SetMode(int index) {
    mMode = (CamMode *)(index * sizeof(CamMode) + (int)&sCameraModes);
}

/* State dispatch: honors the deferred-change flags, then calls the state's
 * +0 member-function pointer on the camera. */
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

/* Per-frame state tick: mFovAngle eases toward the mode record's +0x24
 * angle, then the state's +8 member-function pointer runs. */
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

/* The floor under the player asks for a rise slope, for this frame only:
   CLPS behaviour 0 the high one (CAM_FLAG_SLOPE_HIGH), anything else the low
   one (CAM_FLAG_SLOPE_LOW). Sole caller is daPly_c::GetCeilingGrateY. */
void dCamera_c::SetRiseSlopeFlag(unsigned char playerID, int clpsBehavior) {
    if (playerID != gLocalPlayerId)
        return;

    if (clpsBehavior == 0)
        mFlags |= CAM_FLAG_SLOPE_HIGH;
    else
        mFlags |= CAM_FLAG_SLOPE_LOW;
}

/* Replace both rise-slope limits (0xfffffd39 or 0xd1b) when SetRiseSlopeFlag
   asked this frame; callers are UpdateDefaultCamera and Mode8DirectionsCamera. */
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

/* Chooses the camera mode and view object from the floor under pos: the
 * target player's own floor record when it is the player (except in level
 * 0x1c), otherwise a ground check from up to 0x100 units above pos. Records
 * the choice in mAreaMode and mViewObj. Returns the player's ground height,
 * or the floor height when a type-4 view object takes over. Callers are
 * UpdateDefaultCamera and GoBehindPlayer. */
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
                if (((CamViewObj *)*outView)->p1 == 2) { // a view object with p1 == 2 snaps the camera when the fixed mode newly takes over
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

/* Picks *outMode for the camera-area type under the target (the ground's CLPS
 * camera behaviour) and its view object. Type 7, or an actor to frame, aims
 * mLookTargetPos midway between that point and pos at half their distance.
 * Otherwise the default follow mode maps the other area types to their modes.
 * Returns 0 when the current mode (flag 0x20) or mFlags 0x100 holds the mode.
 * Sole caller is ChooseAreaMode. */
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
        else if (areaType == 6) // CLPS camera behaviour 6
            *outMode = &sCameraModeForArea6;
        else if (areaType == 0xa) // CLPS camera behaviour 0xa
            *outMode = &sCameraModeForAreaA;
        else if (areaType == 0xb) // CLPS camera behaviour 0xb
            *outMode = &sCameraModeForAreaB;
        else if (areaType == CAM_AREA_8_DIRECTIONS)
            *outMode = &sCameraMode8Directions;
        else if (areaType == 2) // CLPS camera behaviour 2
            *outMode = &sCameraModeForArea2;
    }
    return 1;
}

/* Places lookAt for the follow modes: mode's look-at point ahead of the
 * target player, pulled in by walls and ceilings and lifted onto the ground,
 * eases mLookAtOffset toward it at speed, then moves lookAt.y within the
 * mode's followRise. Returns the ground height under that point. Callers are
 * UpdateDefaultCamera and GoBehindPlayerState_Main. */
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
                ApproachAsymptoticMinStep(&left, 0, 0x100, FX_MUL(speed, FX32_CONST(0.375)), FX32_CONST(1)); // 0x100: closes 1/16 of the remaining horizontal gap per frame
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

/* ---------------------------------------------------------------------------
 * The camera's states and script ops.
 *
 * The states run through the State records of the sCameraDefaultState table,
 * and the script ops through the member-function table RunCameraCommand
 * builds from the sCamOp_* constants. Their names are not recovered: both dispatches reach them as
 * the code words of the .data PMF constants, whose symbol is the address
 * label. The follow and placement helpers among them are dCamera_c members;
 * the rest stay free and take the camera as their first argument.
 * ------------------------------------------------------------------------- */

/* KuppaScript.cpp's readers of the script's unaligned operands and its
   lookups of the script's actors. */
dActor_c *KuppaScript::FindScriptPlayer(u32 character);
dActor_c *KuppaScript::FindDemoActor(u32 param1);

/* local extern: math/CalcLib.h spells the Vec3 helpers with const Vector3 *,
   which this file's VecFx32 callers cannot pass; only these two are taken
   from it. */
/* int target: a short parameter sign-extends and ApproachLookAtAndAngles /
   UpdateDefaultCamera no longer reproduce. C linkage matches the definition. */
extern "C" s32 ApproachAngle(s16 *cur, s32 target, s32 div, s32 band, s32 step);
extern "C" {
extern unsigned short DecIfAbove0_Short(unsigned short *p);
/* local extern: math/MtxStack.h declares these; see the matrix helpers above. */
extern void Matrix4x3_FromTranslation(Matrix4x3 *m, int x, int y, int z);
extern void Matrix4x3_ApplyInPlaceToRotationX(Matrix4x3 *m, short angle);
extern void Matrix4x3_ApplyInPlaceToRotationY(Matrix4x3 *m, short angle);

extern int NormalizeVec3IfNonZero(Vector3 *v);
/* The 64-bit squared distance between two points. */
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
/* The per-player controller records, indexed by gActivePlayerSlot: the
   camera reads the turn buttons (held, pressed), the camera-input scale (mag)
   and axes (nx, ny), and the control mode. */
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
/* The turn-by-buttons follow (mode sCameraMode8Directions), Super Mario 64's
   mode_8_directions_camera: the yaw is mBaseAngleY plus mBaseAngleOffset
   (s8DirModeBaseYaw plus s8DirModeYawOffset there), the 0x100/0x200 buttons
   step mBaseAngleOffset by 0x2000 (45 degrees) and button 0x4000 swings the
   camera behind the player. A type-2 view object supplies the base yaw at
   +0xa; its byte 1 zero means jump to it at once (snap mEasedAngleY and set
   mFlags bit 4, which places pos directly). */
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
        mRecentering = (ApproachAngle(&mEasedAngleY, mBehindAngleY, 4, DEG(5.625), DEG(1.40625)) != 0); // turn 1/4 of the gap, at most 5.625 degrees, at least 1.40625 degrees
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
            /* Here mStateTimer is the delay before a held turn button
               repeats. */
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
                    mStateTimer = 20; // frames before the next turn-button press is read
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
    ApproachAsymptoticMinStep(&pos.y, vout.y, 0x300, FX32_CONST(24), 0x100); // 0x300: closes 3/16 of the gap per frame; 0x100 is the least step
    vout.y = pos.y;
    if (ApproachLinear(pos, vout, behindHeld != 0 ? FX32_CONST(192) : FX32_CONST(64)) != 0 && behindHeld == 0) {
        mFlags &= ~CAM_FLAG_TURNING;
    }
    mAngleY = mEasedAngleY;
}

/* The orbit for modes sCameraModeRadial and sCameraModeRadialFar, the radial camera of
   Super Mario 64's update_radial_camera and radial_camera_move, which turn
   around the area's centre point: ease mAngleY, at a rate scaled by how far
   the player moved this frame, toward the yaw from the view object (the
   centre) to lookAt, pushed a step to the side the target player faces away
   from. With byte 0 and byte 1 both clear, a wall between lookAt and the
   object can take over the yaw (except in three levels). */
void dCamera_c::UpdateRadialCamera(CamViewObj *obj, int speed) {
    Vector3 v;
    s16 angle;
    u8 b0, b1;
    int step;
    int rate;

    SetVec(v, obj->x << 12, obj->y << 12, obj->z << 12);
    angle = Vec3_HorzAngle(&v, &lookAt);

    rate = 8; // default: FX_MUL(speed, 8) as the step of the yaw approach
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
            rate = (gCurrentSublevel == SUBLEVEL_EX_MARIO) ? 0x12 : 0xf; // multiplier of speed for the yaw step: 0x12 in the Mario Ex stage, 0xf elsewhere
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

/* The fixed-point follow (mode sCameraModeFixed), Super Mario 64's
   update_fixed_camera: place pos on the line from the view object's ground
   point (sFixedModeBasePosition there) to the target, at the fraction and
   distance limits of row p1 of sFixedCameraLimits, raised by 0x220000 less the
   distance when closer than that (the N64's 300 - distCamToFocus). */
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

/* The view-object orbit (mode sCameraModeSpiralStairs), Super Mario 64's
   update_spiral_stairs_camera: turn sSpiralStairsOffset by the yaw from the object
   (the staircase centre) to the target, held within 0x4000 (90 degrees) of
   the yaw from the object to pos, probe the floor 0.7 (0xb33) of the way out
   from lookAt, and lift the result 125 (0x7d000) above the floor below it. */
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

/* The path follow (mode sCameraModeParallelTracking), Super Mario 64's
   update_parallel_tracking_camera: keep pos on the path the view object's
   byte 1 names, abreast of lookAt, stepping mPathNode forward or back as
   lookAt passes a node, with the N64's 400 and 700 limits as 0x190000 and
   0x2bc000. */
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

/* Render's view while gGamePaused (in melonDS it runs, called from Render, on
   the course pause menu and not during play), from mFixedViewPos: v1 halfway
   up from the fixed point to the target, v2 far out and above the target on
   the bearing from v1, boxed by sPauseViewBoundsBombHei in level 6 and sPauseViewBoundsWaterCity
   in level 0x15. */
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

    v2->y = mTargetPos.y + 0x8f7690; // target-relative eye height: 2295.4 units
    v2->x = mTargetPos.x + FX_MUL(FX_SinIdx(ang >> 4), 0x15a6f80); // 0x15a6f80: horizontal radius (5543 units) of the eye around the target
    v2->z = mTargetPos.z + FX_MUL(FX_CosIdx(ang >> 4), 0x15a6f80); // same radius, along cos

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

    *out = 0xe38 /* 20 degrees of fov (65536 / 18) */;
    gClipper.SetProjection(mAspect, *out, mNear, mFar);
    mFlags &= ~CAM_FLAG_UNDERWATER;
}

/* Entry of the state SetDefaultState enters (sCameraDefaultState): mode sCameraModeDefault,
 * the area-chosen mode. */
int dCamera_c::DefaultState_Init() {
    mMode = &sCameraModeDefault;
    return 1;
}

/* UpdateDefaultCamera's helper. */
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

/* The per-frame follow (Super Mario 64's update_default_camera), the main of
   the default state and of the water, underwater, fly, spin, slide, climb,
   cannon-entry and bowser-tail states: track the target player, pick the
   mode record and view object for its area (ChooseAreaMode), hand the four
   special modes to their handlers, and otherwise orbit pos around lookAt at
   the mode's distances, turning from walls and keeping pos between the
   ground and the ceiling.
 *
 * Register-shaped locals keep their ROM register names. The compiler ranks a
 * reused local's later live ranges by the order the local was first assigned,
 * so the near limit reuses the mode-flags local and the far limit reuses the
 * rate/near-distance local; that reuse is what places them in fp and sl. */
s32 dCamera_c::UpdateDefaultCamera() {
    /* Last frame's turn buttons (turnInput at the bottom): Sound_PlayBank2_2D(NCS_SE_SYS_BUZZER) fires
       only on the frame they go from released to held. */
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
        ApproachAsymptoticMinStep(&mFocusBlend, r4, 0x100, 0x80, 0x10); // closes 1/16 of the gap per frame, at most 0x80, at least 0x10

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
        /* near limit -> fp (reuses the flags local), far limit -> r4 (reuses the
           near-distance local): both must be later live ranges of already-assigned
           locals for the allocator to colour them fp/sl. */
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
                        /* sb = dist is assigned inside the test: hoisting it above the if
                           re-lays the function (290 words differ). */
                        if (turnInput != 0 || mRecentering != 0 || mTurningToTarget != 0 ||
                            r7 <= nearDist || (sb = dist) < fp || sb <= farDist) {
                            sb = mAngleY;
                            mAngleY = Vec3_HorzAngle(&lookAt, &pos);
                            if (turnInput != 0 || mRecentering != 0) {
                                if ((turnInput & CAM_BUTTON_BEHIND) || mRecentering != 0) {
                                    if (turnInput != 0) {
                                        mBehindAngleY = mTargetPlayer->mAngle.y + DEG(180);
                                    }
                                    mRecentering = ApproachAngle(&mAngleY, mBehindAngleY, 4, DEG(11.25), // turn 1/4 of the gap, at most 11.25 degrees, at least 5.625 degrees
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
                                if (ApproachAngle(&mAngleY, mTargetAngleY, 0x10, DEG(2.8125), DEG(1.40625)) == 0) // turn 1/16 of the gap, at most 2.8125 degrees, at least 1.40625 degrees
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
                                        ApproachAngle(&mAngleY, t0, 0x14, DEG(8.4375), 0x28); // turn 1/20 of the gap, at most 8.4375 degrees, at least 0x28
                                    } else if (m->flags & CAMMODE_FLAG_KEEP_YAW) {
                                        mAngleY = sb;
                                    } else if (r7 <= nearDist) {
                                        ApproachAngle(&mAngleY, t0, 0x14, DEG(0.55), 0x28); // turn 1/20 of the gap, at most 0.55 degrees, at least 0x28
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
                                    ApproachAngle((s16 *)&pitch, sb, 0x20, DEG(11.25), 0); // turn 1/32 of the gap, at most 11.25 degrees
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
                                t0 = 0xa49; // 0xa49: the rise slope while the float mode is falling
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
                        ApproachAsymptoticMinStep(&pos.y, goalY, 0x300, FX32_CONST(20), 0x100); // closes 3/16 of the gap per frame, at least 0x100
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

/* The states' entry ops: each switches to mode record N of sCameraModes.
   This one is the entry of the state SetWaterSurfaceState enters
   (sCameraWaterSurfaceState). */
int dCamera_c::WaterSurfaceState_Init() {
    SetMode(CAM_MODE_WATER_SURFACE);
    return 1;
}

/* Entry of the state SetUnderwaterState enters (sCameraUnderwaterState). */
int dCamera_c::UnderwaterState_Init() {
    this->SetMode(CAM_MODE_UNDERWATER);
    return 1;
}

/* Entry of the state SetFlyState enters (sCameraFlyState). */
int dCamera_c::FlyState_Init() {
    this->SetMode(CAM_MODE_FLY);
    return 1;
}

/* Entry of the state SetCarriedState enters (sCameraCarriedState). */
int dCamera_c::CarriedState_Init() {
    this->SetMode(CAM_MODE_CARRIED);
    return 1;
}

/* Entry of the state SetSpinState enters (sCameraSpinState). */
int dCamera_c::SpinState_Init() {
    this->SetMode(CAM_MODE_SPIN);
    return 1;
}

/* Entry of the state SetFloatState enters (sCameraFloatState). */
int dCamera_c::FloatState_Init() {
    this->SetMode(CAM_MODE_FLOAT);
    return 1;
}

/* Entry of the state SetClimbState enters (sCameraClimbState); SetClimbLowState
   and SetHeadstandState enter it too and then set mode 5 or 8. */
int dCamera_c::ClimbState_Init() {
    this->SetMode(CAM_MODE_CLIMB);
    return 1;
}

/* Entry of the state SetSlideState enters (sCameraSlideState). */
int dCamera_c::SlideState_Init() {
    this->SetMode(CAM_MODE_SLIDE);
    return 1;
}

/* Entry of the camera-zoom state (sCameraCameraZoomState), which daPly_c::St_CameraZoom_Init
   enters after ZoomIn; TalkState_Init also runs it after saving the camera.
   Mode sCameraModeZoom, turning to the yaw behind the target player. */
int dCamera_c::CameraZoomState_Init() {
    mMode = &sCameraModeZoom;
    mTurningToTarget = 1;
    mTargetAngleY = mTargetPlayer->mAngle.y + DEG(180);
    mFlags &= ~CAM_FLAG_HOLD_MODE;
    return 1;
}

/* The camera-zoom state: while mTurningToTarget is set, carry lookAt and pos
   along with the player and turn to the point sZoomTurnOffset off it;
   afterwards follow its facing, with the stylus axes adding up to 0x2000 of
   yaw (the rest turns the player) and 0x1c00 of pitch. The eye eases to
   0x48000 (ScaleDistByFov). */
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

/* Entry of the state SetTalkState enters (sCameraTalkState). */
int dCamera_c::TalkState_Init() {
    SaveCameraStateBeforeTalk();
    return CameraZoomState_Init();
}

/* The talk state (sCameraTalkState): turn to the point sTalkTurnOffset off the
   player first, then let the stylus axes swing mAngleY up to 0x5000 off
   mTargetAngleY and the pitch up to 0x1c00. */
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

/* Entry of the state SetNoControlState enters (sCameraNoControlState): mode 0x13, and
   arm mStateTimer, which NoControlState_Main counts down. */
int dCamera_c::NoControlState_Init() {
    this->SetMode(CAM_MODE_NO_CONTROL);
    this->mStateTimer = 28; // frames the view is held while control is off
    return 1;
}

/* Mode 0x13: follow (UpdateDefaultCamera) until mStateTimer runs out, then
   switch to mode 0x14. */
void dCamera_c::NoControlState_Main() {
    if (DecIfAbove0_Short(&this->mStateTimer) == 0) {
        this->SetMode(CAM_MODE_NO_CONTROL_END);
    }
    this->UpdateDefaultCamera();
}

/* Entry of the state SetEnterCannonState enters (sCameraEnterCannonState). */
int dCamera_c::EnterCannonState_Init() {
    this->SetMode(CAM_MODE_ENTER_CANNON);
    return 1;
}

/* Entry to the first-person cannon-aim state (sCameraInsideCannonState): mode 0x18, pos
   at the player, facing its way. */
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

/* The first-person cannon-aim state: the camera-input axes turn
   mTargetAngleY (held within 0x4000 of mBehindAngleY) and the pitch, with the turning sound, and
   lookAt is rebuilt 0x280000 in front of pos. The player faces away from the
   camera. */
int dCamera_c::InsideCannonState_Main() {
    Vector3 v;
    int step;
    short prevTargetYaw, prevPitch;

    StartCannonViewWipe();
    this->UpdateInputScale();

    if (gControllerInputs[gActivePlayerSlot].mag != 0) {
        step = (gControllerInputs[gActivePlayerSlot].mode == 2) ? CAM_STICK_STEP_MODE2 : CAM_STICK_TURN_SCALE; // controller input mode 2 steps the turn faster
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

/* Entry of the state LookAtExit enters (sCameraLookAtExitState). */
int dCamera_c::LookAtExitState_Init() {
    this->SetMode(CAM_MODE_LOOK_AT_EXIT);
    return 1;
}

/* The exit-viewing state: turn toward mLookTargetPos, carry it toward
   sLookAtExitOffset turned by mTargetAngleY around mLookTarget, and orbit at
   0x300000. */
int dCamera_c::LookAtExitState_Main() {
    this->ApproachLookAtAndAngles(&this->mLookTargetPos, this->mTargetAngleY, 0);

    Vector3 goal;
    Vector3 offset = sLookAtExitOffset;

    Vec3_RotateYAndTranslate(&goal, this->mLookTarget, this->mTargetAngleY, &offset);

    ApproachLinear(this->mLookTargetPos, goal, FX32_CONST(8));

    this->ApproachDist(FX32_CONST(768.0));

    return 1;
}

/* Entry of the state SetFocusPlayerState enters (sCameraFocusPlayerState): mode 0x1f, pos
 * at the offset sFocusPlayerPosOffset from mTargetPos, turned by the player's yaw. */
int dCamera_c::FocusPlayerState_Init() {
    this->SetMode(CAM_MODE_FOCUS_PLAYER);
    Vector3 offset = sFocusPlayerPosOffset;
    Vec3_RotateYAndTranslate(&this->pos, &this->mTargetPos, this->mTargetPlayer->mAngle.y, &offset);
    return 1;
}

/* Frame the target player as the focus actor for this frame (Behavior
   clears it again), snap pos (CAM_FLAG_SNAP_POS) and follow. */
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

/* Walk pos along mPosPath and lookAt along mLookAtPath (MovePointAlongSpline,
   sharing one segment index and progress), then re-aim. Returns 0 once
   either path has run out. */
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

/* Scale a horizontal distance by the field of view (mInvSinFov). */
unsigned int dCamera_c::ScaleDistByFov(int x) {
    long long prod = x * (long long)mInvSinFov;
    long long sum = prod + CAM_FX_ROUND;
    unsigned int lo = sum;
    unsigned int hi = (sum >> 32);
    return (lo >> 12) | (hi << 20);
}

/* Scale a height by the field of view (mInvCosFov). */
unsigned int dCamera_c::ScaleHeightByFov(int a) {
    unsigned long long prod = a * (unsigned long long)mInvCosFov;
    unsigned long long sum = prod + CAM_FX_ROUND;
    unsigned int lo = sum;
    unsigned int hi = (sum >> 32);
    return (lo >> 12) | (hi << 20);
}

/* Is any of the twelve star markers within 0x8000 of the target? */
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

/* Ease out toward target: shrink the distance from target to out with
   ApproachAsymptoticMinStep and rebuild out along the same line. Returns 1 on
   arrival. */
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
    arrived = ApproachAsymptoticMinStep(&remaining, 0, 0x200, FX32_CONST(64), FX32_CONST(8)); // closes 1/8 of the gap per frame, at most 64 units, at least 8 units
    Vec3_MulScalarInPlace(&offset, FX_Div(remaining, len));
    {
        struct Vector3 res;
        Vec3_Add(&res, target, &offset);
        *out = res;
    }
    return arrived == 0;
}

/* Recompute mAngleY and mAngleX from the lookAt -> pos line. */
void dCamera_c::UpdateAngles() {
    mAngleY = Vec3_HorzAngle(&lookAt, &pos);
    mAngleX = Vec3_VertAngle(&lookAt, &pos);
}

/* Ease lookAt toward the given point and the two angles toward the given
   yaw and pitch. Returns 1 once all three have arrived. */
int dCamera_c::ApproachLookAtAndAngles(Vector3 *target, int angleY, int angleX) {
    int moving;
    int angleMoving;
    moving = (Camera_EaseOutToward(this, &lookAt, target) != 1);
    UpdateAngles();
    angleMoving = ApproachAngle(&mAngleY, angleY, 8, DEG(90), DEG(0.703125)); // turn 1/8 of the gap, at most 90 degrees, at least 0.703125 degrees
    if (angleMoving != 0)
        moving = 1;
    angleMoving = ApproachAngle(&mAngleX, angleX, 8, DEG(90), DEG(0.703125)); // turn 1/8 of the gap, at most 90 degrees, at least 0.703125 degrees
    return (moving | angleMoving) == 0;
}

/* Ease the lookAt-to-pos distance toward dist and rebuild pos from lookAt
   and the two angles. Returns 1 on arrival. */
int dCamera_c::ApproachDist(int dist) {
    struct Vector3 v;
    int len;
    int r;
    Vec3_Sub(&v, &pos, &lookAt);
    len = VEC_Mag(&v);
    r = ApproachAsymptoticMinStep(&len, dist, 0x300, FX32_CONST(96), 0x200); // closes 3/16 of the gap per frame, at most 96 units, at least 0x200
    SetVec(v, 0, 0, len);
    Matrix4x3_FromTranslation(&gScratchMtx, lookAt.x, lookAt.y, lookAt.z);
    Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, mAngleY);
    Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, mAngleX);
    MTX_MultVec43(&v, &gScratchMtx, &pos);
    return r == 0;
}

/* Keep pos out of walls: probe from above the target (flags 0x40200) and
   from the previous pos, and pull pos in to the hit. A hit facing the same
   way as mWallNormal, or within 0x80000 of mWallPos, is ignored. */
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

/* SM64's move_point_along_spline, in fixed point (CutsceneSpline.h). */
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

/* Ease mInputScale toward the active player's camera-input entry: slowly
   while it is nonzero, quickly back to 0. */
int dCamera_c::UpdateInputScale() {
    s16 dest = gControllerInputs[gActivePlayerSlot].mag;
    return ApproachLinear2(this->mInputScale, dest, dest != 0 ? CAM_INPUT_SCALE_SLOW : FX32_CONST(0.25));
}

/* The camera's horizontal input axis, scaled by mInputScale. */
short dCamera_c::GetScaledInputX() {
    short axis = gControllerInputs[gActivePlayerSlot].nx;
    short scale = this->mInputScale;
    return FX_MUL(axis, scale);
}

/* The camera's vertical input axis, scaled by mInputScale. */
short dCamera_c::GetScaledInputY() {
    short axis = gControllerInputs[gActivePlayerSlot].ny;
    short scale = this->mInputScale;
    return FX_MUL(axis, scale);
}

/* Copy the target player's position into mTargetPos and keep lookAt's
   offset from it in mLookAtOffset. */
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

/* Keep pos at least CAM_MIN_ABOVE_TARGET above the target. */
void dCamera_c::ClampPosAboveTarget() {
    int limit = mTargetPos.y + CAM_MIN_ABOVE_TARGET;
    if (pos.y < limit) {
        pos.y = limit;
    }
}

/* Prepare a collision query for the camera. It always stops ignoring
 * vanish surfaces, then starts again if the target is a vanished daPly_c,
 * and finally enables camera mode on the query.
 *
 * Codegen note: the (actorID == 0xbf) test is held in an enum-typed boolean.
 * Under -O4 -enum int this materializes the comparison as a full 32-bit 0/1
 * value (cmp; moveq #1; movne #0; cmp #0; beq) instead of folding it into a
 * single branch -- that is what the ROM does. A plain `int` bool folds to a
 * bare `bne`; a `u8` bool masks with `ands #0xff`; only the (int-width) enum
 * bool gives the exact `cmp r0, #0`. */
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

/* The script ops, called through RunCameraCommand's member-function table
   with the command's operands. The class is opaque: only the pointer-to-
   member representation matters. */
typedef int (CamPmfHost::*CamScriptOp)(unsigned char *, int, int);

extern CamScriptOp sCamOp_SetLookAtFromRecord, sCamOp_SetPosFromRecord, sCamOp_SetLookAtAndPosFromRecord, sCamOp_SetFovFromRecord, sCamOp_ApproachFov,
    sCamOp_ExpandViewport, sCamOp_FollowPaths, sCamOp_ClampLookAtAboveScriptPlayer, sCamOp_SetLookAtBehindScriptPlayer, sCamOp_ApproachHeightsAboveDemoActor, sCamOp_SetLookAtAboveDemoActor,
    sCamOp_AddDemoActorHeightToPos, sCamOp_FollowPathsAboveDemoActor, sCamOp_SetScriptParam, sCamOp_ApproachScriptParam, sCamOp_ApproachLookAt, sCamOp_ApproachPos,
    sCamOp_CutsceneDanceFlyAwayStart, sCamOp_ApproachLookAtFromPlayer, sCamOp_FocusInFrontOfMario, sCamOp_ApproachOrbit, sCamOp_CutscenePanCvar9, sCamOp_RotateAndMoveVec3f,
    sCamOp_ApproachFovAngle, sCamOp_CutsceneDanceShakeFov, sCamOp_CutsceneDanceCloseupStart, sCamOp_CutsceneDanceCloseupFlyAbove, sCamOp_CutsceneKeyDanceJumpCvar, sCamOp_CutsceneGrandStarStart,
    sCamOp_CutsceneGrandStarFrontOfMario, sCamOp_CutsceneGrandStarFocusMario, sCamOp_CutsceneGrandStarMarioJump, sCamOp_CutsceneGrandStarAccelCvar2, sCamOp_CutsceneGrandStarApproachMario, sCamOp_CutsceneGrandStarMoveCvar2,
    sCamOp_CutsceneGrandStarFlyStart, sCamOp_CutsceneGrandStarFlyMoveToMario, sCamOp_CutsceneGrandStarFlyMarioOffscreen, sCamOp_CutsceneGrandStarFlyAppCvars;

/* Run one camera script command: byte 6 picks the op, and the operands
   follow from byte 7. The table is built on first use. */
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

/* Script op: set lookAt from three whole-unit shorts. */
int dCamera_c::SetLookAtFromRecord(u8 *data) {
    SetVec(this->lookAt, ReadUnalignedShort(data) << 12, ReadUnalignedShort(data + 2) << 12, // record: x, y, z as s16 whole units at +0, +2, +4
           ReadUnalignedShort(data + 4) << 12); // z at +4
    return 1;
}

/* Script op: set pos from three whole-unit shorts. */
s32 dCamera_c::SetPosFromRecord(u8 *data, int a, int b) {
    SetVec(this->pos, ReadUnalignedShort(data) << 12, ReadUnalignedShort(data + 2) << 12, // record: x, y, z as s16 whole units at +0, +2, +4
           ReadUnalignedShort(data + 4) << 12); // z at +4
    return 1;
}

/* Script op: set lookAt, then pos. */
int dCamera_c::SetLookAtAndPosFromRecord(u8 *data, int a, int b) {
    this->SetLookAtFromRecord(data);
    return this->SetPosFromRecord(data + 6, a, b); // the pos record follows the 6-byte lookAt record
}

/* Script op: set mFovAngle. */
int dCamera_c::SetFovFromRecord(u8 *data) {
    this->mFovAngle = ReadUnalignedUshort(data);
    return 1;
}

/* Script op: step mFovAngle toward a target by a rate. */
int dCamera_c::ApproachFov(u8 *data) {
    short v1 = ReadUnalignedShort(data);
    short v2 = ReadUnalignedShort(data + 2); // record: the angle target s16 at +0, its step s16 at +2
    ApproachLinear2(this->mFovAngle, v1, v2);
    return 1;
}

/* Script op: grow the viewport from the given rectangle to the full screen
   over frames lo..hi, keeping mAspect in step. */
int dCamera_c::ExpandViewport(u8 *src, int lo, int hi) {
    fx32 slope = FX_Div((gKuppaScriptFrame - lo) << 12, (hi - lo) << 12);
    this->mViewport[0] = (FX_MUL((src[0] << 12), slope) >> 12);
    this->mViewport[1] = (FX_MUL((src[1] << 12), slope) >> 12);
    this->mViewport[2] = ((FX_MUL(((src[2] - 0xff) << 12), slope) >> 12) + 0xff); // 0xff: the last pixel column of the screen, the full-size viewport edge
    this->mViewport[3] = ((FX_MUL(((src[3] - 0xbf) << 12), slope) >> 12) + 0xbf); // 0xbf: the last pixel row of the screen
    this->mAspect = FX_Div(((this->mViewport[2] - this->mViewport[0]) + 1) << 12,
                           ((this->mViewport[3] - this->mViewport[1]) + 1) << 12);
    return 1;
}

/* Script op: on its first frame, reset the path walk and take the lookAt
   and pos paths; every frame, walk them. */
int dCamera_c::FollowPaths(u8 *src, int id) {
    if (id == gKuppaScriptFrame) {
        this->ResetPathProgress();
        this->mLookAtPath = (CutsceneSpline *)ReadUnalignedInt(src);
        this->mPosPath = (CutsceneSpline *)ReadUnalignedInt(src + 4); // record: lookAt path pointer at +0, pos path pointer at +4
    }
    this->MoveAlongPaths();
    return 1;
}

/* Script op 7: from 0x190 on the first frame, ease savedLookAt.y toward 0x50
   above the script player's ground plus 1.1 times his height over it, and
   keep lookAt.y at least that high. */
int dCamera_c::ClampLookAtAboveScriptPlayer(u8 *data, int first) {
    daPly_c *a;
    int diff, val, target;
    if (first == gKuppaScriptFrame)
        this->savedLookAt.y = FX32_CONST(400);
    a = (daPly_c *)KuppaScript::FindScriptPlayer(0);
    diff = a->mPos.y - a->mGroundY;
    val = FX_MUL(diff, 0x1199); // about 1.1 (0x1199/4096): the player height over his ground that is added
    target = a->mGroundY + FX32_CONST(80) + val;
    ApproachAsymptotic(&this->savedLookAt.y, target, 0xa3, CAM_NO_STEP_LIMIT); // 0xa3: closes 0xa3/4096 of the gap per frame
    if (this->lookAt.y < this->savedLookAt.y)
        this->lookAt.y = this->savedLookAt.y;
    return 1;
}

/* Script op 8: unless the script player is more than 0x300 below pos, put
   lookAt 0x50 above him and behind him along his facing (local -z), 0x64
   back or a tenth of the height gap if that is more. */
int dCamera_c::SetLookAtBehindScriptPlayer() {
    dActor_c *a;
    int diff, absdiff, val;
    Vector3 v;

    a = KuppaScript::FindScriptPlayer(0);
    diff = a->mPos.y - this->pos.y;
    SetVec(v, 0, FX32_CONST(80), diff);
    absdiff = diff < 0 ? -diff : diff;
    val = FX_MUL(absdiff, -0x199); // about -0.1 of the height gap
    v.z = val;
    if (val > -FX32_CONST(100))
        v.z = -FX32_CONST(100);
    if (diff > -FX32_CONST(768))
        Vec3_RotateYAndTranslate(&this->lookAt, &a->mPos, a->mAngle.y, &v);
    return 1;
}

/* Script op: ease pos.y and lookAt.y toward heights above demo actor 0x13. */
int dCamera_c::ApproachHeightsAboveDemoActor() {
    dActor_c *actor = KuppaScript::FindDemoActor(DEMO_ACTOR_CAMERA_TARGET);
    Vector3 *pos = &actor->mPos;
    int v1 = pos->y;
    ApproachAsymptotic(&this->pos.y, v1 + FX32_CONST(35), 0x51, CAM_NO_STEP_LIMIT); // 0x51: closes 0x51/4096 of the gap per frame
    int v2 = pos->y;
    ApproachAsymptotic(&this->lookAt.y, v2 + FX32_CONST(125), 0x266, CAM_NO_STEP_LIMIT); // 0x266: closes 0x266/4096 of the gap per frame
    return 1;
}

/* Script op: lookAt at demo actor 0x13, mScriptParam above it. */
int dCamera_c::SetLookAtAboveDemoActor() {
    dActor_c *obj = KuppaScript::FindDemoActor(DEMO_ACTOR_CAMERA_TARGET);
    Vector3 *base = &obj->mPos;

    SetVec(this->lookAt, base->x, base->y + this->mScriptParam, base->z);
    return 1;
}

/* Script op: raise pos by demo actor 0x13's height. */
int dCamera_c::AddDemoActorHeightToPos() {
    dActor_c *a;
    int *dst;

    a = KuppaScript::FindDemoActor(DEMO_ACTOR_CAMERA_TARGET);
    dst = &this->pos.y;
    *dst = *dst + a->mPos.y;
    return 1;
}

/* Script op: walk the paths, then ease pos.y toward demo actor 0x13's
   height above where the walk left it. */
int dCamera_c::FollowPathsAboveDemoActor() {
    fx32 y;
    dActor_c *obj;

    y = this->pos.y;
    this->MoveAlongPaths();
    obj = KuppaScript::FindDemoActor(DEMO_ACTOR_CAMERA_TARGET);
    ApproachAsymptotic(&y, this->pos.y + obj->mPos.y, 0x11e, CAM_NO_STEP_LIMIT); // 0x11e: closes 0x11e/4096 of the gap per frame
    this->pos.y = y;
    return 1;
}

/* Script op: set mScriptParam. */
int dCamera_c::SetScriptParam(u8 *data) {
    this->mScriptParam = ReadUnalignedSignedInt(data);
    return 1;
}

/* Script op: step mScriptParam toward a target by a rate. */
int dCamera_c::ApproachScriptParam(u8 *data) {
    int v1 = ReadUnalignedSignedInt(data);
    int v2 = ReadUnalignedSignedInt(data + 4); // record: target s32 at +0, step s32 at +4
    ApproachLinear(this->mScriptParam, v1, v2);
    return 1;
}

/* Ease each axis of cur toward goal by its own rate (Super Mario 64's
   approach_vec3f_asymptotic). */
static inline void ApproachVecAsymptotic(Vector3 &cur, const Vector3 &goal, const Vector3 &rate) {
    ApproachAsymptotic(&cur.x, goal.x, rate.x, CAM_NO_STEP_LIMIT);
    ApproachAsymptotic(&cur.y, goal.y, rate.y, CAM_NO_STEP_LIMIT);
    ApproachAsymptotic(&cur.z, goal.z, rate.z, CAM_NO_STEP_LIMIT);
}

/* Script op: step each lookAt axis toward a whole-unit target by its own
   rate. */
int dCamera_c::ApproachLookAt(u8 *data) {
    Vector3 goal;
    Vector3 rate;
    SetVec(goal, ReadUnalignedShort(data) << 12, ReadUnalignedShort(data + 2) << 12, // record: goal x, y, z as s16 whole units at +0, +2, +4
           ReadUnalignedShort(data + 4) << 12); // z at +4
    SetVec(rate, ReadUnalignedShort(data + 6), ReadUnalignedShort(data + 8), // rates: x, y, z s16 at +6, +8, +0xa
           ReadUnalignedShort(data + 0xa)); // z rate at +0xa
    ApproachVecAsymptotic(this->lookAt, goal, rate);
    return 1;
}

/* Script op: the same for pos. */
int dCamera_c::ApproachPos(u8 *data) {
    Vector3 goal;
    Vector3 rate;
    SetVec(goal, ReadUnalignedShort(data) << 12, ReadUnalignedShort(data + 2) << 12, // record: goal x, y, z as s16 whole units at +0, +2, +4
           ReadUnalignedShort(data + 4) << 12); // z at +4
    SetVec(rate, ReadUnalignedShort(data + 6), ReadUnalignedShort(data + 8), // rates: x, y, z s16 at +6, +8, +0xa
           ReadUnalignedShort(data + 0xa)); // z rate at +0xa
    ApproachVecAsymptotic(this->pos, goal, rate);
    return 1;
}

/* Script op, Super Mario 64's cutscene_dance_fly_away_start: clear the orbit
   offsets and seed mOrbitTargetYaw from mFixedViewPos, or per level and area
   (the N64's four star_dance_bound_yaw cases). */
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
    if (lvl == COURSE_SNOW_MT && gLastCollectedStarId == 4) { // star id 4 of Snow Mountain
        StarDanceBoundYaw(cam, DEG(120.9375), DEG(11.25));
    } else if (lvl == COURSE_HIGH_MT && gLastCollectedStarId == 2) { // star id 2 of Tall Tall Mountain
        StarDanceBoundYaw(cam, 0, DEG(11.25));
    } else if (lvl == COURSE_SNOW_LAND && gLastCollectedStarId == 1) {
        StarDanceBoundYaw(cam, DEG(45), DEG(11.25));
    } else if (lvl == COURSE_RAINBOW_CRUISE && gLastCollectedStarId == 3) { // star id 3 of Rainbow Cruise
        StarDanceBoundYaw(cam, 0, DEG(11.25));
    }
    return 1;
}

/* Super Mario 64's approach_vec3f_asymptotic, in fixed point: step each axis
   of self toward src by its own fraction of the gap (0x1000 = all of it).
   self is a Vector3, not the camera: callers pass &camera->lookAt. */
void ApproachVec3fAsymptotic(Vector3 *self, const Vector3 *src, int stepX, int stepY, int stepZ) {
    ApproachAsymptotic(&self->x, src->x, stepX, CAM_NO_STEP_LIMIT);
    ApproachAsymptotic(&self->y, src->y, stepY, CAM_NO_STEP_LIMIT);
    ApproachAsymptotic(&self->z, src->z, stepZ, CAM_NO_STEP_LIMIT);
}

/* The same with one rate for all three axes. Its callers' declaration
   says int, and the ROM hands back whatever ApproachVec3fAsymptotic left in r0, so
   there is no return statement. */
extern "C" void ApproachVec3fAsymptoticUniform(void *dest, const Vector3 *src, int step) {
    ApproachVec3fAsymptotic((Vector3 *)dest, src, step, step, step);
}

/* Super Mario 64's vec3f_get_dist_and_angle: the distance and the pitch and
   yaw from v0 to v1. */
extern "C" void Vec3fGetDistAndAngle(const Vector3 *v0, const Vector3 *v1, int *outDist,
                                     short *outVertAng, short *outHorzAng) {
    *outDist = Vec3_Dist(v0, v1);
    *outVertAng = Vec3_VertAngle(v1, v0);
    *outHorzAng = Vec3_HorzAngle(v0, v1);
}

/* Super Mario 64's vec3f_set_dist_and_angle, the inverse: res is trans plus
   mag along pitch ang, turned by yaw angY. The N64 takes the origin first;
   this takes the result first. */
extern "C" void Vec3fSetDistAndAngle(Vector3 *res, const Vector3 *trans, fx32 mag, short ang,
                                     short angY) {
    Vector3 v;
    unsigned idx = (unsigned short)ang >> 4;

    v.x = 0;
    v.y = FX_MUL(mag, FX_SinIdx(idx));
    v.z = FX_MUL(mag, FX_CosIdx(idx));
    Vec3_RotateYAndTranslate(res, trans, angY, &v);
}

/* Script op: step lookAt toward the target player's position plus a
   whole-unit offset. */
int dCamera_c::ApproachLookAtFromPlayer(u8 *data) {
    struct Vector3 v;
    int b;
    SetVec(v, ReadUnalignedShort(data) << 12, ReadUnalignedShort(data + 2) << 12, // record: offset x, y, z as s16 whole units at +0, +2, +4
           ReadUnalignedShort(data + 4) << 12); // z at +4
    b = data[6] << 4; // the rate byte at +6, times 16
    VEC_Add(&v, &this->mTargetPlayer->mPos, &v);
    ApproachVec3fAsymptoticUniform(&this->lookAt, &v, b);
    return 1;
}

/* Script op, Super Mario 64's focus_in_front_of_mario with the whole offset
   as operands (the N64 fixes x at 0 and y at 100): step lookAt toward a
   whole-unit offset turned to face the target player (yaw + 0x8000). */
int FocusInFrontOfMario(dCamera_c *cam, u8 *rec) {
    Vector3 v;
    Vector3 res;
    dActor_c *owner;
    int step;
    SetVec(v, ReadUnalignedShort(rec) << 12, ReadUnalignedShort(rec + 2) << 12, // record: offset x, y, z as s16 whole units at +0, +2, +4
           ReadUnalignedShort(rec + 4) << 12); // z at +4
    step = rec[6] << 4; // the rate byte at +6, times 16
    owner = cam->mTargetPlayer;
    Vec3_RotateYAndTranslate(&res, &owner->mPos, owner->mAngle.y + DEG(180), &v);
    ApproachVec3fAsymptoticUniform(&cam->lookAt, &res, step);
    return 1;
}

/* Script op: orbit pos around the target player (Camera_ApproachOrbitAroundTarget) toward the
   record's distance, pitch and yaw; a yaw of -1 means mOrbitTargetYaw. */
int dCamera_c::ApproachOrbit(u8 *data) {
    fx32 distTarget = ReadUnalignedShort(data) << 12;
    int distStep = data[2] << 4;
    short vertTarget = ReadUnalignedShort(data + 3); // pitch target s16 at +3
    short vertDiv = data[5]; // pitch divisor byte at +5
    short horzTarget = ReadUnalignedShort(data + 6); // yaw target s16 at +6
    if (horzTarget == -1)
        horzTarget = this->mOrbitTargetYaw;
    Camera_ApproachOrbitAroundTarget(this, distTarget, distStep, vertTarget, vertDiv, horzTarget, data[8]); // data[8]: the yaw divisor
    return 1;
}

/* Script op, Super Mario 64's cutscene_pan_cvar9 with the pitch and yaw steps
   (-29 and 29 there) as operands: orbit lookAt around pos. On the first frame
   savedLookAt takes lookAt; every frame the two offsets accumulate and are
   added to the angles of the pos -> savedLookAt line before lookAt is rebuilt
   from it. */
int CutscenePanCvar9(dCamera_c *cam, u8 *data, int frame) {
    int dist;
    short vert, horz;
    if (frame == gKuppaScriptFrame) {
        cam->savedLookAt = cam->lookAt;
    }
    cam->mPitchOffset -= ReadUnalignedShort(data);
    cam->mYawOffset += ReadUnalignedShort(data + 2); // record: pitch step s16 at +0, yaw step s16 at +2
    Vec3fGetDistAndAngle(&cam->pos, &cam->savedLookAt, &dist, &vert, &horz);
    vert = (vert + cam->mPitchOffset);
    horz = (horz + cam->mYawOffset);
    Vec3fSetDistAndAngle(&cam->lookAt, &cam->pos, dist, vert, horz);
    return 1;
}

/* Script op: move pos by a distance and two angles relative to the target
   player, the steps of Super Mario 64's rotate_and_move_vec3f. The rotate
   and fly-away dances use it where the N64 calls that helper. */
int RotateAndMoveVec3f(dCamera_c *cam, u8 *p) {
    Vector3 *v = &cam->mTargetPlayer->mPos;
    int dist;
    short vert;
    short horz;

    Vec3fGetDistAndAngle(v, &cam->pos, &dist, &vert, &horz);
    dist = ReadUnalignedSignedInt(p) + dist;
    vert = (ReadUnalignedShort(p + 4) + vert); // the pitch step s16 at +4 of each record
    horz = (ReadUnalignedShort(p + 6) + horz); // the yaw step s16 at +6
    Vec3fSetDistAndAngle(&cam->pos, v, dist, vert, horz);
    return 1;
}

/* Script op: turn mFovAngle toward the record's target by its rate with
   ApproachAngle (ApproachFov steps it linearly). */
int dCamera_c::ApproachFovAngle(u8 *data) {
    short v = ReadUnalignedShort(data);
    unsigned char b = data[2];
    ApproachAngle(&this->mFovAngle, v, b, DEG(90), 0);
    return 1;
}

/* Script op, Super Mario 64's cutscene_dance_shake_fov with set_fov_shake's
   arguments as operands. Each dance script passes the values of its N64
   *_shake_fov: 0x200/0x28 for the default and rotate dances, 0x300/0x30
   closeup, 0x400/0x30 fly-away and 0x180/0x30 key dance, each with 0x8000. */
int CutsceneDanceShakeFov(dCamera_c *cam, u8 *data) {
    int v1 = ReadUnalignedShort(data);
    int v2 = ReadUnalignedShort(data + 2); // record: three s16 operands at +0, +2, +4
    int v3 = ReadUnalignedShort(data + 4); // third operand at +4
    cam->SetFovShake(v1, v2, v3);
    return 1;
}

/* Script op, Super Mario 64's cutscene_dance_closeup_start: the per-level orbit
   yaws (StarDanceBoundYaw). */
int CutsceneDanceCloseupStart(dCamera_c *cam) {
    dCamera_c *camera = cam;
    int lvl = SublevelToLevel(gCurrentSublevel);

    if (lvl == COURSE_KAIZOKU && gLastCollectedStarId == 5) { // star id 5 of Pirate Ship
        StarDanceBoundYaw(camera, 0, DEG(90));
    } else if (lvl == COURSE_WATER_LAND && gLastCollectedStarId == 1) {
        StarDanceBoundYaw(camera, DEG(180), DEG(112.5));
    }

    return 1;
}

/* Script op, Super Mario 64's cutscene_dance_closeup_fly_above: orbit pos
   toward mOrbitTargetYaw, slower in two areas. */
int CutsceneDanceCloseupFlyAbove(dCamera_c *cam) {
    short amt = DEG(33.75);
    int level = SublevelToLevel(gCurrentSublevel);
    if ((level == COURSE_SNOW_LAND && gLastCollectedStarId == 6) || (level == COURSE_CLOCK_TOWER && gLastCollectedStarId == 4)) // star id 6 of Snow Land, or star id 4 of Clock Tower
        amt = DEG(11.25);
    Camera_ApproachOrbitAroundTarget(cam, FX32_CONST(800), 0xcc, amt, 0x10, cam->mOrbitTargetYaw, 8); // 0xcc: closes 0xcc/4096 of the distance gap per frame; 0x10 is the pitch divisor; 8 the yaw divisor
    return 1;
}

/* Script op, Super Mario 64's cutscene_key_dance_jump_cvar with the cvar 7
   and 8 offsets as operands: place lookAt and pos at whole-unit offsets
   turned to face the target player. Only the key dance uses it, and its four
   records carry the N64's jump_closeup, jump_lower_left, jump_above and
   jump_last offsets exactly. */
int CutsceneKeyDanceJumpCvar(dCamera_c *cam, u8 *rec) {
    Vector3 v;
    Vector3 w;
    dActor_c *owner;
    short angle;
    Vector3 *pos;

    SetVec(v, ReadUnalignedShort(rec) << 12, ReadUnalignedShort(rec + 2) << 12, // record: lookAt offset x, y, z as s16 whole units at +0, +2, +4
           ReadUnalignedShort(rec + 4) << 12); // z at +4
    SetVec(w, ReadUnalignedShort(rec + 6) << 12, ReadUnalignedShort(rec + 8) << 12, // pos offset x, y, z at +6, +8, +0xa
           ReadUnalignedShort(rec + 0xa) << 12); // z at +0xa

    owner = cam->mTargetPlayer;
    pos = &owner->mPos;
    angle = owner->mAngle.y + DEG(180);
    Vec3_RotateYAndTranslate(&cam->lookAt, pos, angle, &v);
    Vec3_RotateYAndTranslate(&cam->pos, pos, angle, &w);
    return 1;
}

/* Script op, Super Mario 64's cutscene_grand_star_start: savedLookAt at
   sGrandStarStartLookAtOffset in front of the target player, at height 0x1c9000. */
int CutsceneGrandStarStart(dCamera_c *cam) {
    Vector3 offset = sGrandStarStartLookAtOffset;

    short angle = cam->mTargetPlayer->mAngle.y;
    angle = (angle + DEG(180));

    Vec3_RotateYAndTranslate(&cam->savedLookAt, &cam->mTargetPlayer->mPos, angle, &offset);

    cam->savedLookAt.y = FX32_CONST(457);
    return 1;
}

/* Script op, Super Mario 64's cutscene_grand_star_front_of_mario: orbit pos
   (Camera_ApproachOrbitAroundTarget) from the target player toward savedLookAt's distance and
   angles, swung 0x1200 to the side. */
int CutsceneGrandStarFrontOfMario(dCamera_c *cam) {
    int dist;
    short vertAng;
    short horzAng;

    Vec3fGetDistAndAngle(&cam->mTargetPlayer->mPos, &cam->savedLookAt, &dist, &vertAng, &horzAng);
    Camera_ApproachOrbitAroundTarget(cam, dist, 0x199, vertAng, 0x20, (horzAng + DEG(25.3125)), 0x14); // 0x199: closes 0x199/4096 of the distance gap per frame; pitch divisor 0x20; yaw divisor 0x14
    return 1;
}

/* Script op, Super Mario 64's cutscene_grand_star_focus_mario: step lookAt
   toward a point above the target player. */
int CutsceneGrandStarFocusMario(dCamera_c *cam) {
    Vector3 *base = &cam->mTargetPlayer->mPos;
    Vector3 src;
    SetVec(src, base->x, FX32_CONST(407) + ((base->y - FX32_CONST(307)) >> 1), base->z);
    ApproachVec3fAsymptotic(&cam->lookAt, &src, FX32_CONST(0.5), 0xccc, FX32_CONST(0.5)); // 0xccc: the y rate, 0.8 of the gap per frame
    return 1;
}

/* Script op, Super Mario 64's cutscene_grand_star_mario_jump: turn to the yaw
   behind the target player and clear savedLookAt. */
int CutsceneGrandStarMarioJump(dCamera_c *cam) {
    int yaw = cam->mTargetPlayer->mAngle.y;
    yaw += DEG(180);
    cam->mTargetAngleY = yaw;
    SetVec(cam->savedLookAt, 0, 0, 0);
    return 1;
}

/* Script op, Super Mario 64's cutscene_grand_star_accel_cvar2: speed
   savedLookAt.z up toward -40 and set its x to -5 (the N64's 5, mirrored
   by the DS camera's yaw + 0x8000). */
int CutsceneGrandStarAccelCvar2(dCamera_c *cam) {
    ApproachLinear(cam->savedLookAt.z, -FX32_CONST(40), FX32_CONST(2));
    cam->savedLookAt.x = -FX32_CONST(5);
    return 1;
}

/* Script op, Super Mario 64's cutscene_grand_star_approach_mario: ease
   savedLookAt.z to 0 and pos's x and z toward the target player. */
int CutsceneGrandStarApproachMario(dCamera_c *cam) {
    ApproachLinear(cam->savedLookAt.z, 0, FX32_CONST(2));

    cam->savedLookAt.x = 0;

    Vector3 *target = &cam->mTargetPlayer->mPos;

    ApproachAsymptotic(&cam->pos.x, target->x, CAM_GRAND_STAR_FOLLOW_RATE, CAM_NO_STEP_LIMIT);
    ApproachAsymptotic(&cam->pos.z, target->z, CAM_GRAND_STAR_FOLLOW_RATE, CAM_NO_STEP_LIMIT);

    return 1;
}

/* Script op, Super Mario 64's cutscene_grand_star_move_cvar2: pos = savedLookAt
   turned by mTargetAngleY, added to pos. */
int CutsceneGrandStarMoveCvar2(dCamera_c *cam) {
    short angle = cam->mTargetAngleY;
    Vec3_RotateYAndTranslate(&cam->pos, &cam->pos, angle, &cam->savedLookAt);
    return 1;
}

/* Script op, Super Mario 64's cutscene_grand_star_fly_start: clears
   savedLookAt, sets savedPos to (0, lookAt's height above the target player,
   0), and clears mScriptParam and mRampSpeed. */
int CutsceneGrandStarFlyStart(dCamera_c *cam) {
    SetVec(cam->savedLookAt, 0, 0, 0);
    SetVec(cam->savedPos, 0, cam->lookAt.y - cam->mTargetPlayer->mPos.y, 0);
    cam->mScriptParam = 0;
    cam->mRampSpeed = 0;

    return 1;
}

/* Script op, Super Mario 64's cutscene_grand_star_fly_move_to_mario: step
   savedLookAt toward sGrandStarFlyLookAtGoal and ease savedPos's y to 0 and its z to
   -0xc8000. Its member-function constant is sCamOp_CutsceneGrandStarFlyMoveToMario. */
int CutsceneGrandStarFlyMoveToMario(dCamera_c *cam) {
    Vector3 offset = sGrandStarFlyLookAtGoal;

    ApproachVec3fAsymptoticUniform(&cam->savedLookAt, &offset, 0xcc); // 0xcc: closes 0xcc/4096 of the gap per frame
    ApproachLinear(cam->savedPos.y, 0, FX32_CONST(2));
    ApproachLinear(cam->savedPos.z, -FX32_CONST(200), 0x6aaa); // 0x6aaa: the step per frame
    return 1;
}

/* Script op, Super Mario 64's cutscene_grand_star_fly_mario_offscreen: ramp
   mRampSpeed up to 0xf000 and ease savedLookAt and savedPos onto fixed targets,
   paced by it. Its member-function constant is sCamOp_CutsceneGrandStarFlyMarioOffscreen. Defined last, so
   it lands at the run's low edge. */
int CutsceneGrandStarFlyMarioOffscreen(dCamera_c *cam) {
    ApproachLinear(cam->mRampSpeed, FX32_CONST(15), 0x199); // 0x199: the ramp step per frame
    ApproachLinear(cam->savedLookAt.x, FX32_CONST(2000), cam->mRampSpeed);
    ApproachLinear(cam->savedLookAt.y, FX32_CONST(1200), cam->mRampSpeed / 10); // step = mRampSpeed / 10
    ApproachLinear(cam->savedLookAt.z, FX32_CONST(1000), cam->mRampSpeed / 10); // step = mRampSpeed / 10
    ApproachLinear(cam->savedPos.x, 0, cam->mRampSpeed);
    ApproachLinear(cam->savedPos.y, FX32_CONST(1200), cam->mRampSpeed >> 1);
    ApproachLinear(cam->savedPos.z, FX32_CONST(1000), cam->mRampSpeed * 10 / 15); // step = mRampSpeed * 10 / 15
    return 1;
}

/* Nineteen camera states, definition order is retail __sinit order.
   mwcc emits __sinit_d_camera.cpp from these, which was the handwritten
   __sinit_02073a24. */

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
