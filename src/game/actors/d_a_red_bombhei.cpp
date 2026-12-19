//cpp
/* Stands in the level turning to face the nearest player. When a player walks
 * into its talk cylinder it starts a conversation. The red-coin variant picks
 * its message from the red coins collected; the cannon variants, while the
 * level's cannon is still closed, run a short cutscene that swings the camera
 * over to the cannon shutter, opens it, waits for it to finish and swings the
 * camera back.
 *
 *   0 EnterIdle / UpdateIdle  idle: wait for a talk
 *   1 EnterTalk / UpdateTalk  talk
 *   2 EnterCannonOpening / UpdateCannonOpening  open the cannon
 *
 * Source order is the reverse of the ROM. The factory is written first.
 */
/* leftovers: sRedBombheiStates keeps its address name.
 */

#include "daRedBombhei_c.h"
#include "common.h"
#include "SharedFilePtr.h"
#include "daPly_c.h"
#include "dCamera_c.h"
#include "dBgCh_Gnd.h"
#include "SaveData.h"
#include "daObjCannonShutter_c.h"
#include "Sound.h"
#include "math/Approach.h"
#include "SpawnInfo.h"
#include "nitro/fx/fx_cp.h"
#include "math/CalcLib.h"
#include "math/MtxStack.h"
#include "sound_data.h"
#include "Sublevel.h"
#include "player_talk_ids.h"

/* Message ids, named after the function that shows each; a _BASE id is added to the player's param1. */
#define RED_BOMBHEI_MSG_UPDATE_TALK 0x15b
#define RED_BOMBHEI_MSG_UPDATE_TALK_2 0x15c
#define RED_BOMBHEI_MSG_UPDATE_TALK_3 0x15d
#define RED_BOMBHEI_MSG_UPDATE_TALK_4 0x15e
#define RED_BOMBHEI_MSG_UPDATE_TALK_5 0x15f
#define RED_BOMBHEI_MSG_UPDATE_TALK_6 0x8f
#define RED_BOMBHEI_MSG_UPDATE_TALK_7 0x14a
#define RED_BOMBHEI_MSG_UPDATE_TALK_8 0x90
#define RED_BOMBHEI_MSG_UPDATE_TALK_9 0x14b

/* Opacity (0..31) of the drop shadow. */
#define RED_BOMBHEI_SHADOW_ALPHA 15
#define RED_BOMBHEI_MSG_STATE_SCROLL 3 /* gMsgState values (Message.h MSG_STATE_*): scrolling a line up... */
#define RED_BOMBHEI_MSG_STATE_CLOSED 9 /* ... and the box closed */
#define RED_BOMBHEI_VARIANT_MASK 0xff /* mAngle.x's low byte picks the role */
#define RED_BOMBHEI_MSG_CANNON_HINT 0x8a /* the cannon talk whose second page shows the touch-screen arrows */
#define RED_BOMBHEI_RED_COINS_FEW 3 /* the red-coin talk says "few" up to this many red coins... */
#define RED_BOMBHEI_RED_COINS_MANY 6 /* ... "many" up to this many... */
#define RED_BOMBHEI_RED_COINS_ONE_LEFT 7 /* ... and has its own talk at this many */
#define RED_BOMBHEI_NO_MSG_PARAM 0xffff /* param1 when the buddy carries no message id */
#define RED_BOMBHEI_SHUTTER_PARAM_MASK 0xff /* a cannon shutter's param1 low byte; 1 is the one this buddy opens */

/* sRedBombheiStates indices: the state ChangeState installs. */
#define STATE_IDLE 0

/* mCutsceneStep of the cannon-opening talk: the message, then the camera pans
 * to the shutter, waits for it to open and pans back before the talk ends. */
#define CANNON_STEP_SHOW_MESSAGE 0
#define CANNON_STEP_OPEN_SHUTTER 1
#define CANNON_STEP_WAIT_SHUTTER 2
#define CANNON_STEP_PAN_BACK 3
#define CANNON_STEP_FINISH 4

/* dActor_c::mFlags bits, after the bit table in include/dActor_c.h. */
#define MFLAG_CLIP_BEHAVIOR 0x1

struct BCA_File;


enum {
    kPlayerActorID        = 0xbf,
    kCannonShutterActorID = 0x0e,
};

/* The low byte of the spawn X angle picks what this buddy does. */
enum {
    kVariantCannonPan = 1,  /* opens the cannon; the camera pans to the shutter */
    kVariantCannonCut = 2,  /* opens the cannon; the camera cuts to the shutter */
    kVariantRedCoins  = 3,  /* explains red coins */
};

enum {
    kStateIdle   = 0,
    kStateTalk   = 1,
    kStateCannon = 2,
};

/* The three character-specific spawn parameters: a buddy placed with one of
   these only appears for Mario, Luigi or Wario respectively. */
enum {
    kParamMario = 0xb26,
    kParamLuigi = 0xb27,
    kParamWario = 0xb28,
};

/* Behavior calls the current state through this member-pointer table. */
typedef void (daRedBombhei_c::*RedBombheiStatePMF)();
struct RedBombheiState {
    RedBombheiStatePMF enter;
    RedBombheiStatePMF update;
};

/* Runtime asset handles, distinct from the NitroFS file IDs. */
enum daRedBombhei_c_AssetId { ASSET_RED_BOMBHEI_BMD = 0x02b9, ASSET_RED_WAIT_BCA = 0x02ba };

/* This TU's file handles and state table, in the order the retail
   initializer builds them. */
ModelFile gRedBombheiModelFile(ASSET_RED_BOMBHEI_BMD);
AnimFile gRedBombheiWaitAnimFile(ASSET_RED_WAIT_BCA);

RedBombheiState sRedBombheiStates[3] = {
    {&daRedBombhei_c::EnterIdle, &daRedBombhei_c::UpdateIdle},
    {&daRedBombhei_c::EnterTalk, &daRedBombhei_c::UpdateTalk},
    {&daRedBombhei_c::EnterCannonOpening, &daRedBombhei_c::UpdateCannonOpening},
};

extern "C" {

/* -- globals -- */
extern dCamera_c *gCamera;                 /* the camera */
extern s8 gCurrentSublevel;                /* current level */
extern u8 gCurrentStarId;
extern u8 gShowTouchScreenArrows;
extern u8 gShowRedCoinMarkers;
extern u8  gMsgBoxOpen;               /* nonzero while a message box is open */
extern u8  gMsgState;               /* message box page state */
extern s16 gCurrentMsgId;               /* message on screen */

/* -- other modules -- */
int  IsCannonOpenInCurLevel(void);
void OpenCannonInCurLevel(void);
int ObjectMessageIDToActualMessageID(s16);
int SublevelToLevel(int sublevel);

int ApproachAsymptoticMinStep(int *value, int target, int a, int b, int c);
}
int  IsStarCollected(int level, int star);
s8   NumRedCoins(void);
void PlayBank3SoundAtPosition(unsigned int soundID, const Vector3 *camSpacePos);

/* This int-returning predicate is what makes the ROM materialize 0/1
 * before testing it. */
static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == kPlayerActorID;
}

daRedBombhei_c *daRedBombhei_c_classInit() {
    return new daRedBombhei_c();
}

/* The actor profile, in SpawnInfo's layout (include/SpawnInfo.h). The
 * retail values are unchanged. */
SpawnInfo<daRedBombhei_c> g_profile_RED_BOMBHEI = {
    daRedBombhei_c_classInit, /* classInit */
    0x00b5,                   /* behaviorPriority */
    0x002e,                   /* renderPriority */
    0x00000003,               /* actorFlags */
    0x40000,                  /* clipOffsetY */
    0x80000,                  /* clipRadius */
    0x01000000,               /* clipDistance */
    0x01000000                /* farDistance */
};

s32 daRedBombhei_c::InitResources()
{
    Vector3 pos;

    BMD_File *modelFile = dExtSimpleModel_c::LoadFile(gRedBombheiModelFile);
    mAnmModel.SetFile(modelFile, 1, -1);
    mShadowModel.InitCylinder();
    dExtFrameCtrl_c::LoadFile(gRedBombheiWaitAnimFile);
    mdCcAc_c.Init(this, FX32_CONST(140), FX32_CONST(140), DCC_TOUCH | DCC_ENEMY | DCC_CHAR_PROJECTILE, 0);
    ChangeState(STATE_IDLE);
    mShutterID = 0;

    {
        int z = mPos.z;
        int y = mPos.y + FX32_CONST(100);
        pos.x = mPos.x;
        pos.y = y;
        pos.z = z;
    }

    dBgCh_Gnd ground;
    ground.SetObjAndPos(pos, 0);
    if (ground.DetectClsn() != 0)
        mPos.y = ground.clsnY;

    if (IsCharacterSpecific() != 0) {
        u8 character = ClosestPlayer()->mCharacter;
        if ((character == 0 && param1 == kParamMario) ||
            (character == 1 && param1 == kParamLuigi) ||
            (character == PLAYER_CHAR_WARIO && param1 == kParamWario) || SaveData::HasPlayerLostCap())
            return 0;
    }

    if (IsCannonRole() != 0 && gCurrentSublevel == SUBLEVEL_KAIZOKU_IRIE &&
        (gCurrentStarId == 1 || IsStarCollected(SublevelToLevel(SUBLEVEL_KAIZOKU_IRIE), 1) == 0))
        return 0;
    return 1;
}

/* Runs the state, keeps turning toward a player within 300.0, and plays
   sound 0xd7 at the start of each animation loop. */
s32 daRedBombhei_c::Behavior()
{
    Vector3 playerPos;
    daPly_c *player;
    UpdateState();
    player = ClosestPlayer();
    if (player != 0) {
        Vector3 *src = &player->mPos;
        playerPos = *src;
        if (Vec3_HorzDist(&mPos, &playerPos) < FX32_CONST(300)) {
            short angle = Vec3_HorzAngle(&mPos, &playerPos);
            ApproachLinear(mAngle.y, angle, DEG(1.40625));
        }
    }
    mAnmModel.Advance();
    if ((unsigned short)(mAnmModel.currFrame >> 12) == 0)
        PlayBank3SoundAtPosition(NCS_SE_SCT_RBM_WALK, &mCamSpacePos);
    UpdateModelTransform();
    mdCcAc_c.Clear();
    mdCcAc_c.Update();
    return 1;
}

s32 daRedBombhei_c::Render()
{
    mAnmModel.Render(0);
    return 1;
}

s32 daRedBombhei_c::CleanupResources()
{
    gRedBombheiModelFile.Release();
    gRedBombheiWaitAnimFile.Release();
    return 1;
}

/* Places the model and drops the shadow under the body. */
void daRedBombhei_c::UpdateModelTransform() {
    Matrix4x3_FromRotationY(&this->mAnmModel.mat4x3, this->mAngle.y);
    this->mAnmModel.mat4x3.t.x = this->mPos.x >> 3;
    this->mAnmModel.mat4x3.t.y = (this->mPos.y + FX32_CONST(4)) >> 3;
    this->mAnmModel.mat4x3.t.z = this->mPos.z >> 3;
    this->mShadowMat = IDENTITY_MATRIX4X3;
    this->mShadowMat.t.x = this->mPos.x >> 3;
    this->mShadowMat.t.y = (this->mPos.y - FX32_CONST(8)) >> 3;
    this->mShadowMat.t.z = this->mPos.z >> 3;
    DropShadowRadHeight(this->mShadowModel, this->mShadowMat, FX32_CONST(100), FX32_CONST(50), RED_BOMBHEI_SHADOW_ALPHA);
}

/* Moves the camera point *cur one step toward target, easing the distance
   between them down toward zero. Returns 1 once it has arrived. */
int daRedBombhei_c::StepCameraPoint(Vector3 *cur, Vector3 *target) {
    Vector3 delta;
    int len;
    int remaining;
    int newLen;
    Vec3_Sub(&delta, cur, target);
    len = VEC_Mag(&delta);
    if (len == 0) return 1;
    newLen = len;
    remaining = ApproachAsymptoticMinStep(&newLen, 0, FX32_CONST(0.25), FX32_CONST(256), FX32_CONST(1));
    Vec3_MulScalarInPlace(&delta, FX_Div(newLen, len));
    {
        Vector3 next;
        Vec3_Add(&next, target, &delta);
        cur->x = next.x;
        cur->y = next.y;
        cur->z = next.z;
    }
    return remaining == 0;
}

/* Cutscene step 3: pan the camera back to where it was before the cutscene.
   Returns 1 once both points have arrived. */
int daRedBombhei_c::PanCameraBack() {
    dCamera_c *cam = gCamera;
    int posDone;
    Vector3 lookAt;
    Vector3 pos;
    {
        const Vector3 &l = cam->lookAt;
        lookAt = l;
    }
    {
        const Vector3 &p = cam->pos;
        pos = p;
    }
    int lookAtDone = StepCameraPoint(&lookAt, &this->mSavedCamLookAt);
    posDone = StepCameraPoint(&pos, &this->mSavedCamPos);
    if ((this->mAngle.x & RED_BOMBHEI_VARIANT_MASK) == kVariantCannonCut) {
        lookAtDone = 1;
        posDone = 1;
        cam->SetLookAt(this->mSavedCamLookAt);
        cam->SetPos(this->mSavedCamPos);
    } else {
        cam->SetLookAt(lookAt);
        cam->SetPos(pos);
    }
    if (lookAtDone != 0 && posDone != 0) return 1;
    return 0;
}

/* Cutscene step 1: pan the camera over to the cannon shutter -- looking at a
   point 128.0 up and 10.0 behind it from 512.0 up and 200.0 in front. Returns 1
   once both points have arrived. */
int daRedBombhei_c::PanCameraToShutter() {
    int posDone, lookAtDone;
    dCamera_c *cam;
    dActor_c *shutter;
    Vector3 lookAt, pos, targetLookAt, targetPos, offset, sum, sum2;
    unsigned id = this->mShutterID;
    cam = gCamera;
    if (id != 0) {
        shutter = dActor_c::FindWithID(id);
        if (shutter != 0) {
            targetLookAt.x = 0;
            targetLookAt.y = FX32_CONST(128);
            targetLookAt.z = -FX32_CONST(10);
            targetPos.x = 0;
            targetPos.y = FX32_CONST(512);
            targetPos.z = FX32_CONST(200);
            offset.x = 0;
            offset.y = 0;
            offset.z = 0;
            Matrix4x3_FromRotationY(&gScratchMtx, shutter->mAngle.y);
            MTX_MultVec43(&targetLookAt, &gScratchMtx, &offset);
            Vec3_Add(&sum, &shutter->mPos, &offset);
            targetLookAt = sum;
            offset.x = 0;
            offset.y = 0;
            offset.z = 0;
            MTX_MultVec43(&targetPos, &gScratchMtx, &offset);
            Vec3_Add(&sum2, &shutter->mPos, &offset);
            targetPos = sum2;
            {
                const Vector3 &l = cam->lookAt;
                lookAt = l;
            }
            {
                const Vector3 &p = cam->pos;
                pos = p;
            }
            lookAtDone = StepCameraPoint(&lookAt, &targetLookAt);
            posDone = StepCameraPoint(&pos, &targetPos);
            if ((this->mAngle.x & RED_BOMBHEI_VARIANT_MASK) == kVariantCannonCut) {
                lookAtDone = 1;
                posDone = 1;
                cam->SetLookAt(targetLookAt);
                cam->SetPos(targetPos);
            } else {
                cam->SetLookAt(lookAt);
                cam->SetPos(pos);
            }
        }
    }
    /* With no shutter, both flags are read uninitialized; the ROM does the same. */
    return lookAtDone != 0 && posDone != 0;
}

/* Is this the buddy that opens the cannon? */
int daRedBombhei_c::IsCannonRole() {
    int variant = this->mAngle.x;
    int result = 1;
    variant = variant & RED_BOMBHEI_VARIANT_MASK;
    if (variant == kVariantCannonPan) return result;
    if (variant != kVariantCannonCut) result = 0;
    return result;
}

/* Is this the red-coin tutor? */
int daRedBombhei_c::IsRedCoinRole() {
    return (this->mAngle.x & RED_BOMBHEI_VARIANT_MASK) == kVariantRedCoins;
}

/* Was this buddy placed for one character only? */
int daRedBombhei_c::IsCharacterSpecific() {
    int result = 1;
    int isMarioOrLuigi = result;
    int param = this->param1;
    if (param != kParamMario) {
        if (param != kParamLuigi)
            isMarioOrLuigi = 0;
    }
    if (!isMarioOrLuigi) {
        if (param != kParamWario)
            result = 0;
    }
    return result;
}

/* Opens message msgID on the talking player's screen, with the talk sound. */
void daRedBombhei_c::ShowTalkMessage(int msgID, u8 msgFlag) {
    daPly_c *player = this->mTalkPlayer;
    Vector3 pos;
    int x = this->mPos.x;
    int z = this->mPos.z;
    int y = this->mPos.y + FX32_CONST(50);
    pos.x = x;
    pos.y = y;
    pos.z = z;
    PlayBank3SoundAtPosition(NCS_SE_SCT_RBM_MESSAGE, &this->mCamSpacePos);
    player->ShowMessage(*this, (s16)msgID, &pos, msgFlag, 0);
}

void daRedBombhei_c::UpdateState() {
    int j = this->mState;
    (this->*sRedBombheiStates[j].update)();
}

void daRedBombhei_c::ChangeState(int state) {
    this->mState = state;
    int j = this->mState;
    (this->*sRedBombheiStates[j].enter)();
}

void daRedBombhei_c::EnterIdle() {
    mAnmModel.SetAnim((BCA_File *)gRedBombheiWaitAnimFile.filePtr, ANIM_LOOP, FX32_ONE, 0);
}

/* State 0 update: start talking when a player walks into the talk cylinder. */
void daRedBombhei_c::UpdateIdle() {
    dActor_c *other;
    if ((this->mdCcAc_c.hitFlags & DCC_TOUCHED) == 0)
        return;
    other = dActor_c::FindWithID(this->mdCcAc_c.otherOwner);
    if (other == 0)
        return;
    if (!IsPlayerActor(other))
        return;
    this->mTalkPlayer = (daPly_c *)other;
    if (this->mTalkPlayer->StartTalk(*this, false) == 0)
        return;
    ChangeState(kStateTalk);
}

/* State 1 enter. */
void daRedBombhei_c::EnterTalk() {
    this->mMsgPage = 0;
    this->mPrevMsgPageState = 0;
}

/* State 1 update: turn to the player, open the right message, and track the
   message box to light the hint arrow on the pages that point somewhere. */
void daRedBombhei_c::UpdateTalk() {
    daPly_c *player = this->mTalkPlayer;
    int msgID = 0;
    int param = this->param1;
    s16 angle;
    Vector3 playerPos;
    int msg;
    u16 shownMsg;
    if (param != RED_BOMBHEI_NO_MSG_PARAM)
        msgID = (u16)param;
    {
        Vector3 *p = &player->mPos;
        int a = p->x;
        playerPos.x = a;
        int b = p->y;
        playerPos.y = b;
        int c = p->z;
        playerPos.z = c;
    }
    angle = Vec3_HorzAngle(&this->mPos, &playerPos);

    if (IsCannonRole() != 0) {
        if (IsCannonOpenInCurLevel() == 0) {
            ChangeState(kStateCannon);
            return;
        }
    }

    switch (player->GetTalkState()) {
    case PLAYER_TALK_STARTING:
        if (ApproachLinear(this->mAngle.y, angle, DEG(11.25)) != 0) {
            if (IsRedCoinRole() != 0) {
                if ((gSaveBlock.file.flags2 & FILE_FLAGS2_RED_COIN_BOMB_TALK_DONE) == 0) {
                    gSaveBlock.file.flags2 |= FILE_FLAGS2_RED_COIN_BOMB_TALK_DONE;
                    msg = RED_BOMBHEI_MSG_UPDATE_TALK;
                } else if (NumRedCoins() <= RED_BOMBHEI_RED_COINS_FEW) {
                    msg = RED_BOMBHEI_MSG_UPDATE_TALK_2;
                } else if (NumRedCoins() <= RED_BOMBHEI_RED_COINS_MANY) {
                    msg = RED_BOMBHEI_MSG_UPDATE_TALK_3;
                } else if (NumRedCoins() == RED_BOMBHEI_RED_COINS_ONE_LEFT) {
                    msg = RED_BOMBHEI_MSG_UPDATE_TALK_4;
                } else {
                    msg = RED_BOMBHEI_MSG_UPDATE_TALK_5;
                }
                ShowTalkMessage(msg, 0);
                gShowRedCoinMarkers = 1;
            } else if (IsCannonRole() != 0 && IsCannonOpenInCurLevel() != 0) {
                if (this->mCannonOpened == 0) {
                    if (gCurrentSublevel == SUBLEVEL_BOMBHEI_MAP)
                        msg = RED_BOMBHEI_MSG_UPDATE_TALK_6;
                    else
                        msg = RED_BOMBHEI_MSG_UPDATE_TALK_7;
                } else {
                    if (gCurrentSublevel == SUBLEVEL_BOMBHEI_MAP)
                        msg = RED_BOMBHEI_MSG_UPDATE_TALK_8;
                    else
                        msg = RED_BOMBHEI_MSG_UPDATE_TALK_9;
                }
                this->mCannonOpened = 1;
                ShowTalkMessage(msg, 0);
            } else {
                msg = ObjectMessageIDToActualMessageID(msgID);
                msg = msg + player->param1;
                ShowTalkMessage((u16)msg, 0);
            }
        }
        break;
    case PLAYER_TALK_ACTIVE:
        break;
    default:
        ChangeState(kStateIdle);
        break;
    }

    if (gMsgBoxOpen == 0)
        return;

    if (gMsgState == RED_BOMBHEI_MSG_STATE_CLOSED) {
        if (IsRedCoinRole() != 0)
            gShowRedCoinMarkers = 0;
    }

    {
        u8 pageState = gMsgState;
        if (this->mPrevMsgPageState != pageState) {
            if (pageState == RED_BOMBHEI_MSG_STATE_SCROLL || pageState == RED_BOMBHEI_MSG_STATE_CLOSED) {
                this->mMsgPage++;
            }
        }
    }

    shownMsg = gCurrentMsgId;
    if (shownMsg == RED_BOMBHEI_MSG_UPDATE_TALK_2 || shownMsg == RED_BOMBHEI_MSG_UPDATE_TALK_4 || IsCharacterSpecific() != 0) {
        if (this->mMsgPage == 0)
            gShowTouchScreenArrows = 1;
        else
            gShowTouchScreenArrows = 0;
    }

    if (shownMsg == RED_BOMBHEI_MSG_UPDATE_TALK || shownMsg == RED_BOMBHEI_MSG_UPDATE_TALK_3) {
        if (this->mMsgPage == 1)
            gShowTouchScreenArrows = 1;
        else
            gShowTouchScreenArrows = 0;
    }

    if (shownMsg == RED_BOMBHEI_MSG_CANNON_HINT) {
        if (this->mMsgPage == 1)
            gShowTouchScreenArrows = 1;
        if (gMsgState == RED_BOMBHEI_MSG_STATE_CLOSED)
            gShowTouchScreenArrows = 0;
    }

    if (this->mMsgHint != gShowTouchScreenArrows && gShowTouchScreenArrows != 0)
        Sound_PlayBank2_2D(NCS_SE_SYS_WATCH_LOWER);

    this->mMsgHint = gShowTouchScreenArrows;
    this->mPrevMsgPageState = gMsgState;
}

/* State 2 enter: find this level's closed cannon shutter. */
void daRedBombhei_c::EnterCannonOpening() {
    dActor_c *actor;
    actor = dActor_c::FindWithActorID(kCannonShutterActorID, 0);
    while (actor) {
        if ((actor->param1 & RED_BOMBHEI_SHUTTER_PARAM_MASK) == 1) {
            if (((daObjCannonShutter_c *)actor)->mCannonOpen == 0) {
                this->mShutterID = actor->uniqueID;
            }
        }
        actor = dActor_c::FindWithActorID(kCannonShutterActorID, actor);
    }
    this->mCutsceneStep = CANNON_STEP_SHOW_MESSAGE;
}

/* State 2 update: the cannon-opening cutscene, one step at a time. */
void daRedBombhei_c::UpdateCannonOpening() {
    daPly_c *player = this->mTalkPlayer;
    dCamera_c *cam = gCamera;
    Vector3 playerPos;
    s16 angle;
    int *src = &player->mPos.x;

    playerPos.x = src[0];
    playerPos.y = src[1];
    playerPos.z = src[2];
    angle = Vec3_HorzAngle(&this->mPos, &playerPos);

    switch (this->mCutsceneStep) {
    case CANNON_STEP_SHOW_MESSAGE:
        /* Show the cannon message; on talk state 2 save the camera and take it. */
        switch (player->GetTalkState()) {
        case PLAYER_TALK_STARTING: {
            int msg;
            if (ApproachLinear(this->mAngle.y, angle, DEG(11.25)) == 0)
                return;
            msg = gCurrentSublevel == SUBLEVEL_BOMBHEI_MAP ? RED_BOMBHEI_MSG_UPDATE_TALK_6 : RED_BOMBHEI_MSG_UPDATE_TALK_7;
            if (this->mShutterID != 0)
                ShowTalkMessage(msg, 1);
            else
                ShowTalkMessage(msg, 0);
            return;
        }
        case PLAYER_TALK_HELD: {
            Vector3 *lookAt = &cam->lookAt;
            Vector3 *pos = &cam->pos;
            this->mSavedCamLookAt.x = lookAt->x;
            this->mSavedCamLookAt.y = lookAt->y;
            this->mSavedCamLookAt.z = lookAt->z;
            this->mSavedCamPos.x = pos->x;
            this->mSavedCamPos.y = pos->y;
            this->mSavedCamPos.z = pos->z;
            cam->SetFlag_3();
            this->mFlags &= ~MFLAG_CLIP_BEHAVIOR;
            this->mCutsceneStep += 1;
            return;
        }
        case PLAYER_TALK_NONE:
            OpenCannonInCurLevel();
            this->mCannonOpened = 1;
            ChangeState(kStateIdle);
            return;
        }
        return;
    case CANNON_STEP_OPEN_SHUTTER: {
        /* dCamera_c over to the shutter, then open it. */
        dActor_c *shutter;
        if (this->mShutterID == 0)
            return;
        if (PanCameraToShutter() == 0)
            return;
        shutter = dActor_c::FindWithID(this->mShutterID);
        if (shutter == 0)
            return;
        ((daObjCannonShutter_c *)shutter)->StartOpening();
        this->mCutsceneStep += 1;
        return;
    }
    case CANNON_STEP_WAIT_SHUTTER: {
        /* Wait for the shutter to finish opening. */
        unsigned int id = this->mShutterID;
        if (id == 0)
            return;
        if (((daObjCannonShutter_c *)dActor_c::FindWithID(id))->mCannonOpen == 1)
            this->mCutsceneStep += 1;
        return;
    }
    case CANNON_STEP_PAN_BACK:
        /* dCamera_c back. */
        if (PanCameraBack() != 0)
            this->mCutsceneStep += 1;
        return;
    case CANNON_STEP_FINISH: {
        /* Finish the talk and hand the camera back. */
        int talkState = player->GetTalkState();
        if (talkState == PLAYER_TALK_ACTIVE)
            return;
        if (talkState == PLAYER_TALK_HELD) {
            int msg = gCurrentSublevel == SUBLEVEL_BOMBHEI_MAP ? RED_BOMBHEI_MSG_UPDATE_TALK_8 : RED_BOMBHEI_MSG_UPDATE_TALK_9;
            ShowTalkMessage(msg, 0);
            return;
        }
        this->mFlags |= MFLAG_CLIP_BEHAVIOR;
        OpenCannonInCurLevel();
        this->mCannonOpened = 1;
        cam->mFlags &= ~CAMERA_FLAG_SCRIPT_HOLD;
        ChangeState(kStateIdle);
        return;
    }
    }
}

/* NOT WRITTEN HERE ON PURPOSE. The inline destructor in the header
   emits D1 then D0 -- the cartridge's order -- and no D2. */
