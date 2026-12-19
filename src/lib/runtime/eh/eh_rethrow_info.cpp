#pragma exceptions on
#include "game/player/player_walk_action.h"
namespace std {
void terminate();
}

extern unsigned char EH_NextAction(struct ActionWalk* c);
extern "C" {
extern unsigned char* ReadSignedVarInt(unsigned char* p, int* out);
}

CatchInfo* EH_FindRethrowCatchInfo(ThrowContext* c, struct ActionCursor* cursor)
{
    struct ActionWalk l;
    unsigned char sel;
    int tmp;
    CatchInfo* info;

    l.iterator = cursor->iterator;
    l.unknown_14 = cursor->unknown_14;
    l.m_throw = *c;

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
            case 17:
            case 18:
                sel = EH_NextAction(&l);
                continue;
            case EH_ACTION_ACTIVE_CATCH_BLOCK:
                break;
        }
        break;
    }
    ReadSignedVarInt(l.iterator.mAction + 1, &tmp);
    info = (CatchInfo*)(l.m_throw.mFP + tmp);
    c->mThrowType = info->mTypeInfo;
    c->mLocation = info->mLocation;
    c->mDtor = 0;
    c->mCatchInfo = info;
    return info;
}
