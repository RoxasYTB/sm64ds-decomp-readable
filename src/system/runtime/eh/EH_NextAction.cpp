#include "types.h"
#include "private/arm9_action_walk.h"
/* std::terminate takes no arguments. The default arm still passes the
 * opcode and the 0x80 test: that cast is a direct bl to _ZSt9terminatev,
 * and it keeps r1 live from the flag test. An ellipsis declaration links
 * to a different symbol. */
namespace std {
void terminate();
}
extern void EH_FindActionTable(int x, ActionIterator *b);
extern u8 *ReadUnsignedVarInt(u8 *p, int *out);
extern "C" u8 *ReadSignedVarInt(u8 *p, int *out);

u8 EH_NextAction(ActionWalk *c) {
    ThrowContext *frame = &c->mThrow;
    u8 *ip;
    u8 op;
    int m;
    u8 *p1;
    u8 *p2;
    u8 *p3;
    u8 *p4;
    ActionWalk *ctx;
    void *x;
    int buf[40]; // one slot per operand decoded below

    for (;;) {
        ip = c->iterator.mAction;
        if (ip != 0) {
            op = *ip;
            m = op & EH_ACTION_END;
            if (m == 0) {
                break;
            }
        }
        x = frame->UnwindFrame(c);
        EH_FindActionTable((int)x, &c->iterator);
        if (c->iterator.mActionTable == 0) {
            std::terminate();
        }
        frame->ReadFrameHeader(&c->iterator);
        if (c->iterator.mAction == 0) {
            continue;
        }
        goto tail;
    }

    switch (op & EH_ACTION_OP_MASK) {
    case EH_ACTION_DESTROY_LOCAL:
        p1 = ReadSignedVarInt(ip + 1, &buf[0]); // first operand, a signed varint
        c->iterator.mAction = p1 + sizeof(void *);
        break;
    case EH_ACTION_DESTROY_LOCAL_COND:
        p1 = ReadSignedVarInt(ip + 1, &buf[1]); // first operand, a signed varint
        p2 = ReadSignedVarInt(p1, &buf[2]); // second operand, a signed varint
        c->iterator.mAction = p2 + sizeof(void *);
        break;
    case EH_ACTION_DESTROY_LOCAL_POINTER:
        p1 = ReadSignedVarInt(ip + 1, &buf[3]); // first operand, a signed varint
        c->iterator.mAction = p1 + sizeof(void *);
        break;
    case EH_ACTION_DESTROY_LOCAL_ARRAY:
        p1 = ReadSignedVarInt(ip + 1, &buf[4]); // first operand, a signed varint
        p2 = ReadUnsignedVarInt(p1, &buf[5]); // second operand, an unsigned varint
        p3 = ReadUnsignedVarInt(p2, &buf[6]); // third operand, an unsigned varint
        c->iterator.mAction = p3 + sizeof(void *);
        break;
    case EH_ACTION_DESTROY_BASE:
        p1 = ReadSignedVarInt(ip + 1, &buf[7]); // first operand, a signed varint
        p2 = ReadSignedVarInt(p1, &buf[8]); // second operand, a signed varint
        c->iterator.mAction = p2 + sizeof(void *);
        break;
    case EH_ACTION_DESTROY_MEMBER:
        p1 = ReadSignedVarInt(ip + 1, &buf[9]); // first operand, a signed varint
        p2 = ReadSignedVarInt(p1, &buf[10]); // second operand, a signed varint
        c->iterator.mAction = p2 + sizeof(void *);
        break;
    case EH_ACTION_DESTROY_MEMBER_COND:
        p1 = ReadSignedVarInt(ip + 1, &buf[11]); // first operand, a signed varint
        p2 = ReadSignedVarInt(p1, &buf[12]); // second operand, a signed varint
        p3 = ReadSignedVarInt(p2, &buf[13]); // third operand, a signed varint
        c->iterator.mAction = p3 + sizeof(void *);
        break;
    case EH_ACTION_DESTROY_MEMBER_ARRAY:
        p1 = ReadSignedVarInt(ip + 1, &buf[14]); // first operand, a signed varint
        p2 = ReadSignedVarInt(p1, &buf[15]); // second operand, a signed varint
        p3 = ReadUnsignedVarInt(p2, &buf[16]); // third operand, an unsigned varint
        p4 = ReadUnsignedVarInt(p3, &buf[17]); // fourth operand, an unsigned varint
        c->iterator.mAction = p4 + sizeof(void *);
        break;
    case EH_ACTION_DELETE_POINTER:
        p1 = ReadSignedVarInt(ip + 1, &buf[18]); // first operand, a signed varint
        c->iterator.mAction = p1 + sizeof(void *);
        break;
    case EH_ACTION_DELETE_POINTER_COND:
        p1 = ReadSignedVarInt(ip + 1, &buf[19]); // first operand, a signed varint
        p2 = ReadSignedVarInt(p1, &buf[20]); // second operand, a signed varint
        c->iterator.mAction = p2 + sizeof(void *);
        break;
    case EH_ACTION_CATCH_BLOCK:
        p1 = ReadUnsignedVarInt(ip + 5, &buf[21]); // first operand, an unsigned varint (after four skipped bytes)
        p2 = ReadSignedVarInt(p1, &buf[22]); // second operand, a signed varint
        c->iterator.mAction = p2;
        break;
    case EH_ACTION_ACTIVE_CATCH_BLOCK:
        p1 = ReadSignedVarInt(ip + 1, &buf[23]); // first operand, a signed varint
        c->iterator.mAction = p1;
        break;
    case EH_ACTION_SPECIFICATION:
        p1 = ReadUnsignedVarInt(ip + 1, &buf[24]); // first operand, an unsigned varint
        p2 = ReadUnsignedVarInt(p1, &buf[25]); // second operand, an unsigned varint
        p3 = ReadSignedVarInt(p2, &buf[26]); // third operand, a signed varint
        c->iterator.mAction = p3 + (buf[24] * 4); // 4 bytes for each of the buf[24] entries that follow
        break;
    case EH_ACTION_CATCH_BLOCK_32:
        p1 = ReadSignedVarInt(ip + 1, &buf[27]); // first operand, a signed varint
        p2 = ReadSignedVarInt(p1, &buf[28]); // second operand, a signed varint
        buf[30] = ((p2[0] | (p2[1] << 8)) | (p2[2] << 16)) | (p2[3] << 24); // third operand: a little-endian word
        p3 = ReadSignedVarInt(p2 + 4, &buf[29]); // third operand, a signed varint
        c->iterator.mAction = p3 + sizeof(void *);
        break;
    case 17: // an action the SDK does not name: four signed varints
        p1 = ReadSignedVarInt(ip + 1, &buf[31]); // first operand, a signed varint
        p2 = ReadSignedVarInt(p1, &buf[33]); // second operand, a signed varint
        p3 = ReadSignedVarInt(p2 + 1, &buf[32]); // third operand, a signed varint (after a skipped byte)
        p4 = ReadSignedVarInt(p3, &buf[34]); // fourth operand, a signed varint
        c->iterator.mAction = p4 + sizeof(void *);
        break;
    case 18: // unnamed: three varints
        p1 = ReadSignedVarInt(ip + 1, &buf[35]); // first operand, a signed varint
        p2 = ReadSignedVarInt(p1 + 1, &buf[36]); // second operand, a signed varint (after a skipped byte)
        p3 = ReadUnsignedVarInt(p2, &buf[37]); // third operand, an unsigned varint
        c->iterator.mAction = p3 + sizeof(void *);
        break;
    case 19: // unnamed: one varint, then the next action follows at once
        p1 = ReadSignedVarInt(ip + 1, &buf[38]); // first operand, a signed varint
        c->iterator.mAction = p1;
        break;
    case 0:
    case 1:
    case EH_ACTION_TERMINATE:
    default:
        ((void (*)(int, int))std::terminate)(op & EH_ACTION_OP_MASK, m);
        break;
    }

tail:
    op = (*c->iterator.mAction) & EH_ACTION_OP_MASK;
    ctx = c;
    if (op != 1) {
        return op;
    }
    {
        int *pv = &buf[39]; // the branch operand
        u8 **curptr = &c->iterator.mAction;
        do {
            ReadSignedVarInt(ctx->iterator.mAction + 1, pv);
            *curptr = (*curptr) + buf[39]; // branch offset
            op = (*c->iterator.mAction) & EH_ACTION_OP_MASK;
        } while (op == 1);
    }
    return op;
}
