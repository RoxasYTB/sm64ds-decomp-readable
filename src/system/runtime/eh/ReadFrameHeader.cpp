#include "types.h"
#include "private/throw_context.h"

#define EH_FRAME_HAS_FP        0x40 /* byte 0: the frame has a frame pointer */
#define EH_FRAME_ARGS_PUSHED   0x20 /* byte 0: arguments were pushed on entry */
#define EH_FRAME_FP_IS_R7      0x80 /* byte 0: the frame pointer is r7, not r11 */
#define EH_FRAME_HEADER_LEN    2    /* the flags byte and the saved-register byte precede the varints */
#define EH_FRAME_SAVED_LR      0x4000 /* bit 14 of mSavedRegMask: lr is always saved */
#define EH_FP_REG_R7           7
#define EH_FP_REG_R11          11

u8 *ReadUnsignedVarInt(u8 *src, int *dst);

/* C++ exception runtime: read the frame header at the action table's start.
 * Byte 0 holds the flags (0x20 arguments pushed, 0x40 frame pointer, 0x80
 * that pointer is r7). Byte 1 holds the saved r4..r11 mask; lr is always
 * saved. Then come the frame size and, with a frame pointer, a second
 * LEB128. mFP becomes the frame pointer's value, or mSP when there is none. */
void ThrowContext::ReadFrameHeader(ActionIterator *it) {
    u8 *data = it->mActionTable;
    unsigned int flags = data[0];
    int f40 = flags & EH_FRAME_HAS_FP;
    int f80;
    u8 *p;
    mFrame.mHasFP = (f40 != 0);
    mFrame.mArgsPushed = ((flags & EH_FRAME_ARGS_PUSHED) != 0);
    f80 = flags & EH_FRAME_FP_IS_R7;
    mFrame.mFPIsR7 = (f80 != 0);
    mFrame.mSavedRegMask = data[1] << 4;
    p = data + EH_FRAME_HEADER_LEN;
    mFrame.mSavedRegMask |= EH_FRAME_SAVED_LR;
    p = ReadUnsignedVarInt(p, &mFrame.mFrameSize);
    if (f40) {
        p = ReadUnsignedVarInt(p, &mFrame.mFPInfo);
    }
    if (f40) {
        if (f80) {
            mFP = (char *)mFrame.mGPR[EH_FP_REG_R7];
        } else {
            mFP = (char *)mFrame.mGPR[EH_FP_REG_R11];
        }
        return;
    }
    mFP = mSP;
}
