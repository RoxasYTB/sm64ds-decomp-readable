enum d_a_pg_mthr_AssetId {
    ASSET_PENGUIN_BMD = 0x03fb,
    ASSET_PENGUIN_ANGRY_BTP = 0x03fd,
    ASSET_PENGUIN_WAIT1_BCA = 0x0406,
    ASSET_PENGUIN_WAIT1_BTP = 0x0407,
    ASSET_PENGUIN_WALK_BCA = 0x0408
};

#include "game/game_common.h"
#include "audio/sound_ids.h"
#include "game/actors/npc/mother_penguin.h"
#include "base_types.h"
#include "nitro/fx/fx_types.h"
#include "game/game_decls.h"
#include "engine/file/shared_file_ref.h"
#include "engine/model/model_texture_pattern.h"
#include "engine/collision/terrain_query_ground.h"
#include "engine/animation/frame_control.h"
#include "engine/collision/surface_attributes.h"
#include "engine/collision/surface_hit.h"
#include "game/player/player_actor.h"
#include "engine/collision/terrain_query_actor.h"
#include "audio/sound_player.h"
#include "engine/math/approach_helpers.h"
#include "nitro/fx/fx_coprocessor.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "game/player/player_dialog_ids.h"

#define PG_MTHR_NUM_ANIM_FILES 2
#define PG_MTHR_NUM_TEX_PAT_FILES 2

#define PG_MTHR_STATE_TALK_ENTER_TALK_TIMER_FRAMES 60

#define PG_MTHR_SLOT_PARAM_MASK 0xf

#define PG_MTHR_SHADOW_ALPHA 15
#define PG_MTHR_TURN_RATE 0x514
#define PG_MTHR_LOOK_RATE 0x250
#define PG_MTHR_FOOT_FRAME_A 9
#define PG_MTHR_FOOT_FRAME_B 0x15
#define PG_MTHR_CRY_FRAME_A 0x10
#define PG_MTHR_CRY_FRAME_B 0x25
#define PG_MTHR_STAR_PARAM_NO_MARKER 0x40
#define TALK_STEP_TURN_AND_SPEAK 1
#define TALK_STEP_WAIT_END 2
#define TALK_STEP_COOLDOWN 3

#define STATE_STAND 0
#define STATE_TALK 1
#define STATE_FOLLOW 2

enum {
    ACTOR_PLAYER = 0xbf,
    ACTOR_BABY_PENGUIN = 0x100,
    ACTOR_POWER_STAR = 0xb2,
    CHAR_YOSHI = 3,
    MSG_NO_BABY = 0xac,
    MSG_OWN_BABY = 0xad,
    MSG_OTHER_BABY = 0xae,
    BABY_OWN = 0,
    BABY_OTHER = 1,

    HOME_RANGE = 0x5dc000,
    LOOK_RANGE = 0x1c2000,

    LOOK_BONE = 5,
    HIT_TOUCH = 0x8000000
};

typedef daPgMthr_c::State PgMthrState;
extern "C" {
extern int AngleDiff(int a, int b);
extern AnimFile gPenguinWalkAnimationFile;
extern TexSeqFile gPenguinAngryTextureSequenceFile;
extern TexSeqFile gPenguinWait1TextureSequenceFile;
extern AnimFile gPenguinWait1AnimationFile;
extern PgMthrState sPgMthrStates[3];
extern ModelFile gPgMthrPenguinModelFile;
extern SharedFilePtr *sPgMthrTexPatFiles[2];
extern SharedFilePtr *sPgMthrAnimFiles[2];
}

daPgMthr_c *daPgMthr_c_classInit() {
    return new daPgMthr_c();
}

int daPgMthr_c::InitResources()
{
    BMD_File *m = dExtSimpleModel_c::LoadFile(gPgMthrPenguinModelFile);
    mAnmModel.SetFile(m, 1, 1);
    for (int i = 0; i < PG_MTHR_NUM_ANIM_FILES; i++)
        dExtFrameCtrl_c::LoadFile(*sPgMthrAnimFiles[i]);
    for (int i = 0; i < PG_MTHR_NUM_TEX_PAT_FILES; i++) {
        SharedFilePtr *t = sPgMthrTexPatFiles[i];
        dExtAnmTexPat_c::LoadFile(*t);
        dExtAnmTexPat_c::Prepare(*(BMD_File *)gPgMthrPenguinModelFile.filePtr, *(BTP_File *)t->filePtr);
    }
    if (mShadowModel.InitCylinder() == 0)
        return 0;
    mdCcAc_c.Init(this, FX32_CONST(260), FX32_CONST(300), DCC_TOUCH | DCC_PLAYER_INTERACT | DCC_CHAR_PROJECTILE, DCC_COLLECTABLE | DCC_PLAYER_INTERACT);
    ChangeState(STATE_STAND);
    mVertAccel = -FX32_CONST(2);
    mTerminalVelocity = -FX32_CONST(60);
    mScale.x = FX32_ONE;
    mScale.y = FX32_ONE;
    mScale.z = FX32_ONE;
    mWithMeshClsn.Init(this, FX32_CONST(50), FX32_CONST(50), 0, 0);
    Vector3 pos;
    pos.x = mPos.x;
    pos.y = mPos.y;
    pos.z = mPos.z;
    pos.y += FX32_CONST(20);
    dBgCh_Gnd ground;
    ground.SetObjAndPos(pos, 0);
    if (ground.DetectClsn())
        mPos.y = ground.clsnY;
    else
        mPos.y = pos.y;
    mHomePos = mPos;
    mPlayer = 0;
    UpdateModelAndShadow();
    return 1;
}

int daPgMthr_c::Behavior()
{
    CallStateUpdate();
    mAnmModel.dExtFrameCtrl_c::Advance();
    mTextureSequence.Advance();
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    mAnmModel.UpdateVerts();
    UpdateModelAndShadow();
    return 1;
}

int daPgMthr_c::Render()
{
    mTextureSequence.Update(mAnmModel.data);
    mAnmModel.dExtSimpleModel_c::Render(0);
    return 1;
}

void daPgMthr_c::OnPendingDestroy()
{
}

int daPgMthr_c::CleanupResources()
{
    gPgMthrPenguinModelFile.Release();
    for (int i = 0; i < PG_MTHR_NUM_ANIM_FILES; i++)
        sPgMthrAnimFiles[i]->Release();
    for (int i = 0; i < PG_MTHR_NUM_TEX_PAT_FILES; i++)
        sPgMthrTexPatFiles[i]->Release();
    return 1;
}

void daPgMthr_c::ChangeState(int i) {
    mState = &sPgMthrStates[i];
    CallStateEnter();
}

void daPgMthr_c::CallStateEnter() {
    StateFunc *enter = &mState->enter;
    (this->**enter)();
}

void daPgMthr_c::CallStateUpdate() {
    StateFunc *update = &mState->update;
    (this->**update)();
}

int daPgMthr_c::StateStandEnter() {
    mAnmModel.SetAnim((BCA_File *)gPenguinWait1AnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mAnmModel.speed = FX32_ONE;
    mTextureSequence.SetFile(*(BTP_File *)gPenguinWait1TextureSequenceFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mHorzSpeed = 0;
    mPlayer = 0;
    mCurrentStateId = STATE_STAND;
    return 1;
}

int daPgMthr_c::StateStandUpdate() {
    daPly_c *toucher;
    dActor_c *held;
    daPly_c *near;

    if (mGaveStar != 0)
        CheckFollow();
    toucher = FindNewToucher();
    held = 0;
    if (toucher != 0) {
        if (toucher->param1 != CHAR_YOSHI)
            held = toucher->mHeldObj;
        BeginTalk(toucher, held);
    }
    near = ClosestPlayer();
    TurnHeadToward((char *)near);
    UpdatePos(&mdCcAc_c);
    UpdateFloorAndWalls(&mWithMeshClsn);
    if (mGaveStar == 0 && mHoldingBaby == 0) {
        unsigned int frame = ((unsigned int)mAnmModel.currFrame << 4) >> 16;
        if (frame == PG_MTHR_CRY_FRAME_A || frame == PG_MTHR_CRY_FRAME_B)
            PlayBank3SoundAt(NCS_SE_SCT_LPN_VOICE, &mCamSpacePos);
    }
    return 1;
}

int daPgMthr_c::StateTalkEnter() {
    mAnmModel.SetAnim((BCA_File *)gPenguinWait1AnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mAnmModel.speed = FX32_ONE;
    mTalkStep = 0;
    mTalkTimer = PG_MTHR_STATE_TALK_ENTER_TALK_TIMER_FRAMES;
    mCurrentStateId = STATE_TALK;
    return 1;
}

int daPgMthr_c::StateTalkUpdate() {
    switch (mTalkStep) {
    case 0:
        if (mdCcAc_c.hitFlags & HIT_TOUCH) {
            if (mPlayer->StartTalk(*this, 1)) {
                mTalkStep++;
            }
        } else {
            ChangeState(STATE_STAND);
        }
        break;
    case TALK_STEP_TURN_AND_SPEAK:
        if (ApproachLinear(mAngle.y, Vec3_HorzAngle(&mPos, &mPlayer->mPos), PG_MTHR_TURN_RATE)) {
            Matrix4x3_FromTranslation(&gScratchMtx, mPos.x, mPos.y, mPos.z);
            Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, mAngle.y);
            Matrix4x3_ApplyInPlaceToTranslation(&gScratchMtx, 0, FX32_CONST(768), -FX32_CONST(1152));
            {
                Vector3 mouth;
                mouth.x = gScratchMtx.t.x;
                mouth.y = gScratchMtx.t.y;
                mouth.z = gScratchMtx.t.z;
                if (mPlayer->ShowMessage(*this, mMessageId, &mouth, 0, 0)) {
                    PlayBank3SoundAt(NCS_SE_SCT_LPN_VOICE, &mCamSpacePos);
                    mTalkStep++;
                }
            }
        }
        break;
    case TALK_STEP_WAIT_END:
        if (mPlayer->GetTalkState() == PLAYER_TALK_NONE) {
            if (mMessageId == MSG_OWN_BABY) {
                unsigned starParam;
                unsigned char slot;
                mGaveStar = 1;
                slot = (unsigned char)(param1 & PG_MTHR_SLOT_PARAM_MASK);
                starParam = slot | PG_MTHR_STAR_PARAM_NO_MARKER;
                dActor_c::Spawn(ACTOR_POWER_STAR, starParam, mPos, 0, mAreaId, -1);
            }
            mPlayer->DropActor();
            mTalkStep++;
        }
        break;
    case TALK_STEP_COOLDOWN:
        if (!DecIfAbove0_Byte(&mTalkTimer))
            ChangeState(STATE_STAND);
        break;
    }
    TurnHeadToward((char *)mPlayer);
    if (mGaveStar == 0 && mHoldingBaby == 0) {
        unsigned frame = ((unsigned)mAnmModel.currFrame << 4) >> 0x10;
        if (frame == PG_MTHR_CRY_FRAME_A || frame == PG_MTHR_CRY_FRAME_B)
            PlayBank3SoundAt(NCS_SE_SCT_LPN_VOICE, &mCamSpacePos);
    }
    return 1;
}

int daPgMthr_c::StateFollowEnter() {
    if (mPlayer == 0 && mGaveStar == 0)
        ChangeState(STATE_STAND);
    mHorzSpeed = FX32_CONST(5);
    mAnmModel.SetAnim((BCA_File *)gPenguinWalkAnimationFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mAnmModel.speed = FX32_ONE;
    mTextureSequence.SetFile(*(BTP_File *)gPenguinAngryTextureSequenceFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
    mCurrentStateId = STATE_FOLLOW;
    return 1;
}

int daPgMthr_c::StateFollowUpdate() {
    ApproachLinear(mAngle.y, Vec3_HorzAngle(&mPos, &mPlayer->mPos), PG_MTHR_TURN_RATE);
    mPrevAngle.y = mAngle.y;
    UpdatePos(&mdCcAc_c);
    UpdateFloorAndWalls(&mWithMeshClsn);
    TurnHeadToward((char *)mPlayer);
    unsigned int frame = ((unsigned int)mAnmModel.currFrame << 4) >> 0x10;
    if (frame == PG_MTHR_FOOT_FRAME_A || frame == PG_MTHR_FOOT_FRAME_B)
        PlayBank3SoundAt(NCS_SE_SCT_LPN_WALK, &mCamSpacePos);
    int holding;
    if (mPlayer->param1 == CHAR_YOSHI)
        holding = (mPlayer->mObjInMouth != 0);
    else
        holding = (mPlayer->mHeldObj != 0);
    if (holding == 0 || Vec3_Dist(&mHomePos, &mPlayer->mPos) > HOME_RANGE) {
        mPlayer = 0;
        ChangeState(STATE_STAND);
    }
    return 1;
}

void daPgMthr_c::UpdateModelAndShadow() {
    Matrix4x3_FromRotationY(&mAnmModel.mat4x3, mAngle.y);
    mAnmModel.mat4x3.t.x = mPos.x >> 3;
    mAnmModel.mat4x3.t.y = mPos.y >> 3;
    mAnmModel.mat4x3.t.z = mPos.z >> 3;
    DropShadowRadHeight(mShadowModel, mAnmModel.mat4x3, FX32_CONST(320), FX32_CONST(80), PG_MTHR_SHADOW_ALPHA);
    if (mLookAngX != 0 || mLookAngY != 0) {
        Matrix4x3 *bone = &mAnmModel.data.transforms[LOOK_BONE];
        gScratchMtx = *bone;
        Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, mLookAngY);
        Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, mLookAngX);
        mAnmModel.data.transforms[LOOK_BONE] = gScratchMtx;
    }
}

void daPgMthr_c::UpdateFloorAndWalls(dBgCh_Actr *w) {
    dBgCh_Actr_UpdateDiscreteNoLava_veneer(w);
    if (w->IsOnGround() != 0) {
        Vector3 n;
        dBgPi *floor = w->GetFloorResult();
        floor->surface.CopyNormalTo(n);
        if (n.y != 0) {
            int s = FX_MUL(n.x, mSpeed.x) + FX_MUL(n.z, mSpeed.z);
            mSpeed.y = -(FX_Div(s, n.y) + FX32_CONST(8));
        }
    }
    if (w->IsOnWall() != 0) {
        dBgPi wall(*w->GetWallResult());
        Vector3 wn;
        wall.surface.CopyNormalTo(wn);
    }
}

static inline int IsActorID(dActor_c *actor, int id) {
    return actor->actorID == id;
}

void daPgMthr_c::CheckFollow() {
    daPly_c *p = ClosestPlayer();
    dActor_c *held;

    if (p == 0)
        return;
    if (Vec3_Dist(&mHomePos, &p->mPos) > HOME_RANGE)
        return;
    if (p->param1 == CHAR_YOSHI)
        held = (dActor_c *)p->mObjInMouth;
    else
        held = (dActor_c *)p->mHeldObj;
    if (held == 0)
        return;
    {
        if (!IsActorID(held, ACTOR_BABY_PENGUIN))
            return;
    }
    if (held->param1 != BABY_OWN)
        return;
    mPlayer = p;
    ChangeState(STATE_FOLLOW);
}

void daPgMthr_c::TurnHeadToward(char *b) {
    dActor_c *who;
    fx32 dist;
    s16 horzAngle;
    s16 delta, vert;
    Vector3 lookTarget;
    Vector3 nodePos;
    Matrix4x3 *bone;
    fx32 tx, ty, tz;

    if (b == 0)
        return;
    who = (dActor_c *)b;

    dist = Vec3_HorzDist(&mPos, &who->mPos);
    horzAngle = Vec3_HorzAngle(&mPos, &who->mPos);

    if (dist < LOOK_RANGE && AngleDiff(horzAngle, mAngle.y) < DEG(28.125)) {
        tz = who->mPos.z;
        ty = who->mPos.y + FX32_CONST(1600);
        tx = who->mPos.x;
        lookTarget.x = tx;
        lookTarget.z = tz;
        lookTarget.y = ty;
        bone = &mAnmModel.data.transforms[LOOK_BONE];
        nodePos.x = bone->t.x;
        nodePos.y = bone->t.y;
        nodePos.z = bone->t.z;
        vert = Vec3_VertAngle(&nodePos, &lookTarget);
        delta = horzAngle - mAngle.y;
    } else {
        vert = 0;
        delta = 0;
    }

    ApproachLinear(mLookAngY, delta, PG_MTHR_LOOK_RATE);
    ApproachLinear(mLookAngX, vert, PG_MTHR_LOOK_RATE);
}

void daPgMthr_c::BeginTalk(daPly_c *who, dActor_c *held) {
    if (held && IsActorID(held, ACTOR_BABY_PENGUIN) && held->param1 == BABY_OTHER) {
        mPlayer = who;
        mMessageId = MSG_OTHER_BABY;
        mHoldingBaby = 1;
        ChangeState(STATE_TALK);
        return;
    }
    if (mGaveStar)
        return;
    if (held && IsActorID(held, ACTOR_BABY_PENGUIN) && held->param1 == BABY_OWN) {
        mMessageId = MSG_OWN_BABY;
    } else {
        if (mHoldingBaby)
            return;
        mMessageId = MSG_NO_BABY;
    }
    mPlayer = who;
    ChangeState(STATE_TALK);
}

daPly_c *daPgMthr_c::FindNewToucher() {
    daPly_c *newToucher = 0;
    if (mdCcAc_c.hitFlags & HIT_TOUCH) {
        struct dActor_c *a = dActor_c::FindWithID(mdCcAc_c.otherOwner);
        if (a) {
            if (IsActorID(a, ACTOR_PLAYER)) {
                if (a != mLastPlayer)
                    newToucher = static_cast<daPly_c *>(a);
                mLastPlayer = a;
            }
        }
    } else {
        mLastPlayer = newToucher;
    }
    return newToucher;
}

ModelFile gPgMthrPenguinModelFile(ASSET_PENGUIN_BMD);
AnimFile gPenguinWait1AnimationFile(ASSET_PENGUIN_WAIT1_BCA);
AnimFile gPenguinWalkAnimationFile(ASSET_PENGUIN_WALK_BCA);
TexSeqFile gPenguinAngryTextureSequenceFile(ASSET_PENGUIN_ANGRY_BTP);
TexSeqFile gPenguinWait1TextureSequenceFile(ASSET_PENGUIN_WAIT1_BTP);

PgMthrState sPgMthrStates[3] = {
    {&daPgMthr_c::StateStandEnter, &daPgMthr_c::StateStandUpdate},
    {&daPgMthr_c::StateTalkEnter, &daPgMthr_c::StateTalkUpdate},
    {&daPgMthr_c::StateFollowEnter, &daPgMthr_c::StateFollowUpdate},
};
