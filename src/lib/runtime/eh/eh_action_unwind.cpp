#pragma exceptions on

#include "runtime/eh_throw_context.h"
#include "runtime/eh_actions.h"

namespace std {
void terminate();
}

extern "C" {
typedef void (*F2)(int, int);
typedef void (*F1)(int);

extern unsigned char* read_sleb128(unsigned char* p, int* out);
}

extern void EH_FindActionTable(int pc, EhActionIterator* info);
extern unsigned char* ReadUnsignedVarInt(unsigned char* p, int* out);

void EhThrowContext::UnwindToAction(EhActionIterator* s, char* end)
{
    unsigned char op;
    unsigned char* p;

    for (;;) {
        p = s->m_action;
        if (p == 0) {
            EH_FindActionTable((int)UnwindFrame(s), s);
            if (s->mActionTable == 0)
                std::terminate();
            ReadFrameHeader(s);
            p = s->m_action;
            if (p == 0)
                continue;
        }
        op = *p;
        switch (op & EH_ACTION_OP_MASK) {
            case 1: {
                int v0;
                read_sleb128(p + 1, &v0);
                s->m_action += v0;
                break;
            }
            case EH_ACTION_DESTROY_LOCAL: {
                int v0;
                unsigned char* q;
                int fp;
                q = read_sleb128(p + 1, &v0);
                fp = q[0] | (q[1] << 8) | (q[2] << 16) | (q[3] << 24);
                ((F2)fp)((int)(this->m_fp + v0), -1);
                s->m_action = q + sizeof(void*);
                break;
            }
            case EH_ACTION_DESTROY_LOCAL_COND: {
                int v0;
                int v1;
                int fl;
                unsigned char* q;
                unsigned char* adv;
                int fp;
                int t;
                fl = s->m_action[0] & EH_ACTION_COND_IN_REG;
                q = read_sleb128(read_sleb128(p + 1, &v0), &v1);
                fp = q[0] | (q[1] << 8) | (q[2] << 16) | (q[3] << 24);
                adv = q + sizeof(void*);
                if (fl != 0)
                    t = this->m_frame.m_gpr[v0] & 0xff;
                else
                    t = (unsigned char)this->m_fp[v0];
                if (t != 0)
                    ((F2)fp)((int)(this->m_fp + v1), -1);
                s->m_action = adv;
                break;
            }
            case EH_ACTION_DESTROY_LOCAL_POINTER: {
                int v0;
                int fl;
                unsigned char* q;
                unsigned char* adv;
                int fp;
                int a;
                fl = s->m_action[0] & EH_ACTION_OBJ_IN_REG;
                q = read_sleb128(p + 1, &v0);
                fp = q[0] | (q[1] << 8) | (q[2] << 16) | (q[3] << 24);
                adv = q + sizeof(void*);
                if (fl != 0)
                    a = this->m_frame.m_gpr[v0];
                else
                    a = *(int*)(this->m_fp + v0);
                ((F2)fp)(a, -1);
                s->m_action = adv;
                break;
            }
            case EH_ACTION_DESTROY_LOCAL_ARRAY: {
                int v0;
                int v1;
                int v2;
                unsigned char* q;
                unsigned char* adv;
                int fp;
                int n;
                int b;
                q = ReadUnsignedVarInt(ReadUnsignedVarInt(read_sleb128(p + 1, &v0), &v1), &v2);
                fp = q[0] | (q[1] << 8) | (q[2] << 16) | (q[3] << 24);
                adv = q + sizeof(void*);
                b = (int)(this->m_fp + v0);
                n = v1;
                b += n * v2;
                if (n != 0) {
                    do {
                        b -= v2;
                        ((F2)fp)(b, -1);
                    } while (--n != 0);
                }
                s->m_action = adv;
                break;
            }
            case EH_ACTION_DESTROY_BASE: {
                int v0;
                int v1;
                int fl;
                unsigned char* q;
                unsigned char* adv;
                int fp;
                int a;
                fl = s->m_action[0] & EH_ACTION_OBJ_IN_REG;
                q = read_sleb128(read_sleb128(p + 1, &v0), &v1);
                fp = q[0] | (q[1] << 8) | (q[2] << 16) | (q[3] << 24);
                adv = q + sizeof(void*);
                if (fl != 0)
                    a = this->m_frame.m_gpr[v0];
                else
                    a = *(int*)(this->m_fp + v0);
                ((F2)fp)(a + v1, 0);
                s->m_action = adv;
                break;
            }
            case EH_ACTION_DESTROY_MEMBER: {
                int v0;
                int v1;
                int fl;
                unsigned char* q;
                unsigned char* adv;
                int fp;
                int a;
                fl = s->m_action[0] & EH_ACTION_OBJ_IN_REG;
                q = read_sleb128(read_sleb128(p + 1, &v0), &v1);
                fp = q[0] | (q[1] << 8) | (q[2] << 16) | (q[3] << 24);
                adv = q + sizeof(void*);
                if (fl != 0)
                    a = this->m_frame.m_gpr[v0];
                else
                    a = *(int*)(this->m_fp + v0);
                ((F2)fp)(a + v1, -1);
                s->m_action = adv;
                break;
            }
            case EH_ACTION_DESTROY_MEMBER_COND: {
                int v0;
                int v1;
                int v2;
                int fl;
                unsigned char* q;
                unsigned char* adv;
                int fp;
                int t;
                int a;
                fl = s->m_action[0] & EH_ACTION_OBJ_IN_REG;
                q = read_sleb128(read_sleb128(read_sleb128(p + 1, &v0), &v1), &v2);
                fp = q[0] | (q[1] << 8) | (q[2] << 16) | (q[3] << 24);
                adv = q + sizeof(void*);
                if ((op & EH_ACTION_COND_IN_REG) != 0)
                    t = (short)this->m_frame.m_gpr[v0];
                else
                    t = *(short*)(this->m_fp + v0);
                if (t != 0) {
                    if (fl != 0)
                        a = this->m_frame.m_gpr[v1];
                    else
                        a = *(int*)(this->m_fp + v1);
                    ((F2)fp)(a + v2, -1);
                }
                s->m_action = adv;
                break;
            }
            case EH_ACTION_DESTROY_MEMBER_ARRAY: {
                int v0;
                int v1;
                int v2;
                int v3;
                int fl;
                unsigned char* q;
                unsigned char* adv;
                int fp;
                int n;
                int b;
                fl = s->m_action[0] & EH_ACTION_OBJ_IN_REG;
                q = ReadUnsignedVarInt(
                        ReadUnsignedVarInt(read_sleb128(read_sleb128(p + 1, &v0), &v1), &v2), &v3
                );
                fp = q[0] | (q[1] << 8) | (q[2] << 16) | (q[3] << 24);
                adv = q + sizeof(void*);
                if (fl != 0)
                    b = this->m_frame.m_gpr[v0] - (-v1);
                else
                    b = *(int*)(this->m_fp + v0) - (-v1);
                n = v2;
                b += n * v3;
                if (n != 0) {
                    do {
                        b -= v3;
                        ((F2)fp)(b, -1);
                    } while (--n != 0);
                }
                s->m_action = adv;
                break;
            }
            case EH_ACTION_DELETE_POINTER: {
                int v0;
                int fl;
                unsigned char* q;
                unsigned char* adv;
                int fp;
                int a;
                fl = s->m_action[0] & EH_ACTION_OBJ_IN_REG;
                q = read_sleb128(p + 1, &v0);
                fp = q[0] | (q[1] << 8) | (q[2] << 16) | (q[3] << 24);
                adv = q + sizeof(void*);
                if (fl != 0)
                    a = this->m_frame.m_gpr[v0];
                else
                    a = *(int*)(this->m_fp + v0);
                ((F1)fp)(a);
                s->m_action = adv;
                break;
            }
            case EH_ACTION_DELETE_POINTER_COND: {
                int v0;
                int v1;
                int fl;
                unsigned char* q;
                unsigned char* adv;
                int fp;
                int t;
                int a;
                fl = s->m_action[0] & EH_ACTION_OBJ_IN_REG;
                q = read_sleb128(read_sleb128(p + 1, &v0), &v1);
                fp = q[0] | (q[1] << 8) | (q[2] << 16) | (q[3] << 24);
                adv = q + sizeof(void*);
                if ((op & EH_ACTION_COND_IN_REG) != 0)
                    t = this->m_frame.m_gpr[v0] & 0xff;
                else
                    t = (unsigned char)this->m_fp[v0];
                if (t != 0) {
                    if (fl != 0)
                        a = this->m_frame.m_gpr[v1];
                    else
                        a = *(int*)(this->m_fp + v1);
                    ((F1)fp)(a);
                }
                s->m_action = adv;
                break;
            }
            case EH_ACTION_CATCH_BLOCK: {
                int v0;
                int v1;
                unsigned char* q;
                if (end == (char*)p)
                    return;
                q = read_sleb128(ReadUnsignedVarInt(p + 1 + sizeof(void*), &v0), &v1);
                s->m_action = q;
                break;
            }
            case EH_ACTION_ACTIVE_CATCH_BLOCK: {
                int v0;
                unsigned char* q;
                EhCatchInfo* e;
                int fp;
                q = read_sleb128(p + 1, &v0);
                e = (EhCatchInfo*)(this->m_fp + v0);
                fp = e->m_dtor;
                if (fp != 0) {
                    if (this->m_location == e->m_location)
                        this->m_dtor = fp;
                    else
                        ((F2)fp)(e->m_location, -1);
                }
                s->m_action = q;
                break;
            }
            case EH_ACTION_SPECIFICATION: {
                int v0;
                int v1;
                int v2;
                unsigned char* q;
                if (end == (char*)p)
                    return;
                q = read_sleb128(ReadUnsignedVarInt(ReadUnsignedVarInt(p + 1, &v0), &v1), &v2);
                s->m_action = q + v0 * 4;
                break;
            }
            case EH_ACTION_CATCH_BLOCK_32: {
                int v0;
                int v1;
                int v2;

                volatile int k;
                int fl;
                unsigned char* q;
                unsigned char* adv;
                int fp;
                int a;
                fl = s->m_action[0] & EH_ACTION_OBJ_IN_REG;
                q = read_sleb128(read_sleb128(p + 1, &v0), &v1);
                k = q[0] | (q[1] << 8) | (q[2] << 16) | (q[3] << 24);
                q = read_sleb128(q + sizeof(void*), &v2);
                fp = q[0] | (q[1] << 8) | (q[2] << 16) | (q[3] << 24);
                adv = q + sizeof(void*);
                if (fl != 0)
                    a = this->m_frame.m_gpr[v0];
                else
                    a = *(int*)(this->m_fp + v0);
                ((F2)fp)(a + v1, k + v2);
                s->m_action = adv;
                break;
            }
            case 0x11: {
                int v0;
                int v1;
                int v2;
                int v3;
                int fl;
                int fl2;
                unsigned char* q;
                unsigned char* adv;
                int fp;
                int a;
                int b;
                fl = s->m_action[0] & EH_ACTION_OBJ_IN_REG;
                q = read_sleb128(read_sleb128(p + 1, &v0), &v2);
                fl2 = *q++ & 0x20;
                q = read_sleb128(read_sleb128(q, &v1), &v3);
                fp = q[0] | (q[1] << 8) | (q[2] << 16) | (q[3] << 24);
                adv = q + sizeof(void*);
                if (fl != 0)
                    a = this->m_frame.m_gpr[v0];
                else
                    a = *(int*)(this->m_fp + v0);
                if (fl2 != 0)
                    b = this->m_frame.m_gpr[v1];
                else
                    b = *(int*)(this->m_fp + v1);
                ((F2)fp)(a + v2, b + v3);
                s->m_action = adv;
                break;
            }
            case 0x12: {
                int v0;
                int v1;
                int v2;
                int fl2;
                int fl;
                unsigned char* q;
                unsigned char* adv;
                int fp;
                int b;
                int n;
                fl = s->m_action[0] & EH_ACTION_OBJ_IN_REG;
                q = read_sleb128(p + 1, &v0);
                fl2 = *q++ & 0x20;
                q = ReadUnsignedVarInt(read_sleb128(q, &v1), &v2);
                fp = q[0] | (q[1] << 8) | (q[2] << 16) | (q[3] << 24);
                adv = q + sizeof(void*);
                {
                    int a;
                    if (fl != 0)
                        a = this->m_frame.m_gpr[v0];
                    else
                        a = *(int*)(this->m_fp + v0);
                    if (fl2 != 0)
                        b = this->m_frame.m_gpr[v1];
                    else
                        b = *(int*)(this->m_fp + v1);
                    a += b;
                    n = (u32)b / (u32)v2;
                    if (n != 0) {
                        do {
                            a -= v2;
                            ((F2)fp)(a, -1);
                        } while (--n != 0);
                    }
                }
                s->m_action = adv;
                break;
            }
            case 0x13: {
                int v0;
                unsigned char* q;
                q = read_sleb128(p + 1, &v0);
                s->m_action = q;
                break;
            }
            default:
                std::terminate();
                break;
        }
        if ((op & EH_ACTION_END) != 0)
            s->m_action = 0;
    }
}
