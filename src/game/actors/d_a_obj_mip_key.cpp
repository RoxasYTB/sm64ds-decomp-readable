//cpp
/* The key Mip drops. It chases the player, then runs the save conversation.
 * The loose and carried states each have an entry and an update.
 */
// Notes:
// - mKeyKind stays the header's name; mMipUniqueId is the spawning Mip's uniqueID. The loose update
//   approaches through mSpeed.x/mSpeed.z, and 19c selects the entry.
// - CollectMinigameKey, StartMinigameMenu and Vec3_VertAngle are arm9
//   helpers no header declares yet.
// - The model handle gMipKeyModelFile is constructed by daMip_c.
//   g_profile stays with the registry.

#include "daObj_Mip_Key_c.h"
#include "SpawnInfo.h"
#include "common.h"
#include "SharedFilePtr.h"
#include "daPly_c.h"
#include "dCamera_c.h"
#include "Message.h"
#include "Sound.h"
#include "math/Approach.h"
#include "math/CalcLib.h"
#include "math/MtxStack.h"
#include "SaveBlock.h"
#include "sound_data.h"

/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
#define OBJ_MIP_KEY_STATE_LOOSE_ENTER_STATE_TIMER_FRAMES 10

/* Fields of the spawn parameters (param1 etc.), named after the member each one fills. */
#define OBJ_MIP_KEY_KEY_KIND_PARAM_MASK 0xff

/* Message ids handed to ShowMessage, named after the function that shows each. */
#define OBJ_MIP_KEY_MSG_STATE_CARRIED 0x18b

/* Music volume (of 127) while the jingle plays on the sub channel. */
#define OBJ_MIP_KEY_VOLUME_DUCKED_JINGLE 18

/* Positions are shifted right by this to build a model or shadow matrix translation. */
#define OBJ_MIP_KEY_POS_SHIFT 3

/* Opacity (0..31) of the drop shadow. */
#define OBJ_MIP_KEY_SHADOW_ALPHA 15

/* daObj_Mip_Key_c::mTalkState, the save conversation while the key is carried. */
#define TALK_STEP_START_JINGLE 0
#define TALK_STEP_WAIT_CHOICE 1
#define TALK_STEP_WAIT_SAVED 2
#define TALK_STEP_WAIT_SAVED_THEN_MINIGAME 3
#define TALK_STEP_MESSAGE 4
#define TALK_STEP_JINGLE_AND_CHOICE 6
#define TALK_STEP_WAIT_TALK_END 10

#define OBJ_MIP_KEY_MUSIC_FADE_RESTORE 0x7444 /* Sound::PlaySub's fade argument (fx32, about 7.3) when the area music comes back */
#define OBJ_MIP_KEY_MUSIC_FADE_DUCK 0x15ccc /* fade argument (fx32, about 21.8) when the key jingle starts */
/* gMsgChoiceResult values of the three-way question (save and quit, save and play the minigame, go on) */
#define OBJ_MIP_KEY_CHOICE3_SAVE_MINIGAME 2
#define OBJ_MIP_KEY_CHOICE3_CONTINUE 3
/* and of the two-way question (save, go on) */
#define OBJ_MIP_KEY_CHOICE2_CONTINUE 2
#define OBJ_MIP_KEY_KIND_SPECIAL 0x4d /* mKeyKind with its own save flag and message */
#define OBJ_MIP_KEY_KIND_RABBIT_7 7 /* mKeyKind of rabbit 7's castle key */
#define OBJ_MIP_KEY_FLAGS1_SPECIAL_TAKEN 0x80 /* flags1 bit set when the special key is taken */
#define OBJ_MIP_KEY_MSG_MINIGAME_KEY 0x189 /* message ids said when the key is taken */
#define OBJ_MIP_KEY_MSG_RABBIT_7_KEY 0x18c
#define OBJ_MIP_KEY_MSG_SPECIAL_KEY 0x149
#define OBJ_MIP_KEY_CARRIED_SPIN 0x500 /* mAngle.y added each frame while carried */
void CollectMinigameKey(int t, int x);
void StartMinigameMenu(u8 a);

extern dCamera_c *gCamera;
extern u8 gMsgBoxOpen;
extern u8 gMsgChoiceResult;
/* MIPS's model-file handle, owned and constructed by d_a_mip.cpp's static
 * init. */
extern ModelFile gMipKeyModelFile;
extern MipKeyState sMipKeyLooseState;
extern MipKeyState sMipKeyCarriedState;

/* PMF literals in unowned .data; the initializer copies them pairwise
 * into the two state records below. */
extern MipKeyPMF sStateLooseEnterPmf;
extern MipKeyPMF sStateLoosePmf;
extern MipKeyPMF sStateCarriedEnterPmf;
extern MipKeyPMF sStateCarriedPmf;

#pragma defer_codegen off


daObj_Mip_Key_c::~daObj_Mip_Key_c() {}

// End the conversation, restore control flags and retire the key.

void daObj_Mip_Key_c::FinishConversation() {
    Sound::PlaySub(NCS_BGM_KAGI, SOUND_VOLUME_MAX, 0, OBJ_MIP_KEY_MUSIC_FADE_RESTORE, 0);
    Message::EndTalk();
    gCamera->mFlags &= ~CAMERA_FLAG_SCRIPT_HOLD;
    mPlayer->mStateFlags &= ~PLAYER_SF_HELD_BY_MESSAGE;
    MarkForDestruction();
}

// Carried update: follow the player and advance the save conversation.

int daObj_Mip_Key_c::StateCarried() {
    daPly_c *other = mPlayer;
    unsigned char mode;
    Vector3 *playerPos;

    if (other == 0)
        return 1;

    playerPos = (&other->mPos);
    Vector3 v;
    v = *playerPos;
    v.y += FX32_CONST(200);
    ApproachLinear(mPos.y, v.y, FX32_CONST(10));

    mPos.x = v.x;
    mPos.z = v.z;
    mode = gMsgChoiceResult;

    switch (mTalkState) {
    case TALK_STEP_START_JINGLE:
        if (!Sound::PlaySub(NCS_BGM_KAGI, OBJ_MIP_KEY_VOLUME_DUCKED_JINGLE, SOUND_VOLUME_MAX, OBJ_MIP_KEY_MUSIC_FADE_DUCK, 0))
            break;
        mTalkState = TALK_STEP_WAIT_CHOICE;
    case TALK_STEP_WAIT_CHOICE:
        if (gMsgBoxOpen == 0) {
            if (mode == 1) {
                Sound_PlayBank2_2D(NCS_SE_SYS_QUIT_WITH_SAVE);
                Message::DisplaySaving(MSG_SAVING);
                mTalkState = TALK_STEP_WAIT_SAVED;
            } else if (mode == OBJ_MIP_KEY_CHOICE3_SAVE_MINIGAME) {
                Sound_PlayBank2_2D(NCS_SE_SYS_QUIT_WITH_SAVE);
                Message::DisplaySaving(MSG_SAVING);
                mTalkState = TALK_STEP_WAIT_SAVED_THEN_MINIGAME;
            } else if (mode == OBJ_MIP_KEY_CHOICE3_CONTINUE) {
                Sound_PlayBank2_2D(NCS_SE_SYS_MENU_DECIDE);
                if (mWaitForTalk) {
                    mTalkState = TALK_STEP_WAIT_TALK_END;
                } else {
                    FinishConversation();
                }
            }
        }
        break;
    case TALK_STEP_WAIT_SAVED:
        if (gMsgBoxOpen == 0) {
            if (mWaitForTalk) {
                mTalkState = TALK_STEP_WAIT_TALK_END;
            } else {
                FinishConversation();
            }
        }
        break;
    case TALK_STEP_WAIT_SAVED_THEN_MINIGAME:
        if (gMsgBoxOpen == 0) {
            Sound::PlaySub(NCS_BGM_KAGI, SOUND_VOLUME_MAX, 0, OBJ_MIP_KEY_MUSIC_FADE_RESTORE, 0);
            StartMinigameMenu(1);
            Message::EndTalk();
            MarkForDestruction();
        }
        break;
    case TALK_STEP_MESSAGE: {
        int shown;
        shown = mPlayer->ShowMessage(*this, OBJ_MIP_KEY_MSG_STATE_CARRIED, 0, 1, 0);
        if (shown == 1) {
            mWaitForTalk = 1;
            mTalkState = TALK_STEP_START_JINGLE;
        }
    } break;
    case TALK_STEP_JINGLE_AND_CHOICE:
        if (Sound::PlaySub(NCS_BGM_KAGI, OBJ_MIP_KEY_VOLUME_DUCKED_JINGLE, SOUND_VOLUME_MAX, OBJ_MIP_KEY_MUSIC_FADE_DUCK, 0)) {
            if (gMsgBoxOpen == 0) {
                if (mode == 1) {
                    Sound_PlayBank2_2D(NCS_SE_SYS_QUIT_WITH_SAVE);
                    Message::DisplaySaving(MSG_SAVING);
                    mTalkState = TALK_STEP_WAIT_SAVED;
                } else if (mode == OBJ_MIP_KEY_CHOICE2_CONTINUE) {
                    Sound_PlayBank2_2D(NCS_SE_SYS_MENU_DECIDE);
                    FinishConversation();
                }
            }
        }
        break;
    case TALK_STEP_WAIT_TALK_END:
        if (mPlayer->HasFinishedTalking() == 1) {
            FinishConversation();
        }
        break;
    }
    return 1;
}

// Carried entry: stop moving and select the conversation.

int daObj_Mip_Key_c::StateCarriedEnter() {
    int kind;
    mSpeed.x = 0;
    mSpeed.y = 0;
    mSpeed.z = 0;
    mAngle.x = 0;
    kind = mKeyKind;
    if (kind != OBJ_MIP_KEY_KIND_SPECIAL) {
        if (kind != OBJ_MIP_KEY_KIND_RABBIT_7) {
            CollectMinigameKey(kind, mPlayer->param1);
            mPlayer->SetNoControlState(PLAYER_NOCTRL_COLLECT, OBJ_MIP_KEY_MSG_MINIGAME_KEY, 1);
            mTalkState = TALK_STEP_START_JINGLE;
        } else {
            gSaveBlock.file.flags1 |= FILE_FLAGS1_RABBIT_7_KEY_TAKEN;
            mPlayer->SetNoControlState(PLAYER_NOCTRL_COLLECT, OBJ_MIP_KEY_MSG_RABBIT_7_KEY, 1);
            mTalkState = TALK_STEP_JINGLE_AND_CHOICE;
        }
    } else {
        gSaveBlock.file.flags1 |= OBJ_MIP_KEY_FLAGS1_SPECIAL_TAKEN;
        mPlayer->SetNoControlState(PLAYER_NOCTRL_COLLECT, OBJ_MIP_KEY_MSG_SPECIAL_KEY, 1);
        mTalkState = TALK_STEP_JINGLE_AND_CHOICE;
    }
    return 1;
}

// Loose update: turn toward the player and approach until caught.

int daObj_Mip_Key_c::StateLoose() {
    Vector3 v;
    Vector3 out;
    Vector3 pp;
    daPly_c *player;
    Vector3 *ppos;

    mAngle.x += DEG(22.5);
    if (mStateTimer != 0) {
        return 1;
    }
    player = ClosestPlayer();
    if (player == 0) {
        return 1;
    }

    ppos = &player->mPos;
    v.x = 0;
    v.y = 0;
    v.z = 0;
    out.x = 0;
    out.y = 0;
    out.z = 0;
    pp.x = ppos->x;
    pp.y = ppos->y;
    pp.z = ppos->z;
    mPrevAngle.y = Vec3_HorzAngle(&mPos, &pp);
    mPrevAngle.x = Vec3_VertAngle(&mPos, &pp);
    v.z = FX32_CONST(20);
    Matrix4x3_FromRotationY(&gScratchMtx, mPrevAngle.y);
    Matrix4x3_ApplyInPlaceToRotationX(&gScratchMtx, mPrevAngle.x);
    MTX_MultVec43(&v, &gScratchMtx, &out);
    ApproachLinear(mSpeed.x, out.x, FX32_ONE);
    ApproachLinear(mSpeed.y, out.y, FX32_ONE);
    ApproachLinear(mSpeed.z, out.z, FX32_ONE);
    if (pp.y + FX32_CONST(100) > mPos.y) {
        mPlayer = player;
        ChangeState(&sMipKeyCarriedState);
    }
    return 1;
}

// Loose entry: wait ten frames before chasing.

int daObj_Mip_Key_c::StateLooseEnter() {
    mStateTimer = OBJ_MIP_KEY_STATE_LOOSE_ENTER_STATE_TIMER_FRAMES;
    mSpeed.y = FX32_CONST(20);
    return 1;
}

// Install a state and run its entry callback.

int daObj_Mip_Key_c::ChangeState(MipKeyState *p) {
    mState = p;
    if (mState->enter == 0)
        return 1;
    return (this->*mState->enter)();
}

// Build the render matrix and place the cylinder shadow.

void daObj_Mip_Key_c::UpdateModelAndShadow() {
    Vector3 v;
    Vec3_Asr(&v, &mPos, OBJ_MIP_KEY_POS_SHIFT);
    Matrix4x3_FromTranslation(&gScratchMtx, v.x, v.y, v.z);
    Matrix4x3_ApplyInPlaceToRotationXYZExt(&gScratchMtx, mAngle.x, mAngle.y, mAngle.z);
    mModel.mat4x3 = gScratchMtx;
    Matrix4x3_FromTranslation(&gScratchMtx, mPos.x >> 3, (mPos.y - FX32_CONST(50)) >> 3, mPos.z >> 3);
    DropShadowRadHeight(mShadowModel, mModel.mat4x3, FX32_CONST(35), FX32_CONST(300), OBJ_MIP_KEY_SHADOW_ALPHA);
}


int daObj_Mip_Key_c::CleanupResources() {
    gMipKeyModelFile.Release();
    return 1;
}


void daObj_Mip_Key_c::OnPendingDestroy() {}


int daObj_Mip_Key_c::Render() {
    if (mState == &sMipKeyCarriedState) {
        mAngle.y += OBJ_MIP_KEY_CARRIED_SPIN;
    }
    UpdateModelAndShadow();
    mModel.Render(0);
    return 1;
}


int daObj_Mip_Key_c::Behavior() {
    DecIfAbove0_Short(&mStateTimer);
    if (mState->execute)
        (this->*mState->execute)();
    int nextSpeed = mSpeed.y + mVertAccel;
    int capped = mTerminalVelocity;
    if (nextSpeed >= capped)
        capped = nextSpeed;
    /* The read-back-and-store of mSpeed.z is what the ROM does; it is not dead. */
    int unk0acCopy = mSpeed.z;
    mSpeed.y = capped;
    mSpeed.z = unk0acCopy;
    UpdatePosWithOnlySpeed(0);
    return 1;
}


int daObj_Mip_Key_c::InitResources() {
    BMD_File *f = dExtSimpleModel_c::LoadFile(gMipKeyModelFile);
    if (mModel.SetFile(f, 1, -1) == 0)
        return 0;
    mShadowModel.InitCylinder();
    mKeyKind = param1 & OBJ_MIP_KEY_KEY_KIND_PARAM_MASK;
    mTerminalVelocity = -FX32_CONST(60);
    mMipUniqueId = 0;
    ChangeState(&sMipKeyLooseState);
    return 1;
}

// classInit is a lineage-supported project spelling; ROM RTTI proves the class.
// The exact original factory spelling is unknown (old alias: RabbitKey_Spawn).

daObj_Mip_Key_c *daObj_Mip_Key_c_classInit(void) {
    return new daObj_Mip_Key_c();
}

/* OBJ_MIP_KEY registry row. */
extern "C" SpawnInfo<daObj_Mip_Key_c> g_profile_OBJ_MIP_KEY = {daObj_Mip_Key_c_classInit,
                                                               0x00e5,
                                                               0x0054,
                                                               0x00000002,
                                                               0x00064000,
                                                               0x00064000,
                                                               0x01000000,
                                                               0x01000000};

/* Static-init globals (was the handwritten __sinit_ov085_0212f9bc shard).
 * Each 16-byte state record takes its enter/execute PMFs from the .data
 * literals above. */
MipKeyState sMipKeyLooseState = {sStateLooseEnterPmf, sStateLoosePmf};
MipKeyState sMipKeyCarriedState = {sStateCarriedEnterPmf, sStateCarriedPmf};
