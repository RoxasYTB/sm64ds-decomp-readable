//cpp
/* Wing cap feather (FEATHER 345) -- ov002/daFeather_c.
 *
 * The collectible feather that gives the player wings: Behavior hands any
 * touching player to daPly_c::InitWingFeathers and destroys itself. Until
 * then it sways down on mDriftSpeed/mSwayAngle float physics shared with the
 * sibling water bubble (daObjAbuku_c), blinking through its last 45 ground
 * frames before it pops.
 *
 * What stays, and why:
 * - dBgCh_Actr_UpdateContinuous_Veneer: arm9's own tail veneer; no method.
 * - Vec3_Asr: its definition takes a plain triple and no header declares it,
 *   so it keeps a local extern "C".
 * - mSwayAngle is an s16 angle: the increment sign-extends it (ldrsh) and
 *   FX_SinIdx((u16)mSwayAngle >> 4) re-reads it zero-extended (ldrh), the
 *   SM64 angle idiom.
 * - dCamera_c::mAngleY (gCamera): the halfword InitResources and Behavior
 *   add 0x4000 to.
 * - gGameMode game-mode flag,
 *   gScratchMtx scratch matrix, gFeatherModelFile file handle: ROM labels.
 * - g_profile_FEATHER is the 0x1c actor descriptor between the typeinfo
 *   and the vtable.
 */

#include "common.h"
#include "GameMode.h"
#include "SpawnInfo.h"
#include "daFeather_c.h"
#include "daPly_c.h"
#include "dCamera_c.h"
#include "SharedFilePtr.h"
#include "dBgCh_Gnd.h"
#include "nitro/fx/fx.h"
#include "nitro/fx/fx_trig.h"
#include "math/Approach.h"
#include "math/CalcLib.h"
#include "math/MtxStack.h"
#include "Particle__System.h"
#include "ParticleIds.h"

/* Actor ids, from symbols/actor_debug_names.tsv. */
#define ACTOR_PLAYER 191

#define FEATHER_FALL_ACCEL 0x199 /* mVertAccel is its negative */
#define FEATHER_LIFE_FRAMES 180
#define FEATHER_SWAY_STEP 0x50
#define FEATHER_GROUND_BRAKE 0x555
#define FEATHER_DRIFT_STEP 0x332
#define FEATHER_BLINK_FRAMES 0x2d /* it blinks on odd frames while mLifeTimer is below this */
#define FEATHER_POS_SHIFT 3
#define FEATHER_SHADOW_ALPHA 0xf
#define FEATHER_SHADOW_SHRINK 0x180

extern ModelFile gFeatherModelFile;
extern unsigned char gGameMode;
extern dCamera_c *gCamera;

/* ==========================================================================
 *
 * The registry factory. It is the TOP of the cartridge's contiguous run, so
 * it is written FIRST here: mwccarm lays .text down in reverse source order.
 *
 * C LINKAGE IS LOAD-BEARING -- the ROM symbol is the bare name.
 * `return new daFeather_c()` MATCHES; the synthesized ctor stores
 * `_ZTV11daFeather_c + 2` because this TU defines the vtable. `new` calls
 * the inherited fBase_c::operator new (`_ZN7fBase_cnwEm`).
 *
 * Reconstructed source-style name: SM64DS proves this class through
 * allocation size, vtable identity, and the FEATHER registry profile; later
 * EAD lineage supplies classInit. Exact original spelling is not preserved.
 * Historical alias: daFeather_c_Spawn.
 * ======================================================================== */

daFeather_c *daFeather_c_classInit(void) {
    return new daFeather_c();
}

extern "C" SpawnInfo<daFeather_c> g_profile_FEATHER = {
    daFeather_c_classInit,
    0x0159,     /* behavior priority */
    0x0159,     /* render priority */
    0x00000002, /* actorFlags */
    0x00060000,
    0x00200000,
    0x01000000,
    0x01000000,
};

/* ==========================================================================
 * Vtable slot 0.
 * ======================================================================== */

int daFeather_c::InitResources() {
    BMD_File *bmd;
    int b;

    bmd = dExtSimpleModel_c::LoadFile(gFeatherModelFile);
    if (!mModel.SetFile(bmd, 1, 1))
        return 0;
    if (!mShadowModel.InitCylinder())
        return 0;

    mVertAccel = -FEATHER_FALL_ACCEL;
    mTerminalVelocity = -FX32_CONST(40);
    mdCcAc_c.Init(this, FX32_CONST(110), FX32_CONST(110), DCC_CHAR_MOVEMENT | DCC_COLLECTABLE, 0);
    UpdateModelAndShadow();
    mWithMeshClsn.Init(this, FX32_CONST(40), FX32_CONST(10), 0, 0);

    mAngle.x = DEG(90);
    mAngle.z = -DEG(90);
    b = (gGameMode == GAME_MODE_VS);
    if (!b) {
        /* dCamera_c::mAngleY, the same halfword Behavior re-reads every frame. */
        mAngle.y = gCamera->mAngleY + DEG(90);
    }
    mLifeTimer = FEATHER_LIFE_FRAMES;
    mSpeed.y = FX32_CONST(3);
    return 1;
}

/* ==========================================================================
 * Vtable slot 6.
 * ======================================================================== */

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

static inline int IsVsMode(void) {
    return gGameMode == GAME_MODE_VS;
}

int daFeather_c::Behavior() {
    {
        if (!IsVsMode()) {
            daPly_c *p = ClosestPlayer();
            if (p->param1 != PLAYER_CHAR_MARIO || p->IsCollectingCap() != 0) {
                SmallPoofDust();
                MarkForDestruction();
                return 1;
            }
        }
    }

    mParticle = Particle::System::New(mParticle, kPtclFeather, mPos.x, mPos.y, mPos.z, 0, 0);

    UpdatePos(0);
    dBgCh_Actr_UpdateContinuous_Veneer(&mWithMeshClsn);

    if (mWithMeshClsn.IsOnGround() != 0) {
        ApproachLinear2(mSwayAngle, 0, FEATHER_SWAY_STEP);
        ApproachLinear(mHorzSpeed, 0, FEATHER_GROUND_BRAKE);
        if (DecIfAbove0_Byte(&mLifeTimer) == 0) {
            Particle::System::NewSimple(kPtclItemVanish, mPos.x, mPos.y, mPos.z);
            MarkForDestruction();
        }
    } else {
        mSwayAngle += DEG(5.625);
        mHorzSpeed = FX_MUL(mDriftSpeed, FX_CosIdx((u16)mSwayAngle >> 4));
    }

    ApproachLinear(mDriftSpeed, FX32_CONST(16), FEATHER_DRIFT_STEP);

    mAngle.x = FX_SinIdx((u16)mSwayAngle >> 4) + DEG(90);
    mAngle.z = FX_CosIdx((u16)mSwayAngle >> 4) * 2 - DEG(135);

    {
        if (!IsVsMode()) {
            mAngle.y = gCamera->mAngleY + DEG(90);
        }
    }

    u32 id = mdCcAc_c.otherOwner;
    if (id != 0) {
        dActor_c *a = dActor_c::FindWithID(id);
        if (a != 0) {
            if (IsPlayerActor(a)) {
                ((daPly_c *)a)->InitWingFeathers(true);
                Particle::System::NewSimple(kPtclItemVanish, mPos.x, mPos.y, mPos.z);
                MarkForDestruction();
                return 1;
            }
        }
    }

    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    UpdateModelAndShadow();
    return 1;
}

/* ==========================================================================
 * Vtable slot 9.
 * ======================================================================== */

int daFeather_c::Render() {
    u8 b = mLifeTimer;
    if (b < FEATHER_BLINK_FRAMES && (b & 1) != 0)
        return 1;
    mModel.Render(0);
    return 1;
}

/* ==========================================================================
 * Vtable slot 3. Releases the one shared file the class holds; it never
 * touches `this`, which is why the legacy C form could declare itself
 * nullary and still reproduce.
 * ======================================================================== */

int daFeather_c::CleanupResources() {
    gFeatherModelFile.Release();
    return 1;
}

/* ==========================================================================
 * Rebuilds mModel.mat4x3 from the position and angles, then drops the
 * shadow: a fixed-size one in game mode 1, a ground-raycast one otherwise.
 * ======================================================================== */

void daFeather_c::UpdateModelAndShadow() {
    Vector3 pos;
    Vector3 v;
    int b;

    Vec3_Asr(&v, &mPos, FEATHER_POS_SHIFT);
    Matrix4x3_FromTranslation(&gScratchMtx, v.x, v.y, v.z);
    Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, mAngle.y);
    Matrix4x3_ApplyInPlaceToRotationZ(&gScratchMtx, mAngle.z);
    Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, mAngle.x);
    mModel.mat4x3 = gScratchMtx;

    b = (gGameMode == GAME_MODE_VS);
    if (b) {
        Matrix4x3_FromRotationY(&mShadowMtx, mAngle.y);
        mShadowMtx.t.x = mPos.x >> 3;
        mShadowMtx.t.y = mPos.y >> 3;
        mShadowMtx.t.z = mPos.z >> 3;
        DropShadowRadHeight(mShadowModel, mShadowMtx, FX32_CONST(150), FX32_CONST(800), FEATHER_SHADOW_ALPHA);
        return;
    }

    {
        int r5;
        int r4;

        dBgCh_Gnd rg;
        pos.x = mPos.x;
        pos.y = mPos.y;
        pos.z = mPos.z;
        pos.y = pos.y + FX32_CONST(20);
        rg.SetObjAndPos(pos, this);
        rg.DetectClsn();

        r5 = mPos.y - rg.clsnY;
        if (r5 <= FX32_ONE)
            r5 = FX32_ONE;
        r4 = FX32_CONST(150) - FX_MUL(r5, FEATHER_SHADOW_SHRINK);
        if (r4 < FX32_CONST(10))
            r4 = FX32_CONST(10);

        Matrix4x3_FromRotationY(&mShadowMtx, mAngle.y);
        mShadowMtx.t.x = mPos.x >> 3;
        mShadowMtx.t.y = mPos.y >> 3;
        mShadowMtx.t.z = mPos.z >> 3;
        DropShadowRadHeight(mShadowModel, mShadowMtx, r4, r5 + FX32_CONST(40), FEATHER_SHADOW_ALPHA);
    }
}

/* ==========================================================================
 * ROM ordinals 1/0 -- _ZN11daFeather_cD0Ev/_ZN11daFeather_cD1Ev.
 *
 * NOT WRITTEN HERE ON PURPOSE. The destructor body is INLINE in
 * include/daFeather_c.h and declared ahead of the out-of-line virtuals:
 * out of line, mwcc emits D0 ahead of D1 and the cartridge has D1 first,
 * plus a homeless D2. D0's trailing deallocation is the inherited inline
 * operator delete, which is why nothing here names a heap.
 * ======================================================================== */
