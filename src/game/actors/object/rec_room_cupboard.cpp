#include "game/actors/object/rec_room_cupboard.h"
#include "audio/sound_ids.h"
#include "game/player/player_actor.h"
#include "menu/message/message_screen.h"
#include "audio/sound_player.h"
#include "engine/math/approach_helpers.h"
#include "engine/math/calc.h"
#include "nitro/fx/fx_types.h"
#include "nitro/fx/fx_trigonometry.h"
#include "game/player/player_dialog_ids.h"

enum {
    kPlayerActor = 0xbf,
    kCylinderCount = 5,
    kCylinderMiddle = 2,
    kCylinderSpacing = 100,
    kCylinderRadius = 110 << 12,
    kCylinderHeight = 140 << 12,
    kCylinderFlags = 0x4800002,
    kFrontReach = 90 << 12,
    kQuarterTurn = 0x4000,
    kHalfTurn = 0x8000,
    kTurnStep = 0x800,
    kMenuMessage = 0xb09,
    kSavingMessage = 0x295,
    kMenuJingle = 0x98,
    kSaveJingle = 0x97,
    kTouched = 0x8000000,
    kResultFinish = 1,
    kResultSaving = 2
};

extern "C" {
int AngleDiff(int a, int b);
}
void StartMinigameMenu(unsigned char returnToRecRoom);

extern u8 gMsgChoiceResult;
extern u8 gMsgBoxOpen;

#pragma defer_codegen off

daObjCloset_c::~daObjCloset_c() {}

s32 daObjCloset_c::CleanupResources() {
    return 1;
}

static inline int IsPlayerActor(dActor_c *actor) {
    return actor->actorID == kPlayerActor;
}

s32 daObjCloset_c::Behavior() {
    Vector3 selfPos, frontPos, playerPos;
    Vector3 actorPos;
    Vector3 colliderPos;
    daPly_c *target = mTalkingPlayer;

    if (target) {
        selfPos = mPos;
        frontPos = mPos;
        frontPos.x += FX_MUL(FX_SinIdx((u16)mAngle.y >> 4), kFrontReach);
        frontPos.z += FX_MUL(FX_CosIdx((u16)mAngle.y >> 4), kFrontReach);
        {
            const Vector3 &plyPos = target->mPos;
            playerPos = plyPos;
        }

        switch (target->GetTalkState()) {
        case PLAYER_TALK_STARTING: {
            short facing = (mAngle.y + kHalfTurn);
            if (ApproachLinear(target->mAngle.y, facing, kTurnStep) != 0) {
                mMessageID = kMenuMessage;
                Message::PrepareTalk();
                target->ShowMessage2(*this, (s16)mMessageID, 0, 1, 0);
            }
            break;
        }
        case PLAYER_TALK_ACTIVE:
            break;
        default: {
            u8 result = gMsgChoiceResult;
            if (mMessageID == kMenuMessage) {
                if (result == kResultFinish) {
                    if (mSoundStarted == 0) {
                        Sound_PlayBank2_2D(kMenuJingle);
                        mSoundStarted = 1;
                    }
                    if (target->HasFinishedTalking() != 0) {
                        Message::EndTalk();
                        mTalkingPlayer = 0;
                        mSoundStarted = 0;
                    }
                } else if (result == kResultSaving) {
                    if (mSoundStarted == 0) {
                        Sound_PlayBank2_2D(kSaveJingle);
                        mSoundStarted = 1;
                    }
                    Message::DisplaySaving(kSavingMessage);
                } else if (gMsgBoxOpen == 0) {
                    StartMinigameMenu(1);
                    mTalkingPlayer = 0;
                    mSoundStarted = 0;
                }
            } else {
                mTalkingPlayer = 0;
                mSoundStarted = 0;
            }
            break;
        }
        }
    } else {
        int i;
        for (i = 0; i < kCylinderCount; i++) {
            if ((mColliders[i].hitFlags & kTouched) == 0)
                continue;
            u32 id = mColliders[i].otherOwner;
            dActor_c *actor = dActor_c::FindWithID(id);
            if (actor == 0)
                continue;
            if (!IsPlayerActor(actor))
                continue;
            short angleToActor;
            int diff;
            {
                const Vector3 &ap = actor->mPos;
                actorPos = ap;
            }
            angleToActor = Vec3_HorzAngle(&mPos, &actorPos);
            diff = AngleDiff(angleToActor, mAngle.y);
            if (diff < kQuarterTurn) {
                if (((daPly_c *)actor)->StartTalk(*this, 0) != 0) {
                    mTalkingPlayer = (daPly_c *)actor;
                    break;
                }
            }
        }
    }

    {
        int j;
        for (j = 0; j < kCylinderCount; j++) {
            colliderPos = mPos;
            {
                int dist = ((kCylinderMiddle - j) * kCylinderSpacing) << 12;
                s16 side = mAngle.y + kQuarterTurn;
                colliderPos.x += FX_MUL(FX_SinIdx((u16)side >> 4), dist);
                colliderPos.z += FX_MUL(FX_CosIdx((u16)side >> 4), dist);
            }
            mColliders[j].pos = colliderPos;
            mColliders[j].Clear();
            mColliders[j].Update();
        }
    }

    return 1;
}

s32 daObjCloset_c::InitResources() {
    for (int i = 0; i < kCylinderCount; i++)
        mColliders[i].Init(this, mPos, kCylinderRadius, kCylinderHeight, kCylinderFlags, 0);
    return 1;
}

daObjCloset_c *daObjCloset_c_classInit() {
    return new daObjCloset_c();
}
