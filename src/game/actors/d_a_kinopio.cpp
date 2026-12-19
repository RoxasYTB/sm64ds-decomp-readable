//cpp
/* daKinopio_c -- Toad (KINOPIO), ov085.
 *
 * He idles until a Mario (actor 0xbf) touches him, then turns to face the
 * player and talks. His head tracks the closest player and he fades out at a
 * distance. A Toad tied to a star (low byte of mAngle.x) whose star is still
 * uncollected, while the player owns the star count sStarRequirements asks
 * for, says his base line, spawns POWER_STAR 0xb2 after the talk and only
 * then moves on to his next line. If the star is already collected or the
 * player has too few stars, InitResources starts him on the next line
 * instead. Variant 1 keeps a companion actor 0x10d keyed to the nearest
 * player's character.
 *
 * leftovers:
 * - Source is ROM-ascending under defer_codegen off; the destructor is
 *   header-declared and defined out of line (D1 then D0, no D2).
 * - The qualified `mAnmModel.dExtSimpleModel_c::Render(0)` is the matched
 *   form.
 * - The companion Spawn passes mPos itself (a real Vector3 local changes
 *   codegen, unlike the star Spawn's).
 * - Vec3_* helpers, NumRabbitsCaught / IsCapHeldByToad,
 *   ObjectMessageIDToActualMessageID, IsStarCollectedInCurLevel,
 *   NumStars and gCurrentSublevel / gSaveBlock keep linker names; the
 *   ov002 file handles stay address-named.
 */
#include "common.h"
#include "daKinopio_c.h"
#include "SharedFilePtr.h"
#include "daPly_c.h"
#include "Message.h"
#include "dCc_c.h"
#include "dBgCh_Gnd.h"
#include "math/Approach.h"
#include "SpawnInfo.h"
#include "math/MtxStack.h"
#include "SaveBlock.h"
#include "Sound.h"
#include "math/CalcLib.h"
#include "Sublevel.h"
#include "sound_data.h"

/* The last argument of each model's SetFile. */
#define KINOPIO_POLYGON_ID 0x16 /* SetFile: the model's polygon ID */

/* mOpacity of a fully opaque actor. */
#define KINOPIO_OPACITY_FULL 0xff
#define KINOPIO_OPACITY_FAR 60 /* mTargetOpacity when the player is too far or not in front */
#define KINOPIO_OPACITY_STEP 6 /* ApproachLinear2 step of mOpacity */
#define KINOPIO_HEAD_JOINT 5 /* the head joint of mAnmModel */
#define KINOPIO_CAP_OFFSET_Z (-FX32_CONST(0.625)) /* the cap's z offset from the head joint */
#define KINOPIO_HEAD_YAW_STEP 0x250 /* ApproachLinear step of the head yaw, angle units (about 3.3 degrees) */
#define KINOPIO_ALL_RABBITS_CAUGHT 0x1c /* NumRabbitsCaught result that selects the final message */
#define KINOPIO_MSG_ALL_RABBITS_CAUGHT 0x134 /* said when NumRabbitsCaught() == KINOPIO_ALL_RABBITS_CAUGHT */
#define KINOPIO_MSG_RABBITS_MISSING 0x133 /* said for any other non-zero rabbit count */
#define KINOPIO_MSG_CAP_BASE 0xb0a /* first cap-returning message; the player's param1 is added */
#define KINOPIO_STAR_PARAM_FLAG 0x20 /* or-ed into the star's spawnParam */
#define KINOPIO_CAP_TYPE_TAKEN 0x13 /* OBJ_MARIO_CAP type 19: starts in the taken state (follows the player) */
#define KINOPIO_CAP_TYPE_DORMANT 0xd /* OBJ_MARIO_CAP type 13: does nothing until Toad hands it over */
#define KINOPIO_CAP_CHARACTER_SHIFT 8 /* the cap's mModelIndex is param bits 8..11 */
#define KINOPIO_MSG_UNSET 0xffff /* mMessageID value for 'unset', replaced by 0 */
#define KINOPIO_MSG_STAR_0 0xaf5 /* messages that ask for the first, second and third star requirement */
#define KINOPIO_MSG_STAR_1 0xaf7
#define KINOPIO_MSG_STAR_2 0xaf9
#define KINOPIO_BGM_RATE FX32_CONST(7.1333) /* Sound::PlaySub's fx32 argument for NCS_BGM_KINOPIO */

/* Opacity (0..31) of the drop shadow. */
#define KINOPIO_SHADOW_ALPHA 15

/* sKinopioStates indices: the state SetState installs. */
#define STATE_WAIT 0
#define STATE_TALK 1

/* Actor ids, from symbols/actor_debug_names.tsv. */
#define ACTOR_STAR 178
#define ACTOR_PLAYER 191
#define ACTOR_OBJ_MARIO_CAP 269

struct BCA_File;
struct BMD_File;

/* The pointer-to-member state table, defined after the profile below.
   mwccarm leaves a file-scope variable's name unmangled in C++, so this
   names the ROM symbol as spelled. */
extern daKinopio_c::State sKinopioStates[2];

/* Runtime asset handles, distinct from the NitroFS file IDs. */
enum daKinopio_c_AssetId {
    ASSET_KINOPIO_BMD = 0x035c,
    ASSET_KINOPIO_WAIT1_BCA = 0x035d,
    ASSET_KINOPIO_WAIT2_BCA = 0x035e
};

/* This TU's file handles, in the order the retail initializer
   builds them. */
ModelFile gKinopioModelFile(ASSET_KINOPIO_BMD);
AnimFile gKinopioIdleAnimFile(ASSET_KINOPIO_WAIT1_BCA);
AnimFile gKinopioTalkAnimFile(ASSET_KINOPIO_WAIT2_BCA);

extern "C" {

/* ov085 statics */
extern const u8 sStarRequirements[4] = {20, 40, 60, 0}; /* star-count requirement table */

/* ov002 statics -- the three models the variant-1 Toad preloads */
extern ModelFile gMarioCapModelFile;
extern ModelFile gLuigiCapModelFile;
extern ModelFile gWarioCapModelFile;

/* arm9 statics */
extern s8 gCurrentSublevel;

/* math / vector helpers. (ApproachLinear, from math/Approach.h, returns whether
   it arrived, and that is load-bearing: St_Talk_Main tests the result to decide
   whether the turn has finished.) */
s32 AngleDiff(s32 a, s32 b);

/* game state */
int IsCapHeldByToad(void);
int ObjectMessageIDToActualMessageID(s16 id);
}
int NumRabbitsCaught(void);
int IsStarCollectedInCurLevel(int starID);
u8 NumStars(void);

/* Actor ID 0xbf is PLAYER. This int-returning predicate is what makes the
 * ROM materialize 0/1 before testing it. */
static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

#pragma defer_codegen off

/* ONE definition, TWO ROM functions. The empty
 * body is one vptr store plus the member destructors in reverse
 * declaration order, then dActor_c's own; D0 adds the inline operator
 * delete through dActor_c. */
daKinopio_c::~daKinopio_c()
{
}

/* Which line of dialogue this Toad says. The player's param1 (+8) shifts
 * the id per character; the 0x32 mode overrides it entirely. */
int daKinopio_c::GetMessageID() {
    daPly_c *player = mTalkPlayer;
    u16 messageID = mMessageID;

    if (gCurrentSublevel == SUBLEVEL_PLAYROOM) {
        int state = NumRabbitsCaught();
        switch (state) {
        case KINOPIO_ALL_RABBITS_CAUGHT:
            return KINOPIO_MSG_ALL_RABBITS_CAUGHT;
        case 0: {
            int message = ObjectMessageIDToActualMessageID(messageID);
            int sum = message + player->param1;
            return (u16)sum;
        }
        default:
            return KINOPIO_MSG_RABBITS_MISSING;
        }
    }

    if (mVariant == 1 && IsCapHeldByToad() != 0) {
        int playerParam = player->param1;
        int message = KINOPIO_MSG_CAP_BASE;
        message += playerParam;
        return ObjectMessageIDToActualMessageID((u16)message);
    }

    int message = ObjectMessageIDToActualMessageID(messageID);
    int sum = message + player->param1;
    return (u16)sum;
}

void daKinopio_c::St_Talk_Main()
{
    daPly_c *player;
    int messageID;
    s16 angleToPlayer;
    Vector3 playerPos;
    Vector3 messagePos;
    Vector3 starPos;
    int talkState;

    player = mTalkPlayer;
    messageID = GetMessageID();
    {
        Vector3 *pos = &player->mPos;
        playerPos.x = pos->x;
        playerPos.y = pos->y;
        playerPos.z = pos->z;
    }
    angleToPlayer = Vec3_HorzAngle(&mPos, &playerPos);
    talkState = player->GetTalkState();
    switch (talkState) {
    case 0: {
        if (ApproachLinear(mAngle.y, angleToPlayer, DEG(11.25)) == 0)
            return;
        if (gCurrentSublevel == SUBLEVEL_PLAYROOM) {
            if ((gSaveBlock.file.flags1 & FILE_FLAGS1_PLAYROOM_TOAD_TALK_DONE) == 0)
                gSaveBlock.file.flags1 |= FILE_FLAGS1_PLAYROOM_TOAD_TALK_DONE;
        }
        if (Sound::PlaySub(NCS_BGM_KINOPIO, SOUND_VOLUME_DUCKED, SOUND_VOLUME_MAX, FX32_CONST(21.4), 1) == 0)
            return;
        {
            int z = mPos.z;
            int y = mPos.y + FX32_CONST(70);
            messagePos.x = mPos.x;
            messagePos.y = y;
            messagePos.z = z;
        }
        player->ShowMessage(*this, (s16)messageID, &messagePos, 0, 0);
        return;
    }
    case 1:
        return;
    default:
        break;
    }

    if (mTalkFinished == 0) {
        mTalkFinished = 1;
        if (mStarID != STAR_ID_NONE && IsStarCollectedInCurLevel(mStarID) == 0) {
            if (NumStars() >= sStarRequirements[mStarReqIndex]) {
                starPos.x = mPos.x;
                starPos.y = mPos.y;
                starPos.z = mPos.z;
                starPos.y += FX32_CONST(200);
                dActor_c::Spawn(
                    ACTOR_STAR, mStarID | KINOPIO_STAR_PARAM_FLAG, starPos, 0, mAreaId, -1);
                mMessageID++;
            }
        }
    }

    if (mVariant == 1 && IsCapHeldByToad() != 0) {
        u32 id = mCapUniqueID;
        if (id != 0) {
            dActor_c *found = dActor_c::FindWithID(id);
            if (found != 0) {
                found->MarkForDestruction();
                mCapUniqueID = 0;
                SpawnSoundObj(1);
                {
                    u32 param = KINOPIO_CAP_TYPE_TAKEN;
                    param |= player->mCharacter << KINOPIO_CAP_CHARACTER_SHIFT;
                    dActor_c::Spawn(ACTOR_OBJ_MARIO_CAP, param, playerPos, 0, mAreaId, -1);
                }
            }
        }
    }

    if (Sound::PlaySub(NCS_BGM_KINOPIO, SOUND_VOLUME_MAX, 0, KINOPIO_BGM_RATE, 0) == 0)
        return;
    Message::EndTalk();
    SetState(STATE_WAIT);
}

void daKinopio_c::St_Talk_Init()
{
    mAnmModel.SetAnim((BCA_File *)gKinopioTalkAnimFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
}

void daKinopio_c::St_Idle_Main()
{
    if ((mCollider.hitFlags & DCC_TOUCHED) == 0)
        return;

    void *actor = dActor_c::FindWithID(mCollider.otherOwner);
    if (actor == 0)
        return;
    if (!IsPlayerActor((dActor_c *)actor))
        return;

    mTalkPlayer = (daPly_c *)actor;
    if (mTalkPlayer->StartTalk(*this, 0) == 0)
        return;

    Message::PrepareTalk();
    SetState(STATE_TALK);
}

void daKinopio_c::St_Idle_Init()
{
    mAnmModel.SetAnim((BCA_File *)gKinopioIdleAnimFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
}

void daKinopio_c::SetState(s32 state)
{
    mState = state;
    s32 index = mState;
    (this->*sKinopioStates[index].init)();
}

void daKinopio_c::RunState()
{
    s32 index = mState;
    (this->*sKinopioStates[index].main)();
}

/* transforms[KINOPIO_HEAD_JOINT] is the head bone. */
void daKinopio_c::UpdateModelPose()
{
    Matrix4x3 *dst;
    dActor_c *actor;
    u32 id;
    Vector3 capPos;

    Matrix4x3_FromRotationY(&mAnmModel.mat4x3, mAngle.y);
    mAnmModel.mat4x3.t.x = mPos.x >> 3;
    mAnmModel.mat4x3.t.y = (mPos.y + FX32_CONST(4)) >> 3;
    mAnmModel.mat4x3.t.z = mPos.z >> 3;

    gScratchMtx = mAnmModel.data.transforms[KINOPIO_HEAD_JOINT];
    Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, mHeadYaw);
    Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, mHeadPitch);
    mAnmModel.data.transforms[KINOPIO_HEAD_JOINT] = gScratchMtx;

    id = mCapUniqueID;
    if (id != 0) {
        actor = dActor_c::FindWithID(id);
        if (actor != 0) {
            capPos.x = 0;
            capPos.y = 0;
            capPos.z = 0;
            dst = &mAnmModel.data.transforms[KINOPIO_HEAD_JOINT];
            MTX_Concat43(dst, &mAnmModel.mat4x3, &mCapTransform);

            gScratchMtx = mCapTransform;
            Matrix4x3_ApplyInPlaceToTranslation(&gScratchMtx, 0, FX32_CONST(4), KINOPIO_CAP_OFFSET_Z);
            Matrix4x3_ApplyInPlaceToRotationXYZExt(&gScratchMtx, -DEG(22.5), 0, 0);
            mCapTransform = gScratchMtx;

            capPos.x = gScratchMtx.t.x;
            capPos.y = gScratchMtx.t.y;
            capPos.z = gScratchMtx.t.z;
            capPos.y <<= 3;
            capPos.x <<= 3;
            capPos.z <<= 3;
            actor->mPos.x = capPos.x;
            actor->mPos.y = capPos.y;
            actor->mPos.z = capPos.z;
            actor->mCarryMatrix = &mCapTransform;
        }
    }

    mShadowTransform = IDENTITY_MATRIX4X3;
    mShadowTransform.t.x = mPos.x >> 3;
    mShadowTransform.t.y = (mPos.y - FX32_CONST(8)) >> 3;
    mShadowTransform.t.z = mPos.z >> 3;
    DropShadowRadHeight(mShadowModel, mShadowTransform, FX32_CONST(80), FX32_CONST(100), KINOPIO_SHADOW_ALPHA);
}

/* The three ov002 handles are released only by the variant that took them. */
int daKinopio_c::CleanupResources()
{
    if (mVariant == 1) {
        gMarioCapModelFile.Release();
        gLuigiCapModelFile.Release();
        gWarioCapModelFile.Release();
    }
    gKinopioModelFile.Release();
    gKinopioIdleAnimFile.Release();
    gKinopioTalkAnimFile.Release();
    return 1;
}

/* One call. THE CALL IS QUALIFIED, AND THAT IS LOAD-BEARING. dExtSimpleModel_c::Render is
 * virtual (slot 5 of _ZTV17dExtSimpleModel_c) and dExtAnmModel_c overrides it, so a plain
 * `mAnmModel.Render(0)` emits the vtable dispatch -- three words where the ROM
 * has one `bl`. Naming the base explicitly suppresses the dispatch and
 * reproduces the cartridge exactly. The null argument is the scale, and passing
 * 0 is what makes this Toad render at his own size rather than a
 * caller-supplied one. */
int daKinopio_c::Render()
{
    mAnmModel.dExtSimpleModel_c::Render(0);
    return 1;
}

/* This Toad watches the player and turns his head; everything else in the
 * function is bookkeeping around that.
 *
 * The head-turn is two smoothed axes: mHeadYaw chases mHeadYawTarget at 0x250 a
 * frame and mHeadPitch chases mHeadPitchTarget at 0x100, and the targets are
 * recomputed each frame from the player's direction. He only tracks while the
 * player is inside the distance threshold AND within 0x3000 of his facing; out
 * of range the targets go to zero and the head returns to centre.
 *
 * The threshold widens from 0xfa000 to 0x1f4000 when gCurrentSublevel is 0x32 -- a
 * mode in which he also slowly rotates his whole body toward the player rather
 * than just his head, and in which he never fades out. mAngle.y is his facing,
 * and the ApproachLinear on it in that one branch is the only place the body
 * turns.
 *
 * The opacity ramp is the other half: mTargetOpacity is the target and mOpacity
 * the current value, stepped by 6 a frame, and the model's opacity is that value
 * shifted right by 3. Anything that should keep him visible -- being close,
 * having a live tracked actor, or the 0x32 mode -- writes 0xff into the
 * target. */
int daKinopio_c::Behavior()
{
    RunState();
    mAnmModel.UpdateVerts();

    daPly_c *player = ClosestPlayer();
    if (player != 0) {
        s32 threshold = FX32_CONST(250);
        if (gCurrentSublevel == SUBLEVEL_PLAYROOM)
            threshold = FX32_CONST(500);

        Vector3 *psrc = &player->mPos;
        Vector3 playerPos;
        playerPos.x = psrc->x;
        playerPos.y = psrc->y;
        playerPos.z = psrc->z;

        s32 horzDist = Vec3_HorzDist(&mPos, &playerPos);

        Vector3 lookTarget;
        lookTarget.y = playerPos.y;
        lookTarget.x = playerPos.x;
        lookTarget.z = playerPos.z;
        lookTarget.y = playerPos.y + FX32_CONST(30);

        s16 yawToPlayer = Vec3_HorzAngle(&mPos, &lookTarget);
        s16 pitchToPlayer = Vec3_VertAngle(&mPos, &lookTarget);

        if (horzDist < FX32_CONST(400))
            mTargetOpacity = KINOPIO_OPACITY_FULL;
        else
            mTargetOpacity = KINOPIO_OPACITY_FAR;

        if (horzDist < threshold && AngleDiff(yawToPlayer, mAngle.y) < DEG(67.5)) {
            mHeadYawTarget = (s16)(yawToPlayer - mAngle.y);
            mHeadPitchTarget = pitchToPlayer;
        } else if (gCurrentSublevel != SUBLEVEL_PLAYROOM) {
            mHeadYawTarget = 0;
            mHeadPitchTarget = 0;
        } else {
            ApproachLinear(mAngle.y, yawToPlayer, DEG(1.40625));
            mHeadYawTarget = 0;
            mHeadPitchTarget = 0;
        }
    } else {
        mTargetOpacity = KINOPIO_OPACITY_FAR;
    }

    {
        u32 id = mCapUniqueID;
        if (id != 0) {
            if (dActor_c::FindWithID(id) != 0)
                mTargetOpacity = KINOPIO_OPACITY_FULL;
        }
    }

    if (gCurrentSublevel == SUBLEVEL_PLAYROOM)
        mTargetOpacity = KINOPIO_OPACITY_FULL;

    ApproachLinear(mHeadYaw, mHeadYawTarget, KINOPIO_HEAD_YAW_STEP);
    ApproachLinear(mHeadPitch, mHeadPitchTarget, DEG(1.40625));

    ApproachLinear2(mOpacity, mTargetOpacity, KINOPIO_OPACITY_STEP);

    mAnmModel.Advance();

    UpdateModelPose();

    mAnmModel.speed = FX32_ONE;

    mAnmModel.ApplyOpacity((u8)(mOpacity >> 3), 1);

    mCollider.Clear();
    mCollider.Update();

    return 1;
}

/* Spawn-time setup, and most of it is unpacking the spawn parameter.
 *
 * mParam carries three things at once. The low half becomes mMessageID, the
 * dialogue id, with 0xffff meaning "none" and normalising to 0. The TOP byte of
 * mAngle.x becomes mVariant, which selects a variant -- value 1 is the one that
 * preloads the three ov002 models and, in multiplayer, spawns a companion actor
 * 0x10d keyed to the nearest player's character. The LOW byte of mAngle.x becomes
 * mStarID, a star index; 0xff means "not tied to a star".
 *
 * When it IS tied to a star, the dialogue id shifts by one unless the star is
 * already collected or the player has fewer stars than the table at
 * sStarRequirements requires -- which is how one Toad says different things
 * before and after you have earned what he is guarding.
 *
 * Finally he is dropped onto the ground: a dBgCh_Gnd is aimed 0x14000 above his
 * spawn point and, if it hits, mPos.y is snapped to the surface. The local
 * dBgCh_Gnd is declared at that exact mid-function construction point, so the
 * compiler emits both its constructor and destructor naturally. */
int daKinopio_c::InitResources()
{
    Vector3 objPos;
    dExtFrameCtrl_c::LoadFile(gKinopioIdleAnimFile);
    dExtFrameCtrl_c::LoadFile(gKinopioTalkAnimFile);
    mAnmModel.SetFile(dExtSimpleModel_c::LoadFile(gKinopioModelFile), 1, KINOPIO_POLYGON_ID);
    mShadowModel.InitCylinder();
    mCollider.Init(this, FX32_CONST(120), FX32_CONST(140), DCC_TOUCH | DCC_ENEMY | DCC_CHAR_PROJECTILE, 0);
    mOpacity = KINOPIO_OPACITY_FULL;
    mTargetOpacity = KINOPIO_OPACITY_FULL;
    mMessageID = param1;
    mStarID = (u8)mAngle.x;
    mVariant = (u8)(mAngle.x >> 8);
    if (mMessageID == KINOPIO_MSG_UNSET)
        mMessageID = 0;
    mCapUniqueID = 0;
    if (mVariant == 1) {
        dExtSimpleModel_c::LoadFile(gMarioCapModelFile);
        dExtSimpleModel_c::LoadFile(gLuigiCapModelFile);
        dExtSimpleModel_c::LoadFile(gWarioCapModelFile);
        if (IsCapHeldByToad() != 0) {
            daPly_c *player = ClosestPlayer();
            if (player != 0) {
                u32 param = KINOPIO_CAP_TYPE_DORMANT;
                param |= player->mCharacter << KINOPIO_CAP_CHARACTER_SHIFT;
                dActor_c *spawned = dActor_c::Spawn(ACTOR_OBJ_MARIO_CAP, param, mPos, 0, mAreaId, -1);
                if (spawned != 0)
                    mCapUniqueID = spawned->uniqueID;
            }
        }
    }
    if (mStarID != STAR_ID_NONE) {
        u16 message = mMessageID;
        switch (message) {
        case KINOPIO_MSG_STAR_0: mStarReqIndex = 0; break;
        case KINOPIO_MSG_STAR_1: mStarReqIndex = 1; break;
        case KINOPIO_MSG_STAR_2: mStarReqIndex = 2; break; /* third entry of sStarRequirements */
        }
        if (IsStarCollectedInCurLevel(mStarID) != 0 ||
            NumStars() < sStarRequirements[mStarReqIndex]) {
            mMessageID++;
        }
    }
    SetState(STATE_WAIT);
    objPos.x = mPos.x;
    objPos.y = mPos.y;
    objPos.z = mPos.z;
    objPos.y = objPos.y + FX32_CONST(20);
    {
        dBgCh_Gnd ground;
        ground.SetObjAndPos(objPos, 0);
        if (ground.DetectClsn())
            mPos.y = ground.clsnY;
    }
    return 1;
}

daKinopio_c *daKinopio_c_classInit(void) {
    return new daKinopio_c();
}

/* The actor profile, in SpawnInfo's layout (include/SpawnInfo.h). The
 * retail values are unchanged. */
SpawnInfo<daKinopio_c> g_profile_KINOPIO = {
    daKinopio_c_classInit, /* classInit */
    0x00b9,                /* behaviorPriority */
    0x00ab,                /* renderPriority */
    0x00000003,            /* actorFlags */
    0x40000,               /* clipOffsetY */
    0x80000,               /* clipRadius */
    0x01000000,            /* clipDistance */
    0x01000000             /* farDistance */
};

/* SetState and RunState index this by mState: 0 idles, 1 talks. */
daKinopio_c::State sKinopioStates[2] = {
    {&daKinopio_c::St_Idle_Init, &daKinopio_c::St_Idle_Main, "WAIT"},
    {&daKinopio_c::St_Talk_Init, &daKinopio_c::St_Talk_Main, "TALK"},
};
