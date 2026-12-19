//cpp
/* Genuine production translation unit for ov002/daObjDorifu_c.
 *
 * The abstract base of the rickshaw drifting-platform family: five planks,
 * one of them solid at a time. `dorifu` is the katakana clipping of "drift".
 * include/daObjDorifu_c.h carries the layout evidence; this file carries the
 * six functions the cartridge places.
 *
 * ROM class identity: _ZTI13daObjDorifu_c and
 * _ZTS13daObjDorifu_c ("13daObjDorifu_c"). The vtable
 * storage begins two words before its public address point,
 * _ZTV13daObjDorifu_c: 32 slots, running up to _ZTI19daObjHatenaSwitch_c.
 * Behavior is the key function (first non-pure, non-inline virtual), so
 * this TU owns the RTTI/type name/vtable as compiler-only deadstrip output.
 *
 * The cartridge orders this run D0 then D1, but
 * the header-inline destructor always emits D1-then-D0 under deferred
 * codegen (every other lever measured and refuted, and moving it out of
 * line breaks the three descendants' inlined vptr stores). So this file
 * uses `#pragma defer_codegen off` with two parse-time forcing calls --
 * `delete p` pulls D0 first, `p->~daObjDorifu_c()` pulls D1 second -- and
 * reads low-address-first. Do not reorder.
 */

#pragma defer_codegen off

#include "daObjDorifu_c.h"
#include "Event.h"
#include "math/CalcLib.h"
#include "math/MtxStack.h"

/* Loop bounds: the number of entries each loop walks, named after the array it indexes. */
#define OBJ_DORIFU_NUM_PLANK_CLSN 5
#define OBJ_DORIFU_NUM_PLANK_MODELS 5
#define OBJ_DORIFU_LAST_PLANK 4 /* index of the last plank; mActivePlank stops here */

/* Timer lengths and thresholds, named after the function and the timer member they belong to. */
#define OBJ_DORIFU_BEHAVIOR_STEP_TIMER_FRAMES 2
#define OBJ_DORIFU_INIT_RESOURCES_STEP_TIMER_FRAMES 2

/* Fields of the spawn parameters (param1 etc.), named after the member each one fills. */
#define OBJ_DORIFU_EVENT_BIT_PARAM_MASK 15

/* Behavior's mState values. What each does is read off the code: 0 and 2 wait
   on Event::GetBit(mEventBit) going set and clear, 1 and 3 step mActivePlank
   down to 0 and back up to 4, one plank each time mStepTimer runs out. */
enum {
    STATE_AWAIT_EVENT_SET = 0,
    STATE_STEP_DOWN = 1,
    STATE_AWAIT_EVENT_CLEAR = 2,
    STATE_STEP_UP = 3
};

/* No source here: both destructor variants come from the ONE inline body in
 * include/daObjDorifu_c.h -- the class's descendants inline its vptr store,
 * which the compiler can only do from a visible body, so the definition
 * cannot move into this file.
 *
 * The two calls below are never executed and exist only to make the compiler
 * emit the out-of-line copies at parse time, in the cartridge's order. The
 * delete-expression is required for D0: a plain `p->~daObjDorifu_c()` asks
 * only for the complete-object half, because dBgActor_c declares Kill, a key
 * function reachable from this class. The explicit destructor call then asks
 * for D1 by name. Both spellings are carried over verbatim from the
 * per-function sources this file replaces. */

/* Not called. Forces the out-of-line copy of the deleting destructor. */
void daObjDorifu_c_EmitDeletingDestructor(daObjDorifu_c *p) {
    delete p;
}

/* Not called. Forces the out-of-line copy of the inline destructor. */
void daObjDorifu_c_EmitDestructor(daObjDorifu_c *p) {
    p->~daObjDorifu_c();
}

/* daObjDorifu_c::CleanupResources. Shared cleanup for the three concrete drifting-platform
 * descendants. Their slot-3 overrides pass their own five-entry resource table here. */
s32 daObjDorifu_c::CleanupResources(daObjDorifuResources *resources) {
    for (s32 i = 0; i < OBJ_DORIFU_NUM_PLANK_CLSN; ++i) {
        if (mPlankClsn[i].IsEnabled())
            mPlankClsn[i].Disable();
        resources[i].modelFile->Release();
        resources[i].clsnFile->Release();
    }
    return 1;
}

/* daObjDorifu_c::Render -- vtable slot 9.
 * reloc: _ZTV13daObjDorifu_c+0x24 -> daObjDorifu_c::Render, where
 * _ZTV10dBgActor_c+0x24 -> fBase_c::Render, so this is a real override.
 *
 * Indexes the dExtSimpleModel_c[5] at 0x320 with the byte at 0xdc8 and calls the element's
 * vtable slot 5 with a literal 0 -- dExtSimpleModel_c::Render(const VecFx32 *), NULL. */
s32 daObjDorifu_c::Render() {
    mPlankModels[mActivePlank].Render(0);
    return 1;
}

/* daObjDorifu_c::Behavior -- vtable slot 6, and this class's
 * key function: the first non-pure, non-inline virtual the header declares, so
 * this definition is what anchors _ZTV13daObjDorifu_c / _ZTI13daObjDorifu_c
 * into this translation unit.
 *
 * The state machine include/daObjDorifu_c.h's banner describes, and the
 * function the four bytes at 0xdc8 were named from. Slot 6 of
 * _ZTV13daObjDorifu_c holds daObjDorifu_c::Behavior where _ZTV10dBgActor_c holds something
 * else, so it is this class's own override of the virtual fBase_c declares.
 *
 * The three collider calls are spelled as methods: dBgW_KcMbg inherits
 * IsEnabled, Enable and Disable from dBgW, which declares them. A bare
 * `extern int _ZN4dBgW9IsEnabledEv(void *)` was emitted verbatim from C but
 * would be mangled a SECOND time from C++, which this file is. */
s32 daObjDorifu_c::Behavior() {
    int i;

    switch (mState) {
    case STATE_AWAIT_EVENT_SET:
        if (Event::GetBit(mEventBit))
            mState = STATE_STEP_DOWN;
        break;
    case STATE_STEP_DOWN:
        if (DecIfAbove0_Byte(&mStepTimer) == 0) {
            mActivePlank--;
            mStepTimer = OBJ_DORIFU_BEHAVIOR_STEP_TIMER_FRAMES;
        }
        if (mActivePlank == 0) {
            mActivePlank = 0;
            mState = STATE_AWAIT_EVENT_CLEAR;
        }
        break;
    case STATE_AWAIT_EVENT_CLEAR:
        if (Event::GetBit(mEventBit) == 0)
            mState = STATE_STEP_UP;
        break;
    case STATE_STEP_UP:
        if (DecIfAbove0_Byte(&mStepTimer) == 0) {
            mActivePlank++;
            mStepTimer = OBJ_DORIFU_BEHAVIOR_STEP_TIMER_FRAMES;
        }
        if (mActivePlank >= OBJ_DORIFU_LAST_PLANK) {
            mActivePlank = OBJ_DORIFU_LAST_PLANK;
            mState = STATE_AWAIT_EVENT_SET;
        }
        break;
    }

    for (i = 0; i < OBJ_DORIFU_NUM_PLANK_CLSN; i++) {
        if (i == mActivePlank) {
            if (!mPlankClsn[i].IsEnabled())
                mPlankClsn[i].Enable(this);
        } else {
            if (mPlankClsn[i].IsEnabled())
                mPlankClsn[i].Disable();
        }
    }
    return 1;
}

/* daObjDorifu_c::InitResources. Shared initialization for the three concrete
 * drifting-platform descendants. Each passes its own five-entry daObjDorifuResources table. The raw matrix
 * copies are load-bearing: ordinary C++ struct assignment scalarizes them
 * instead of emitting the ROM's ldm/stm sequence. */
s32 daObjDorifu_c::InitResources(daObjDorifuResources *resources) {
    s32 i;
    s32 j;
    Matrix4x3 *sourceMat;
    dExtSimpleModel_c *modelDst;
    dBgW_KcMbg *clsn;
    daObjDorifuResources *clsnResource = resources;

    for (i = 0; i < OBJ_DORIFU_NUM_PLANK_MODELS; ++i)
        mPlankModels[i].SetFile(dExtSimpleModel_c::LoadFile(*resources[i].modelFile), 1, -1);

    mActivePlank = OBJ_DORIFU_LAST_PLANK;
    mStepTimer = OBJ_DORIFU_INIT_RESOURCES_STEP_TIMER_FRAMES;
    mEventBit = param1 & OBJ_DORIFU_EVENT_BIT_PARAM_MASK;
    Matrix4x3_FromRotationY(&mPlankModels[0].mat4x3, mAngle.y);
    mPlankModels[0].mat4x3.t.x = mPos.x >> 3;
    mPlankModels[0].mat4x3.t.y = mPos.y >> 3;
    mPlankModels[0].mat4x3.t.z = mPos.z >> 3;
    mPlatformMat = mPlankModels[0].mat4x3;
    mPlatformMat.t.x = mPos.x;
    mPlatformMat.t.y = mPos.y;
    mPlatformMat.t.z = mPos.z;

    j = 0;
    sourceMat = &mPlankModels[0].mat4x3;
    modelDst = mPlankModels;
    clsn = mPlankClsn;
    for (; j < OBJ_DORIFU_NUM_PLANK_MODELS; ++j) {
        modelDst->mat4x3 = *sourceMat;
        clsn->SetFile(dBgW_Kc::LoadFile(*clsnResource->clsnFile), mPlatformMat, FX32_CONST(1.0), mAngle.y,
                      *clsnResource->clps);
        if (j == mActivePlank)
            clsn->Enable(this);
        modelDst++;
        clsnResource++;
        clsn++;
    }
    return 1;
}
