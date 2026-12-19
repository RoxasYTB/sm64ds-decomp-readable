enum d_a_obj_hatena_switch_AssetId {
    ASSET_HATENA_SWITCH_BCA = 0x046c,
    ASSET_HATENA_SWITCH_BMD = 0x046d,
    ASSET_HATENA_SWITCH_END_KCL = 0x046e,
    ASSET_HATENA_SWITCH_START_KCL = 0x046f
};

#include "game/actors/object/question_switch.h"
#include "game/actor/spawn_params.h"
#include "menu/message/message_screen.h"
#include "game/player/player_actor.h"
#include "engine/file/shared_file_ref.h"
#include "audio/sound_player.h"
#include "engine/particle/particle_engine.h"
#include "engine/particle/particle_effect_ids.h"
#include "engine/math/calc.h"
#include "engine/math/matrix_stack.h"
#include "nitro/fx/fx_types.h"
#include "engine/save/save_section.h"
#include "audio/sound_ids.h"
#include "game/player/player_dialog_ids.h"

#define OBJ_HATENA_SWITCH_INIT_RESOURCES_PRESS_TIMER_FRAMES 8
#define OBJ_HATENA_SWITCH_BEHAVIOR_SOUND_DELAY_FRAMES 75
#define OBJ_HATENA_SWITCH_BEHAVIOR_PRESS_TIMER_FRAMES 8

#define OBJ_HATENA_SWITCH_MSG_BEHAVIOR 0x183
#define OBJ_HATENA_SWITCH_BGM_RATE 0x8777
#define OBJ_HATENA_SWITCH_TALK_AFTER_HELD 1
#define OBJ_HATENA_SWITCH_TALK_CAMERA_FLAG_3 2
#define OBJ_HATENA_SWITCH_CHOICE_SKIP 2

#define OBJ_HATENA_SWITCH_CLSN_SCALE 0x199

#define OBJ_HATENA_SWITCH_POS_SHIFT 3

#define MFLAG_OFF_SCREEN 0x8

enum d_a_obj_hatena_switch_ActorId {
    ACTOR_PLAYER = 191,
    ACTOR_BLOCK_S = 194,
};

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == ACTOR_PLAYER;
}

static inline int IsCrateActor(dActor_c *actor) {
    return actor->actorID == ACTOR_BLOCK_S;
}

static inline int IsOffScreen(dActor_c *actor) {
    return (actor->mFlags & MFLAG_OFF_SCREEN) != 0;
}

extern ModelFile gHatenaSwitchModelFile;
extern AnimFile gHatenaSwitchAnimationFile;
extern ClsnFile gHatenaSwitchStartCollisionFile;
extern ClsnFile gHatenaSwitchEndCollisionFile;
extern CLPS_Block gHatenaSwitchStaticClps;
extern CLPS_Block gHatenaSwitchMovingClps;
extern u8 gMsgChoiceResult;
extern u8 gMsgBoxOpen;

daObjHatenaSwitch_c *daObjHatenaSwitch_c_classInit() {
    return new daObjHatenaSwitch_c();
}

extern "C" SpawnInfo<daObjHatenaSwitch_c> g_profile_HATENA_SWITCH = {
    daObjHatenaSwitch_c_classInit,
    0x001a,
    0x0126,
    0x00000002,
    0x00100000,
    0x00200000,
    0x01000000,
    0,
};

void daObjHatenaSwitch_c::AfterClsnCallback(dBgW *collider, dActor_c *owner, dActor_c *other) {
    ((daObjHatenaSwitch_c *)owner)->HandleClsn(*other);
}

void daObjHatenaSwitch_c::HandleClsn(dActor_c &other) {
    if (!IsPlayerActor(&other) && !IsCrateActor(&other))
        return;

    if (other.mPos.y > mPos.y + FX32_CONST(100))
        mPressedThisFrame = 1;
}

s32 daObjHatenaSwitch_c::InitResources() {
    BMD_File *model = dExtSimpleModel_c::LoadFile(gHatenaSwitchModelFile);
    mAnmModel.SetFile(model, 1, -1);

    BCA_File *anim = dExtFrameCtrl_c::LoadFile(gHatenaSwitchAnimationFile);
    mAnmModel.SetAnim(anim, ANIM_LOOP, FX32_ONE, 0);
    mAnmModel.SetFlags(ANIM_PLAY_ONCE);
    mAnmModel.speed = FX32_ONE;
    UpdateModelTransform();

    KCL_File *staticClsn = dBgW_Kc::LoadFile(gHatenaSwitchStartCollisionFile);
    mStaticMeshCollider.SetFile(staticClsn, mClsnMat, OBJ_HATENA_SWITCH_CLSN_SCALE, mAngle.y, gHatenaSwitchStaticClps);

    KCL_File *movingClsn = dBgW_Kc::LoadFile(gHatenaSwitchEndCollisionFile);
    mMovingMeshCollider.SetFile(movingClsn, mClsnMat, OBJ_HATENA_SWITCH_CLSN_SCALE, mAngle.y, gHatenaSwitchMovingClps);

    mStaticMeshCollider.SetStoodOnCallback(&daObjHatenaSwitch_c::AfterClsnCallback);

    if (gSaveBlock.file.flags1 & FILE_FLAGS1_QUESTION_SWITCH_PRESSED) {
        mActiveMeshCollider = &mMovingMeshCollider;
        mAnmModel.currFrame = mAnmModel.GetFrameCount() << 12;
        mAnmModel.Advance();
    } else {
        mActiveMeshCollider = &mStaticMeshCollider;
        mAnmModel.currFrame = 0;
    }

    UpdateClsnTransform();
    mPressTimer = OBJ_HATENA_SWITCH_INIT_RESOURCES_PRESS_TIMER_FRAMES;
    mTalkingPlayer = 0;
    return 1;
}

s32 daObjHatenaSwitch_c::Behavior() {
    if (mSoundDelay != 0) {
        if (DecIfAbove0_Short(&mSoundDelay) == 0)
            Sound::PlaySub(NCS_BGM_NAZO, SOUND_VOLUME_MAX, 0, OBJ_HATENA_SWITCH_BGM_RATE, false);
    }

    if (mTalking != 0) {
        daPly_c *player = mTalkingPlayer;
        if (player != 0) {
            switch (player->GetTalkState()) {
            case PLAYER_TALK_STARTING:
                Sound::PlaySub(NCS_BGM_NAZO, SOUND_VOLUME_DUCKED, SOUND_VOLUME_MAX, FX32_CONST(107), false);
                mSoundDelay = OBJ_HATENA_SWITCH_BEHAVIOR_SOUND_DELAY_FRAMES;
                if (mAnmModel.Finished() != 0) {
                    Message::PrepareTalk();
                    player->ShowMessage(*this, OBJ_HATENA_SWITCH_MSG_BEHAVIOR, 0, OBJ_HATENA_SWITCH_TALK_AFTER_HELD, OBJ_HATENA_SWITCH_TALK_CAMERA_FLAG_3);
                }
                break;
            case PLAYER_TALK_ACTIVE:
                break;
            default:
                if (gMsgChoiceResult == 1) {
                    Message::DisplaySaving(MSG_SAVING);
                } else if (gMsgChoiceResult == OBJ_HATENA_SWITCH_CHOICE_SKIP) {
                    if (player->HasFinishedTalking() != 0) {
                        Message::EndTalk();
                        mTalkingPlayer = 0;
                        mTalking = 0;
                    }
                } else if (gMsgBoxOpen == 0) {
                    if (player->HasFinishedTalking() != 0) {
                        Message::EndTalk();
                        mTalkingPlayer = 0;
                        mTalking = 0;
                    }
                }
                break;
            }
        } else {
            daPly_c *player = ClosestPlayer();
            if (player->mIsAirborne == 0) {
                if (player->StartTalk(*this, true) != 0)
                    mTalkingPlayer = player;
            }
        }
    }

    {
        u8 pressed = mPressedThisFrame;
        if (pressed != 0) {
            if (DecIfAbove0_Byte(&mPressTimer) == 0) {
                if (mActiveMeshCollider->IsEnabled() != 0)
                    mActiveMeshCollider->Disable();
                mActiveMeshCollider = &mMovingMeshCollider;
                gSaveBlock.file.flags1 |= FILE_FLAGS1_QUESTION_SWITCH_PRESSED;
                {
                    Vector3 position(mPos.x, mPos.y + FX32_CONST(100), mPos.z);
                    Particle::System::NewSimple(kPtclHatenaSwitchPressA, position.x, position.y,
                                                position.z);
                    Particle::System::NewSimple(kPtclHatenaSwitchPressB, position.x, position.y,
                                                position.z);
                    Particle::System::NewSimple(kPtclHatenaSwitchPressC, position.x, position.y,
                                                position.z);
                }
                Particle::System::NewSimple(kPtclHatenaSwitchPressD, mPos.x, mPos.y, mPos.z);
                mTalking = 1;
            }
        } else if (pressed == 0) {
            mPressTimer = OBJ_HATENA_SWITCH_BEHAVIOR_PRESS_TIMER_FRAMES;
        }
    }

    if ((gSaveBlock.file.flags1 & FILE_FLAGS1_QUESTION_SWITCH_PRESSED) == 0)
        mActiveMeshCollider = &mStaticMeshCollider;

    if (UpdateClsnState() == 0) {
        if (mActiveMeshCollider == &mStaticMeshCollider) {
            mAnmModel.currFrame = 0;
        } else if (mAnmModel.Finished() == 0) {
            mAnmModel.Advance();
            if (mAnmModel.Finished() != 0)
                Sound::PlayBank3(NCS_SE_SCT_BIGSWITCH, mCamSpacePos);
        }
        UpdateModelTransform();
        UpdateClsnTransform();
    }

    mPressedThisFrame = 0;
    return 1;
}

s32 daObjHatenaSwitch_c::Render() {
    mAnmModel.Render(0);
    return 1;
}

s32 daObjHatenaSwitch_c::CleanupResources() {
    if (mStaticMeshCollider.IsEnabled())
        mStaticMeshCollider.Disable();
    if (mMovingMeshCollider.IsEnabled())
        mMovingMeshCollider.Disable();
    gHatenaSwitchModelFile.Release();
    gHatenaSwitchAnimationFile.Release();
    gHatenaSwitchStartCollisionFile.Release();
    gHatenaSwitchEndCollisionFile.Release();
    return 1;
}

void daObjHatenaSwitch_c::UpdateModelTransform() {
    Vector3 shifted;
    Vec3_Asr(&shifted, &mPos, OBJ_HATENA_SWITCH_POS_SHIFT);
    Matrix4x3_FromTranslation(&gScratchMtx, shifted.x, shifted.y, shifted.z);
    Matrix4x3_ApplyInPlaceToRotationY(&gScratchMtx, mAngle.y);
    mAnmModel.mat4x3 = gScratchMtx;
    mModel.mat4x3 = mAnmModel.mat4x3;
}

void daObjHatenaSwitch_c::UpdateClsnTransform() {
    mClsnMat = mAnmModel.mat4x3;
    mClsnMat.t.x = mPos.x;
    mClsnMat.t.y = mPos.y;
    mClsnMat.t.z = mPos.z;
    mActiveMeshCollider->Transform(mClsnMat, mAngle.y);
}

s32 daObjHatenaSwitch_c::UpdateClsnState() {
    if (IsOffScreen(this)) {
        if (mActiveMeshCollider->IsEnabled())
            mActiveMeshCollider->Disable();
        return 1;
    }

    if (!mActiveMeshCollider->IsEnabled())
        mActiveMeshCollider->Enable(this);
    return 0;
}

void daObjHatenaSwitch_c::OnGroundPounded(dActor_c &other) {
    mPressTimer = 0;
}

ModelFile gHatenaSwitchModelFile(ASSET_HATENA_SWITCH_BMD);
AnimFile gHatenaSwitchAnimationFile(ASSET_HATENA_SWITCH_BCA);
ClsnFile gHatenaSwitchStartCollisionFile(ASSET_HATENA_SWITCH_START_KCL);
ClsnFile gHatenaSwitchEndCollisionFile(ASSET_HATENA_SWITCH_END_KCL);
