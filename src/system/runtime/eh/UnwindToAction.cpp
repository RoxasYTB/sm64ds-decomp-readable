/* Load-bearing: the ROM build passes -Cpp_exceptions off, and the
   .exceptix record (UnwindToAction, length 0x88c)
   exists only because this pragma turns exceptions back on. */
#pragma exceptions on
/* UnwindToAction   [mwccarm 1.2/base, 1.2/sp2, 1.2/sp2p3, 2004/b56]
 * C++ exception unwinder: interprets a function's exception-action table, running
 * the destructors of everything live in the frame, until it reaches `end`. (An
 * earlier banner called it a wireless bytecode VM and a sibling of MBi_ChildCallback;
 * the ThrowContext/CatchInfo evidence below says otherwise.) When s->mAction runs
 * out, UnwindFrame unwinds one frame, EH_FindActionTable finds that frame's table
 * (std::terminate runs when none covers the PC) and ReadFrameHeader reads the
 * frame header. LEB128 operands come via ReadSignedVarInt (signed) / ReadUnsignedVarInt
 * (unsigned); each destroy action ends in a 4-byte destructor address. Opcode bits:
 * 0x20/0x40 take the operand from c->mFrame.mGPR[] instead of the frame at c->mFP, and
 * 0x80 ends the list (s->mAction = 0); cases 0xc/0xf return when they reach `end`.
 *
 * EXTENT: the compiled object is 0x88c bytes and is byte-identical to the ROM.
 * The final 12 bytes are the severed epilogue
 * the symbol table had split off (notes/mwccarm-codegen.md 9a(3)); the symbol map
 * now merges the pair (UnwindToAction size 0x88c) and this file is the source of
 * the full extent.
 *
 * Load-bearing spellings (do not "clean up"):
 *   - case 9's `- (-v1)` beats the canonicalizer: `a + v1` and `v1 + a` both
 *     re-canonicalize to +(v1, a) and walk right-to-left, rotating three scratch
 *     registers away from the ROM; `a - (-v1)` survives to late strength reduction,
 *     which folds it to the add with +(a, v1) order intact.
 *   - each case takes its register flag as `fl = s->mAction[0] & 0x20` (0x40 in
 *     case 3), re-reading the action byte instead of using op. The compiler
 *     CSEs the load into op but keeps fl as its own value, which is computed
 *     before the operand reads as in the ROM (`and r6, r5, #0x20` ahead of the
 *     bl). With `fl = op & 0x20` the and sinks past the call: 72 words differ
 *     and the function is 0x20 bytes short. These also miss:
 *     - `(op & m) != 0` and `!!(op & m)` (0x8ec)
 *     - `? 1 : 0` and `if (fl) fl = 1` (693 or more words)
 *     - a narrower or bool fl (165 to 708 words)
 *     - fl at function scope (76 words)
 *     - an inline ActionFlag(op, m) helper, by value or by reference (72 or
 *       215 words)
 *     - `*p & m` (72 words)
 *   - case 0x10's volatile k: the ROM spills k to [sp, #0x84] across the
 *     ReadSignedVarInt for v2 and reloads it. These cost 83 words:
 *     - plain int or unsigned k
 *     - k declared first or as an initialized declaration
 *     - an inline ReadAddr(q, &k / k) helper
 */
#include "private/throw_context.h"
#include "private/eh_action.h"

namespace std {
void terminate();
}

extern "C" {

typedef void (*F2)(int, int);
typedef void (*F1)(int);

/* File-local views. The roles match CodeWarrior's exception runtime: case 0xd
 * is its ACTIVECATCHBLOCK (hand a live catch object's destructor on to a
 * rethrow at the same location, else destroy it), and SetupCatchInfo fills the
 * CatchInfo the same way that runtime's catch setup does ('*' pointer types
 * get a copied pointer). Names follow those roles. ActionIterator and
 * CatchInfo are shared (private/throw_context.h). */
extern unsigned char *ReadSignedVarInt(unsigned char *p, int *out);
}

extern void EH_FindActionTable(int a, ActionIterator *s);
extern unsigned char *ReadUnsignedVarInt(unsigned char *p, int *out);

void ThrowContext::UnwindToAction(ActionIterator *s, char *end) {
    unsigned char op;
    unsigned char *p;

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
            unsigned char *q;
            int fp;
            q = ReadSignedVarInt(p + 1, &v0);
            fp = q[0] | (q[1] << 8) | (q[2] << 16) | (q[3] << 24);
            ((F2)fp)((int)(this->mFP + v0), -1);
            s->mAction = q + sizeof(void *);
            break;
        }
        case EH_ACTION_DESTROY_LOCAL_COND: {
            int v0;
            int v1;
            int fl;
            unsigned char *q;
            unsigned char *adv;
            int fp;
            int t;
            fl = s->mAction[0] & EH_ACTION_COND_IN_REG;
            q = ReadSignedVarInt(ReadSignedVarInt(p + 1, &v0), &v1);
            fp = q[0] | (q[1] << 8) | (q[2] << 16) | (q[3] << 24);
            adv = q + sizeof(void *);
            if (fl != 0)
                t = this->mFrame.mGPR[v0] & 0xff; // the condition byte, kept in a saved register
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
            unsigned char *q;
            unsigned char *adv;
            int fp;
            int a;
            fl = s->mAction[0] & EH_ACTION_OBJ_IN_REG;
            q = ReadSignedVarInt(p + 1, &v0);
            fp = q[0] | (q[1] << 8) | (q[2] << 16) | (q[3] << 24);
            adv = q + sizeof(void *);
            if (fl != 0)
                a = this->mFrame.mGPR[v0];
            else
                a = *(int *)(this->mFP + v0);
            ((F2)fp)(a, -1);
            s->mAction = adv;
            break;
        }
        case EH_ACTION_DESTROY_LOCAL_ARRAY: {
            int v0;
            int v1;
            int v2;
            unsigned char *q;
            unsigned char *adv;
            int fp;
            int n;
            int b;
            q = ReadUnsignedVarInt(ReadUnsignedVarInt(ReadSignedVarInt(p + 1, &v0), &v1), &v2);
            fp = q[0] | (q[1] << 8) | (q[2] << 16) | (q[3] << 24);
            adv = q + sizeof(void *);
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
            unsigned char *q;
            unsigned char *adv;
            int fp;
            int a;
            fl = s->mAction[0] & EH_ACTION_OBJ_IN_REG;
            q = ReadSignedVarInt(ReadSignedVarInt(p + 1, &v0), &v1);
            fp = q[0] | (q[1] << 8) | (q[2] << 16) | (q[3] << 24);
            adv = q + sizeof(void *);
            if (fl != 0)
                a = this->mFrame.mGPR[v0];
            else
                a = *(int *)(this->mFP + v0);
            ((F2)fp)(a + v1, 0);
            s->mAction = adv;
            break;
        }
        case EH_ACTION_DESTROY_MEMBER: {
            int v0;
            int v1;
            int fl;
            unsigned char *q;
            unsigned char *adv;
            int fp;
            int a;
            fl = s->mAction[0] & EH_ACTION_OBJ_IN_REG;
            q = ReadSignedVarInt(ReadSignedVarInt(p + 1, &v0), &v1);
            fp = q[0] | (q[1] << 8) | (q[2] << 16) | (q[3] << 24);
            adv = q + sizeof(void *);
            if (fl != 0)
                a = this->mFrame.mGPR[v0];
            else
                a = *(int *)(this->mFP + v0);
            ((F2)fp)(a + v1, -1);
            s->mAction = adv;
            break;
        }
        case EH_ACTION_DESTROY_MEMBER_COND: {
            int v0;
            int v1;
            int v2;
            int fl;
            unsigned char *q;
            unsigned char *adv;
            int fp;
            int t;
            int a;
            fl = s->mAction[0] & EH_ACTION_OBJ_IN_REG;
            q = ReadSignedVarInt(
                ReadSignedVarInt(ReadSignedVarInt(p + 1, &v0), &v1), &v2);
            fp = q[0] | (q[1] << 8) | (q[2] << 16) | (q[3] << 24);
            adv = q + sizeof(void *);
            if ((op & EH_ACTION_COND_IN_REG) != 0)
                t = (short)this->mFrame.mGPR[v0];
            else
                t = *(short *)(this->mFP + v0);
            if (t != 0) {
                if (fl != 0)
                    a = this->mFrame.mGPR[v1];
                else
                    a = *(int *)(this->mFP + v1);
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
            unsigned char *q;
            unsigned char *adv;
            int fp;
            int n;
            int b;
            fl = s->mAction[0] & EH_ACTION_OBJ_IN_REG;
            q = ReadUnsignedVarInt(
                ReadUnsignedVarInt(ReadSignedVarInt(ReadSignedVarInt(p + 1, &v0), &v1), &v2), &v3);
            fp = q[0] | (q[1] << 8) | (q[2] << 16) | (q[3] << 24);
            adv = q + sizeof(void *);
            if (fl != 0)
                b = this->mFrame.mGPR[v0] - (-v1);
            else
                b = *(int *)(this->mFP + v0) - (-v1);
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
            unsigned char *q;
            unsigned char *adv;
            int fp;
            int a;
            fl = s->mAction[0] & EH_ACTION_OBJ_IN_REG;
            q = ReadSignedVarInt(p + 1, &v0);
            fp = q[0] | (q[1] << 8) | (q[2] << 16) | (q[3] << 24);
            adv = q + sizeof(void *);
            if (fl != 0)
                a = this->mFrame.mGPR[v0];
            else
                a = *(int *)(this->mFP + v0);
            ((F1)fp)(a);
            s->mAction = adv;
            break;
        }
        case EH_ACTION_DELETE_POINTER_COND: {
            int v0;
            int v1;
            int fl;
            unsigned char *q;
            unsigned char *adv;
            int fp;
            int t;
            int a;
            fl = s->mAction[0] & EH_ACTION_OBJ_IN_REG;
            q = ReadSignedVarInt(ReadSignedVarInt(p + 1, &v0), &v1);
            fp = q[0] | (q[1] << 8) | (q[2] << 16) | (q[3] << 24);
            adv = q + sizeof(void *);
            if ((op & EH_ACTION_COND_IN_REG) != 0)
                t = this->mFrame.mGPR[v0] & 0xff; // the condition byte, kept in a saved register
            else
                t = (unsigned char)this->mFP[v0];
            if (t != 0) {
                if (fl != 0)
                    a = this->mFrame.mGPR[v1];
                else
                    a = *(int *)(this->mFP + v1);
                ((F1)fp)(a);
            }
            s->mAction = adv;
            break;
        }
        case EH_ACTION_CATCH_BLOCK: {
            int v0;
            int v1;
            unsigned char *q;
            if (end == (char *)p)
                return;
            q = ReadSignedVarInt(ReadUnsignedVarInt(p + 1 + sizeof(void *), &v0), &v1);
            s->mAction = q;
            break;
        }
        case EH_ACTION_ACTIVE_CATCH_BLOCK: {
            int v0;
            unsigned char *q;
            CatchInfo *e;
            int fp;
            q = ReadSignedVarInt(p + 1, &v0);
            e = (CatchInfo *)(this->mFP + v0);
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
            unsigned char *q;
            if (end == (char *)p)
                return;
            q = ReadSignedVarInt(ReadUnsignedVarInt(ReadUnsignedVarInt(p + 1, &v0), &v1), &v2);
            s->mAction = q + v0 * 4;
            break;
        }
        case EH_ACTION_CATCH_BLOCK_32: {
            int v0;
            int v1;
            int v2;
            /* Kept (#821 r79): unsigned long k, k read after v2 from a saved byte pointer, and
               k in an int[2] are 151, 154 and 151 words off. */
            volatile int k;
            int fl;
            unsigned char *q;
            unsigned char *adv;
            int fp;
            int a;
            fl = s->mAction[0] & EH_ACTION_OBJ_IN_REG;
            q = ReadSignedVarInt(ReadSignedVarInt(p + 1, &v0), &v1);
            k = q[0] | (q[1] << 8) | (q[2] << 16) | (q[3] << 24);
            q = ReadSignedVarInt(q + sizeof(void *), &v2);
            fp = q[0] | (q[1] << 8) | (q[2] << 16) | (q[3] << 24);
            adv = q + sizeof(void *);
            if (fl != 0)
                a = this->mFrame.mGPR[v0];
            else
                a = *(int *)(this->mFP + v0);
            ((F2)fp)(a + v1, k + v2);
            s->mAction = adv;
            break;
        }
        case 0x11: { // unnamed action 0x11: two objects, each with its own in-register flag
            int v0;
            int v1;
            int v2;
            int v3;
            int fl;
            int fl2;
            unsigned char *q;
            unsigned char *adv;
            int fp;
            int a;
            int b;
            fl = s->mAction[0] & EH_ACTION_OBJ_IN_REG;
            q = ReadSignedVarInt(ReadSignedVarInt(p + 1, &v0), &v2);
            fl2 = *q++ & 0x20; // EH_ACTION_OBJ_IN_REG for the second object
            q = ReadSignedVarInt(ReadSignedVarInt(q, &v1), &v3);
            fp = q[0] | (q[1] << 8) | (q[2] << 16) | (q[3] << 24);
            adv = q + sizeof(void *);
            if (fl != 0)
                a = this->mFrame.mGPR[v0];
            else
                a = *(int *)(this->mFP + v0);
            if (fl2 != 0)
                b = this->mFrame.mGPR[v1];
            else
                b = *(int *)(this->mFP + v1);
            ((F2)fp)(a + v2, b + v3);
            s->mAction = adv;
            break;
        }
        case 0x12: { // unnamed action 0x12: a call taking an object and a displacement, with a second pair
            int v0;
            int v1;
            int v2;
            int fl2;
            int fl;
            unsigned char *q;
            unsigned char *adv;
            int fp;
            int b;
            int n;
            fl = s->mAction[0] & EH_ACTION_OBJ_IN_REG;
            q = ReadSignedVarInt(p + 1, &v0);
            fl2 = *q++ & 0x20; // EH_ACTION_OBJ_IN_REG for the second object
            q = ReadUnsignedVarInt(ReadSignedVarInt(q, &v1), &v2);
            fp = q[0] | (q[1] << 8) | (q[2] << 16) | (q[3] << 24);
            adv = q + sizeof(void *);
            {
                int a;
                if (fl != 0)
                    a = this->mFrame.mGPR[v0];
                else
                    a = *(int *)(this->mFP + v0);
                if (fl2 != 0)
                    b = this->mFrame.mGPR[v1];
                else
                    b = *(int *)(this->mFP + v1);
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
        case 0x13: { // unnamed action 0x13
            int v0;
            unsigned char *q;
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
