//cpp
/* Production translation unit for ov002/daObjHeart_c.
 * 8 function(s). The HEART healing pickup.
 *
 * NAME: _ZTS12daObjHeart_c is "12daObjHeart_c";
 * _ZTI12daObjHeart_c reads [__si_class_type_info, that string, _ZTI8dActor_c]. The tree
 * previously called the class HealingHeart (coined; vtable address only).
 *
 * The out-of-line destructor is the key function, so this TU emits _ZTV/_ZTI/
 * _ZTS. Under `#pragma defer_codegen off` it comes out D1, D0
 * then a D2 the cartridge has no home for (manifest: deadstrip);
 * the same pragma lays .text down in source order, so this file is ROM-ascending.
 *
 * UpdateModelMatrix is a coined name; the cartridge records no name for it.
 */

/* Runtime asset handles resolved through the overlay 0 file table. */
enum daObjHeart_c_AssetId { ASSET_OBJ_HEART_BMD = 0x0470, ASSET_OBJ_HEART_WAIT_BCA = 0x0471 };

#pragma defer_codegen off

#include "common.h"
#include "SpawnInfo.h"
#include "daObjHeart_c.h"
#include "daPly_c.h"
#include "SharedFilePtr.h"
#include "Sound.h"
#include "math/CalcLib.h"
#include "math/MtxStack.h"
#include "sound_data.h"

/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
#define OBJ_HEART_BEHAVIOR_HEAL_TIMER_FRAMES 90
#define OBJ_HEART_BEHAVIOR_HEAL_TIMER_FRAMES_LIMIT 45
#define OBJ_HEART_SPIN_NORMAL FX32_CONST(1) /* mAnimSpeed it settles at */
#define OBJ_HEART_SPIN_FAST FX32_CONST(8) /* mAnimSpeed it speeds up to just after healing */
#define OBJ_HEART_HEAL_BASE 0x100 /* Heal amount when the player is slow (a coin heals 0x100) */
#define OBJ_HEART_FAST_SPEED 8 /* player's horizontal speed (whole units) from which the heal grows */
#define OBJ_HEART_SPEED_PER_STEP 4 /* each this many extra units of speed add another 0x100 */

/* Actor IDs, named after the ROM debug name of their profile. */
enum daObjHeart_c_ActorId {
    ACTOR_PLAYER = 191,
};

extern ModelFile gObjHeartModelFile;
extern AnimFile gObjHeartWaitAnimationFile;

/* local extern: no shared header declares it. */
extern "C" int ApproachAsymptoticMinStep(int *ptr, int target, int rate, int limit, int step);

daObjHeart_c::~daObjHeart_c() {}

void daObjHeart_c::UpdateModelMatrix() {
    Matrix4x3_FromRotationY(&mAnmModel.mat4x3, mAngle.y);
    mAnmModel.mat4x3.t.x = mPos.x >> 3;
    mAnmModel.mat4x3.t.y = mPos.y >> 3;
    mAnmModel.mat4x3.t.z = mPos.z >> 3;
}

s32 daObjHeart_c::CleanupResources() {
    gObjHeartModelFile.Release();
    gObjHeartWaitAnimationFile.Release();
    return 1;
}

s32 daObjHeart_c::Render() {
    mAnmModel.Render(0);
    return 1;
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

s32 daObjHeart_c::Behavior() {
    s32 spin = OBJ_HEART_SPIN_NORMAL;
    DecIfAbove0_Byte(&mHealTimer);

    if (mdCcAc_c.otherOwner != 0) {
        if (mWasTouched == 0) {
            mWasTouched = 1;
            mHealTimer = 0;
        }
        if (mHealTimer == 0) {
            dActor_c *other = dActor_c::FindWithID(mdCcAc_c.otherOwner);
            if (other != 0) {
                if (IsPlayerActor(other)) {
                    s32 scaled = other->mHorzSpeed / 0x1000;
                    s32 amount = OBJ_HEART_HEAL_BASE;
                    if (scaled >= OBJ_HEART_FAST_SPEED) {
                        scaled -= OBJ_HEART_FAST_SPEED;
                        amount = (scaled / OBJ_HEART_SPEED_PER_STEP + 1) << 8;
                    }
                    ((daPly_c *)other)->Heal(amount);
                    Sound::PlayBank3(NCS_SE_SCT_HEART_TOUCH, mCamSpacePos);
                }
            }
            mHealTimer = OBJ_HEART_BEHAVIOR_HEAL_TIMER_FRAMES;
        }
    } else {
        mWasTouched = 0;
    }

    if (mHealTimer > OBJ_HEART_BEHAVIOR_HEAL_TIMER_FRAMES_LIMIT)
        spin = OBJ_HEART_SPIN_FAST;
    ApproachAsymptoticMinStep(&mAnimSpeed, spin, FX32_CONST(0.25), FX32_CONST(2), FX32_CONST(0.03125));
    mAnmModel.speed = mAnimSpeed;
    mAnmModel.Advance();
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    return 1;
}

s32 daObjHeart_c::InitResources() {
    mAnmModel.SetFile(dExtSimpleModel_c::LoadFile(gObjHeartModelFile), 1, -1);
    mAnmModel.SetAnim(dExtFrameCtrl_c::LoadFile(gObjHeartWaitAnimationFile), ANIM_LOOP, FX32_ONE, 0);
    mdCcAc_c.Init(this, FX32_CONST(60), FX32_CONST(120), DCC_CHAR_MOVEMENT | DCC_COLLECTABLE, DCC_YOSHI_TONGUE);
    mAnimSpeed = FX32_CONST(1.0);
    UpdateModelMatrix();
    return 1;
}

/* Reconstructed source-style name; historical alias HealingHeart_Spawn. */
daObjHeart_c *daObjHeart_c_classInit(void) {
    return new daObjHeart_c();
}

extern "C" SpawnInfo<daObjHeart_c> g_profile_HEART = {
    daObjHeart_c_classInit,
    0x0129,     /* behavior priority */
    0x00aa,     /* render priority */
    0x00000003, /* actorFlags */
    0x00060000,
    0x00060000,
    0x01000000,
    0x01000000,
};

/* Retail initializer order: model 0x470, then animation 0x471. mwcc emits
 * __sinit_d_a_obj_heart.cpp from these two definitions. */
ModelFile gObjHeartModelFile(ASSET_OBJ_HEART_BMD);
AnimFile gObjHeartWaitAnimationFile(ASSET_OBJ_HEART_WAIT_BCA);
