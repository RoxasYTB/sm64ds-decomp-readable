#pragma defer_codegen off

#include "game/actors/object/switch_shutter.h"
#include "engine/file/shared_file_ref.h"
#include "engine/collision/terrain_world.h"
#include "audio/sound_player.h"
#include "game/stage/stage_events.h"
#include "engine/math/calc.h"

#include "engine/file/resource_spec.h"
#include "audio/sound_ids.h"

#define OBJ_SWDOOR_UPDATE_SHUTTER_TIMER_FRAMES 64
#define OBJ_SWDOOR_INIT_RESOURCES_FROM_TIMER_FRAMES 5

#define OBJ_SWDOOR_EVENT_BIT_PARAM_SHIFT 1
#define OBJ_SWDOOR_EVENT_BIT_PARAM_MASK 0x1f

#define MFLAG_CLIP_BEHAVIOR 0x1

#define STATE_WAIT_EVENT 0
#define STATE_TURN 1
#define STATE_DONE 2

void daObjSwdoor_c_EmitDeletingDestructor(daObjSwdoor_c *p) {
    delete p;
}

void daObjSwdoor_c_EmitDestructor(daObjSwdoor_c *p) {
    p->~daObjSwdoor_c();
}

s32 daObjSwdoor_c::CleanupResourcesFrom(ResourceDescriptor *descriptor) {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
    descriptor->model->Release();
    descriptor->collision->Release();
    return 1;
}

s32 daObjSwdoor_c::Render() {
    mModel.Render(0);
    return 1;
}

s32 daObjSwdoor_c::UpdateShutter() {
    switch (mState) {
    case STATE_WAIT_EVENT:
        if (Event::GetBit(mEventBit) != 0) {
            if (DecIfAbove0_Byte(&mTimer) == 0) {
                mTimer = OBJ_SWDOOR_UPDATE_SHUTTER_TIMER_FRAMES;
                mState++;
                mFlags &= ~MFLAG_CLIP_BEHAVIOR;
                Sound::PlayBank3(NCS_SE_SCT_METALGATE, mCamSpacePos);
            }
        }
        break;
    case STATE_TURN:
        if (DecIfAbove0_Byte(&mTimer) != 0) {
            if (mTurnDir != 0) {
                mAngle.y += DEG(1.40625);
            } else {
                mAngle.y -= DEG(1.40625);
            }
        } else {
            mState++;
            mFlags |= MFLAG_CLIP_BEHAVIOR;
        }
        break;
    case STATE_DONE:
        break;
    }

    UpdateModelPosAndRotY();
    return 1;
}

s32 daObjSwdoor_c::InitResourcesFrom(ResourceDescriptor *descriptor) {
    mModel.SetFile(dExtSimpleModel_c::LoadFile(*descriptor->model), 1, -1);
    UpdateModelPosAndRotY();
    UpdateClsnPosAndRot();
    mMeshCollider.SetFile(dBgW_Kc::LoadFile(*descriptor->collision), mClsnMat, FX32_CONST(1.0), mAngle.y,
                          *descriptor->clps);
    mMeshCollider.SetBeforeClsnCallback(&dBgW::UpdatePosAndAngs);
    mMeshCollider.Enable(this);
    mTurnDir = param1 & 1;
    mEventBit = (param1 >> OBJ_SWDOOR_EVENT_BIT_PARAM_SHIFT) & OBJ_SWDOOR_EVENT_BIT_PARAM_MASK;
    mState = STATE_WAIT_EVENT;
    mTimer = OBJ_SWDOOR_INIT_RESOURCES_FROM_TIMER_FRAMES;
    return 1;
}
