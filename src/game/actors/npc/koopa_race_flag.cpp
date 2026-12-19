enum daRFlag_c_AssetId { ASSET_OBJ_RACE_FLAG_BMD = 0x0488, ASSET_OBJ_RACE_FLAG_WAIT_BCA = 0x0489 };

#include "game/actors/npc/koopa_race_flag.h"
#include "game/game_decls.h"
#include "game/stage/course_timer.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_player.h"
#include "engine/math/matrix_stack.h"
#include "audio/sound_ids.h"

#define R_FLAG_BEHAVIOR_VICTORY_TIMER_FRAMES_LIMIT 90
#define R_FLAG_ACTOR_PLAYER 191
#define R_FLAG_GOAL_BGM_RATE 0x8777
#define R_FLAG_CLSN_RADIUS 0x35555
#define R_FLAG_TOUCH_CHECK_OFF 0xff

struct BMD_File;
struct BCA_File;

extern Timer gRaceTimer;

extern ModelFile gObjRaceFlagModelFile;
extern AnimFile gObjRaceFlagWaitAnimationFile;

#pragma defer_codegen off

daRFlag_c::~daRFlag_c() {}

void daRFlag_c::UpdateModelMatrix() {
    Matrix4x3_FromRotationY(&mAnmModel.mat4x3, mAngle.y);
    mAnmModel.mat4x3.t.x = mPos.x >> 3;
    mAnmModel.mat4x3.t.y = (mPos.y + FX32_CONST(60)) >> 3;
    mAnmModel.mat4x3.t.z = mPos.z >> 3;
}

int daRFlag_c::CleanupResources() {
    gObjRaceFlagModelFile.Release();
    gObjRaceFlagWaitAnimationFile.Release();
    return 1;
}

int daRFlag_c::Render() {
    mAnmModel.Render(0);
    return 1;
}

int daRFlag_c::Behavior() {
    unsigned int id;
    dActor_c *a;
    int b;

    if (mHasTouchedFlag == 0) {
        id = mdCcAc_c.otherOwner;
        if (id != 0) {
            a = dActor_c::FindWithID(id);
            if (a != 0) {
                b = a->actorID;
                b = b == R_FLAG_ACTOR_PLAYER;
                if (b) {
                    mHasTouchedFlag = 1;
                    gRaceTimer.StopTimer();
                    mVictoryTimer = 1;
                    Sound::PlaySub(NCS_BGM_GOAL, SOUND_VOLUME_DUCKED, SOUND_VOLUME_MAX, FX32_CONST(107), 0);
                }
            }
        }
    }

    if (mVictoryTimer != 0) {
        mVictoryTimer += 1;
        if (mVictoryTimer >= R_FLAG_BEHAVIOR_VICTORY_TIMER_FRAMES_LIMIT) {
            if (Sound::PlaySub(NCS_BGM_GOAL, SOUND_VOLUME_MAX, 0, R_FLAG_GOAL_BGM_RATE, 0) != 0) {
                mVictoryTimer = 0;
            }
        }
    }

    mAnmModel.Advance();
    UpdateModelMatrix();
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    return 1;
}

int daRFlag_c::InitResources() {
    mAnmModel.SetFile(dExtSimpleModel_c::LoadFile(gObjRaceFlagModelFile), 1, -1);
    mAnmModel.SetAnim(dExtFrameCtrl_c::LoadFile(gObjRaceFlagWaitAnimationFile), ANIM_LOOP, FX32_ONE, 0);
    mdCcAc_c.Init(this, R_FLAG_CLSN_RADIUS, FX32_CONST(660), DCC_CHAR_PROJECTILE | DCC_CHAR_BODY | DCC_PLAYER_INTERACT | DCC_HANDSTAND, 0);
    mHasTouchedFlag = R_FLAG_TOUCH_CHECK_OFF;
    mVictoryTimer = 0;
    return 1;
}

daRFlag_c *daRFlag_c_classInit(void) {
    return new daRFlag_c();
}

ModelFile gObjRaceFlagModelFile(ASSET_OBJ_RACE_FLAG_BMD);
AnimFile gObjRaceFlagWaitAnimationFile(ASSET_OBJ_RACE_FLAG_WAIT_BCA);
