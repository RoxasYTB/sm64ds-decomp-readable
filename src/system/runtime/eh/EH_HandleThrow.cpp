/* Load-bearing: the ROM build passes -Cpp_exceptions off, and the
   .exceptix record at 0x020738ec (EH_HandleThrow, length 0xe4)
   exists only because this pragma turns exceptions back on. */
#pragma exceptions on
#include "private/arm9_action_walk.h"
namespace std {
void terminate();
}

extern void EH_FindActionTable(int handle, ActionIterator *ctx);

extern struct CatchInfo *EH_FindRethrowCatchInfo(ThrowContext *c, struct ActionCursor *cursor);

extern unsigned char *ReadUnsignedVarInt(unsigned char *p, int *out);
extern "C" unsigned char *ReadSignedVarInt(unsigned char *p, int *out);

/* EH runtime: the throw driver that __rethrow branches to. It finds the
   action table for the throw's return address (EH_FindActionTable) and calls the
   terminate path (std::terminate) if there is none, reads the frame
   (ReadFrameHeader), picks up the rethrown exception's catch record
   (EH_FindRethrowCatchInfo) unless the context already carries a thrown type, and
   finds the handler (FindHandler). It then reads the handler's landing
   offset and catch-info offset, unwinds the frames above it
   (UnwindToAction), fills the handler's catch info (SetupCatchInfo) and
   jumps to the landing pad (JumpToLandingPad). */
extern "C" void EH_HandleThrow(ThrowContext *s) {
    int local0;
    struct ActionCursor ctx;
    int blk[3];
    unsigned char *q;
    EH_FindActionTable(s->mReturnAddr, &ctx.iterator);
    if (ctx.iterator.mActionTable == 0) {
        std::terminate();
    }
    s->ReadFrameHeader(&ctx.iterator);
    if (s->mThrowType != 0) {
        s->mCatchInfo = 0;
    } else {
        s->mCatchInfo = EH_FindRethrowCatchInfo(s, &ctx);
    }
    q = s->FindHandler(&ctx, &local0);
    blk[0] = q[1] | (q[2] << 8) | (q[3] << 16) | (q[4] << 24);
    ReadSignedVarInt(ReadUnsignedVarInt(q + 5, &blk[1]), &blk[2]);
    s->UnwindToAction(&ctx.iterator, (char *)q);
    s->SetupCatchInfo(blk[2], local0);
    s->JumpToLandingPad(&ctx.iterator, ctx.iterator.mFuncStart + blk[1]);
}
