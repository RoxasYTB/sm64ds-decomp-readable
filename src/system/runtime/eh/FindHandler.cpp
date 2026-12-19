/* Load-bearing: the ROM build passes -Cpp_exceptions off, and the
   .exceptix record (FindHandler, length 0x1e0)
   exists only because this pragma turns exceptions back on. */
#pragma exceptions on
#include "types.h"
#include "private/arm9_action_walk.h"

namespace std {
void terminate();
}

extern u8 *ReadUnsignedVarInt(u8 *p, int *out);
extern int EH_IsTypeInSpecification(void *a, ExSpecification *spec);
extern "C" u8 *ReadSignedVarInt(u8 *p, int *out);
extern "C" int __throw_catch_compare(const u8 *throwtype, const u8 *catchtype, int *offset_result);

extern unsigned char EH_NextAction(struct ActionWalk *c);

/* A catch-clause action as case 12 decodes it: the catch type string, the
   handler's offset from the function start, and the frame offset of its
   CatchInfo. The counterpart of ExSpecification. */
struct ExCatchBlock {
    int mCatchType;
    int mPCOffset;
    int mCatchInfoRef;
};

/* EH runtime: search the current frame's actions for a handler, walking
   them with CurrentAction (current) and EH_NextAction (next). Action 12 is
   a catch clause: its type string is matched against the thrown type with
   __throw_catch_compare. Action 15 is an exception
   specification: a thrown type it does not list (EH_IsTypeInSpecification) goes to
   HandleUnexpected. Actions 1 and 14, and any unknown action, call the
   terminate path (std::terminate). The other actions are skipped. */
u8 *ThrowContext::FindHandler(struct ActionCursor *src, int *flag) {
    struct ActionWalk buf;
    int state;

    buf.iterator = src->iterator;
    buf.unknown_14 = src->unknown_14;
    buf.mThrow = *this;

    state = buf.CurrentAction();

    for (;; state = EH_NextAction(&buf)) {
        switch (state) {
        case EH_ACTION_CATCH_BLOCK:
        {
            ExCatchBlock catchBlock;
            u8 *cur = buf.iterator.mAction;
            catchBlock.mCatchType = cur[1] | (cur[2] << 8) | (cur[3] << 16) | (cur[4] << 24); // bytes 1 to 4 of the action: the catch type word
            u8 *p = ReadUnsignedVarInt(cur + 5, &catchBlock.mPCOffset); // the varints follow the opcode byte and the 4-byte word
            p = ReadSignedVarInt(p, &catchBlock.mCatchInfoRef);
            if (!__throw_catch_compare((u8 *)this->mThrowType, (u8 *)catchBlock.mCatchType, flag)) {
                continue;
            }
            break;
        }

        case EH_ACTION_SPECIFICATION:
        {
            ExSpecification spec;
            u8 *cur = buf.iterator.mAction;
            u8 *p = ReadUnsignedVarInt(cur + 1, &spec.mSpecCount);
            p = ReadUnsignedVarInt(p, &spec.mPCOffset);
            p = ReadSignedVarInt(p, &spec.mCatchInfoRef);
            spec.mSpecs = p;
            if (EH_IsTypeInSpecification((void *)this->mThrowType, &spec) == 0) {
                HandleUnexpected(&src->iterator, &spec, buf.iterator.mAction);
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
        case 17: // unnamed actions 17 to 19: none of them carries a handler
        case 18: // see case 17
        case 19: // see case 17
            continue;
        }
        break;
    }

    return buf.iterator.mAction;
}
