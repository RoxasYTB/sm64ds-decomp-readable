//cpp
/* Jolly Roger Bay treasure chest (TREASURE_BOX, actor 0x0d). Each chest
 * has a 1-based order. The wrong order shocks the player and resets the
 * room. The last chest spawns the star.
 *
 * _ZTS _ZTS11daObjTbox_c, _ZTI _ZTI11daObjTbox_c (base _ZTI8dActor_c),
 * _ZTV _ZTV11daObjTbox_c. Was TreasureChest..
 * The destructor is inline in daObjTbox_c.h: D1 then D0, no D2.
 * Highest address first.
 */
// Notes:
// - Sound_PlayBank2_2D (Sound.h) and PlayBank3SoundAtPosition keep their linker names. State0
//   calls them with a sound id, and the second also takes a position.
// - gNumberModelFile and gAbukuModelFile are ov002 handles this TU
//   borrows.
// - g_profile_TREASURE_BOX stays, outside this text span.

/* Runtime asset handles resolved through the overlay 0 file table. */
enum daObjTbox_c_AssetId { ASSET_T_BOX_BMD = 0x04a6, ASSET_T_BOX_OPEN_BCA = 0x04a7 };
#define OBJ_TBOX_ACTOR_PLAYER 0xbf /* actor id of a player */
#define OBJ_TBOX_REVEAL_FRAME 0x14 /* frame of the opening animation where the content appears */
#define OBJ_TBOX_STAR_HOW_TO_SPAWN 4 /* UntrackAndSpawnStar's howToSpawnStar */

#include "daObjTbox_c.h"
#include "daPly_c.h"
#include "SharedFilePtr.h"
#include "Sound.h"
#include "math/CalcLib.h"
#include "math/MtxStack.h"
#include "sound_data.h"

#define OBJ_TBOX_STAR_MARKER_TYPE 2 /* TrackStar's marker type */

/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
#define OBJ_TBOX_STATE0_STATE_TIMER_FRAMES_LIMIT 88
#define OBJ_TBOX_STATE0_STATE_TIMER_FRAMES 90
#define OBJ_TBOX_INIT_STATE1_STATE_TIMER_FRAMES 45


/* dActor_c::mFlags bits, after the bit table in include/dActor_c.h. */
#define MFLAG_CLIP_BEHAVIOR 0x1

/* Actor IDs, named after the ROM debug name of their profile. */
enum daObjTbox_c_ActorId {
    ACTOR_TREASURE_BOX = 13,
    ACTOR_OBJ_ABUKU = 291,
};

extern "C" {
s32 AngleDiff(s32 a, s32 b);
}
void PlayBank3SoundAtPosition(u32 code, const Vector3 *pos);

/* The overlay's three {init, behavior} pointer-to-member pairs, filled by the
 * static initializer this TU now carries. */
extern daObjTbox_c::StateFunc sTboxStates[][2];
extern ModelFile gTBoxModelFile;
extern AnimFile gTBoxOpenAnimationFile;
extern ModelFile gNumberModelFile;
extern ModelFile gAbukuModelFile;

/* TREASURE_BOX factory. */
daObjTbox_c *daObjTbox_c_classInit() {
    return new daObjTbox_c();
}

int daObjTbox_c::InitResources() {
    dExtSimpleModel_c::LoadFile(gNumberModelFile);
    dExtSimpleModel_c::LoadFile(gAbukuModelFile);
    mAnmModel.SetFile(dExtSimpleModel_c::LoadFile(gTBoxModelFile), 1, -1);
    mAnmModel.SetAnim(dExtFrameCtrl_c::LoadFile(gTBoxOpenAnimationFile), ANIM_PLAY_ONCE, FX32_ONE, 0);
    mCylinder.Init(this, FX32_CONST(150), FX32_CONST(150), DCC_CHAR_PROJECTILE | DCC_ENEMY, 0);
    UpdateModelTransform();
    mOrder = param1;
    mStarID = param1 >> 8;
    if (mStarID != STAR_ID_NONE) {
        mTrackedStarID = TrackStar(mStarID, OBJ_TBOX_STAR_MARKER_TYPE);
    }
    return 1;
}

int daObjTbox_c::Behavior() {
    CallStateBehavior();
    mCylinder.Clear();
    mCylinder.Update();
    return 1;
}

int daObjTbox_c::Render() {
    mAnmModel.Render(0);
    return 1;
}

/* Four releases: two handles live in this
 * overlay and two in ov002, borrowed from the always-resident module. The
 * ROM's order is own-first, borrowed-after. */
int daObjTbox_c::CleanupResources() {
    gTBoxModelFile.Release();
    gTBoxOpenAnimationFile.Release();
    gNumberModelFile.Release();
    gAbukuModelFile.Release();
    return 1;
}

void daObjTbox_c::CallStateBehavior() {
    s32 index = mState;
    (this->*sTboxStates[index][1])();
}

/* daObjTbox_c::mState, the index into sTboxStates: a chest opened out of
 * order sends the others back to CLOSED. */
#define TBOX_STATE_CLOSED 0
#define TBOX_STATE_OPENING 1
#define TBOX_STATE_OPEN 2

void daObjTbox_c::SetState(s32 state) {
    mState = state;
    s32 index = mState;
    (this->*sTboxStates[index][0])();
}

void daObjTbox_c::InitState0() {
    mAnmModel.currFrame = 0;
}

void daObjTbox_c::State0() {
    DecIfAbove0_Short(&mStateTimer);

    if (mStateTimer == OBJ_TBOX_STATE0_STATE_TIMER_FRAMES_LIMIT)
        Sound_PlayBank2_2D(NCS_SE_SYS_BUZZER);

    u32 id = mCylinder.otherOwner;
    if (id == 0)
        return;
    if (mStateTimer != 0)
        return;

    daPly_c *player = (daPly_c *)FindWithID(id);
    if (player == 0)
        return;

    int isPlayer = player->actorID;
    isPlayer = isPlayer == OBJ_TBOX_ACTOR_PLAYER;
    if (isPlayer != false) {
        Vector3 *playerPosPtr = &player->mPos;
        Vector3 playerPos;
        playerPos.x = playerPosPtr->x;
        playerPos.y = playerPosPtr->y;
        playerPos.z = playerPosPtr->z;
        if (AngleDiff(Vec3_HorzAngle(&mPos, &playerPos), mAngle.y) < DEG(90)) {
            int openCount = 0;
            int chestCount = 0;
            dActor_c *chest = FindWithActorID(ACTOR_TREASURE_BOX, 0);
            while (chest != 0) {
                chestCount++;
                if (chest != this) {
                    s32 otherState = ((daObjTbox_c *)chest)->mState;
                    int isOpen = 1;
                    if (otherState != TBOX_STATE_OPENING) {
                        if (otherState != TBOX_STATE_OPEN)
                            isOpen = 0;
                    }
                    if (isOpen != 0)
                        openCount++;
                }
                chest = FindWithActorID(ACTOR_TREASURE_BOX, chest);
            }

            if (openCount + 1 == mOrder) {
                if (chestCount == mOrder) {
                    SpawnSoundObj(0);
                    mIsLastChest = 1;
                } else {
                    Sound_PlayBank2_2D(NCS_SE_SYS_CORRECT_CHIME);
                }
                if (player->mIsUnderwater != 0)
                    PlayBank3SoundAtPosition(NCS_SE_SCT_BOXOPEN_WATER, &mCamSpacePos);
                else
                    PlayBank3SoundAtPosition(NCS_SE_SCT_BOXOPEN, &mCamSpacePos);
                SetState(TBOX_STATE_OPENING);
            } else {
                mStateTimer = OBJ_TBOX_STATE0_STATE_TIMER_FRAMES;
                if (player->mIsMetal != 0)
                    player->Shock(0);
                else
                    player->Shock(1);

                for (;;) {
                    chest = FindWithActorID(ACTOR_TREASURE_BOX, chest);
                    if (chest == 0)
                        break;
                    if (chest != this)
                        ((daObjTbox_c *)chest)->SetState(TBOX_STATE_CLOSED);
                }
            }
        }
    }
}

void daObjTbox_c::InitState1() {
    if (mIsLastChest != 0)
        mStateTimer = OBJ_TBOX_INIT_STATE1_STATE_TIMER_FRAMES;

    mFlags &= ~MFLAG_CLIP_BEHAVIOR;
}

void daObjTbox_c::State1() {
    mAnmModel.Advance();
    if (((u32)(mAnmModel.currFrame << 4) >> 0x10) == OBJ_TBOX_REVEAL_FRAME) {
        daPly_c *player = ClosestPlayer();

        Vector3 spawnPos;
        spawnPos.x = mPos.x;
        spawnPos.y = mPos.y;
        spawnPos.z = mPos.z;
        spawnPos.y += FX32_CONST(200);

        if (mIsLastChest == 0) {
            Vector3 numberPos;
            numberPos.x = spawnPos.x;
            numberPos.y = spawnPos.y;
            numberPos.z = spawnPos.z;
            SpawnNumber(numberPos, mOrder, false, 0, 0);
        }

        if (player->mIsUnderwater != 0) {
            dActor_c *bubble = dActor_c::Spawn(ACTOR_OBJ_ABUKU, 0, spawnPos, 0, mAreaId, -1);
            bubble->mSpeed.x = 0;
            bubble->mSpeed.y = FX32_CONST(0.5);
            bubble->mSpeed.z = 0;
        }
    }

    if (mAnmModel.Finished() != 0)
        SetState(TBOX_STATE_OPEN);
}

void daObjTbox_c::InitState2() {
    if (mIsLastChest == 0)
        mFlags |= MFLAG_CLIP_BEHAVIOR;
}

void daObjTbox_c::State2() {
    if (mIsLastChest == 0)
        return;
    if (mStateTimer == 0)
        return;
    if (DecIfAbove0_Short(&mStateTimer) != 0)
        return;

    if (mStarID != STAR_ID_NONE) {
        Vector3 spawnPos;
        spawnPos.x = mPos.x;
        spawnPos.y = mPos.y;
        spawnPos.z = mPos.z;
        spawnPos.y += FX32_CONST(200);
        UntrackAndSpawnStar(mTrackedStarID, mStarID, spawnPos, OBJ_TBOX_STAR_HOW_TO_SPAWN);
    }

    mFlags |= MFLAG_CLIP_BEHAVIOR;
}

void daObjTbox_c::UpdateModelTransform() {
    Matrix4x3_FromRotationY(&mAnmModel.mat4x3, mAngle.y);
    mAnmModel.mat4x3.t.x = mPos.x >> 3;
    mAnmModel.mat4x3.t.y = mPos.y >> 3;
    mAnmModel.mat4x3.t.z = mPos.z >> 3;
}

/* D1 and D0 come from the inline destructor in daObjTbox_c.h. */

/* The two file-scope resource handles, in retail initializer order: the
   model file, then the animation file. */
ModelFile gTBoxModelFile(ASSET_T_BOX_BMD);
AnimFile gTBoxOpenAnimationFile(ASSET_T_BOX_OPEN_BCA);

/* One {init, behavior} pointer-to-member pair per state. mwcc cannot
   link-time-initialize them, so the initializer copies six descriptor
   records in. */
daObjTbox_c::StateFunc sTboxStates[3][2] = {
    {&daObjTbox_c::InitState0, &daObjTbox_c::State0},
    {&daObjTbox_c::InitState1, &daObjTbox_c::State1},
    {&daObjTbox_c::InitState2, &daObjTbox_c::State2},
};
