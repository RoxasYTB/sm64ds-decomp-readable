//cpp
/* The Trampoline minigames' stylus-drawn trampolines and floating rings.
 * Each line slot in sTrmpLines is a 4x4 patch of positions and normals built
 * from the stroke the player draws; Trampoline 2's rings are TrmpItem records.
 * The per-record helpers are methods of TrmpItem and TrmpLine; the pool
 * walkers are static members.
 *
 * `#pragma defer_codegen off` keeps the bodies in the cartridge's order. */

#define TRMP_LINE_LAST            (TRMP_LINE_GRID - 1) /* index of the last row or column */
#define TRMP_LINE_NORMAL_COMPONENT 0x3ff              /* a packed normal holds three 10-bit components */
#define TRMP_LINE_NORMAL_SCALE     0xff8              /* keeps x >> 3 within the 10 bits (1.0 would overflow) */
#define TRMP_LINE_NORMAL_REG_MASK  0x3fffffff         /* the 30 payload bits of REG_NORMAL */
#define TRMP_LINE_SCREEN_HALF_W    0x80
#define TRMP_LINE_NUM_JUMPERS      5
#define TRMP_MOTION_STILL         0 /* TrmpItem::mMotionKind values */
#define TRMP_MOTION_PATROL        1
#define TRMP_MOTION_BOB           2
#define TRMP_MOTION_SPIN          3
#define TRMP_MOTION_SWAY          4
#define TRMP_MOTION_SPIN_SWAY     5
#define TRMP_MOTION_HOVER         6
#define TRMP_MOTION_SPIN_HOVER    7
#define TRMP_MOTION_SPIN_DRIFT    8
#define TRMP_LINE_MAX_DOUBLINGS   6
#define TRMP_LINE_RING_B_POLYGON_ID 2
#define TRMP_LINE_RING_C_POLYGON_ID 3
#define TRMP_LINE_POLY_ATTR       0x82
#define TRMP_LINE_STATUS_SETTLING 3
#define TRMP_LINE_NUM_COLUMN_STEPS 3
#define TRMP_LINE_START_SLOT      3
#define TRMP_LINE_START_BOUNCES   3
#define TRMP_LINE_START_Y         0xb0
#define TRMP_LINE_T2_START_X      0x10
#define TRMP_LINE_T2_END_X        0xf0
#define TRMP_LINE_T1_START_X      0x18
#define TRMP_LINE_T1_END_X        0xe8
#define TRMP_LINE_MIN_SPAN_PX     8
#define TRMP_LINE_MIN_DIRECTION_X 1401 /* |x| of the unit direction (20.12) below which a line is too steep */

#include "types.h"
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_trig.h"
#include "nitro/gx/g3imm.h"
#include "nitro/gx/g3imm_cmd.h"
#include "nitro/gx/g3imm_light.h"
#include "nitro/hw/registers.h"
#include "MgCamera.h"
#include "decl_common.h"
#include "common.h"
#include "SharedFilePtr.h"
#include "nitro/fx/fx_cp.h"
#include "TrmpLine.h"
#include "TrmpItem.h"
#include "Vector2.h"
#include "Short2.h"
#include "dExtSimpleModel_c.h"
#include "dExtAnmTexSRT_c.h"
#include "math/Approach.h"
#include "math/CalcLib.h"
#include "math/Quaternion.h"
#include "math/MtxStack.h"
#include "MgCamera.h"
#include "sound_data.h"
#include "dExtFrameCtrl_c.h"
#include "mg_limits.h"

/* File ids of the models, animations and texture sequences loaded below. */
#define ASSET_RINGA_BMD 0x021a
#define ASSET_RINGB_BMD 0x021b
#define ASSET_RINGC_BMD 0x021c

#define TRMP_LINE_NUM_SLOTS  4 /* sTrmpLines entries; slot TRMP_LINE_START_SLOT is the start line; the player's lines use the first 3 */
#define TRMP_LINE_NUM_PLAYER_SLOTS 3
#define TRMP_LINE_GRID       4 /* a line is a 4 x 4 grid of vertices */
#define TRMP_LINE_MAX_ALPHA  0x1f
#define TRMP_LINE_SCREEN_H   0xc0
#define TRMP_LINE_MAX_SCORE  999999
#define TRMP_LINE_SCORE_STEP 100 /* base score of a bounce, doubled by each hit up to six */
#define TRMP_LINE_LIFE_FRAMES 600
#define TRMP_LINE_TEX_BYTES  0x400
#define TRMP_LINE_PLTT_BYTES 0x20
#define TRMP_LINE_SIZE       0x32c /* sizeof one sTrmpLines entry */

/* A jumper's contactState, written when it lands on a line */
#define TRMP_CONTACT_NONE     0
#define TRMP_CONTACT_HIT      1
#define TRMP_CONTACT_HARD_HIT 2
#define TRMP_CONTACT_LINE_END 3

#pragma defer_codegen off

struct TrampolineObjectCallbacks {
    virtual Vector3 *GetPos();
    virtual Vector3 *GetPrevPos();
    virtual Vector3 *GetVelocity();
    virtual int IsActive();
    virtual void Clear();
};

/* The two item counters on the jumper, named as in dMgTrmpln2Mario_c.h. */
struct TrampolineJumperCounts : TrampolineObjectCallbacks {
    char pad_04[0x20 - 0x04];
    u16 mItemHitCount;  /* +0x20 items hit; doubles the score */
    s16 mItemPushCount; /* +0x22 item pushes this frame */
};

/* The jumper fields a caught line writes: the same word prefix as the two
   Mario records (contact normal at +0x04, offset, half width, contact kind). */
struct TrampolineContactView : TrampolineObjectCallbacks {
    Vector3 lineNormal; /* +0x04 */
    int alongLine;      /* +0x10 dot with the line direction */
    int lineHalfLength; /* +0x14 */
    u16 contactState;   /* +0x18 0 none, 1 hit, 2 hard hit, 3 line end */
};


/* The three ring model handles (files 0x21a..0x21c), defined at the end of the
   file. */
extern ModelFile sTrmpItemRingAModelFile;
extern ModelFile sTrmpItemRingBModelFile;
extern ModelFile sTrmpItemRingCModelFile;

/* The four line slots, defined beside TrmpLine's constructor below. */
extern TrmpLine sTrmpLines[TRMP_LINE_NUM_SLOTS];

/* This unit's own globals (its .bss claim). sTrmp2MarioPtrs is read only by
   d_mg_trmpln2_mario. */
void *sTrmpLinePlttAddr;
void *sTrmpLineTexAddr;
int sTrmpItemsHit;
int sTrmpItemsActive;
TrmpItem *sTrmpItems;
int sTrmp2Score;
int sTrmpItemCount;
void *sTrmp2MarioPtrs[5];
void *sTrmpJumpers[5];

/* Other units' data. */
extern MgCamera *sMgSubCamera;
extern int sTrmpItemHitsOff; /* d_mg_trmpln2_mario: stops item scoring */
extern const unsigned short sTrmpLineDiffuse[4] = {0x7fff, 0x13ff, 0x011f, 0x0000};
extern const unsigned short sTrmpLineAmbient[4] = {0x3def, 0x018c, 0x318c, 0x0000};
extern const int sTrmpItemHitWidths[3] = {0x16000, 0x20000, 0x30000};
extern const int sTrmpItemPatrolLimits[3] = {0x48000, 0x40000, 0x38000};
extern const int sTrmpItemPatrolSpeed[3] = {0x1200, 0x1000, 0x0e00};
extern int sTrmpLineFlexWeights[];
extern int sTrmpLineTexCoords[];
char sTrmpLinePltt[32] = {
    0x1f, 0x00, 0x3f, 0x00, 0x5f, 0x04, 0x9f, 0x0c, 0xff, 0x14, 0x1f, 0x1d, 0x5f, 0x25, 0x9f, 0x31,
    0x1f, 0x42, 0x5f, 0x4a, 0xbf, 0x52, 0xff, 0x5e, 0x7f, 0x6f, 0x9f, 0x73, 0xdf, 0x7b, 0xff, 0x7f,
};
char sTrmpLineTex[0x400] = {
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xbd, 0x78, 0x34, 0x01,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xcf, 0x69, 0x12, 0x00, 0x00, 0x00,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xbf, 0x27, 0x01, 0x00, 0x00, 0x00, 0x00,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xbf, 0x17, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xdf, 0x28, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x5b, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x9f, 0x13, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x18, 0x00, 0x00, 0x00, 0x00, 0x00, 0x30, 0x86, 0xca, 0xfe,
    0xff, 0xff, 0xff, 0xff, 0xff, 0x8f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x61, 0xda, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0x08, 0x00, 0x00, 0x00, 0x00, 0x71, 0xfb, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0x9f, 0x01, 0x00, 0x00, 0x00, 0x50, 0xfa, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0x3b, 0x01, 0x00, 0x00, 0x00, 0xc7, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xdf, 0x05, 0x00, 0x00, 0x00, 0x81, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0x8f, 0x00, 0x00, 0x00, 0x10, 0xf8, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0x2b, 0x01, 0x00, 0x00, 0x80, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0x07, 0x00, 0x00, 0x00, 0xf7, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xbf, 0x01, 0x00, 0x00, 0x50, 0xfc, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0x7f, 0x00, 0x00, 0x00, 0xa1, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0x2c, 0x01, 0x00, 0x00, 0xf7, 0xff, 0xff, 0xff, 0xff, 0xff, 0xa7, 0xff, 0xff, 0xff,
    0xff, 0xff, 0x09, 0x00, 0x00, 0x10, 0xfb, 0xff, 0xff, 0xff, 0xff, 0x9f, 0x41, 0xfb, 0xff, 0xff,
    0xff, 0xff, 0x06, 0x00, 0x00, 0x60, 0xff, 0xff, 0xff, 0xff, 0xff, 0x6f, 0x00, 0xa3, 0xff, 0xff,
    0xff, 0xdf, 0x12, 0x00, 0x00, 0xa0, 0xff, 0xff, 0xff, 0xff, 0xff, 0x19, 0x00, 0x30, 0xfb, 0xff,
    0xff, 0xbf, 0x00, 0x00, 0x00, 0xd3, 0xff, 0xff, 0xff, 0xff, 0xff, 0x06, 0x00, 0x10, 0xb5, 0xff,
    0xff, 0x8f, 0x00, 0x00, 0x00, 0xf6, 0xff, 0xff, 0xff, 0xff, 0x8f, 0x02, 0x00, 0x00, 0x41, 0xe9,
    0xff, 0x7f, 0x00, 0x00, 0x00, 0xf8, 0xff, 0xff, 0xff, 0xff, 0x3b, 0x00, 0x00, 0x10, 0x00, 0x63,
    0xff, 0x4f, 0x00, 0x00, 0x00, 0xfa, 0xff, 0xff, 0xff, 0xff, 0x06, 0x00, 0x62, 0x04, 0x00, 0x00,
    0xff, 0x3f, 0x00, 0x00, 0x00, 0xfc, 0xff, 0xff, 0xff, 0xbf, 0x13, 0x00, 0xb4, 0x1a, 0x11, 0x00,
    0xff, 0x2f, 0x00, 0x00, 0x00, 0xfe, 0xff, 0xff, 0xff, 0x6f, 0x02, 0x01, 0xf7, 0x9f, 0x03, 0x00,
    0xff, 0x0f, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xef, 0x18, 0x00, 0x30, 0xfa, 0xff, 0x28, 0x00,
    0xff, 0x0f, 0x00, 0x00, 0x00, 0xff, 0xff, 0xff, 0xcf, 0x14, 0x00, 0x50, 0xfc, 0xff, 0x7f, 0x00,
    0xff, 0x2f, 0x01, 0x00, 0x00, 0xfe, 0xff, 0xff, 0x8f, 0x01, 0x00, 0x70, 0xff, 0xff, 0xff, 0x36,
    0xff, 0x3f, 0x00, 0x00, 0x00, 0xfc, 0xff, 0xff, 0x3b, 0x00, 0x10, 0x90, 0xff, 0xff, 0xff, 0x1d,
    0xff, 0x4f, 0x00, 0x00, 0x00, 0xfa, 0xff, 0xff, 0x17, 0x00, 0x00, 0xb4, 0xff, 0xff, 0xff, 0xcf,
    0xff, 0x7f, 0x00, 0x00, 0x00, 0xf8, 0xff, 0xbf, 0x13, 0x00, 0x00, 0xd6, 0xfe, 0xff, 0xff, 0xff,
    0xff, 0x8f, 0x00, 0x00, 0x00, 0xf6, 0xff, 0x7f, 0x00, 0x00, 0x00, 0xe8, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xbf, 0x00, 0x00, 0x10, 0xd3, 0xff, 0xaf, 0x00, 0x01, 0x30, 0xfb, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xdf, 0x02, 0x00, 0x00, 0xa0, 0xff, 0xef, 0x3a, 0x00, 0x50, 0xfe, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0x06, 0x00, 0x00, 0x60, 0xff, 0xff, 0xbe, 0x06, 0x80, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0x09, 0x00, 0x00, 0x10, 0xfb, 0xff, 0xff, 0x9d, 0xf6, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0x2c, 0x00, 0x00, 0x00, 0xf7, 0xff, 0xff, 0xff, 0xfb, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0x7f, 0x00, 0x00, 0x00, 0xa1, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xbf, 0x01, 0x00, 0x00, 0x50, 0xfc, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0x07, 0x00, 0x00, 0x00, 0xf7, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0x2b, 0x00, 0x00, 0x00, 0x80, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0x8f, 0x00, 0x00, 0x00, 0x10, 0xf8, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xdf, 0x05, 0x00, 0x00, 0x00, 0x81, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0x3b, 0x00, 0x00, 0x00, 0x00, 0xc7, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0x9f, 0x01, 0x00, 0x00, 0x00, 0x50, 0xfa, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0x08, 0x00, 0x00, 0x00, 0x00, 0x71, 0xfb, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0x8f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x61, 0xda, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x18, 0x00, 0x00, 0x00, 0x00, 0x00, 0x31, 0x86, 0xca, 0xfe,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x9f, 0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x5b, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xdf, 0x28, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xbf, 0x17, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xbf, 0x27, 0x00, 0x00, 0x00, 0x00, 0x00,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xcf, 0x69, 0x02, 0x00, 0x00, 0x01,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xbd, 0x78, 0x34, 0x02,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
};
extern BTA_File sTrmpItemTextureAnim;
int sTrmpLinePushStrongPitchMid = 0x118;
int sTrmpLineStrongPitchEnd = 0xfffffeca;
int sTrmpLineWeakPitchEnd = 0xfffffeca;
int sTrmpLineWeakPitchMid = 0x118;
int sTrmpLineStrongPitchMid = 0x118;
int sTrmpLinePushStrongPitchEnd = 0xfffffeca;
int sTrmpLinePushWeakPitchMid = 0x118;
int sTrmpLinePushWeakPitchEnd = 0xfffffeca;
extern Vector3 gZeroVector3;
extern Matrix4x3 gViewMtx;       /* the view matrix, Graphics3D.cpp */
extern Quaternion gIdentityQuaternion; /* identity */
extern int gGlobalTimer;

void TrmpItem::GrowScale() {
    ApproachLinear(mScale.x, FX32_CONST(1.125), FX32_CONST(0.03125));
    ApproachLinear(mScale.z, FX32_CONST(1.125), FX32_CONST(0.03125));
    ApproachLinear(mScale.y, FX32_CONST(32), FX32_CONST(0.25));
    if (ApproachLinear2(mAlpha, 0, 1) == 0)
        return;
    mActive = 0;
    ApproachLinear(sTrmpItemsActive, 0, 1);
}

void TrmpItem::ProjectToScreen(unsigned short scoreValue) {
    int screenX, screenY;
    if (mPos.y > 0) {
        Camera_ProjectToScreen(sMgSubCamera, &mPos, &screenX, &screenY);
        screenY = screenY - (Mg_GetTopScreenYOffset() + TRMP_LINE_SCREEN_H);
    } else {
        Camera_ProjectToScreen(sMgMainCamera, &mPos, &screenX, &screenY);
    }
    Jump2Popup_Spawn(screenX << 0xc, screenY << 0xc, (short)scoreValue);
    mState = &TrmpItem::GrowScale;
}

void TrmpItem::MotionSpinHover() {
    /* The spin axis and the reference direction, built on first use. */
    static Vector3 sUnitY(0, FX32_ONE, 0);
    static Vector3 sUnitZ(0, 0, FX32_ONE);

    struct Vector3 normalCopy;
    struct Vector3 tangent;
    struct Vector3 tangentCopy;
    Vec3_RotateZ(&mForward, DEG(1.40625));
    Vec3_NormalizeTo(&normalCopy, &mForward);
    Vec3_Cross(&tangent, &mForward, &sUnitZ);
    mSide.x = tangent.x;
    mSide.y = tangent.y;
    mSide.z = tangent.z;
    Vec3_NormalizeTo(&tangentCopy, &mSide);
    Quaternion_FromVector3(mRotation, &sUnitY, &mForward);
    Quaternion_Normalize(mRotation);
    MotionHover();
}

void TrmpItem::SetMotionSpinHover() {
    mPhase = 0;
    mState = &TrmpItem::MotionSpinHover;
}

void TrmpItem::MotionSpinDrift() {
    /* The spin axis and the reference direction, built on first use. */
    static Vector3 sUnitY(0, FX32_ONE, 0);
    static Vector3 sUnitZ(0, 0, FX32_ONE);

    struct Vector3 normalCopy, tangent, tangentCopy;

    Vec3_RotateZ(&mForward, DEG(1.40625));
    Vec3_NormalizeTo(&normalCopy, &mForward);
    Vec3_Cross(&tangent, &mForward, &sUnitZ);
    mSide.x = tangent.x;
    mSide.y = tangent.y;
    mSide.z = tangent.z;
    Vec3_NormalizeTo(&tangentCopy, &mSide);
    Quaternion_FromVector3(mRotation, &sUnitY, &mForward);
    Quaternion_Normalize(mRotation);
}

void TrmpItem::SetMotionSpinDrift() {
    mState = &TrmpItem::MotionSpinDrift;
}

void TrmpItem::MotionSpinSway() {
    /* The spin axis and the reference direction, built on first use. */
    static Vector3 sUnitY(0, FX32_ONE, 0);
    static Vector3 sUnitZ(0, 0, FX32_ONE);

    struct Vector3 normalCopy;
    struct Vector3 tangent;
    struct Vector3 tangentCopy;
    Vec3_RotateZ(&mForward, DEG(1.40625));
    Vec3_NormalizeTo(&normalCopy, &mForward);
    Vec3_Cross(&tangent, &mForward, &sUnitZ);
    mSide.x = tangent.x;
    mSide.y = tangent.y;
    mSide.z = tangent.z;
    Vec3_NormalizeTo(&tangentCopy, &mSide);
    Quaternion_FromVector3(mRotation, &sUnitY, &mForward);
    Quaternion_Normalize(mRotation);
    MotionSway();
}

void TrmpItem::SetMotionSpinSway() {
    mPhase = DEG(45);
    mState = &TrmpItem::MotionSpinSway;
}

void TrmpItem::MotionHover() {
    mPhase += DEG(1.40625);
    if (mPhase & 0x8000 /* the half-turn bit of the phase */) {
        mVel.y = FX32_CONST(0.75);
    } else {
        mVel.y = -FX32_CONST(0.75);
    }
}

void TrmpItem::SetMotionHover() {
    mPhase = 0;
    mState = &TrmpItem::MotionHover;
}

void TrmpItem::MotionSway() {
    int distanceFromCenterY;
    int xSpeed = FX32_CONST(0.25);

    mPhase += DEG(0.3515625);

    distanceFromCenterY = mPos.y - FX32_CONST(116);
    if (distanceFromCenterY < 0)
        distanceFromCenterY = -distanceFromCenterY;
    xSpeed += FX_Div(distanceFromCenterY, FX32_CONST(76)) >> 3;

    if (mPhase & 0x4000 /* the quarter-turn bit of the phase */)
        mVel.x = xSpeed;
    else
        mVel.x = -xSpeed;
}

void TrmpItem::SetMotionSway() {
    mPhase = DEG(45);
    mState = &TrmpItem::MotionSway;
}

void TrmpItem::MotionSpin() {
    /* The spin axis and the reference direction, built on first use. */
    static Vector3 sUnitY(0, FX32_ONE, 0);
    static Vector3 sUnitZ(0, 0, FX32_ONE);

    struct Vector3 normalCopy, tangent, tangentCopy;

    Vec3_RotateZ(&mForward, DEG(1.40625));
    Vec3_NormalizeTo(&normalCopy, &mForward);
    Vec3_Cross(&tangent, &mForward, &sUnitZ);
    mSide.x = tangent.x;
    mSide.y = tangent.y;
    mSide.z = tangent.z;
    Vec3_NormalizeTo(&tangentCopy, &mSide);
    Quaternion_FromVector3(mRotation, &sUnitY, &mForward);
    Quaternion_Normalize(mRotation);
}

void TrmpItem::SetMotionSpin() {
    mVel.y = 0;
    mState = &TrmpItem::MotionSpin;
}

void TrmpItem::MotionBob() {
    int y = mPos.y;
    if (y > FX32_CONST(128)) {
        mVel.y = -FX32_ONE;
        return;
    }
    if (y < -FX32_CONST(96))
        mVel.y = FX32_ONE;
}

void TrmpItem::SetMotionBob() {
    mVel.y = FX32_ONE;
    mState = &TrmpItem::MotionBob;
}

void TrmpItem::MotionPatrol() {
    int itemType = mSizeIdx;
    if (mPos.x > sTrmpItemPatrolLimits[itemType]) {
        mVel.x = -sTrmpItemPatrolSpeed[itemType];
        return;
    }
    if (mPos.x < -sTrmpItemPatrolLimits[itemType]) {
        mVel.x = sTrmpItemPatrolSpeed[itemType];
    }
}

void TrmpItem::SetMotionPatrol() {
    int itemType = mSizeIdx;
    mVel.x = sTrmpItemPatrolSpeed[itemType];
    mState = &TrmpItem::MotionPatrol;
}

void TrmpItem::MotionStill() {}

void TrmpItem::SetMotionStill() {
    mState = &TrmpItem::MotionStill;
}

void TrmpItem::StateAppear() {
    int yScaleReady = ApproachLinear(mScale.y, FX32_ONE, FX32_CONST(0.046875));
    int xScaleReady = ApproachLinear(mScale.x, FX32_ONE, FX32_CONST(0.09375));
    int zScaleReady = ApproachLinear(mScale.z, FX32_ONE, FX32_CONST(0.09375));
    int responseScaleReady = ApproachLinear(mAppearScale, FX32_CONST(0.5), FX32_CONST(0.0234375));
    if (yScaleReady == 0)
        return;
    if (xScaleReady == 0)
        return;
    if ((zScaleReady & responseScaleReady) == 0)
        return;
    switch (mMotionKind) {
    case TRMP_MOTION_PATROL:
        SetMotionPatrol();
        break;
    case TRMP_MOTION_BOB:
        SetMotionBob();
        break;
    case TRMP_MOTION_SPIN:
        SetMotionSpin();
        break;
    case TRMP_MOTION_STILL:
        SetMotionStill();
        break;
    case TRMP_MOTION_SWAY:
        SetMotionSway();
        break;
    case TRMP_MOTION_HOVER:
        SetMotionHover();
        break;
    case TRMP_MOTION_SPIN_DRIFT:
        SetMotionSpinDrift();
        break;
    case TRMP_MOTION_SPIN_SWAY:
        SetMotionSpinSway();
        break;
    case TRMP_MOTION_SPIN_HOVER:
        SetMotionSpinHover();
        break;
    }
}

void TrmpItem::StartAppear() {
    ApproachLinear(sTrmpItemsActive, sTrmpItemCount, 1);
    mAlpha = TRMP_LINE_MAX_ALPHA;
    mVel.x = 0;
    mVel.y = 0;
    mVel.z = 0;
    mState = &TrmpItem::StateAppear;
}

void TrmpItem::ReflectOffLine(TrampolineObjectCallbacks *jumper) {
    Vector3 negativeEndOffset;
    Vector3 positiveEndOffset;
    Vector3 itemToJumper;
    Vector3 pushSum;
    Vector3 halfSpan;
    Vector3 normalVelocityChange;
    Vector3 relativePosition;
    Vector3 negativeEndCorrection;
    Vector3 positiveEndCorrection;
    Vector3 endVelocityChange;
    Vector3 *position;
    int along;
    Vector3 *velocity;
    int negativeEndDistance;
    int positiveEndDistance;
    int across;

    if (mState == &TrmpItem::GrowScale)
        return;

    position = jumper->GetPos();
    velocity = jumper->GetVelocity();

    pushSum = gZeroVector3;
    Vec3_Sub(&relativePosition, position, &mPos);
    positiveEndOffset = relativePosition;
    negativeEndOffset = relativePosition;
    itemToJumper = relativePosition;

    Vec3_MulScalar(&halfSpan, &mSide, sTrmpItemHitWidths[mSizeIdx]);
    VEC_Add(&negativeEndOffset, &halfSpan, &negativeEndOffset);
    VEC_Subtract(&positiveEndOffset, &halfSpan, &positiveEndOffset);

    negativeEndOffset.y += FX32_CONST(14);
    positiveEndOffset.y += FX32_CONST(14);
    negativeEndOffset.y >>= 1;
    positiveEndOffset.y >>= 1;

    negativeEndDistance = VEC_Mag(&negativeEndOffset);
    positiveEndDistance = VEC_Mag(&positiveEndOffset);
    along = VEC_DotProduct(&itemToJumper, &mSide);
    across = VEC_DotProduct(&itemToJumper, &mForward);

    if (negativeEndDistance < FX32_CONST(14) && NormalizeVec3IfNonZero(&negativeEndOffset) != 0) {
        Vec3_MulScalarInPlace(&negativeEndOffset, FX32_CONST(14) - negativeEndDistance);
        negativeEndOffset.y <<= 1;
        Vec3_MulScalar(&negativeEndCorrection, &negativeEndOffset, mAppearScale);
        VEC_Add(position, &negativeEndCorrection, position);
        VEC_Add(&pushSum, &negativeEndOffset, &pushSum);
        ((TrampolineJumperCounts *)jumper)->mItemPushCount += 1;
    } else if (positiveEndDistance < FX32_CONST(14) && NormalizeVec3IfNonZero(&positiveEndOffset) != 0) {
        Vec3_MulScalarInPlace(&positiveEndOffset, FX32_CONST(14) - positiveEndDistance);
        positiveEndOffset.y <<= 1;
        Vec3_MulScalar(&positiveEndCorrection, &positiveEndOffset, mAppearScale);
        VEC_Add(position, &positiveEndCorrection, position);
        VEC_Add(&pushSum, &positiveEndOffset, &pushSum);
        ((TrampolineJumperCounts *)jumper)->mItemPushCount += 1;
    }

    Vec3_MulScalar(&endVelocityChange, &pushSum, FX32_CONST(0.0625));
    VEC_Add(velocity, &endVelocityChange, velocity);

    {
        int x = velocity->x;
        if (x < -FX32_CONST(1))
            x = -FX32_CONST(1);
        else if (x > FX32_CONST(1))
            x = FX32_CONST(1);
        velocity->x = x;
    }

    {
        int maxYVelocity = sTrmp2RiseSpeedMax;
        int minYVelocity = sTrmp2FallSpeed;
        int y = velocity->y;
        if (y >= minYVelocity) {
            if (y <= maxYVelocity)
                maxYVelocity = y;
            minYVelocity = maxYVelocity;
        }
        velocity->y = minYVelocity;
    }

    if ((across < 0 ? -across : across) >= FX32_CONST(14))
        return;

    if (along < 0)
        along = -along;
    if (along >= sTrmpItemHitWidths[mSizeIdx])
        return;

    Vec3_MulScalar(&normalVelocityChange, &mForward, FX32_CONST(0.02734375));
    if (across > 0)
        Vec3_MulScalarInPlace(&normalVelocityChange, -FX32_CONST(1));
    {
        int yChange = normalVelocityChange.y;
        if (yChange > FX32_CONST(0.03125))
            yChange = FX32_CONST(0.03125);
        normalVelocityChange.y = yChange;
    }
    VEC_Add(velocity, &normalVelocityChange, velocity);
}

/* The ROM re-reads sTrmpItems and recomputes the element address at each use,
   so UpdateWithJumper indexes sTrmpItems[itemIndex] afresh each time; caching
   the element in a local reallocates the whole loop. */

void TrmpItem::UpdateWithJumper(TrampolineObjectCallbacks *jumperObject, int arg1) {
    TrampolineJumperCounts *jumper = (TrampolineJumperCounts *)jumperObject;
    int itemIndex;
    int doubling;
    int scoreIncrement;
    int hitCount;
    int scoreDoublings;

    if (sTrmpItemHitsOff != 0)
        return;
    jumper->mItemPushCount = 0;

    for (itemIndex = 0; itemIndex < sTrmpItemCount; itemIndex++) {
        if (sTrmpItems[itemIndex].mActive == 0)
            continue;
        sTrmpItems[itemIndex].ReflectOffLine(jumper);
        if (sTrmpItems[itemIndex].HitTest2D(jumper, arg1) == 0)
            continue;
        ApproachLinear(sTrmpItemsHit, MG_COUNTER_MAX, 1);
        hitCount = jumper->mItemHitCount;
        // Double the award for each prior hit, up to six doublings.
        scoreIncrement = TRMP_LINE_SCORE_STEP;
        scoreDoublings = (hitCount > TRMP_LINE_MAX_DOUBLINGS) ? TRMP_LINE_MAX_DOUBLINGS : hitCount;
        for (doubling = 0; doubling < scoreDoublings; doubling++)
            scoreIncrement <<= 1;
        switch (hitCount) {
        case 0:
            D3D_PlaySeAtX(NCS_SE_MGM_RING1, sTrmpItems[itemIndex].mPos.x);
            break;
        case 1:
            D3D_PlaySeAtX(NCS_SE_MGM_RING2, sTrmpItems[itemIndex].mPos.x);
            break;
        case 2:
            D3D_PlaySeAtX(NCS_SE_MGM_RING3, sTrmpItems[itemIndex].mPos.x);
            break;
        case 3:
            D3D_PlaySeAtX(NCS_SE_MGM_RING4, sTrmpItems[itemIndex].mPos.x);
            break;
        case 4:
        default:
            D3D_PlaySeAtX(NCS_SE_MGM_RING5, sTrmpItems[itemIndex].mPos.x);
            break;
        }
        ApproachLinear(sTrmp2Score, TRMP_LINE_MAX_SCORE, scoreIncrement);
        Trmp2Spinner_InitAll(jumper->mItemHitCount);
        sTrmpItems[itemIndex].ProjectToScreen((short)scoreIncrement);
        jumper->mItemHitCount++;
    }
}

// The caller supplies a third argument; this implementation does not read it.
int TrmpItem::HitTest2D(TrampolineObjectCallbacks *jumper, int) {
    Vector2 currentProjection, previousProjection, lineStart, lineEnd;
    Vector2 testDirection, firstOffset, secondOffset;
    Vector2 movementDirection, toEnd, toStart;
    int currentSide, previousSide, endSide, startSide;
    int result;

    if (mState == &TrmpItem::StateAppear || mState == &TrmpItem::GrowScale)
        return 0;

    result = 0;
    ProjectOnLine(jumper, &currentProjection, &previousProjection);

    {
        const int *halfLengths = sTrmpItemHitWidths;
        lineStart.x = -halfLengths[mSizeIdx];
        lineStart.y = 0;
        lineEnd.x = halfLengths[mSizeIdx];
        lineEnd.y = 0;
    }

    // The projections must straddle the line without lying on it together.
    testDirection.SetDiff(&lineEnd, &lineStart);
    firstOffset.SetDiff(&currentProjection, &lineStart);
    secondOffset.SetDiff(&previousProjection, &lineStart);
    currentSide = testDirection.Cross(&firstOffset);
    previousSide = testDirection.Cross(&secondOffset);
    if (currentSide < -1)
        currentSide = -1;
    else if (currentSide > 1)
        currentSide = 1;
    if (previousSide < -1)
        previousSide = -1;
    else if (previousSide > 1)
        previousSide = 1;
    if (currentSide * previousSide <= 0 && (currentSide != 0 || previousSide != 0)) {

        // Require an intersection strictly between the two line endpoints.
        movementDirection.SetDiff(&currentProjection, &previousProjection);
        testDirection = movementDirection;
        toEnd.SetDiff(&lineEnd, &currentProjection);
        firstOffset = toEnd;
        toStart.SetDiff(&lineStart, &currentProjection);
        secondOffset = toStart;
        endSide = testDirection.Cross(&firstOffset);
        startSide = testDirection.Cross(&secondOffset);
        if (endSide < -1)
            endSide = -1;
        else if (endSide > 1)
            endSide = 1;
        if (startSide < -1)
            startSide = -1;
        else if (startSide > 1)
            startSide = 1;
        if (endSide * startSide < 0 && (endSide != 0 || startSide != 0))
            result = 1;
    }
    return result;
}

void TrmpItem::ProjectOnLine(TrampolineObjectCallbacks *jumper, Vector2 *currentProjection,
                             Vector2 *previousProjection) {
    struct Vector3 currentPosition, previousPosition, currentRelative, previousRelative;
    struct Vector3 *position;
    int across;

    position = jumper->GetPos();
    currentPosition.x = position->x;
    currentPosition.y = position->y;
    currentPosition.z = position->z;
    position = jumper->GetPrevPos();
    previousPosition.x = position->x;
    previousPosition.y = position->y;
    previousPosition.z = position->z;
    Vec3_Sub(&currentRelative, &currentPosition, &mPos);
    Vec3_Sub(&previousRelative, &previousPosition, &mPrevPos);
    // Only the current relative position receives this vertical offset.
    currentRelative.y += FX32_CONST(12);
    across = VEC_DotProduct(&mForward, &currentRelative);
    currentProjection->x = VEC_DotProduct(&mSide, &currentRelative);
    currentProjection->y = across;
    across = VEC_DotProduct(&mPrevForward, &previousRelative);
    previousProjection->x = VEC_DotProduct(&mPrevSide, &previousRelative);
    previousProjection->y = across;
}

void TrmpItem::UpdateMatrix() {
    Matrix4x3 rotation;
    Matrix4x3_FromQuaternion(reinterpret_cast<const Quaternion *>(mRotation), &rotation);
    Matrix4x3_FromTranslation(&gScratchMtx, mPos.x, mPos.y, mPos.z);
    MTX_Concat43(&rotation, &gScratchMtx, &gScratchMtx);
    mModel->mat4x3 = gScratchMtx;
    mTexAnim.Update(mModel->data);
    mModel->ApplyOpacity(mAlpha, 0);
    mModel->Render(&mScale);
}

void TrmpItem::Update() {
    (this->*mState)();
    VEC_Add(&mPos, &mVel, &mPos);
    mTexAnim.Advance();
    mPrevPos.x = mPos.x;
    mPrevPos.y = mPos.y;
    mPrevPos.z = mPos.z;
    mPrevForward.x = mForward.x;
    mPrevForward.y = mForward.y;
    mPrevForward.z = mForward.z;
    mPrevSide.x = mSide.x;
    mPrevSide.y = mSide.y;
    mPrevSide.z = mSide.z;
}

void TrmpItem::Init(const VecFx32 *pos, const Vector3 *normal, int itemType, short motion) {
    /* The axis the starting rotation is built about, built on first use. */
    static Vector3 sUnitY(0, FX32_ONE, 0);

    mPos.x = pos->x;
    mPos.y = pos->y;
    mPos.z = pos->z;
    mForward.x = normal->x;
    mForward.y = normal->y;
    mForward.z = normal->z;
    {
        Vector3 *normalComponents = &mForward;
        mSide.x = normalComponents->x;
        mSide.y = normalComponents->y;
        mSide.z = normalComponents->z;
    }
    Vec3_RotateZ(&mSide, -DEG(90));
    mPrevPos.x = mPos.x;
    mPrevPos.y = mPos.y;
    mPrevPos.z = mPos.z;
    {
        Vector3 *cachedPosition = &mPrevPos;
        mSpawnPos.x = cachedPosition->x;
        mSpawnPos.y = cachedPosition->y;
        mSpawnPos.z = cachedPosition->z;
    }
    mPrevForward.x = mForward.x;
    mPrevForward.y = mForward.y;
    mPrevForward.z = mForward.z;
    mPrevSide.x = mSide.x;
    mPrevSide.y = mSide.y;
    mPrevSide.z = mSide.z;
    mRotation[0] = gIdentityQuaternion.x;
    mRotation[1] = gIdentityQuaternion.y;
    mRotation[2] = gIdentityQuaternion.z;
    mRotation[3] = gIdentityQuaternion.w;
    Quaternion_FromVector3(mRotation, &sUnitY, &mForward);
    mSizeIdx = itemType;
    mMotionKind = motion;
    mActive = 1;
    switch (mSizeIdx) {
    case 0:
        mModel = &mRingA;
        break;
    case 1:
        mModel = &mRingB;
        break;
    case 2:
    default:
        mModel = &mRingC;
        break;
    }
    mScale.x = gZeroVector3.x;
    mScale.y = gZeroVector3.y;
    mScale.z = gZeroVector3.z;
    mAppearScale = 0;
    mUnusedInit = 0x5a; /* never read */
    StartAppear();
}

void TrmpItem::Hide() {
    mActive = 0;
}

void TrmpItem::Load() {
    mRingA.SetFile((BMD_File *)sTrmpItemRingAModelFile.filePtr, 1, -1);
    mRingB.SetFile((BMD_File *)sTrmpItemRingBModelFile.filePtr, 1, -1);
    mRingC.SetFile((BMD_File *)sTrmpItemRingCModelFile.filePtr, 1, -1);
    mRingA.SetPolygonID(1);
    mRingB.SetPolygonID(TRMP_LINE_RING_B_POLYGON_ID);
    mRingC.SetPolygonID(TRMP_LINE_RING_C_POLYGON_ID);
    dExtAnmTexSRT_c::Prepare(*(BMD_File *)sTrmpItemRingAModelFile.filePtr, sTrmpItemTextureAnim);
    mTexAnim.SetFile(sTrmpItemTextureAnim, ANIM_LOOP, FX32_ONE, 0);
    Hide();
}

void TrmpItem::UpdateMatricesAll() {
    int itemIndex;
    for (itemIndex = 0; itemIndex < sTrmpItemCount; itemIndex++) {
        TrmpItem *p = &sTrmpItems[itemIndex];
        if (p->mActive != 0)
            p->UpdateMatrix();
    }
}

void TrmpItem::UpdateAll() {
    int itemIndex;
    for (itemIndex = 0; itemIndex < sTrmpItemCount; itemIndex++) {
        TrmpItem *p = &sTrmpItems[itemIndex];
        if (p->mActive != 0)
            p->Update();
    }
}

void TrmpItem::HideAll(u32) {
    int itemIndex;
    for (itemIndex = 0; itemIndex < sTrmpItemCount; itemIndex++)
        sTrmpItems[itemIndex].Hide();
    sTrmpItemsActive = 0;
    sTrmpItemsHit = 0;
    sTrmp2Score = 0;
}

void TrmpItem::ReleaseFiles() {
    sTrmpItemRingAModelFile.Release();
    sTrmpItemRingBModelFile.Release();
    sTrmpItemRingCModelFile.Release();
}

void TrmpItem::LoadAll(char *items, int count) {
    int itemIndex;
    dExtSimpleModel_c::LoadFile(sTrmpItemRingAModelFile);
    dExtSimpleModel_c::LoadFile(sTrmpItemRingBModelFile);
    dExtSimpleModel_c::LoadFile(sTrmpItemRingCModelFile);
    sTrmpItems = (TrmpItem *)items;
    sTrmpItemCount = count;
    for (itemIndex = 0; itemIndex < sTrmpItemCount; itemIndex++)
        sTrmpItems[itemIndex].Load();
}

TrmpItem *TrmpItem::Spawn(const VecFx32 *pos, const Vector3 *normal, int itemType, short motion) {
    int itemIndex = 0;
    TrmpItem *base;
    if (sTrmpItemCount > 0) {
        base = sTrmpItems;
        do {
            if (base->mActive == 0) {
                sTrmpItems[itemIndex].Init(pos, normal, itemType, motion);
                return &sTrmpItems[itemIndex];
            }
            itemIndex++;
            base++;
        } while (itemIndex < sTrmpItemCount);
    }
    return 0;
}

void TrmpLine::PointDistance(Vector3 *referencePoint, const Vector3 *offsetVector) {
    int row;
    int negatedProjection = -VEC_DotProduct(offsetVector, &mNormal);
    int *amplitude = mFlexAmplitude;
    VecFx32 *restVertex = mRestVerts;
    int weightedAmplitude;
    int *gridWeight = sTrmpLineFlexWeights;
    for (row = 0; row < TRMP_LINE_GRID; row++) {
        int column;
        for (column = 0; column < TRMP_LINE_GRID; column++) {
            Vector3 delta;
            VEC_Subtract(restVertex, referencePoint, &delta);
            /* The long long widening is load-bearing (measured 2026-11-06).
               tools/delaunder.py accepts its removal because it byte-checks only
               one function of this TU; the per-function gate reports NO-REPRO. */
            int halfLength = (long long)(mHalfWidth);
            int distance = VEC_Mag(&delta);
            int distanceWeight = FX_Div(halfLength, halfLength + distance);
            int weightedProjection = FX_MUL(negatedProjection, *gridWeight);
            weightedAmplitude = FX_MUL(weightedProjection, distanceWeight);
            *amplitude = weightedAmplitude;
            restVertex++;
            gridWeight++;
            amplitude++;
        }
    }
}

void TrmpLine::ComputeNormals() {
    Vector3 columnEdge;
    Vector3 rowEdge;
    VecFx32 *v;
    VecFx32 *normal;
    int *packedNormal;
    int row;
    int column;

    v = mVerts;
    normal = mNormals;
    packedNormal = mPackedNormals;

    for (row = 0; row < TRMP_LINE_GRID; row++) {
        for (column = 0; column < TRMP_LINE_GRID; column++) {
            int *components;

            components = (int *)&columnEdge;
            components[0] = 0;
            components[1] = 0;
            components[2] = 0;
            components = (int *)&rowEdge;
            components[0] = 0;
            components[1] = 0;
            components[2] = 0;

            if (column == 0)
                VEC_Subtract(v, v + 1, &columnEdge);
            else if (column == TRMP_LINE_LAST)
                VEC_Subtract(v - 1, v, &columnEdge);
            else
                VEC_Subtract(v - 1, v + 1, &columnEdge);

            if (row == 0)
                VEC_Subtract(v, v + TRMP_LINE_GRID, &rowEdge);
            else if (row == TRMP_LINE_LAST)
                VEC_Subtract(v - TRMP_LINE_GRID, v, &rowEdge);
            else
                VEC_Subtract(v - TRMP_LINE_GRID, v + TRMP_LINE_GRID, &rowEdge);

            VEC_CrossProduct(&columnEdge, &rowEdge, normal);
            VEC_Normalize(normal, normal);

            normal->x = FX_MUL(normal->x, TRMP_LINE_NORMAL_SCALE);
            normal->y = FX_MUL(normal->y, TRMP_LINE_NORMAL_SCALE);
            normal->z = FX_MUL(normal->z, TRMP_LINE_NORMAL_SCALE);

            *packedNormal = ((normal->x >> 3) & TRMP_LINE_NORMAL_COMPONENT) |
                            (((normal->y >> 3) & TRMP_LINE_NORMAL_COMPONENT) << 10) |
                            (((normal->z >> 3) & TRMP_LINE_NORMAL_COMPONENT) << 20);

            normal++;
            packedNormal++;
            v++;
        }
    }
}

/* Loads the object's placement and scale matrices, then draws its 4x4 vertex
 * patch (positions mVerts, packed normals mPackedNormals) as three triangle
 * strips per face, the back face first with negated normals. Each normal
 * pointer steps in its own statement after the REG_NORMAL write; stepping it
 * inside the write reorders the vertex loads. */
void TrmpLine::Draw() {
    int i;
    Matrix4x3 m2;
    Matrix4x3 m1;
    Matrix4x3_FromTranslation(&gScratchMtx, mCenter.x, mCenter.y, mCenter.z);
    MTX_Concat43(&gScratchMtx, &gViewMtx, &m1);
    Matrix4x3_ApplyInPlaceToScale(&gScratchMtx, mScale.x, mScale.y, mScale.z);
    MTX_Concat43(&gScratchMtx, &gViewMtx, &m2);
    G3_MtxMode(GX_MTXMODE_POSITION_VECTOR);
    G3_LoadMtx43(m1.m);
    G3_MtxMode(GX_MTXMODE_POSITION);
    G3_LoadMtx43(m2.m);
    G3_Scale(FX32_CONST(256), FX32_CONST(256), FX32_CONST(256));
    G3_MtxMode(GX_MTXMODE_TEXTURE);
    G3_Identity();
    G3_TexImageParam(GX_TEXFMT_PLTT16, GX_TEXGEN_NORMAL, GX_TEXSIZE_S32, GX_TEXSIZE_T64,
                     GX_TEXREPEAT_ST, GX_TEXFLIP_S, GX_TEXPLTTCOLOR0_USE, (u32)sTrmpLineTexAddr);
    G3_TexPlttBase((u32)sTrmpLinePlttAddr, GX_TEXFMT_PLTT16);
    {
        int polygonId = mSlotIndex;
        const unsigned short *diffuse = sTrmpLineDiffuse;
        /* Load-bearing launder: a plain mAlpha read reorders the
           POLYGON_ATTR loads (28 words differ). r63: a const pointer to
           mAlpha, an int or u8 local, and the attribute bits in SDK
           order all leave 30 words different. */
        /* Kept (#821 r79): an inline LineAlpha(this) returning int or unsigned char, held in
           polygonAlpha or written into the attribute, is 30 words off. */
        volatile unsigned char *alpha = &mAlpha;
        int polygonAlpha = *alpha;
        REG_POLYGON_ATTR = (((polygonId + 1) << 24) | TRMP_LINE_POLY_ATTR) | (polygonAlpha << 16); /* light 1, mode, culling and fog flags of the line polygons */
        {
            unsigned bounce = mBounceCount;
            REG_DIF_AMB = diffuse[bounce] | (sTrmpLineAmbient[bounce] << 16);
        }
    }
    REG_SPE_EMI = 0x8000; /* bit 15: use the shininess table */

    /* back face: row i then row i+1, normals negated */
    for (i = 0; i < TRMP_LINE_LAST; i++) { /* the 3 quad rows between the 4 vertex rows */
        VecFx32 *v0 = &mVerts[i * 4];
        VecFx32 *v1 = &mVerts[(i + 1) * 4];
        int *n0 = &mPackedNormals[i * 4];
        int *n1 = &mPackedNormals[(i + 1) * 4];
        int k;
        G3_Begin(GX_BEGIN_TRIANGLE_STRIP);
        for (k = 0; k < TRMP_LINE_GRID; k++) {
            REG_TEXCOORD = sTrmpLineTexCoords[i * 4 + k];
            REG_NORMAL = -*n0 & TRMP_LINE_NORMAL_REG_MASK;
            n0++;
            G3_Vtx(v0->x >> 8, v0->y >> 8, v0->z >> 8);
            v0++;
            REG_TEXCOORD = sTrmpLineTexCoords[(i + 1) * 4 + k];
            REG_NORMAL = -*n1 & TRMP_LINE_NORMAL_REG_MASK;
            n1++;
            G3_Vtx(v1->x >> 8, v1->y >> 8, v1->z >> 8);
            v1++;
        }
        G3_End();
    }

    /* front face: row i+1 then row i */
    for (i = 0; i < TRMP_LINE_LAST; i++) { /* the 3 quad rows between the 4 vertex rows */
        VecFx32 *v0 = &mVerts[i * 4];
        VecFx32 *v1 = &mVerts[(i + 1) * 4];
        int *n0 = &mPackedNormals[i * 4];
        int *n1 = &mPackedNormals[(i + 1) * 4];
        int k;
        G3_Begin(GX_BEGIN_TRIANGLE_STRIP);
        for (k = 0; k < TRMP_LINE_GRID; k++) {
            REG_TEXCOORD = sTrmpLineTexCoords[(i + 1) * 4 + k];
            REG_NORMAL = *n1;
            n1++;
            G3_Vtx(v1->x >> 8, v1->y >> 8, v1->z >> 8);
            v1++;
            REG_TEXCOORD = sTrmpLineTexCoords[i * 4 + k];
            REG_NORMAL = *n0;
            n0++;
            G3_Vtx(v0->x >> 8, v0->y >> 8, v0->z >> 8);
            v0++;
        }
        G3_End();
    }
}

void TrmpLine::Update() {
    (this->*mState)();
}

void TrmpLine::StateFade() {
    if (ApproachLinear2(mAlpha, 0, 1) != 0) {
        mStatus = 0;
        return;
    }
    mScale.x += FX32_CONST(0.03125);
    mScale.y += FX32_CONST(0.03125);
    mScale.z += FX32_CONST(0.03125);
    ComputeNormals();
}

void TrmpLine::SetStateFade() {
    mState = &TrmpLine::StateFade;
}

void TrmpLine::StateSettle() {
    int normalX, normalY;
    int negativeSine;
    int deflectionX, deflectionY;
    u16 phase;
    int row, column;
    int targetAmplitude, decayStep;
    int *restPosition, *position, *amplitude;

    if ((gGlobalTimer & 1) != 0) {
        if (ApproachLinear2(mAlpha, 0, 1) != 0) {
            mStatus = 0;
        }
    }

    mWobblePhase += mWobbleSpeed;
    phase = mWobblePhase;

    normalX = mNormal.x;
    normalY = mNormal.y;

    negativeSine = -FX_SinIdx(phase >> 4);

    deflectionX = FX_MUL(normalX, negativeSine);
    deflectionY = FX_MUL(normalY, negativeSine);

    restPosition = (int *)mRestVerts;
    position = (int *)mVerts;
    amplitude = mFlexAmplitude;

    targetAmplitude = 0;
    decayStep = FX32_CONST(0.0625);

    for (row = 0; row < TRMP_LINE_GRID; row++) {
        for (column = 0; column < TRMP_LINE_GRID; column++) {
            position[0] = restPosition[0];
            position[1] = restPosition[1];
            position[2] = restPosition[2];
            position[0] = position[0] + FX_MUL(*amplitude, deflectionX);
            position[1] = position[1] + FX_MUL(*amplitude, deflectionY);
            ApproachLinear(*amplitude, targetAmplitude, decayStep);
            restPosition += 3; /* xyz */
            position += 3;
            amplitude += 1;
        }
    }

    ComputeNormals();
}

void TrmpLine::SetStateSettle() {
    mState = &TrmpLine::StateSettle;
}

void TrmpLine::StateFlex() {
    int row, column;
    int normalX, normalY;
    int angleIndex;
    s16 sine;
    int negativeSine;
    int deflectionX, deflectionY;
    int targetAmplitude;
    int firstColumn;
    int decayStep;
    VecFx32 *restPosition;
    VecFx32 *position;
    int *amplitude;

    PushJumper();

    mWobblePhase += mWobbleSpeed;

    normalX = mNormal.x;
    normalY = mNormal.y;

    angleIndex = mWobblePhase >> 4;
    sine = FX_SinIdx(angleIndex);
    negativeSine = -sine;

    restPosition = mRestVerts;
    position = mVerts;

    deflectionX = FX_MUL(normalX, negativeSine);
    deflectionY = FX_MUL(normalY, negativeSine);

    amplitude = mFlexAmplitude;

    targetAmplitude = 0;
    firstColumn = 0;
    decayStep = FX32_CONST(0.0625);

    for (row = 0; row < TRMP_LINE_GRID; row++) {
        for (column = firstColumn; column < TRMP_LINE_GRID; column++) {
            position->x = restPosition->x;
            position->y = restPosition->y;
            position->z = restPosition->z;
            position->x += FX_MUL(*amplitude, deflectionX);
            position->y += FX_MUL(*amplitude, deflectionY);

            ApproachLinear(*amplitude, targetAmplitude, decayStep);
            restPosition++;
            position++;
            amplitude++;
        }
    }

    ComputeNormals();

    if (mSlotIndex == TRMP_LINE_START_SLOT) /* the start line never expires */
        return;

    if (ApproachLinear2(mLifeTimer, 0, 1) == 0)
        return;

    SetStateFade();
}

void TrmpLine::SetStateFlex() {
    mState = &TrmpLine::StateFlex;
}

/*
 * Per-frame gate-crossing check over the five tracked objects
 * (sTrmpJumpers). For each live object, project its current and
 * previous positions onto the gate frame (line+0x14 / line+0x20 basis,
 * line+0x58 half-width). A segment that crosses the gate records the hit
 * (line+0x38 position, line+0x44
 * direction, state 1 or 2 with a sound whose pitch is lerped from the
 * crossing point), decrements the remaining count at line+0x324 and returns 1
 * when it reaches zero. Segments that miss just outside the gate edges are
 * marked state 3.
 *
 * Shape notes: the +-1 clamps are a ternary macro so the constants rank
 * above the coordinate/index locals in the callee-saved band and still
 * hoist in the compiler's own order; each jumper is read straight out of
 * sTrmpJumpers (no named pool local), so the pool address is a compiler
 * temporary and ranks below currentAlong, as the VEC_DotProduct results
 * returned through math/CalcLib.h's inlines do; the +0x320/+0x324 halfword
 * accesses go through line directly, which yields the ROM's shared
 * line+0x300 base and the copied read.
 */
#define CLAMP(v, lo, hi) ((v) < (lo) ? (lo) : (v) > (hi) ? (hi) : (v))

// Consumed prefix only; no complete jumper-object size is implied.

int TrmpLine::PushJumper() {
    int jumperIndex;
    int currentAlong;

    jumperIndex = 0;
    do {
        int currentAcross, previousAlong, previousAcross;
        Vector3 currentPos, previousPos, movementDelta;
        Vector2 previousProjection, currentProjection;
        Vector2 lineStart, lineEnd;
        Vector2 edgeDirection, firstOffset, secondOffset;
        int crossedLine, previousSide, currentSide;
        Vector3 fromStart, fromEnd, halfLineForStart, halfLineForEnd;
        Vector3 *currentPositionPtr;
        Vector3 *previousPositionPtr;

        if (sTrmpJumpers[jumperIndex] == 0)
            continue;
        if (((TrampolineContactView *)sTrmpJumpers[jumperIndex])->IsActive() == 0)
            continue;

        currentPositionPtr = ((TrampolineContactView *)sTrmpJumpers[jumperIndex])->GetPos();
        currentPos.x = currentPositionPtr->x;
        currentPos.y = currentPositionPtr->y;
        currentPos.z = currentPositionPtr->z;

        previousPositionPtr = ((TrampolineContactView *)sTrmpJumpers[jumperIndex])->GetPrevPos();
        previousPos.x = previousPositionPtr->x;
        previousPos.y = previousPositionPtr->y;
        previousPos.z = previousPositionPtr->z;

        Vec3_Sub(&movementDelta, &currentPos, &previousPos);
        VEC_Subtract(&currentPos, &mCenter, &currentPos);
        VEC_Subtract(&previousPos, &mCenter, &previousPos);

        // Test the previous-to-current segment against the c in its own frame.
        currentAlong = VEC_DotProduct(&mAxis, &currentPos);
        currentAcross = VEC_DotProduct(&mNormal, &currentPos);
        previousAlong = VEC_DotProduct(&mAxis, &previousPos);
        previousAcross = VEC_DotProduct(&mNormal, &previousPos);
        VEC_DotProduct(&mNormal, &movementDelta);
        VEC_DotProduct(&mAxis, &movementDelta);

        currentProjection.y = currentAcross;
        previousProjection.x = previousAlong;
        currentProjection.x = currentAlong;
        previousProjection.y = previousAcross;

        lineStart.x = -(mHalfWidth);
        lineStart.y = 0;
        lineEnd.x = mHalfWidth;
        lineEnd.y = 0;

        edgeDirection.SetDiff(&lineStart, &lineEnd);
        firstOffset.SetDiff(&lineStart, &previousProjection);
        secondOffset.SetDiff(&lineStart, &currentProjection);

        crossedLine = 0;
        previousSide = edgeDirection.Cross(&firstOffset);
        currentSide = edgeDirection.Cross(&secondOffset);
        previousSide = CLAMP(previousSide, -1, 1);
        currentSide = CLAMP(currentSide, -1, 1);

        if (previousSide * currentSide <= 0 && previousSide > currentSide) {
            Vector2 edge, e1, e2;
            int startSide, endSide;
            edge.SetDiff(&previousProjection, &currentProjection);
            edgeDirection = edge;
            e1.SetDiff(&previousProjection, &lineStart);
            firstOffset = e1;
            e2.SetDiff(&previousProjection, &lineEnd);
            secondOffset = e2;

            startSide = edgeDirection.Cross(&firstOffset);
            endSide = edgeDirection.Cross(&secondOffset);
            startSide = CLAMP(startSide, -1, 1);
            endSide = CLAMP(endSide, -1, 1);
            if (startSide * endSide <= 0)
                crossedLine = 1;
        }

        if (crossedLine != 0) {
            int offsetTimesHalfLength, edgeRatio;
            mContactPoint.x = currentPos.x;
            mContactPoint.y = currentPos.y;
            mContactPoint.z = currentPos.z;
            mContactMotion.x = movementDelta.x;
            mContactMotion.y = movementDelta.y;
            mContactMotion.z = movementDelta.z;

            edgeRatio = FX_Div((currentAlong < 0) ? -currentAlong : currentAlong, mHalfWidth);
            {
                int halfLength = mHalfWidth;
                int absoluteAlong = (currentAlong < 0) ? -currentAlong : currentAlong;
                offsetTimesHalfLength = FX_MUL(absoluteAlong, halfLength);
            }

            if (offsetTimesHalfLength < FX32_CONST(1024)) {
                ((TrampolineContactView *)sTrmpJumpers[jumperIndex])->contactState =
                    TRMP_CONTACT_HARD_HIT;
                D3D_PlaySePannedLoop(NCS_SE_MGS_TRP_SUPER, mCenter.x,
                                     (sTrmpLinePushWeakPitchEnd * edgeRatio +
                                      sTrmpLinePushWeakPitchMid * (FX32_CONST(1) - edgeRatio)) >>
                                         FX32_SHIFT);
            } else {
                ((TrampolineContactView *)sTrmpJumpers[jumperIndex])->contactState =
                    TRMP_CONTACT_HIT;
                D3D_PlaySePannedLoop(NCS_SE_MGS_TRPOL1, mCenter.x,
                                     (sTrmpLinePushStrongPitchEnd * edgeRatio +
                                      sTrmpLinePushStrongPitchMid * (FX32_CONST(1) - edgeRatio)) >>
                                         FX32_SHIFT);
            }

            {
                Vector3 *lineNormal =
                    &((TrampolineContactView *)sTrmpJumpers[jumperIndex])->lineNormal;
                lineNormal->x = mNormal.x;
                lineNormal->y = mNormal.y;
                lineNormal->z = mNormal.z;
                ((TrampolineContactView *)sTrmpJumpers[jumperIndex])->alongLine = currentAlong;
                ((TrampolineContactView *)sTrmpJumpers[jumperIndex])->lineHalfLength = mHalfWidth;
                mWobblePhase = 0;
                PointDistance(&mContactPoint, &mContactMotion);

                mBouncesLeft -= 1;
                if (mBouncesLeft == 0) {
                    mStatus = TRMP_LINE_STATUS_SETTLING;
                    SetStateSettle();
                    return 1;
                }
                mBounceCount += 1;
            }
        } else {
            Vec3_MulScalar(&halfLineForStart, &mAxis, mHalfWidth);
            Vec3_Add(&fromStart, &currentPos, &halfLineForStart);
            Vec3_MulScalar(&halfLineForEnd, &mAxis, mHalfWidth);
            Vec3_Sub(&fromEnd, &currentPos, &halfLineForEnd);

            if (fromStart.y < 0 && fromStart.y > -FX32_CONST(48)) {
                if (fromStart.x > -FX32_CONST(8) && fromStart.x < 0) {
                    if (movementDelta.x > 0) {
                        ((TrampolineContactView *)sTrmpJumpers[jumperIndex])->contactState =
                            TRMP_CONTACT_LINE_END;
                    }
                }
            } else {
                if (fromEnd.y < 0 && fromEnd.y > -FX32_CONST(48) && fromEnd.x > 0 && fromEnd.x < FX32_CONST(8) &&
                    movementDelta.x < 0) {
                    ((TrampolineContactView *)sTrmpJumpers[jumperIndex])->contactState =
                        TRMP_CONTACT_LINE_END;
                }
            }
        }
    } while (++jumperIndex < TRMP_LINE_NUM_JUMPERS);
    return 0;
}

/* The minigame's touch-drawn line becomes a strip of grid points, and the
 * routine then picks the object that line cuts closest.
 *
 *   THE FRAME. The ROM opens with `sub sp, sp, #0xd4`: fourteen scratch words
 *   of which thirteen are ever written, then thirteen twelve-byte objects of
 *   which twelve are ever written. sp+0x34 and sp+0xc8 are reserved and never
 *   touched. In C that frame is unreachable, because an unused local emits
 *   nothing and is given no home (six shapes were measured, among them a dead
 *   struct copy, a guarded dead store and an aliasing pointer). A type with a
 *   DECLARED destructor behaves differently: the frontend still reserves its
 *   stack slot even when the optimiser empties it. Vector3 declares one already,
 *   for the arrays the ROM destroys through __cxa_vec_cleanup. `spareVec` and
 *   `spare4` are those two reservations written down. Their original spelling is
 *   not recoverable from the bytes; an elided copy of a by-value return is the
 *   likely source.
 *
 *   THE SWAP TEST. Its two reads go through a per-site const cast (see
 *   notes/mwccarm-codegen.md 6bk). The ROM re-reads both halfwords from memory
 *   after writing them, and the cast is its own CSE class, so the stores above
 *   do not forward into it.
 *   Kept (#821 r82): plain startPoint[0] > endPoint[0], and the whole swap as
 *   an inline helper, both forward the stores -> 0x7f8 of 0x800.
 *
 * `colWeight += 0x555` sits at the tail of the inner loop with the other two
 * induction steps. Placed between the two `cell->x` statements instead, which is
 * where the earlier drafts had it, the whole 0x340..0x3e4 window schedules one
 * slot early and 35 words differ. Nothing else moves that residue: 246 pragma
 * names at on and off, every declaration order and type name, the loop form, the
 * pointer form and the multiply operand order are all inert on it.
 */

/* Kept (#821 r72): no spare4, or a Vector2 in its place, keeps Build at 0x800
   but changes its bytes. */
struct Spare4 {
    s32 v;
    ~Spare4() {}
};

void TrmpLine::Build(short *startPoint, short *endPoint) {
    Spare4 spare4;
    Vector3 startPosition, endPosition;
    Vector3 selectedPosition, selectedVelocity;
    Vector3 relativePosition, velocity;
    Vector3 endpointSum, midpoint, lineSpan, directionCopy, zAxis, lineNormal;
    Vector3 spareVec;
    short swapX, swapY;
    fx32 lineLength, rowStep;
    s32 row;
    s32 flag;
    VecFx32 *cell, *mirror;
    void *bestObj;
    void *jumper;
    Vector3 *positionPtr, *velocityPtr;
    s32 selectedAcross, selectedAlong;
    s32 jumperIndex;
    s32 along, across, normalVelocity;
    s32 halfLength;
    s32 absoluteAlong, offsetTimesHalfLength, edgeRatio;

    mStart[0] = startPoint[0];
    mStart[1] = startPoint[1];
    mEnd[0] = endPoint[0];
    mEnd[1] = endPoint[1];

    startPoint[0] = startPoint[0] - TRMP_LINE_SCREEN_HALF_W;
    startPoint[1] = -startPoint[1];
    endPoint[0] = endPoint[0] - TRMP_LINE_SCREEN_HALF_W;
    endPoint[1] = -endPoint[1];

    const s16 *startCmp = startPoint;
    const s16 *endCmp = endPoint;
    if (*startCmp > *endCmp) {
        swapX = startPoint[0];
        swapY = startPoint[1];
        startPoint[0] = endPoint[0];
        startPoint[1] = endPoint[1];
        endPoint[0] = swapX;
        endPoint[1] = swapY;
    }

    {
        s32 ax = startPoint[0] << 12;
        s32 ay = startPoint[1] << 12;
        startPosition.x = ax;
        startPosition.y = ay;
        startPosition.z = 0;
    }
    {
        s32 bx = endPoint[0] << 12;
        s32 by = endPoint[1] << 12;
        endPosition.x = bx;
        endPosition.y = by;
        endPosition.z = 0;
    }

    Vec3_Add(&endpointSum, &startPosition, &endPosition);
    Vec3_MulScalar(&midpoint, &endpointSum, FX32_CONST(0.5));
    mCenter.x = midpoint.x;
    mCenter.y = midpoint.y;
    mCenter.z = midpoint.z;

    Vec3_Sub(&lineSpan, &endPosition, &startPosition);
    mAxis.x = lineSpan.x;
    mAxis.y = lineSpan.y;
    mAxis.z = lineSpan.z;

    Vec3_NormalizeTo(&directionCopy, &mAxis);

    zAxis.x = 0;
    zAxis.y = 0;
    zAxis.z = FX32_ONE;
    Vec3_Cross(&lineNormal, &mAxis, &zAxis);
    mNormal.x = lineNormal.x;
    mNormal.y = lineNormal.y;
    mNormal.z = lineNormal.z;

    if (mNormal.y < 0) {
        mNormal.x = 0 - mNormal.x;
        mNormal.y = 0 - mNormal.y;
    }

    mContactPoint.x = 0;
    mContactPoint.y = 0;
    mContactPoint.z = 0;
    mContactMotion.x = 0 - mNormal.x;
    mContactMotion.y = 0 - mNormal.y;
    mContactMotion.z = 0 - mNormal.z;
    Vec3_MulScalarInPlace(&mContactMotion, FX32_CONST(0.5));

    VEC_Subtract(&startPosition, &mCenter, &startPosition);
    VEC_Subtract(&endPosition, &mCenter, &endPosition);
    lineLength = Vec3_Dist(&startPosition, &endPosition);
    mHalfWidth = lineLength >> 1;
    rowStep = lineLength / TRMP_LINE_NUM_COLUMN_STEPS;

    {
        s32 column;
        s32 rowFrac, colWeight, colFrac;
        s32 accum;
        s32 negRowFrac;
        s32 rowAbs, colAbs;
        s32 colW, invColWeight, rowW, cornerW, weightA, weightB, weightSq;

        row = 0;
        accum = 0;
        rowFrac = -FX32_CONST(0.09375);
        cell = mVerts;
        mirror = mRestVerts;
        do {
            column = 0;
            negRowFrac = 0 - rowFrac;
            colFrac = -FX32_CONST(0.09375);
            colWeight = 0;
            do {
                colAbs = (colFrac < 0) ? (0 - colFrac) : colFrac;
                colW = FX32_CONST(1) - (FX32_CONST(0.09375) - colAbs);
                invColWeight = FX32_CONST(1) - colWeight;
                rowAbs = (rowFrac < 0) ? negRowFrac : rowFrac;
                rowW = FX32_CONST(1) - (FX32_CONST(0.09375) - rowAbs);
                cornerW = FX_MUL(colW, rowW);
                flag = 0;
                weightA = FX_MUL(invColWeight, cornerW);
                weightSq = FX_MUL(cornerW, cornerW);
                weightB = FX_MUL(colWeight, cornerW);

                cell->x = FX_MUL(endPosition.x, weightB);
                cell->x += FX_MUL(startPosition.x, weightA);
                cell->y = FX_MUL(endPosition.y, weightB);
                cell->y += FX_MUL(startPosition.y, weightA);

                cell->z = accum - mHalfWidth;
                cell->z = FX_MUL(cell->z, weightSq);

                mirror->x = cell->x;
                mirror->y = cell->y;
                mirror->z = cell->z;

                column++;
                colFrac += FX32_CONST(0.0625);
                colWeight += FX32_CONST(1.0 / 3.0); /* one third (the grid is 4 wide, 3 steps) */
                cell++;
                mirror++;
            } while (column < TRMP_LINE_GRID);
            row++;
            accum += rowStep;
            rowFrac += FX32_CONST(0.0625);
        } while (row < TRMP_LINE_GRID);
    }

    mWobblePhase = (s16)flag;
    mWobbleSpeed = FX32_CONST(1.25);
    mAlpha = TRMP_LINE_MAX_ALPHA;
    PointDistance(&mContactPoint, &mContactMotion);
    ComputeNormals();

    mScale.x = FX32_ONE;
    mScale.y = FX32_ONE;
    mScale.z = FX32_ONE;

    bestObj = 0;
    selectedAcross = 0;
    selectedAlong = 0;
    selectedPosition.x = 0;
    selectedPosition.y = 0;
    selectedPosition.z = 0;
    selectedVelocity.x = 0;
    selectedVelocity.y = 0;
    selectedVelocity.z = 0;

    jumperIndex = 0;
    do {
        jumper = sTrmpJumpers[jumperIndex];
        if (jumper != 0) {
            if (((TrampolineObjectCallbacks *)jumper)->IsActive() != 0) {
                jumper = sTrmpJumpers[jumperIndex];
                positionPtr = ((TrampolineObjectCallbacks *)jumper)->GetPos();
                relativePosition.x = positionPtr->x;
                relativePosition.y = positionPtr->y;
                relativePosition.z = positionPtr->z;
                jumper = sTrmpJumpers[jumperIndex];
                velocityPtr = ((TrampolineObjectCallbacks *)jumper)->GetVelocity();
                velocity.x = velocityPtr->x;
                velocity.y = velocityPtr->y;
                velocity.z = velocityPtr->z;

                VEC_Subtract(&relativePosition, &mCenter, &relativePosition);
                along = VEC_DotProduct(&mAxis, &relativePosition);
                across = VEC_DotProduct(&mNormal, &relativePosition);
                normalVelocity = VEC_DotProduct(&mNormal, &velocity);
                VEC_DotProduct(&mAxis, &velocity);

                if (normalVelocity < FX32_CONST(0.0625) && across <= selectedAcross && across > -FX32_CONST(36)) {
                    s32 halfLength = mHalfWidth;
                    if (along > -halfLength && along < halfLength) {
                        selectedPosition = relativePosition;
                        selectedVelocity = velocity;
                        bestObj = sTrmpJumpers[jumperIndex];
                        selectedAcross = across;
                        selectedAlong = along;
                    }
                }
            }
        }
        jumperIndex++;
    } while (jumperIndex < TRMP_LINE_NUM_JUMPERS);

    if (bestObj != 0) {
        mContactPoint.x = selectedPosition.x;
        mContactPoint.y = selectedPosition.y;
        mContactPoint.z = selectedPosition.z;
        mContactMotion.x = selectedVelocity.x;
        mContactMotion.y = selectedVelocity.y;
        mContactMotion.z = selectedVelocity.z;

        absoluteAlong = (selectedAlong < 0) ? (0 - selectedAlong) : selectedAlong;
        edgeRatio = FX_Div(absoluteAlong, mHalfWidth);
        halfLength = mHalfWidth;
        absoluteAlong = (selectedAlong < 0) ? (0 - selectedAlong) : selectedAlong;
        offsetTimesHalfLength = FX_MUL(absoluteAlong, halfLength);
        if (offsetTimesHalfLength < FX32_CONST(1024)) {
            ((TrampolineContactView *)bestObj)->contactState = TRMP_CONTACT_HARD_HIT;
            D3D_PlaySePannedLoop(NCS_SE_MGS_TRP_SUPER, mCenter.x,
                                 (sTrmpLineWeakPitchEnd * edgeRatio +
                                  sTrmpLineWeakPitchMid * (FX32_CONST(1) - edgeRatio)) >>
                                     FX32_SHIFT);
        } else {
            ((TrampolineContactView *)bestObj)->contactState = TRMP_CONTACT_HIT;
            D3D_PlaySePannedLoop(NCS_SE_MGS_TRPOL1, mCenter.x,
                                 (sTrmpLineStrongPitchEnd * edgeRatio +
                                  sTrmpLineStrongPitchMid * (FX32_CONST(1) - edgeRatio)) >>
                                     FX32_SHIFT);
        }
        ((TrampolineContactView *)bestObj)->lineNormal.x = mNormal.x;
        ((TrampolineContactView *)bestObj)->lineNormal.y = mNormal.y;
        ((TrampolineContactView *)bestObj)->lineNormal.z = mNormal.z;
        ((TrampolineContactView *)bestObj)->alongLine = selectedAlong;
        ((TrampolineContactView *)bestObj)->lineHalfLength = mHalfWidth;
        mStatus = TRMP_LINE_STATUS_SETTLING;
        PointDistance(&mContactPoint, &mContactMotion);
        SetStateSettle();
        return;
    }

    mLifeTimer = TRMP_LINE_LIFE_FRAMES;
    mStatus = 1;
    SetStateFlex();
}

void TrmpLine::DrawAll() {
    Vector3 light;
    G3_MtxMode(GX_MTXMODE_POSITION_VECTOR);
    G3_LoadMtx43(&gViewMtx);
    light.x = 0;
    light.y = 0;
    light.z = -FX32_CONST(0.998);
    Vec3_RotateX(&light, -DEG(45));
    G3_LightVector(GX_LIGHTID_1, light.x, light.y, light.z);
    G3_LightColor(GX_LIGHTID_1, GX_RGB(31, 31, 31));
    int i;
    for (i = 0; i < TRMP_LINE_NUM_SLOTS; i++) {
        if (sTrmpLines[i].mStatus != 0) {
            sTrmpLines[i].Draw();
        }
    }
}

void TrmpLine::UpdateAll() {
    int i;
    for (i = 0; i < TRMP_LINE_NUM_SLOTS; i++) {
        if (sTrmpLines[i].mStatus != 0)
            sTrmpLines[i].Update();
    }
}

void TrmpLine::ClearAll(u32) {
    int i;
    for (i = 0; i < TRMP_LINE_NUM_PLAYER_SLOTS; i++) {
        sTrmpLines[i].mStatus = 0;
    }
}

void TrmpLine::LoadTextures() {
    sTrmpLineTexAddr = (void *)dExtSimpleModel_c::LoadTextureToVram(sTrmpLineTex, TRMP_LINE_TEX_BYTES);
    sTrmpLinePlttAddr = (void *)Vram_AllocPaletteFromEnd(sTrmpLinePltt, TRMP_LINE_PLTT_BYTES);
}

/* The start line always takes the fourth slot, which TrmpLine::Create never hands out. */
void TrmpLine::CreateStartLineT2() {
    short start[2];
    short end[2];
    start[0] = TRMP_LINE_T2_START_X;
    start[1] = TRMP_LINE_START_Y;
    end[0] = TRMP_LINE_T2_END_X;
    end[1] = TRMP_LINE_START_Y;
    sTrmpLines[TRMP_LINE_START_SLOT].Build(start, end);
    sTrmpLines[TRMP_LINE_START_SLOT].mBouncesLeft = TRMP_LINE_START_BOUNCES;
    sTrmpLines[TRMP_LINE_START_SLOT].mBounceCount = 0;
    sTrmpLines[TRMP_LINE_START_SLOT].mSlotIndex = TRMP_LINE_START_SLOT;
}

/* The start line always takes the fourth slot, which TrmpLine::Create never hands out. */
void TrmpLine::CreateStartLineT1() {
    short start[2];
    short end[2];
    start[0] = TRMP_LINE_T1_START_X;
    start[1] = TRMP_LINE_START_Y;
    end[0] = TRMP_LINE_T1_END_X;
    end[1] = TRMP_LINE_START_Y;
    sTrmpLines[TRMP_LINE_START_SLOT].Build(start, end);
    sTrmpLines[TRMP_LINE_START_SLOT].mBouncesLeft = TRMP_LINE_START_BOUNCES;
    sTrmpLines[TRMP_LINE_START_SLOT].mBounceCount = 0;
    sTrmpLines[TRMP_LINE_START_SLOT].mSlotIndex = TRMP_LINE_START_SLOT;
}

/*
 * Try to place a new line segment between two 16-bit points.
 * Rejects an X span shorter than 8, a zero direction, or a normalized
 * direction whose absolute X component is below 1401. When the full
 * vector is shorter than 0x30000, rescale the direction using a length
 * with Y weighted by 0xc00 (0.75), then rewrite the endpoints around
 * the midpoint. Then find the first free slot (mStatus == 0)
 * among the three, rejecting it if the
 * segment crosses any active (state 1) slot's own segment (mStart/mEnd),
 * and initialises the slot through TrmpLine::Build, returning its
 * address (0 when none is free).
 *
 * Shape notes: the midpoint pair needs named x<<12 / y<<12 temps so the
 * y shift lands in place; the re-scale block reads direction.y inline
 * at both the multiply and the two-word copy into scaledDirection
 * (a named copy of it takes r4 ahead of the umull low word).
 */

int TrmpLine::Create(s16 *startPoint, s16 *endPoint) {
    Short2 deltaPixels;
    Vector2 delta;
    Vector2 direction;
    Vector2 midpoint;
    Vector2 scaledDirection;
    Vector2 adjustedStart;
    Vector2 adjustedEnd;
    Short2 testDirection;
    Short2 firstOffset;
    Short2 secondOffset;
    Short2 otherDirection;
    Short2 firstEndpointOffset;
    Short2 secondEndpointOffset;
    s16 startCopy[2];
    s16 endCopy[2];
    s16 deltaX;
    s16 deltaY;
    int absoluteX;
    int slotIndex;
    int otherSlotIndex;
    TrmpLine *candidateSlot;
    TrmpLine *p;
    int firstCross;
    int secondCross;
    long long weightedYProduct;
    int weightedY;
    int scaledDirectionLength;
    int slotOffset;
    TrmpLine *newLine;

    deltaPixels.SetDiff(startPoint, endPoint);

    deltaX = deltaPixels.x;
    if (deltaX < 0)
        absoluteX = (s16)(-deltaX);
    else
        absoluteX = deltaX;
    if (absoluteX < TRMP_LINE_MIN_SPAN_PX)
        return 0;

    deltaY = deltaPixels.y;
    delta.x = deltaX << 12;
    delta.y = deltaY << 12;
    direction.x = (deltaX >> 1) << 12;
    direction.y = (deltaY >> 1) << 12;

    {
        int ay = startPoint[1];
        int by = endPoint[1];
        int ax = startPoint[0];
        int bx = endPoint[0];
        int y = (ay + by) >> 1;
        int x = (ax + bx) >> 1;
        int x12 = x << 12;
        int y12 = y << 12;
        midpoint.x = x12;
        midpoint.y = y12;
    }

    if (direction.Normalize() == 0)
        return 0;

    {
        int absoluteDirectionX = direction.x;
        if (absoluteDirectionX < 0)
            absoluteDirectionX = -absoluteDirectionX;
        if (absoluteDirectionX < TRMP_LINE_MIN_DIRECTION_X)
            return 0;
    }

    if (delta.Len() < FX32_CONST(48)) {
        weightedYProduct = (long long)direction.y * FX32_CONST(0.75) + FX32_CONST(0.5);
        weightedY = (int)(weightedYProduct >> 12);
        scaledDirection.x = direction.x;
        scaledDirection.y = direction.y;
        scaledDirection.y = weightedY;
        scaledDirectionLength = scaledDirection.Len();
        direction.Scale(FX_Div(FX32_CONST(24), scaledDirectionLength));

        adjustedStart.SetSum(&midpoint, &direction);
        adjustedEnd.SetDiff(&midpoint, &direction);

        startPoint[0] = (s16)(adjustedStart.x >> 12);
        startPoint[1] = (s16)(adjustedStart.y >> 12);
        endPoint[0] = (s16)(adjustedEnd.x >> 12);
        endPoint[1] = (s16)(adjustedEnd.y >> 12);
    }

    candidateSlot = sTrmpLines;
    slotIndex = 0;
    do {
        if (candidateSlot->mStatus == 0) {
            p = sTrmpLines;
            otherSlotIndex = 0;
            do {
                if (slotIndex != otherSlotIndex) {
                    if (p->mStatus == 1) {
                        testDirection.SetDiff(endPoint, startPoint);
                        firstOffset.SetDiff(p->mStart, startPoint);
                        secondOffset.SetDiff(p->mEnd, startPoint);

                        {
                            s16 ax = testDirection.x;
                            s16 ay = testDirection.y;
                            s16 bx = firstOffset.x;
                            s16 by = firstOffset.y;
                            s16 cy = secondOffset.y;
                            firstCross = (int)ax * (int)by - (int)ay * (int)bx;
                            {
                                s16 cx = secondOffset.x;
                                secondCross = (int)ax * (int)cy - (int)ay * (int)cx;
                            }
                        }
                        if (firstCross * secondCross <= 0) {
                            otherDirection.SetDiff(p->mEnd, p->mStart);
                            testDirection.x = otherDirection.x;
                            testDirection.y = otherDirection.y;
                            firstEndpointOffset.SetDiff(startPoint, p->mStart);
                            firstOffset.x = firstEndpointOffset.x;
                            firstOffset.y = firstEndpointOffset.y;
                            secondEndpointOffset.SetDiff(endPoint, p->mStart);
                            secondOffset.x = secondEndpointOffset.x;
                            secondOffset.y = secondEndpointOffset.y;

                            {
                                s16 ax = testDirection.x;
                                s16 ay = testDirection.y;
                                s16 bx = firstOffset.x;
                                s16 by = firstOffset.y;
                                s16 cy = secondOffset.y;
                                firstCross = (int)ax * (int)by - (int)ay * (int)bx;
                                {
                                    s16 cx = secondOffset.x;
                                    secondCross = (int)ax * (int)cy - (int)ay * (int)cx;
                                }
                            }
                            if (firstCross * secondCross <= 0)
                                return 0;
                        }
                    }
                }
                otherSlotIndex++;
                p++;
            } while (otherSlotIndex < TRMP_LINE_NUM_SLOTS);

            startCopy[0] = startPoint[0];
            startCopy[1] = startPoint[1];
            endCopy[0] = endPoint[0];
            endCopy[1] = endPoint[1];
            slotOffset = slotIndex * TRMP_LINE_SIZE;
            newLine = &sTrmpLines[slotIndex];
            newLine->Build(startCopy, endCopy);
            *(s16 *)((int)&sTrmpLines[0].mBouncesLeft + slotOffset) = 1;
            *(u16 *)((int)&sTrmpLines[0].mBounceCount + slotOffset) = 0;
            *(s16 *)((int)&sTrmpLines[0].mSlotIndex + slotOffset) = (s16)slotIndex;
            return (int)newLine;
        }
        slotIndex++;
        candidateSlot++;
    } while (slotIndex < TRMP_LINE_NUM_PLAYER_SLOTS);

    return 0;
}

/* The four line slots. mwcc builds them in this file's static initializer
   with __cxa_vec_ctor and registers their cleanup thunk, __arraydtor. */
TrmpLine sTrmpLines[TRMP_LINE_NUM_SLOTS];

/* The constructor and destructor are inline: mwcc emits a used inline body
   at the end of the file, after the static initializer and __arraydtor, which
   is where the cartridge has D1 and then C1. Out-of-line bodies would come
   ahead of __arraydtor and bring a D2/C2 pair with no ROM home. */
inline TrmpLine::~TrmpLine() {}

inline TrmpLine::TrmpLine() {
    mStatus = 0;
}

/* The ring model handles. The initializer builds them after sTrmpLines,
   in this order. */
ModelFile sTrmpItemRingAModelFile(ASSET_RINGA_BMD);
ModelFile sTrmpItemRingBModelFile(ASSET_RINGB_BMD);
ModelFile sTrmpItemRingCModelFile(ASSET_RINGC_BMD);

/* Lane goals, then the saved copy at +0x10 (sAmidaLaneSaved). */
int sAmidaLaneTargets[8];
