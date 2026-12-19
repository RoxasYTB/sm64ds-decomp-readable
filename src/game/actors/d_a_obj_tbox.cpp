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

#include "daObjTbox_c.h"
#include "daPly_c.h"
#include "SharedFilePtr.h"
#include "Sound.h"
#include "math/CalcLib.h"
#include "math/MtxStack.h"
#include "sound_data.h"

/* dExtFrameCtrl_c flags: 0x40000000 plays the animation once, without looping. */
enum {
    ANIM_PLAY_ONCE = 0x40000000
};

/* dCc_c flags / vulnFlags / hitFlags bits, after the bit table in include/dCc_c.h. */
enum {
    CC_CHAR_PROJECTILE = 0x4,
    CC_ENEMY = 0x200000
};

/* dActor_c::mFlags bits, after the bit table in include/dActor_c.h. */
enum {
    MFLAG_CLIP_BEHAVIOR = 0x1
};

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
    mAnmModel.SetAnim(dExtFrameCtrl_c::LoadFile(gTBoxOpenAnimationFile), ANIM_PLAY_ONCE, 0x1000, 0);
    mCylinder.Init(this, 0x96000, 0x96000, CC_CHAR_PROJECTILE | CC_ENEMY, 0);
    UpdateModelTransform();
    mOrder = param1;
    mStarID = param1 >> 8;
    if (mStarID != 0xff) {
        mTrackedStarID = TrackStar(mStarID, 2);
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

    if (mStateTimer == 88)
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
    isPlayer = isPlayer == 0xbf;
    if (isPlayer != false) {
        Vector3 *playerPosPtr = &player->mPos;
        Vector3 playerPos;
        playerPos.x = playerPosPtr->x;
        playerPos.y = playerPosPtr->y;
        playerPos.z = playerPosPtr->z;
        if (AngleDiff(Vec3_HorzAngle(&mPos, &playerPos), mAngle.y) < 0x4000) {
            int openCount = 0;
            int chestCount = 0;
            dActor_c *chest = FindWithActorID(ACTOR_TREASURE_BOX, 0);
            while (chest != 0) {
                chestCount++;
                if (chest != this) {
                    s32 otherState = ((daObjTbox_c *)chest)->mState;
                    int isOpen = 1;
                    if (otherState != 1) {
                        if (otherState != 2)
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
                SetState(1);
            } else {
                mStateTimer = 90;
                if (player->mIsMetal != 0)
                    player->Shock(0);
                else
                    player->Shock(1);

                for (;;) {
                    chest = FindWithActorID(ACTOR_TREASURE_BOX, chest);
                    if (chest == 0)
                        break;
                    if (chest != this)
                        ((daObjTbox_c *)chest)->SetState(0);
                }
            }
        }
    }
}

void daObjTbox_c::InitState1() {
    if (mIsLastChest != 0)
        mStateTimer = 45;

    mFlags &= ~MFLAG_CLIP_BEHAVIOR;
}

void daObjTbox_c::State1() {
    mAnmModel.Advance();
    if (((u32)(mAnmModel.currFrame << 4) >> 0x10) == 0x14) {
        daPly_c *player = ClosestPlayer();

        Vector3 spawnPos;
        spawnPos.x = mPos.x;
        spawnPos.y = mPos.y;
        spawnPos.z = mPos.z;
        spawnPos.y += 0xc8000;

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
            bubble->mSpeed.y = 0x800;
            bubble->mSpeed.z = 0;
        }
    }

    if (mAnmModel.Finished() != 0)
        SetState(2);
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

    if (mStarID != 0xff) {
        Vector3 spawnPos;
        spawnPos.x = mPos.x;
        spawnPos.y = mPos.y;
        spawnPos.z = mPos.z;
        spawnPos.y += 0xc8000;
        UntrackAndSpawnStar(mTrackedStarID, mStarID, spawnPos, 4);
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
