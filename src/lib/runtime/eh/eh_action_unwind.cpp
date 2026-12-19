#pragma exceptions on

#include "runtime/eh_throw_context.h"
#include "runtime/eh_actions.h"

namespace std {
void terminate();
}

extern "C" {
typedef void (*F2)(int, int);
typedef void (*F1)(int);

extern unsigned char* ReadSignedVarInt(unsigned char* p, int* out);
}

extern void EH_FindActionTable(int a, ActionIterator* s);
extern unsigned char* ReadUnsignedVarInt(unsigned char* p, int* out);

void ThrowContext::UnwindToAction(ActionIterator* s, char* end)
{
    unsigned char op;
    unsigned char* p;

    for (;;) {
        p = s->mAction;
        if (p == 0) {
            EH_FindActionTable((int)UnwindFrame(s), s);
            if (s->mActionTable == 0)
                std::terminate();
            ReadFrameHeader(s);
            p = s->mAction;
            if (p == 0)
                continue;
        }
        op = *p;
        switch (op & EH_ACTION_OP_MASK) {
            case 1: {
                int v0;
                ReadSignedVarInt(p + 1, &v0);
                s->mAction += v0;
                break;
            }
            case EH_ACTION_DESTROY_LOCAL: {
                int v0;
                unsigned char* q;
                int fp;
                q = ReadSignedVarInt(p + 1, &v0);
                fp = q[0] | (q[1] << 8) | (q[2] << 16) | (q[3] << 24);
                ((F2)fp)((int)(this->mFP + v0), -1);
                s->mAction = q + sizeof(void*);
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
                fl = s->mAction[0] & EH_ACTION_COND_IN_REG;
                q = ReadSignedVarInt(ReadSignedVarInt(p + 1, &v0), &v1);
                fp = q[0] | (q[1] << 8) | (q[2] << 16) | (q[3] << 24);
                adv = q + sizeof(void*);
                if (fl != 0)
                    t = this->mFrame.mGPR[v0] & 0xff;
                else
                    t = (unsigned char)this->mFP[v0];
                if (t != 0)
                    ((F2)fp)((int)(this->mFP + v1), -1);
                s->mAction = adv;
                break;
            }
            case EH_ACTION_DESTROY_LOCAL_POINTER: {
                int v0;
                int fl;
                unsigned char* q;
                unsigned char* adv;
                int fp;
                int a;
                fl = s->mAction[0] & EH_ACTION_OBJ_IN_REG;
                q = ReadSignedVarInt(p + 1, &v0);
                fp = q[0] | (q[1] << 8) | (q[2] << 16) | (q[3] << 24);
                adv = q + sizeof(void*);
                if (fl != 0)
                    a = this->mFrame.mGPR[v0];
                else
                    a = *(int*)(this->mFP + v0);
                ((F2)fp)(a, -1);
                s->mAction = adv;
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
                q = ReadUnsignedVarInt(ReadUnsignedVarInt(ReadSignedVarInt(p + 1, &v0), &v1), &v2);
                fp = q[0] | (q[1] << 8) | (q[2] << 16) | (q[3] << 24);
                adv = q + sizeof(void*);
                b = (int)(this->mFP + v0);
                n = v1;
                b += n * v2;
                if (n != 0) {
                    do {
                        b -= v2;
                        ((F2)fp)(b, -1);
                    } while (--n != 0);
                }
                s->mAction = adv;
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
                fl = s->mAction[0] & EH_ACTION_OBJ_IN_REG;
                q = ReadSignedVarInt(ReadSignedVarInt(p + 1, &v0), &v1);
                fp = q[0] | (q[1] << 8) | (q[2] << 16) | (q[3] << 24);
                adv = q + sizeof(void*);
                if (fl != 0)
                    a = this->mFrame.mGPR[v0];
                else
                    a = *(int*)(this->mFP + v0);
                ((F2)fp)(a + v1, 0);
                s->mAction = adv;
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
                fl = s->mAction[0] & EH_ACTION_OBJ_IN_REG;
                q = ReadSignedVarInt(ReadSignedVarInt(p + 1, &v0), &v1);
                fp = q[0] | (q[1] << 8) | (q[2] << 16) | (q[3] << 24);
                adv = q + sizeof(void*);
                if (fl != 0)
                    a = this->mFrame.mGPR[v0];
                else
                    a = *(int*)(this->mFP + v0);
                ((F2)fp)(a + v1, -1);
                s->mAction = adv;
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
                fl = s->mAction[0] & EH_ACTION_OBJ_IN_REG;
                q = ReadSignedVarInt(ReadSignedVarInt(ReadSignedVarInt(p + 1, &v0), &v1), &v2);
                fp = q[0] | (q[1] << 8) | (q[2] << 16) | (q[3] << 24);
                adv = q + sizeof(void*);
                if ((op & EH_ACTION_COND_IN_REG) != 0)
                    t = (short)this->mFrame.mGPR[v0];
                else
                    t = *(short*)(this->mFP + v0);
                if (t != 0) {
                    if (fl != 0)
                        a = this->mFrame.mGPR[v1];
                    else
                        a = *(int*)(this->mFP + v1);
                    ((F2)fp)(a + v2, -1);
                }
                s->mAction = adv;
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
                fl = s->mAction[0] & EH_ACTION_OBJ_IN_REG;
                q = ReadUnsignedVarInt(
                        ReadUnsignedVarInt(ReadSignedVarInt(ReadSignedVarInt(p + 1, &v0), &v1), &v2), &v3
                );
                fp = q[0] | (q[1] << 8) | (q[2] << 16) | (q[3] << 24);
                adv = q + sizeof(void*);
                if (fl != 0)
                    b = this->mFrame.mGPR[v0] - (-v1);
                else
                    b = *(int*)(this->mFP + v0) - (-v1);
                n = v2;
                b += n * v3;
                if (n != 0) {
                    do {
                        b -= v3;
                        ((F2)fp)(b, -1);
                    } while (--n != 0);
                }
                s->mAction = adv;
                break;
            }
            case EH_ACTION_DELETE_POINTER: {
                int v0;
                int fl;
                unsigned char* q;
                unsigned char* adv;
                int fp;
                int a;
                fl = s->mAction[0] & EH_ACTION_OBJ_IN_REG;
                q = ReadSignedVarInt(p + 1, &v0);
                fp = q[0] | (q[1] << 8) | (q[2] << 16) | (q[3] << 24);
                adv = q + sizeof(void*);
                if (fl != 0)
                    a = this->mFrame.mGPR[v0];
                else
                    a = *(int*)(this->mFP + v0);
                ((F1)fp)(a);
                s->mAction = adv;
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
                fl = s->mAction[0] & EH_ACTION_OBJ_IN_REG;
                q = ReadSignedVarInt(ReadSignedVarInt(p + 1, &v0), &v1);
                fp = q[0] | (q[1] << 8) | (q[2] << 16) | (q[3] << 24);
                adv = q + sizeof(void*);
                if ((op & EH_ACTION_COND_IN_REG) != 0)
                    t = this->mFrame.mGPR[v0] & 0xff;
                else
                    t = (unsigned char)this->mFP[v0];
                if (t != 0) {
                    if (fl != 0)
                        a = this->mFrame.mGPR[v1];
                    else
                        a = *(int*)(this->mFP + v1);
                    ((F1)fp)(a);
                }
                s->mAction = adv;
                break;
            }
            case EH_ACTION_CATCH_BLOCK: {
                int v0;
                int v1;
                unsigned char* q;
                if (end == (char*)p)
                    return;
                q = ReadSignedVarInt(ReadUnsignedVarInt(p + 1 + sizeof(void*), &v0), &v1);
                s->mAction = q;
                break;
            }
            case EH_ACTION_ACTIVE_CATCH_BLOCK: {
                int v0;
                unsigned char* q;
                CatchInfo* e;
                int fp;
                q = ReadSignedVarInt(p + 1, &v0);
                e = (CatchInfo*)(this->mFP + v0);
                fp = e->mDtor;
                if (fp != 0) {
                    if (this->mLocation == e->mLocation)
                        this->mDtor = fp;
                    else
                        ((F2)fp)(e->mLocation, -1);
                }
                s->mAction = q;
                break;
            }
            case EH_ACTION_SPECIFICATION: {
                int v0;
                int v1;
                int v2;
                unsigned char* q;
                if (end == (char*)p)
                    return;
                q = ReadSignedVarInt(ReadUnsignedVarInt(ReadUnsignedVarInt(p + 1, &v0), &v1), &v2);
                s->mAction = q + v0 * 4;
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
                fl = s->mAction[0] & EH_ACTION_OBJ_IN_REG;
                q = ReadSignedVarInt(ReadSignedVarInt(p + 1, &v0), &v1);
                k = q[0] | (q[1] << 8) | (q[2] << 16) | (q[3] << 24);
                q = ReadSignedVarInt(q + sizeof(void*), &v2);
                fp = q[0] | (q[1] << 8) | (q[2] << 16) | (q[3] << 24);
                adv = q + sizeof(void*);
                if (fl != 0)
                    a = this->mFrame.mGPR[v0];
                else
                    a = *(int*)(this->mFP + v0);
                ((F2)fp)(a + v1, k + v2);
                s->mAction = adv;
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
                fl = s->mAction[0] & EH_ACTION_OBJ_IN_REG;
                q = ReadSignedVarInt(ReadSignedVarInt(p + 1, &v0), &v2);
                fl2 = *q++ & 0x20;
                q = ReadSignedVarInt(ReadSignedVarInt(q, &v1), &v3);
                fp = q[0] | (q[1] << 8) | (q[2] << 16) | (q[3] << 24);
                adv = q + sizeof(void*);
                if (fl != 0)
                    a = this->mFrame.mGPR[v0];
                else
                    a = *(int*)(this->mFP + v0);
                if (fl2 != 0)
                    b = this->mFrame.mGPR[v1];
                else
                    b = *(int*)(this->mFP + v1);
                ((F2)fp)(a + v2, b + v3);
                s->mAction = adv;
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
                fl = s->mAction[0] & EH_ACTION_OBJ_IN_REG;
                q = ReadSignedVarInt(p + 1, &v0);
                fl2 = *q++ & 0x20;
                q = ReadUnsignedVarInt(ReadSignedVarInt(q, &v1), &v2);
                fp = q[0] | (q[1] << 8) | (q[2] << 16) | (q[3] << 24);
                adv = q + sizeof(void*);
                {
                    int a;
                    if (fl != 0)
                        a = this->mFrame.mGPR[v0];
                    else
                        a = *(int*)(this->mFP + v0);
                    if (fl2 != 0)
                        b = this->mFrame.mGPR[v1];
                    else
                        b = *(int*)(this->mFP + v1);
                    a += b;
                    n = (u32)b / (u32)v2;
                    if (n != 0) {
                        do {
                            a -= v2;
                            ((F2)fp)(a, -1);
                        } while (--n != 0);
                    }
                }
                s->mAction = adv;
                break;
            }
            case 0x13: {
                int v0;
                unsigned char* q;
                q = ReadSignedVarInt(p + 1, &v0);
                s->mAction = q;
                break;
            }
            default:
                std::terminate();
                break;
        }
        if ((op & EH_ACTION_END) != 0)
            s->mAction = 0;
    }
}
