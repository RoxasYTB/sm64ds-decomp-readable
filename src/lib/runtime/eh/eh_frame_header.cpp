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
    int f40 = flags & EH_FRAME_HAS_FP;
    int f80;
    u8* p;
    m_frame.mHasFP = (f40 != 0);
    m_frame.mArgsPushed = ((flags & EH_FRAME_ARGS_PUSHED) != 0);
    f80 = flags & EH_FRAME_FP_IS_R7;
    m_frame.mFPIsR7 = (f80 != 0);
    m_frame.mSavedRegMask = data[1] << 4;
    p = data + EH_FRAME_HEADER_LEN;
    m_frame.mSavedRegMask |= EH_FRAME_SAVED_LR;
    p = ReadUnsignedVarInt(p, &m_frame.mFrameSize);
    if (f40) {
        p = ReadUnsignedVarInt(p, &m_frame.mFPInfo);
    }
    if (f40) {
        if (f80) {
            m_fp = (char*)m_frame.m_gpr[EH_FP_REG_R7];
        } else {
            m_fp = (char*)m_frame.m_gpr[EH_FP_REG_R11];
        }
        return;
    }
    m_fp = mSP;
}
