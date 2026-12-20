#include "base_types.h"
#include "msl/msl_string.h"
#include "msl/msl_stdlib.h"
#include "nitro/os/os_mutexes.h"
#include "msl/msl_locks.h"

#define STR_WORD_BYTES        4
#define RAISE_MAX_SIGNAL      7
#define RAND_MULTIPLIER       0x41c64e6d
#define RAND_INCREMENT        0x3039
#define RAND_RESULT_MASK      0x7fff

#define STR_ALIGN_MASK    3
#define STR_ZERO_BYTE_ADD 0xfefefeff
#define STR_HIGH_BITS     0x80808080

unsigned int random_next = 1;
extern void exit(int status);
typedef void (*sig_func)(int);
extern sig_func s_signal_handlers[];

unsigned int strlen(const char* s)
{
    int n = -1;
    unsigned char c;
    do {
        c = *s++;
        n = n + 1;
    } while (c != 0);
    return n;
}

char* strcpy(char* dst, const char* src)
{
    u8* s = (u8*)src;
    u8* d = (u8*)dst;
    u8* d2 = (u8*)dst;
    u32 a;
    if (((u32)dst & STR_ALIGN_MASK) == ((u32)src & STR_ALIGN_MASK)) {
        a = ((u32)src & STR_ALIGN_MASK) & 0xFFFFFFFFFFFFFFFFull;
        if (a != 0) {
            *d = *s;
            if (*d == 0)
                return dst;
            a = STR_ALIGN_MASK - a;
            if (a != 0) {
                do {
                    *++d2 = *++s;
                    if (*d2 == 0)
                        return dst;
                } while (--a);
            }
            d2++;
            s++;
        }
        {
            u32 w = *(u32*)s;
            if (((w + STR_ZERO_BYTE_ADD) & STR_HIGH_BITS) == 0) {
                d2 -= STR_WORD_BYTES;
                do {
                    d2 += STR_WORD_BYTES;
                    *(u32*)d2 = w;
                    s += STR_WORD_BYTES;
                    w = *(u32*)s;
                } while (((w + STR_ZERO_BYTE_ADD) & STR_HIGH_BITS) == 0);
                d2 += STR_WORD_BYTES;
            }
        }
    }
    *d2 = *s;
    if (*d2 == 0)
        return dst;
    do {
        *++d2 = *++s;
    } while (*d2 != 0);
    return dst;
}

char* strncpy(char* dst, const char* src, unsigned int n)
{
    char* d = dst;
    const unsigned char* s = (const unsigned char*)src;
    if (n == 0)
        return dst;
    do {
        unsigned char c = *s++;
        char* p = d;
        *d++ = c;
        if (*(unsigned char*)p == 0) {
            while (--n)
                *d++ = 0;
            return dst;
        }
    } while (--n);
    return dst;
}

int strcmp(const char* a, const char* b)
{
    unsigned int chunk_b, chunk_a, zero_bytes;
    unsigned int count;
    unsigned int align_a, align_b;
    int difference;
    unsigned char c3, ch_b, ch_a;

    ch_a = *a;
    ch_b = *b;
    difference = ch_a - ch_b;
    if (difference != 0)
        return difference;

    align_a = (unsigned int)a & STR_ALIGN_MASK;
    align_b = (unsigned int)b & STR_ALIGN_MASK;
    if (align_b == align_a) {
        if (align_a != 0) {
            if (ch_a == 0)
                return 0;
            for (count = STR_ALIGN_MASK - align_a; count != 0; count--) {
                c3 = *(++a);
                ch_b = *(++b);
                difference = c3 - ch_b;
                if (difference != 0)
                    return difference;
                if (c3 == 0)
                    return 0;
            }
            ++a;
            ++b;
        }

        chunk_a = *(unsigned int*)a;
        zero_bytes = (chunk_a + STR_ZERO_BYTE_ADD) & STR_HIGH_BITS;
        chunk_b = *(unsigned int*)b;
        if (zero_bytes != 0)
            goto reload_scalar;
        while (chunk_a == chunk_b) {
            chunk_a = *(unsigned int*)(a += STR_WORD_BYTES);
            chunk_b = *(unsigned int*)(b += STR_WORD_BYTES);
            zero_bytes = (chunk_a + STR_ZERO_BYTE_ADD) & STR_HIGH_BITS;
            if (zero_bytes != 0)
                goto reload_scalar;
        }
        return (chunk_a > chunk_b) ? 1 : -1;

    reload_scalar:
        ch_a = *a;
        ch_b = *b;
        difference = ch_a - ch_b;
        if (difference != 0)
            return difference;
    }
    if (ch_a == 0)
        return 0;
    for (;;) {
        c3 = *(++a);
        ch_b = *(++b);
        difference = c3 - ch_b;
        if (difference != 0)
            return difference;
        if (c3 == 0)
            return 0;
    }
}

char* strchr(const char* s, int ch_in)
{
    unsigned char ch = ch_in;
    unsigned char c = *s;
    const char* p = s + 1;
    if (c != 0) {
        do {
            if (c == ch)
                return (char*)(p - 1);
            c = *p++;
        } while (c != 0);
    }
    if (ch != 0)
        return 0;
    return (char*)(p - 1);
}

int raise(int significand)
{
    sig_func signal_func;
    if (significand < 1 || significand > RAISE_MAX_SIGNAL)
        return -1;
    if (OS_TryLockMutex(&__cs[MSL_LOCK_SIGNAL_FUNCS]) == 0) {
        __cs_id[MSL_LOCK_SIGNAL_FUNCS] = OSi_ThreadInfo.current->id;
        __cs_ref[MSL_LOCK_SIGNAL_FUNCS] = 1;
    } else if (__cs_id[MSL_LOCK_SIGNAL_FUNCS] == OSi_ThreadInfo.current->id) {
        __cs_ref[MSL_LOCK_SIGNAL_FUNCS] += 1;
    } else {
        OS_LockMutex(&__cs[MSL_LOCK_SIGNAL_FUNCS]);
        __cs_id[MSL_LOCK_SIGNAL_FUNCS] = OSi_ThreadInfo.current->id;
        __cs_ref[MSL_LOCK_SIGNAL_FUNCS] = 1;
    }
    signal_func = s_signal_handlers[significand - 1];
    if ((unsigned int)signal_func != 1)
        s_signal_handlers[significand - 1] = 0;
    __cs_ref[MSL_LOCK_SIGNAL_FUNCS] -= 1;
    if (__cs_ref[MSL_LOCK_SIGNAL_FUNCS] == 0)
        OS_UnlockMutex(&__cs[MSL_LOCK_SIGNAL_FUNCS]);
    if ((u32)signal_func == 1 || (signal_func == 0 && significand == 1))
        return 0;
    if (signal_func == 0)
        exit(0);
    signal_func(significand);
    return 0;
}

int rand(void)
{
    unsigned int s = random_next * RAND_MULTIPLIER + RAND_INCREMENT;
    random_next = s;
    return (s >> 16) & RAND_RESULT_MASK;
}
