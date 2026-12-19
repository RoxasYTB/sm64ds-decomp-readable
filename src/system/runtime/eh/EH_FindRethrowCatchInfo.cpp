/* Load-bearing: the ROM build passes -Cpp_exceptions off, and the
   .exceptix record (EH_FindRethrowCatchInfo, length 0x154)
   exists only because this pragma turns exceptions back on. */
#pragma exceptions on
#include "private/arm9_action_walk.h"
namespace std {
void terminate();
}

extern unsigned char EH_NextAction(struct ActionWalk *c);
extern "C" {

extern unsigned char *ReadSignedVarInt(unsigned char *p, int *out);
}

/* EH runtime, rethrow: walk a copy of the context's actions to action 13,
   read its signed offset into the frame (ReadSignedVarInt) and return the
   catch record there. c takes the rethrown exception back from it: its type
   and object, no destructor, and the record itself as mCatchInfo. Actions 1
   and 14, and any unknown action, call the terminate path
   (std::terminate). */
CatchInfo *EH_FindRethrowCatchInfo(ThrowContext *c, struct ActionCursor *cursor) {
    struct ActionWalk l;
    unsigned char sel;
    int tmp;
    CatchInfo *info;

    l.iterator = cursor->iterator;
    l.unknown_14 = cursor->unknown_14;
    l.mThrow = *c;

    sel = l.CurrentAction();
    for (;;) {
        switch (sel) {
        case 1:
        case EH_ACTION_TERMINATE:
        default:
            std::terminate();
            break;
        case 0:
        case EH_ACTION_DESTROY_LOCAL:
        case EH_ACTION_DESTROY_LOCAL_COND:
        case EH_ACTION_DESTROY_LOCAL_POINTER:
        case EH_ACTION_DESTROY_LOCAL_ARRAY:
        case EH_ACTION_DESTROY_BASE:
        case EH_ACTION_DESTROY_MEMBER:
        case EH_ACTION_DESTROY_MEMBER_COND:
        case EH_ACTION_DESTROY_MEMBER_ARRAY:
        case EH_ACTION_DELETE_POINTER:
        case EH_ACTION_DELETE_POINTER_COND:
        case EH_ACTION_CATCH_BLOCK:
        case EH_ACTION_SPECIFICATION:
        case EH_ACTION_CATCH_BLOCK_32:
        case 17: // unnamed action 17
        case 18: // unnamed action 18
            sel = EH_NextAction(&l);
            continue;
        case EH_ACTION_ACTIVE_CATCH_BLOCK:
            break;
        }
        break;
    }
    ReadSignedVarInt(l.iterator.mAction + 1, &tmp);
    info = (CatchInfo *)(l.mThrow.mFP + tmp);
    c->mThrowType = info->mTypeInfo;
    c->mLocation = info->mLocation;
    c->mDtor = 0;
    c->mCatchInfo = info;
    return info;
}
