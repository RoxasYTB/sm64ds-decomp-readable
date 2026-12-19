#include "types.h"
#include "private/throw_context.h"

#define EH_FRAME_ARG_BYTES 0x10 /* bytes of the frame held by register arguments when mArgsPushed is set */
#define ARM_REG_LR 14
#define ARM_LAST_REG 15
/* C++ exception runtime: unwind one frame. Reload every register the frame
 * header says the frame saved, walking down from the top of its save area,
 * step mSP past the frame, and return the restored return address (mGPR[14]). */
void *ThrowContext::UnwindFrame(void *) {
    int off = (mFrame.mArgsPushed != 0) ? EH_FRAME_ARG_BYTES : 0;
    int frameSize = mFrame.mFrameSize;
    int *save = (int *)((int)mFP + frameSize - off);
    int i;

    for (i = ARM_LAST_REG; i >= 0; i--) {
        u16 flags = mFrame.mSavedRegMask;
        if (flags & (1 << i)) {
            save -= 1;
            mFrame.mGPR[i] = *save;
        }
    }

    mSP = mFP + frameSize;
    return (void *)mFrame.mGPR[ARM_REG_LR];
}
