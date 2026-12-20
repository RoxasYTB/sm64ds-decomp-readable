#pragma exceptions on
#include "game/player/player_walk_action.h"
namespace std {
void terminate();
}

extern void EH_FindActionTable(int handle, EhActionIterator* ctx);

extern struct EhCatchInfo* EH_FindRethrowCatchInfo(EhThrowContext* c, struct EhActionCursor* cursor);

extern unsigned char* ReadUnsignedVarInt(unsigned char* p, int* out);
extern "C" unsigned char* read_sleb128(unsigned char* p, int* out);

extern "C" void EH_HandleThrow(EhThrowContext* s)
{
    int pointer_adjust;
    struct EhActionCursor ctx;
    int blk[3];
    unsigned char* q;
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
    q = s->FindHandler(&ctx, &pointer_adjust);
    blk[0] = q[1] | (q[2] << 8) | (q[3] << 16) | (q[4] << 24);
    read_sleb128(ReadUnsignedVarInt(q + 5, &blk[1]), &blk[2]);
    s->UnwindToAction(&ctx.iterator, (char*)q);
    s->SetupCatchInfo(blk[2], pointer_adjust);
    s->JumpToLandingPad(&ctx.iterator, ctx.iterator.mFuncStart + blk[1]);
}
