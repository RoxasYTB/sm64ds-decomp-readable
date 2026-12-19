#include "game/game_common.h"
#include "game/actors/npc/toad.h"
#include "engine/file/shared_file_ref.h"
#include "game/player/player_actor.h"
#include "menu/message/message_screen.h"
#include "engine/collision/hitbox.h"
#include "engine/collision/terrain_query_ground.h"
#include "engine/math/approach_helpers.h"
#include "game/actor/spawn_params.h"
#include "engine/math/matrix_stack.h"
#include "engine/save/save_section.h"
#include "audio/sound_player.h"
#include "engine/math/calc.h"
#include "game/stage/area_ids.h"
#include "audio/sound_ids.h"

#define KINOPIO_POLYGON_ID 0x16

#define KINOPIO_OPACITY_FULL 0xff
#define KINOPIO_OPACITY_FAR 60
#define KINOPIO_OPACITY_STEP 6
#define KINOPIO_HEAD_JOINT 5
#define KINOPIO_CAP_OFFSET_Z (-FX32_CONST(0.625))
#define KINOPIO_HEAD_YAW_STEP 0x250
#define KINOPIO_ALL_RABBITS_CAUGHT 0x1c
#define KINOPIO_MSG_ALL_RABBITS_CAUGHT 0x134
#define KINOPIO_MSG_RABBITS_MISSING 0x133
#define KINOPIO_MSG_CAP_BASE 0xb0a
#define KINOPIO_STAR_PARAM_FLAG 0x20
#define KINOPIO_CAP_TYPE_TAKEN 0x13
#define KINOPIO_CAP_TYPE_DORMANT 0xd
#define KINOPIO_CAP_CHARACTER_SHIFT 8
#define KINOPIO_MSG_UNSET 0xffff
#define KINOPIO_MSG_STAR_0 0xaf5
#define KINOPIO_MSG_STAR_1 0xaf7
#define KINOPIO_MSG_STAR_2 0xaf9
#define KINOPIO_BGM_RATE FX32_CONST(7.1333)

#define KINOPIO_SHADOW_ALPHA 15

#define STATE_WAIT 0
#define STATE_TALK 1

#define ACTOR_STAR 178
#define ACTOR_PLAYER 191
#define ACTOR_OBJ_MARIO_CAP 269

struct BCA_File;
struct BMD_File;

extern daKinopio_c::State sKinopioStates[2];

enum daKinopio_c_AssetId {
    ASSET_KINOPIO_BMD = 0x035c,
    ASSET_KINOPIO_WAIT1_BCA = 0x035d,
    ASSET_KINOPIO_WAIT2_BCA = 0x035e
};

ModelFile gKinopioModelFile(ASSET_KINOPIO_BMD);
AnimFile gKinopioIdleAnimFile(ASSET_KINOPIO_WAIT1_BCA);
AnimFile gKinopioTalkAnimFile(ASSET_KINOPIO_WAIT2_BCA);

extern "C" {
extern const u8 sStarRequirements[4] = {20, 40, 60, 0};

extern ModelFile gMarioCapModelFile;
extern ModelFile gLuigiCapModelFile;
extern ModelFile gWarioCapModelFile;

extern s8 gCurrentSublevel;

s32 AngleDiff(s32 a, s32 b);

int IsCapHeldByToad(void);
int ObjectMessageIDToActualMessageID(s16 id);
}
int NumRabbitsCaught(void);
int IsStarCollectedInCurLevel(int starID);
u8 NumStars(void);

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

#pragma defer_codegen off

daKinopio_c::~daKinopio_c()
{
}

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

int daKinopio_c::Render()
{
    mAnmModel.dExtSimpleModel_c::Render(0);
    return 1;
}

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
        case KINOPIO_MSG_STAR_2: mStarReqIndex = 2; break;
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

SpawnInfo<daKinopio_c> g_profile_KINOPIO = {
    daKinopio_c_classInit,
    0x00b9,
    0x00ab,
    0x00000003,
    0x40000,
    0x80000,
    0x01000000,
    0x01000000
};

daKinopio_c::State sKinopioStates[2] = {
    {&daKinopio_c::St_Idle_Init, &daKinopio_c::St_Idle_Main, "WAIT"},
    {&daKinopio_c::St_Talk_Init, &daKinopio_c::St_Talk_Main, "TALK"},
};
