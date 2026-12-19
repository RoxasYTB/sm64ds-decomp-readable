#pragma exceptions on
#include "game/player/player_walk_action.h"
namespace std {
void terminate();
}

extern unsigned char EH_NextAction(struct EhActionWalk* c);
extern "C" {
extern unsigned char* read_sleb128(unsigned char* p, int* out);
}

EhCatchInfo* EH_FindRethrowCatchInfo(EhThrowContext* c, struct EhActionCursor* cursor)
{
    struct EhActionWalk l;
    unsigned char sel;
    int tmp;
    EhCatchInfo* info;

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
    read_sleb128(l.iterator.m_action + 1, &tmp);
    info = (EhCatchInfo*)(l.m_throw.m_fp + tmp);
    c->mThrowType = info->mTypeInfo;
    c->m_location = info->m_location;
    c->m_dtor = 0;
    c->mCatchInfo = info;
    return info;
}
