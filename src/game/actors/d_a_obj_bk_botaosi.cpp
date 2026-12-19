//cpp
/**
 * Whomp's Fortress knock-down plank (registry profile BK_BOTAOSI).
 *
 * A plank standing on end. The first hit starts it wobbling
 * (mState 1); a second hit from above, or a ground pound onto it once it
 * wobbles, tips it over (mState 2) toward the side it was struck from,
 * and it lands flat with an earthquake and a thud (mState 3). The cuboid
 * shadow is re-aimed every frame by UpdateShadow.
 *
 * The class's .text, its .init/.ctor pair and the two resource handles'
 * .bss are owned here. ov015 delinks no .data for this class, so the
 * _ZTV / _ZTI / _ZTS group it names is compiler-only output, compared
 * against the cartridge's own copies.
 *
 * SOURCE ORDER IS ROM ORDER. `#pragma defer_codegen off` makes mwccarm emit
 * each function as it is parsed, so this file is written ROM-ascending: the
 * out-of-line destructor first (D1 daObjBk_Botaosi_c::~daObjBk_Botaosi_c, then D0 daObjBk_Botaosi_c::~daObjBk_Botaosi_c; the D2
 * it also produces has no cartridge home and is deadstripped), the factory
 * last. Same arrangement as src/game/actors/d_a_btt_bk.cpp.
 *
 * What stays, and why:
 * - OnKicked and OnAttacked2 keep #pragma long_calls: the ROM
 *   veneers are the pooled `ldr ip,[pc]; bx ip` absolute tail call (0xc
 *   each); a near `b` to HandleHit in this same TU is 4. The
 *   pragma is positional in 2004/b56.
 * - gBkBotaosiCollisionFile / gBkBotaosiModelFile are this class's
 *   KCL and BMD handles, defined at the file end so mwcc emits the .init.
 *   symbols.txt used to coin PoleBillboard_ClsnFile / PoleBillboard_ModelFile
 *   on the same two addresses -- a stale spelling of a discarded class name --
 *   so this TU keeps the address-true spelling, the way d_a_obj_bk_lift.cpp
 *   does for its pair.
 * - sObjBkBotaosiClps is the CLPS block in overlay .data that
 *   this TU does not own; FX_SinCosTable_ is arm9's sin/cos table,
 *   gScratchMtx arm9's scratch matrix, and gCurrentStarId / gCurrentSublevel
 *   arm9 scene state. AngleDiff, IsStarCollectedInCurLevel and Vec3_Add
 *   have no shared header, so they keep a local extern "C" block.
 * - g_profile_BK_BOTAOSI lives outside this TU.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum daObjBk_Botaosi_c_AssetId { ASSET_BK_BOTAOSI_BMD = 0x0589, ASSET_BK_BOTAOSI_KCL = 0x058a };

#pragma defer_codegen off

#include "daObjBk_Botaosi_c.h"
#include "daPly_c.h"
#include "Sound.h"
#include "SharedFilePtr.h"
#include "dBgW.h"
#include "dBgCh_Gnd.h"
#include "nitro/fx/fx.h"
#include "math/CalcLib.h"
#include "math/MtxStack.h"
#include "nitro/fx/fx_trig.h"
#include "sound_data.h"
#include "Sublevel.h"

/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
#define OBJ_BK_BOTAOSI_ON_HIT_BY_MEGA_CHAR_WOBBLE_TIMER_FRAMES 1600
#define OBJ_BK_BOTAOSI_HANDLE_HIT_WOBBLE_TIMER_FRAMES_LIMIT 800
#define OBJ_BK_BOTAOSI_HANDLE_HIT_WOBBLE_TIMER_FRAMES 1600

/* Opacity (0..31) of the drop shadow. */
#define OBJ_BK_BOTAOSI_SHADOW_ALPHA 15

/* daObjBk_Botaosi_c::mState values. */
#define STATE_STAND 0
#define STATE_WOBBLE 1
#define STATE_FALL 2
#define STATE_FALLEN 3

extern ClsnFile gBkBotaosiCollisionFile;  /* collision KCL */
extern ModelFile gBkBotaosiModelFile; /* plank BMD */
extern struct CLPS_Block sObjBkBotaosiClps;

extern s8 gCurrentSublevel;
extern u8 gCurrentStarId;

/* local extern: arm9 C helpers with no shared header yet. */
extern "C" {
int AngleDiff(int a, int b);
}
int IsStarCollectedInCurLevel(int starID);

/* -------------------------------------------------------------------------- */
/* Empty on purpose. mwccarm destroys the dExtShadowModel_c member, then runs
   ~dBgActor_c inline (its dExtSimpleModel_c and dBgW_KcMbg, then ~dActor_c), and emits
   retail D1 followed by D0. D0's deallocation is an inline operator delete,
   which is why nothing here mentions a heap. */
daObjBk_Botaosi_c::~daObjBk_Botaosi_c() {}

/* -------------------------------------------------------------------------- */
void daObjBk_Botaosi_c::OnHitByMegaChar(daPly_c &player) {
    if (mState >= STATE_FALL)
        return;
    player.IncMegaKillCount();
    mState = STATE_FALL;
    mWobbleTimer = OBJ_BK_BOTAOSI_ON_HIT_BY_MEGA_CHAR_WOBBLE_TIMER_FRAMES;
}

/* -------------------------------------------------------------------------- */
#pragma long_calls on
void daObjBk_Botaosi_c::OnKicked(dActor_c &other) {
    HandleHit(&other);
}
#pragma long_calls off

/* -------------------------------------------------------------------------- */
/* The helper is void; the override falls off its end so the call stays a
   tail call, the shape daObjBk_Lift_c::OnStoodOn has in d_a_obj_bk_lift.cpp. */
#pragma long_calls on
void daObjBk_Botaosi_c::OnAttacked2(dActor_c &other) {
    HandleHit(&other);
}
#pragma long_calls off

/* -------------------------------------------------------------------------- */
/* The hit handler OnKicked and OnAttacked2 share. The first hit starts the
   wobble; a hit within 0x2000 of mAngle.y knocks toward -1, one more than
   0x6000 off it toward +1, and one from the flank in between changes
   nothing else. A hit from well above while the wobble is still strong
   tips the plank over. The second `diff < 0x2000` test is dead, but the
   cartridge compiles it: written as a plain else-if chain the branch
   layout changes and the body DIFFs (measured). */
void daObjBk_Botaosi_c::HandleHit(dActor_c *other) {
    int diff;
    s16 angle;

    if (mState >= STATE_FALL)
        return;
    if (mState == STATE_STAND)
        mState++;

    angle = Vec3_HorzAngle(&mPos, &other->mPos);
    diff = AngleDiff(angle, mAngle.y);
    if (diff < DEG(45)) {
        mKnockDir = -1;
    } else {
        if (diff < DEG(45)) {
        } else if (diff < DEG(135)) {
            return;
        }
        mKnockDir = 1;
    }

    if (mState == STATE_WOBBLE) {
        if (mWobbleTimer >= OBJ_BK_BOTAOSI_HANDLE_HIT_WOBBLE_TIMER_FRAMES_LIMIT) {
            if (other->mPos.y > mPos.y + FX32_CONST(100))
                mState++;
        }
    }
    mWobbleTimer = OBJ_BK_BOTAOSI_HANDLE_HIT_WOBBLE_TIMER_FRAMES;
}

/* -------------------------------------------------------------------------- */
/* Re-aims the cuboid shadow. The plank's tilt (the sine of mAngle.x, scaled
   by 0x7d0) sets how far the shadow stretches and toward which end: a
   non-positive tilt turns it a further half turn. It is centred half a lean
   out from mFront*, and once the plank goes over it drops to mFrontFloorY.
   The two scoped row blocks are load-bearing: written flat, with the table
   lookup inlined, the body DIFFs (measured). */
void daObjBk_Botaosi_c::UpdateShadow() {
    u16 yaw;
    int lean = 0;
    int sine = FX_SinIdx((u16)mAngle.x >> 4);
    int tilt = FX_MUL(sine, FX32_CONST(2000));
    yaw = DEG(180);
    if (tilt <= 0) {
        yaw += DEG(180);
        tilt = -tilt;
    }
    lean = lean + tilt;
    Matrix4x3_FromRotationY(&mShadowMat, (s16)(mAngle.y + yaw));
    {
        int front = mFrontPos.x;
        int cosine = FX_CosIdx((u16)(s16)(mAngle.y + yaw) >> 4);
        mShadowMat.t.x = (front + FX_MUL(cosine, (lean >> 1))) >> 3;
    }
    mShadowMat.t.y = mFrontPos.y >> 3;
    {
        int front = mFrontPos.z;
        int sine2 = FX_SinIdx((u16)(s16)(mAngle.y + yaw) >> 4);
        mShadowMat.t.z = (front + FX_MUL(sine2, (lean >> 1))) >> 3;
    }
    if (mState >= STATE_FALL)
        mShadowMat.t.y = mFrontFloorY >> 3;
    DropShadowScaleXYZ(mShadowModel, mShadowMat, FX32_CONST(200), FX32_CONST(300), lean, OBJ_BK_BOTAOSI_SHADOW_ALPHA);
}

/* -------------------------------------------------------------------------- */
/* mModel's matrix from all three angles, the position in its translation
   row. */
void daObjBk_Botaosi_c::UpdateModelMatrix() {
    Matrix4x3_FromRotationXYZExt(&mModel.mat4x3, mAngle.x, mAngle.y, mAngle.z);
    mModel.mat4x3.t.x = mPos.x >> 3;
    mModel.mat4x3.t.y = mPos.y >> 3;
    mModel.mat4x3.t.z = mPos.z >> 3;
}

/* -------------------------------------------------------------------------- */
int daObjBk_Botaosi_c::CleanupResources() {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();

    gBkBotaosiModelFile.Release();
    gBkBotaosiCollisionFile.Release();
    return 1;
}

/* -------------------------------------------------------------------------- */
int daObjBk_Botaosi_c::Render() {
    mModel.Render(0);
    return 1;
}

/* -------------------------------------------------------------------------- */
int daObjBk_Botaosi_c::Behavior() {
    switch (mState) {
    case STATE_STAND:
        break;
    case STATE_WOBBLE: {
        unsigned short ang = mWobbleAng;
        int s = FX_SinIdx(ang >> 4);
        int amp = mKnockDir;
        int prod = amp * s;
        int d = FX_MUL(prod, mWobbleTimer);
        mAngle.x = d;
        if (mWobbleTimer <= 0) {
            mAngle.x = 0;
            mWobbleAng = 0;
            mState = STATE_STAND;
        } else {
            mWobbleTimer -= 8; /* wobble timer units drained per frame */
        }
        mWobbleAng += DEG(5.625);
        break;
    }
    case STATE_FALL: {
        int amt = mKnockDir << 0x17;
        mFallAngVel += amt >> 16;
        mAngle.x += mFallAngVel;
        if (mKnockDir == -1) {
            if (mAngle.x < -DEG(90)) {
                mAngle.x = -DEG(90);
                mFallAngVel = 0;
                mState++;

                Vector3 pos;
                pos.x = mPos.x;
                pos.y = mPos.y;
                pos.z = mPos.z;
                Earthquake(pos, FX32_CONST(8192));
                Sound::PlayBank3(NCS_SE_SCT_WALL_HIT, mCamSpacePos);
            }
        } else {
            mJumpSpeed += FX32_CONST(2);
            mPos.y += mJumpSpeed;
            int limit = mOriginalPosY + FX32_CONST(70);
            if (mPos.y > limit) {
                mPos.y = limit;
            }
            if (mAngle.x > DEG(90)) {
                mAngle.x = DEG(90);
                mFallAngVel = 0;
                mState++;

                Vector3 pos;
                pos.x = mPos.x;
                pos.y = mPos.y;
                pos.z = mPos.z;
                Earthquake(pos, FX32_CONST(8192));
                Sound::PlayBank3(NCS_SE_SCT_WALL_HIT, mCamSpacePos);
            }
        }
        break;
    }
    case STATE_FALLEN:
        break;
    default:
        break;
    }

    UpdateModelMatrix();
    if (IsClsnInRange(0, 0))
        UpdateClsnPosAndRot();
    UpdateShadow();
    return 1;
}

/* -------------------------------------------------------------------------- */
int daObjBk_Botaosi_c::InitResources() {
    Vector3 a, b, c, d;
    int one;

    mModel.SetFile(dExtSimpleModel_c::LoadFile(gBkBotaosiModelFile), 1, -1);
    mShadowModel.InitCuboid();
    UpdateModelMatrix();
    UpdateClsnPosAndRot();
    mMeshCollider.SetFile(dBgW_Kc::LoadFile(gBkBotaosiCollisionFile), mClsnMat, FX32_CONST(1.0), mAngle.y,
                          sObjBkBotaosiClps);

    mAngle.y += DEG(180);
    a.x = 0;
    a.y = 0;
    a.z = -FX32_CONST(250);
    b.x = 0;
    b.y = 0;
    b.z = 0;

    Matrix4x3_FromRotationY(&gScratchMtx, mAngle.y);
    MTX_MultVec43(&a, &gScratchMtx, &b);
    Vec3_Add(&c, &b, &mPos);
    c.y += FX32_CONST(20);
    /* The floor probe under the swing's far end. The ROM destroys it on
       each return, which is the scope-exit destructor of this local. */
    dBgCh_Gnd gnd;
    gnd.SetObjAndPos(c, 0);
    mFrontFloorY = c.y;
    if (gnd.DetectClsn() != 0)
        mFrontFloorY = gnd.clsnY;

    a.x = 0;
    a.y = 0;
    a.z = FX32_CONST(50);
    b.x = 0;
    b.y = 0;
    b.z = 0;

    Matrix4x3_FromRotationY(&gScratchMtx, mAngle.y);
    MTX_MultVec43(&a, &gScratchMtx, &b);
    Vec3_Add(&d, &b, &mPos);

    one = 1;
    mFrontPos.x = d.x;
    mFrontPos.y = d.y;
    mFrontPos.z = d.z;
    mOriginalPosY = mPos.y;
    mKnockDir = one;

    if (gCurrentSublevel == SUBLEVEL_BATTAN_KING_MAP && (gCurrentStarId == 1 || IsStarCollectedInCurLevel(one) == 0) &&
        mPos.y >= FX32_CONST(3500)) {
        return 0;
    }
    return 1;
}

/* -------------------------------------------------------------------------- */
/* BK_BOTAOSI's registry factory. 0x39c is this class's size, and the calls
   the cartridge inlines here -- fBase_c::operator new, dBgActor_c's base
   constructor, the vptr store and dExtShadowModel_c's constructor on the member at
   0x320 -- are exactly what the implicit default constructor of
   `struct daObjBk_Botaosi_c : dBgActor_c` with a dExtShadowModel_c member
   generates. Same shape as daObjBk_Lift_c_classInit in this overlay. */
daObjBk_Botaosi_c *daObjBk_Botaosi_c_classInit() {
    return new daObjBk_Botaosi_c();
}

/* The ROM's initializer constructs the model handle with file ID 1417 and
 * the collision handle with file ID 1418, registering a destructor node for
 * each. mwcc emits __sinit_d_a_obj_bk_botaosi.cpp from these definitions. */
ModelFile gBkBotaosiModelFile(ASSET_BK_BOTAOSI_BMD);
ClsnFile gBkBotaosiCollisionFile(ASSET_BK_BOTAOSI_KCL);
