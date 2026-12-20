#include "base_types.h"
#include "runtime/eh_throw_context.h"

#define EH_FRAME_HAS_FP        0x40
#define EH_FRAME_ARGS_PUSHED   0x20
#define EH_FRAME_FP_IS_R7      0x80
#define EH_FRAME_HEADER_LEN    2
#define EH_FRAME_SAVED_LR      0x4000
#define EH_FP_REG_R7           7
#define EH_FP_REG_R11          11

u8* ReadUnsignedVarInt(u8* src, int* dst);

void EhThrowContext::ReadFrameHeader(EhActionIterator* it)
{
    u8* data = it->mActionTable;
    unsigned int flags = data[0];
    int has_fp = flags & EH_FRAME_HAS_FP;
    int fp_is_r7;
    u8* p;
    m_frame.mHasFP = (has_fp != 0);
    m_frame.mArgsPushed = ((flags & EH_FRAME_ARGS_PUSHED) != 0);
    fp_is_r7 = flags & EH_FRAME_FP_IS_R7;
    m_frame.mFPIsR7 = (fp_is_r7 != 0);
    m_frame.mSavedRegMask = data[1] << 4;
    p = data + EH_FRAME_HEADER_LEN;
    m_frame.mSavedRegMask |= EH_FRAME_SAVED_LR;
    p = ReadUnsignedVarInt(p, &m_frame.mFrameSize);
    if (has_fp) {
        p = ReadUnsignedVarInt(p, &m_frame.mFPInfo);
    }
    if (has_fp) {
        if (fp_is_r7) {
            m_fp = (char*)m_frame.m_gpr[EH_FP_REG_R7];
        } else {
            m_fp = (char*)m_frame.m_gpr[EH_FP_REG_R11];
        }
        return;
    }
    m_fp = mSP;
}
