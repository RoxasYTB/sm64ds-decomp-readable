//cpp
/* The flag at the end of Koopa the Quick's race. While it is armed,
 * Mario touching the cylinder stops the timer and plays sound 0x1f/0x14.
 * From frame 90 it retries 0x1f/0x7f until PlaySub accepts it. The model
 * sits 60 units above the actor. defer_codegen off: D1 then D0, no D2.
 */
// What stays:
// - The player test stays `b = (actorID == 0xbf)` as an int. A bool does
//   not match Behavior.

/* Runtime asset handles resolved through the overlay 0 file table. */
enum daRFlag_c_AssetId { ASSET_OBJ_RACE_FLAG_BMD = 0x0488, ASSET_OBJ_RACE_FLAG_WAIT_BCA = 0x0489 };

#include "daRFlag_c.h"
#include "decl_common.h"
#include "Timer.h"
#include "SharedFilePtr.h"
#include "Sound.h"
#include "math/MtxStack.h"
#include "sound_data.h"

/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
#define R_FLAG_BEHAVIOR_VICTORY_TIMER_FRAMES_LIMIT 90
#define R_FLAG_ACTOR_PLAYER 191 /* actor id of a player */
#define R_FLAG_GOAL_BGM_RATE 0x8777 /* Sound::PlaySub's fx32 argument for the retry of NCS_BGM_GOAL (about 8.5) */
#define R_FLAG_CLSN_RADIUS 0x35555 /* mdCcAc_c radius: 53.33 units in fx32 */
#define R_FLAG_TOUCH_CHECK_OFF 0xff /* initial mHasTouchedFlag; nonzero, so the touch test in Behavior stays off until something clears it */

struct BMD_File;
struct BCA_File;

extern Timer gRaceTimer;

extern ModelFile gObjRaceFlagModelFile;
extern AnimFile gObjRaceFlagWaitAnimationFile;

#pragma defer_codegen off

/* Empty body: the vptr store and the member destructors (dCcAc_c at 0xd4,
 * dExtAnmModel_c at 0x108, then dActor_c) are consequences of the class. D0's
 * deallocation is the inline operator delete on dActor_c. */
daRFlag_c::~daRFlag_c() {}

/* Builds the model matrix from the actor's facing and position.
 * The flag graphic sits 60.0 (0x3c000) above mPos.y. dExtSimpleModel_c-matrix
 * translation is in 1/8 world units, so the position is shifted down by 3. */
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
