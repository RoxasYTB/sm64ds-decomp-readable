//cpp
/* daObjSwdoor_c -- ov002, the shared base of the switch-operated shutters
 * (RTTI and vtable evidence in include/daObjSwdoor_c.h).
 *
 * Slots 0 (InitResources), 3 (CleanupResources) and 6 (Behavior) are pure
 * virtual here; Render (slot 9) is the one real slot this class fills. The two
 * leaves, daObjBSwdoor_c (ov014) and daObjCvShutter_c (ov021), fill the null
 * slots by calling InitResourcesFrom, CleanupResourcesFrom and UpdateShutter
 * with their own file tables.
 *
 * The class's four byte fields (mTurnDir and mState in dBgActor_c's tail
 * padding, then mTimer and mEventBit) are set by InitResourcesFrom and run
 * by UpdateShutter; the leaves' own methods never name them.
 *
 * Notes:
 * - Abstract class: no factory and no g_profile row.
 */

#pragma defer_codegen off

#include "daObjSwdoor_c.h"
#include "SharedFilePtr.h"
#include "dBgW.h"
#include "Sound.h"
#include "Event.h"
#include "math/CalcLib.h"

#include "ResourceDescriptor.h"
#include "sound_data.h"

/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
#define OBJ_SWDOOR_UPDATE_SHUTTER_TIMER_FRAMES 64
#define OBJ_SWDOOR_INIT_RESOURCES_FROM_TIMER_FRAMES 5

/* Fields of the spawn parameters (param1 etc.), named after the member each one fills. */
#define OBJ_SWDOOR_EVENT_BIT_PARAM_SHIFT 1
#define OBJ_SWDOOR_EVENT_BIT_PARAM_MASK 0x1f

/* dActor_c::mFlags bits, after the bit table in include/dActor_c.h. */
#define MFLAG_CLIP_BEHAVIOR 0x1

/* mState, UpdateShutter's step. */
#define STATE_WAIT_EVENT 0
#define STATE_TURN 1
#define STATE_DONE 2

/* No source here: both destructor variants come from the ONE
 * inline body in include/daObjSwdoor_c.h, which the class's descendants need
 * visible to inline its vptr store.
 *
 * The two calls below are never executed. Under `#pragma defer_codegen off`
 * the compiler emits ordinary functions at parse time in source order, so the
 * delete-expression pulls the deleting variant out of line first and the
 * explicit destructor call pulls the complete-object variant out second --
 * the cartridge's D0-then-D1 order, which no deferred form reaches without a
 * D2 the image does not contain. A delete-expression for D0 because
 * dBgActor_c declares Kill, a key function reachable from this class. */

/* Not called. Forces the out-of-line copy of the deleting destructor. */
void daObjSwdoor_c_EmitDeletingDestructor(daObjSwdoor_c *p) {
    delete p;
}

/* Not called. Forces the out-of-line copy of the inline destructor. */
void daObjSwdoor_c_EmitDestructor(daObjSwdoor_c *p) {
    p->~daObjSwdoor_c();
}

/* daObjSwdoor_c::CleanupResourcesFrom, size 0x48.
 * Teardown both leaves call: disable the collider if enabled, release the
 * descriptor's two files. */
s32 daObjSwdoor_c::CleanupResourcesFrom(ResourceDescriptor *descriptor) {
    if (mMeshCollider.IsEnabled())
        mMeshCollider.Disable();
    descriptor->model->Release();
    descriptor->collision->Release();
    return 1;
}

/* Vtable slot 9, daObjSwdoor_c::Render. Key function. */
s32 daObjSwdoor_c::Render() {
    mModel.Render(0);
    return 1;
}

/* daObjSwdoor_c::UpdateShutter, size 0xf8.
 * Per-frame shutter the leaves install in the null Behavior slot. mState
 * runs 0, 1, 2:
 *   0  wait for the event bit and for the timer to run out, then arm a
 *      0x40-frame timer, clear the 0x1 bit of mFlags and play sound 0x3f;
 *   1  turn mAngle.y by 0x100 a frame (direction from mTurnDir) until the timer
 *      runs out, then set the 0x1 bit of mFlags again;
 *   2  done. */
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

/* daObjSwdoor_c::InitResourcesFrom, size 0xc0.
 * Resource setup both leaves call. The descriptor's model file goes to
 * dExtSimpleModel_c::LoadFile, its collision file to dBgW_Kc::LoadFile, and its CLPS block
 * into SetFile; then the stock UpdatePosAndAngs hook and Enable. The four
 * byte fields are set last: mTurnDir from bit 0 of param1, mEventBit from
 * bits 1..5, mState 0 and the start-up mTimer 5. */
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
