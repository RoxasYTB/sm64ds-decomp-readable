#include "base_types.h"
#include "runtime/eh_throw_context.h"

#define EH_FRAME_ARG_BYTES 0x10
#define ARM_REG_LR 14
#define ARM_LAST_REG 15

void* EhThrowContext::UnwindFrame(void*)
{
    int off = (mFrame.mArgsPushed != 0) ? EH_FRAME_ARG_BYTES : 0;
    int frame_size = mFrame.mFrameSize;
    int* save = (int*)((int)mFP + frame_size - off);
    int i;

    for (i = ARM_LAST_REG; i >= 0; i--) {
        u16 flags = mFrame.mSavedRegMask;
        if (flags & (1 << i)) {
            save -= 1;
            mFrame.mGPR[i] = *save;
        }
    }

    mSP = mFP + frame_size;
    return (void*)mFrame.mGPR[ARM_REG_LR];
}
