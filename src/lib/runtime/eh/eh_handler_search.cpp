#pragma exceptions on
#include "base_types.h"
#include "game/player/player_walk_action.h"

namespace std {
void terminate();
}

extern u8* ReadUnsignedVarInt(u8* p, int* out);
extern int EH_IsTypeInSpecification(void* a, EhExceptionSpec* spec);
extern "C" u8* read_sleb128(u8* p, int* out);
extern "C" int __throw_catch_compare(const u8* throwtype, const u8* catchtype, int* offset_result);

extern unsigned char EH_NextAction(struct EhActionWalk* c);

struct ExCatchBlock {
    int m_catch_type;
    int mPCOffset;
    int mCatchInfoRef;
};

u8* EhThrowContext::FindHandler(struct EhActionCursor* src, int* pointer_adjust)
{
    struct EhActionWalk buf;
    int state;

    buf.iterator = src->iterator;
    buf.saved_word = src->saved_word;
    buf.m_throw = *this;

    state = buf.CurrentAction();

    for (;; state = EH_NextAction(&buf)) {
        switch (state) {
            case EH_ACTION_CATCH_BLOCK: {
                ExCatchBlock catch_block;
                u8* cur = buf.iterator.m_action;
                catch_block.m_catch_type = cur[1] | (cur[2] << 8) | (cur[3] << 16) | (cur[4] << 24);
                u8* p = ReadUnsignedVarInt(cur + 5, &catch_block.mPCOffset);
                p = read_sleb128(p, &catch_block.mCatchInfoRef);
                if (!__throw_catch_compare(
                            (u8*)this->mThrowType, (u8*)catch_block.m_catch_type, pointer_adjust
                    )) {
                    continue;
                }
                break;
            }

            case EH_ACTION_SPECIFICATION: {
                EhExceptionSpec spec;
                u8* cur = buf.iterator.m_action;
                u8* p = ReadUnsignedVarInt(cur + 1, &spec.m_spec_count);
                p = ReadUnsignedVarInt(p, &spec.mPCOffset);
                p = read_sleb128(p, &spec.mCatchInfoRef);
                spec.m_specs = p;
                if (EH_IsTypeInSpecification((void*)this->mThrowType, &spec) == 0) {
                    HandleUnexpected(&src->iterator, &spec, buf.iterator.m_action);
                }
                continue;
            }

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
            case EH_ACTION_ACTIVE_CATCH_BLOCK:
            case EH_ACTION_CATCH_BLOCK_32:
            case 17:
            case 18:
            case 19:
                continue;
        }
        break;
    }

    return buf.iterator.m_action;
}
