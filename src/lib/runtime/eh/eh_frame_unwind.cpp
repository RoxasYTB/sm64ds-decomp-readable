#include "base_types.h"
#include "runtime/eh_throw_context.h"

#define EH_FRAME_ARG_BYTES 0x10
#define ARM_REG_LR 14
#define ARM_LAST_REG 15

void* EhThrowContext::UnwindFrame(void*)
{
    int off = (m_frame.mArgsPushed != 0) ? EH_FRAME_ARG_BYTES : 0;
    int frame_size = m_frame.mFrameSize;
    int* save = (int*)((int)m_fp + frame_size - off);
    int i;

    for (i = ARM_LAST_REG; i >= 0; i--) {
        u16 flags = m_frame.mSavedRegMask;
        if (flags & (1 << i)) {
            save -= 1;
            m_frame.m_gpr[i] = *save;
        }
    }

    mSP = m_fp + frame_size;
    return (void*)m_frame.m_gpr[ARM_REG_LR];
}
