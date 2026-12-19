#include "base_types.h"
#include "game/player/player_walk_action.h"

namespace std {
void terminate();
}
extern void EH_FindActionTable(int x, ActionIterator* b);
extern u8* ReadUnsignedVarInt(u8* p, int* out);
extern "C" u8* ReadSignedVarInt(u8* p, int* out);

u8 EH_NextAction(ActionWalk* c)
{
    ThrowContext* frame = &c->m_throw;
    u8* ip;
    u8 op;
    int m;
    u8* p1;
    u8* p2;
    u8* p3;
    u8* p4;
    ActionWalk* ctx;
    void* x;
    int buf[40];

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
            p1 = ReadSignedVarInt(ip + 1, &buf[0]);
            c->iterator.mAction = p1 + sizeof(void*);
            break;
        case EH_ACTION_DESTROY_LOCAL_COND:
            p1 = ReadSignedVarInt(ip + 1, &buf[1]);
            p2 = ReadSignedVarInt(p1, &buf[2]);
            c->iterator.mAction = p2 + sizeof(void*);
            break;
        case EH_ACTION_DESTROY_LOCAL_POINTER:
            p1 = ReadSignedVarInt(ip + 1, &buf[3]);
            c->iterator.mAction = p1 + sizeof(void*);
            break;
        case EH_ACTION_DESTROY_LOCAL_ARRAY:
            p1 = ReadSignedVarInt(ip + 1, &buf[4]);
            p2 = ReadUnsignedVarInt(p1, &buf[5]);
            p3 = ReadUnsignedVarInt(p2, &buf[6]);
            c->iterator.mAction = p3 + sizeof(void*);
            break;
        case EH_ACTION_DESTROY_BASE:
            p1 = ReadSignedVarInt(ip + 1, &buf[7]);
            p2 = ReadSignedVarInt(p1, &buf[8]);
            c->iterator.mAction = p2 + sizeof(void*);
            break;
        case EH_ACTION_DESTROY_MEMBER:
            p1 = ReadSignedVarInt(ip + 1, &buf[9]);
            p2 = ReadSignedVarInt(p1, &buf[10]);
            c->iterator.mAction = p2 + sizeof(void*);
            break;
        case EH_ACTION_DESTROY_MEMBER_COND:
            p1 = ReadSignedVarInt(ip + 1, &buf[11]);
            p2 = ReadSignedVarInt(p1, &buf[12]);
            p3 = ReadSignedVarInt(p2, &buf[13]);
            c->iterator.mAction = p3 + sizeof(void*);
            break;
        case EH_ACTION_DESTROY_MEMBER_ARRAY:
            p1 = ReadSignedVarInt(ip + 1, &buf[14]);
            p2 = ReadSignedVarInt(p1, &buf[15]);
            p3 = ReadUnsignedVarInt(p2, &buf[16]);
            p4 = ReadUnsignedVarInt(p3, &buf[17]);
            c->iterator.mAction = p4 + sizeof(void*);
            break;
        case EH_ACTION_DELETE_POINTER:
            p1 = ReadSignedVarInt(ip + 1, &buf[18]);
            c->iterator.mAction = p1 + sizeof(void*);
            break;
        case EH_ACTION_DELETE_POINTER_COND:
            p1 = ReadSignedVarInt(ip + 1, &buf[19]);
            p2 = ReadSignedVarInt(p1, &buf[20]);
            c->iterator.mAction = p2 + sizeof(void*);
            break;
        case EH_ACTION_CATCH_BLOCK:
            p1 = ReadUnsignedVarInt(ip + 5, &buf[21]);
            p2 = ReadSignedVarInt(p1, &buf[22]);
            c->iterator.mAction = p2;
            break;
        case EH_ACTION_ACTIVE_CATCH_BLOCK:
            p1 = ReadSignedVarInt(ip + 1, &buf[23]);
            c->iterator.mAction = p1;
            break;
        case EH_ACTION_SPECIFICATION:
            p1 = ReadUnsignedVarInt(ip + 1, &buf[24]);
            p2 = ReadUnsignedVarInt(p1, &buf[25]);
            p3 = ReadSignedVarInt(p2, &buf[26]);
            c->iterator.mAction = p3 + (buf[24] * 4);
            break;
        case EH_ACTION_CATCH_BLOCK_32:
            p1 = ReadSignedVarInt(ip + 1, &buf[27]);
            p2 = ReadSignedVarInt(p1, &buf[28]);
            buf[30] = ((p2[0] | (p2[1] << 8)) | (p2[2] << 16)) | (p2[3] << 24);
            p3 = ReadSignedVarInt(p2 + 4, &buf[29]);
            c->iterator.mAction = p3 + sizeof(void*);
            break;
        case 17:
            p1 = ReadSignedVarInt(ip + 1, &buf[31]);
            p2 = ReadSignedVarInt(p1, &buf[33]);
            p3 = ReadSignedVarInt(p2 + 1, &buf[32]);
            p4 = ReadSignedVarInt(p3, &buf[34]);
            c->iterator.mAction = p4 + sizeof(void*);
            break;
        case 18:
            p1 = ReadSignedVarInt(ip + 1, &buf[35]);
            p2 = ReadSignedVarInt(p1 + 1, &buf[36]);
            p3 = ReadUnsignedVarInt(p2, &buf[37]);
            c->iterator.mAction = p3 + sizeof(void*);
            break;
        case 19:
            p1 = ReadSignedVarInt(ip + 1, &buf[38]);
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
        int* pv = &buf[39];
        u8** curptr = &c->iterator.mAction;
        do {
            ReadSignedVarInt(ctx->iterator.mAction + 1, pv);
            *curptr = (*curptr) + buf[39];
            op = (*c->iterator.mAction) & EH_ACTION_OP_MASK;
        } while (op == 1);
    }
    return op;
}
