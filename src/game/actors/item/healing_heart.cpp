enum daObjHeart_c_AssetId { ASSET_OBJ_HEART_BMD = 0x0470, ASSET_OBJ_HEART_WAIT_BCA = 0x0471 };

#pragma defer_codegen off

#include "game/game_common.h"
#include "game/actor/spawn_params.h"
#include "game/actors/item/healing_heart.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_player.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"

#define OBJ_HEART_BEHAVIOR_HEAL_TIMER_FRAMES 90
#define OBJ_HEART_BEHAVIOR_HEAL_TIMER_FRAMES_LIMIT 45
#define OBJ_HEART_SPIN_NORMAL FX32_CONST(1)
#define OBJ_HEART_SPIN_FAST FX32_CONST(8)
#define OBJ_HEART_HEAL_BASE 0x100
#define OBJ_HEART_FAST_SPEED 8
#define OBJ_HEART_SPEED_PER_STEP 4

enum daObjHeart_c_ActorId {
    ACTOR_PLAYER = 191,
};

extern ModelFile gObjHeartModelFile;
extern AnimFile gObjHeartWaitAnimationFile;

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

daObjHeart_c *daObjHeart_c_classInit(void) {
    return new daObjHeart_c();
}

extern "C" SpawnInfo<daObjHeart_c> g_profile_HEART = {
    daObjHeart_c_classInit,
    0x0129,
    0x00aa,
    0x00000003,
    0x00060000,
    0x00060000,
    0x01000000,
    0x01000000,
};

ModelFile gObjHeartModelFile(ASSET_OBJ_HEART_BMD);
AnimFile gObjHeartWaitAnimationFile(ASSET_OBJ_HEART_WAIT_BCA);
