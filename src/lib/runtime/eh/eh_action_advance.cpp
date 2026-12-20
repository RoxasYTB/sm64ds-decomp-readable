#include "base_types.h"
#include "game/player/player_walk_action.h"

namespace std {
void terminate();
}
extern void EH_FindActionTable(int pc, EhActionIterator* info);
extern u8* ReadUnsignedVarInt(u8* p, int* out);
extern "C" u8* read_sleb128(u8* p, int* out);

u8 EH_NextAction(EhActionWalk* c)
{
    EhThrowContext* frame = &c->m_throw;
    u8* ip;
    u8 op;
    int m;
    u8* after_first;
    u8* after_second;
    u8* after_third;
    u8* p4;
    EhActionWalk* ctx;
    void* x;
    int buf[40];

    for (;;) {
        ip = c->iterator.m_action;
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
        if (c->iterator.m_action == 0) {
            continue;
        }
        goto tail;
    }

    switch (op & EH_ACTION_OP_MASK) {
        case EH_ACTION_DESTROY_LOCAL:
            after_first = read_sleb128(ip + 1, &buf[0]);
            c->iterator.m_action = after_first + sizeof(void*);
            break;
        case EH_ACTION_DESTROY_LOCAL_COND:
            after_first = read_sleb128(ip + 1, &buf[1]);
            after_second = read_sleb128(after_first, &buf[2]);
            c->iterator.m_action = after_second + sizeof(void*);
            break;
        case EH_ACTION_DESTROY_LOCAL_POINTER:
            after_first = read_sleb128(ip + 1, &buf[3]);
            c->iterator.m_action = after_first + sizeof(void*);
            break;
        case EH_ACTION_DESTROY_LOCAL_ARRAY:
            after_first = read_sleb128(ip + 1, &buf[4]);
            after_second = ReadUnsignedVarInt(after_first, &buf[5]);
            after_third = ReadUnsignedVarInt(after_second, &buf[6]);
            c->iterator.m_action = after_third + sizeof(void*);
            break;
        case EH_ACTION_DESTROY_BASE:
            after_first = read_sleb128(ip + 1, &buf[7]);
            after_second = read_sleb128(after_first, &buf[8]);
            c->iterator.m_action = after_second + sizeof(void*);
            break;
        case EH_ACTION_DESTROY_MEMBER:
            after_first = read_sleb128(ip + 1, &buf[9]);
            after_second = read_sleb128(after_first, &buf[10]);
            c->iterator.m_action = after_second + sizeof(void*);
            break;
        case EH_ACTION_DESTROY_MEMBER_COND:
            after_first = read_sleb128(ip + 1, &buf[11]);
            after_second = read_sleb128(after_first, &buf[12]);
            after_third = read_sleb128(after_second, &buf[13]);
            c->iterator.m_action = after_third + sizeof(void*);
            break;
        case EH_ACTION_DESTROY_MEMBER_ARRAY:
            after_first = read_sleb128(ip + 1, &buf[14]);
            after_second = read_sleb128(after_first, &buf[15]);
            after_third = ReadUnsignedVarInt(after_second, &buf[16]);
            p4 = ReadUnsignedVarInt(after_third, &buf[17]);
            c->iterator.m_action = p4 + sizeof(void*);
            break;
        case EH_ACTION_DELETE_POINTER:
            after_first = read_sleb128(ip + 1, &buf[18]);
            c->iterator.m_action = after_first + sizeof(void*);
            break;
        case EH_ACTION_DELETE_POINTER_COND:
            after_first = read_sleb128(ip + 1, &buf[19]);
            after_second = read_sleb128(after_first, &buf[20]);
            c->iterator.m_action = after_second + sizeof(void*);
            break;
        case EH_ACTION_CATCH_BLOCK:
            after_first = ReadUnsignedVarInt(ip + 5, &buf[21]);
            after_second = read_sleb128(after_first, &buf[22]);
            c->iterator.m_action = after_second;
            break;
        case EH_ACTION_ACTIVE_CATCH_BLOCK:
            after_first = read_sleb128(ip + 1, &buf[23]);
            c->iterator.m_action = after_first;
            break;
        case EH_ACTION_SPECIFICATION:
            after_first = ReadUnsignedVarInt(ip + 1, &buf[24]);
            after_second = ReadUnsignedVarInt(after_first, &buf[25]);
            after_third = read_sleb128(after_second, &buf[26]);
            c->iterator.m_action = after_third + (buf[24] * 4);
            break;
        case EH_ACTION_CATCH_BLOCK_32:
            after_first = read_sleb128(ip + 1, &buf[27]);
            after_second = read_sleb128(after_first, &buf[28]);
            buf[30] = ((after_second[0] | (after_second[1] << 8)) | (after_second[2] << 16))
                    | (after_second[3] << 24);
            after_third = read_sleb128(after_second + 4, &buf[29]);
            c->iterator.m_action = after_third + sizeof(void*);
            break;
        case 17:
            after_first = read_sleb128(ip + 1, &buf[31]);
            after_second = read_sleb128(after_first, &buf[33]);
            after_third = read_sleb128(after_second + 1, &buf[32]);
            p4 = read_sleb128(after_third, &buf[34]);
            c->iterator.m_action = p4 + sizeof(void*);
            break;
        case 18:
            after_first = read_sleb128(ip + 1, &buf[35]);
            after_second = read_sleb128(after_first + 1, &buf[36]);
            after_third = ReadUnsignedVarInt(after_second, &buf[37]);
            c->iterator.m_action = after_third + sizeof(void*);
            break;
        case 19:
            after_first = read_sleb128(ip + 1, &buf[38]);
            c->iterator.m_action = after_first;
            break;
        case 0:
        case 1:
        case EH_ACTION_TERMINATE:
        default:
            ((void (*)(int, int))std::terminate)(op & EH_ACTION_OP_MASK, m);
            break;
    }

tail:
    op = (*c->iterator.m_action) & EH_ACTION_OP_MASK;
    ctx = c;
    if (op != 1) {
        return op;
    }
    {
        int* pv = &buf[39];
        u8** curptr = &c->iterator.m_action;
        do {
            read_sleb128(ctx->iterator.m_action + 1, pv);
            *curptr = (*curptr) + buf[39];
            op = (*c->iterator.m_action) & EH_ACTION_OP_MASK;
        } while (op == 1);
    }
    return op;
}
