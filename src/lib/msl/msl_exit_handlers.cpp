#include "base_types.h"
#include "msl/msl_string.h"
#include "msl/msl_locks.h"
#include "msl/msl_stdlib.h"
#include "msl/msl_file.h"
#include "nitro/os/os_mutexes.h"
#include "msl/msl_varargs.h"
#include "runtime/softfp_traps.h"

#define SIGFPE 2
#define SOFTFP_HANDLER_INEXACT 4
#define STD_FILE_COUNT 3
#define WCTOMB_BUF_SIZE 4
#define FILL_BYTE_MASK 0xff
#define FILL_BLOCK_BYTES 0x20
#define FILL_WORD_ALIGN_MASK 3
#define FORMAT_INVALID_CHAR 0xFF

extern "C" {
asm u32 AtomicSwap(u32 value, void *lock) { swp r0, r0, [r1]; bx lr }
}

#pragma push
#pragma defer_codegen off
namespace CoreLib {
void __builtin_trap(void)
{
    asm { dcd 0xe7ffffff }
}
}
#pragma pop

extern "C" {
#pragma push
#pragma defer_codegen off
int fflush(FILE* file);
extern void _ExitProcess(void);

extern volatile int __atexit_curr_func;
extern void (*__atexit_funcs[])(void);
extern void (*__console_exit)(void);

void __exit(int status)
{
    if (OS_TryLockMutex(&__cs[atexit_funcs_access]) == 0) {
        __cs_id[atexit_funcs_access] = OSi_ThreadInfo.current->id;
        __cs_ref[atexit_funcs_access] = 1;
    } else if (__cs_id[atexit_funcs_access] == OSi_ThreadInfo.current->id) {
        __cs_ref[atexit_funcs_access]++;
    } else {
        OS_LockMutex(&__cs[atexit_funcs_access]);
        __cs_id[atexit_funcs_access] = OSi_ThreadInfo.current->id;
        __cs_ref[atexit_funcs_access] = 1;
    }

    while (__atexit_curr_func > 0) {
        int n = __atexit_curr_func - 1;
        __atexit_curr_func = n;
        __atexit_funcs[n]();
    }

    __cs_ref[atexit_funcs_access]--;
    if (__cs_ref[atexit_funcs_access] == 0) {
        OS_UnlockMutex(&__cs[atexit_funcs_access]);
    }
    if (__console_exit != 0) {
        __console_exit();
        __console_exit = 0;
    }
    fflush(0);
    _ExitProcess();
}
#pragma pop

#pragma push
#pragma defer_codegen off
typedef void (*exit_proc)(void);

extern int __aborting;
extern exit_proc __stdio_exit;
void __destroy_global_chain(void);

void exit(int status)
{
    if (__aborting == 0) {
        __destroy_global_chain();
        if (__stdio_exit != 0) {
            __stdio_exit();
            __stdio_exit = 0;
        }
    }
    __exit(status);
}
#pragma pop

#pragma push
#pragma defer_codegen off
int raise(int sig);
extern int __aborting;

void abort(void)
{
    raise(1);
    __aborting = 1;
    exit(1);
}
#pragma pop

typedef union Pair {
    double d;
    float f;
    struct {
        int x, y;
    } w;
} Pair;
void SoftFp_DispatchTrap(int a0, Pair p1, Pair p2, unsigned int flags);

#pragma push
#pragma defer_codegen off
float SoftFp_TrapDoubleFloatResult(double a, double b, int op)
{
    Pair u1, u2, out;
    u1.d = a;
    u2.d = b;
    SoftFp_DispatchTrap((int)&out, u1, u2, op);
    return out.f;
}
#pragma pop

#pragma push
#pragma defer_codegen off
double SoftFp_TrapDoubleDoubleResult(double a, double b, int op)
{
    Pair u1, u2, out;
    u1.d = a;
    u2.d = b;
    SoftFp_DispatchTrap((int)&out, u1, u2, op);
    return out.d;
}
#pragma pop

#pragma push
#pragma defer_codegen off
float SoftFp_TrapFloatFloatResult(float a, float b, int op)
{
    Pair u1, u2, out;
    u1.f = a;
    u2.f = b;
    SoftFp_DispatchTrap((int)&out, u1, u2, op);
    return out.f;
}
#pragma pop

#pragma push
#pragma defer_codegen off
double SoftFp_TrapDoubleUnary(double a, int op)
{
    Pair u1, out;
    u1.d = a;
    SoftFp_DispatchTrap((int)&out, u1, u1, op);
    return out.d;
}
#pragma pop

#pragma push
#pragma defer_codegen off
float SoftFp_TrapFloatUnary(float a, int op)
{
    Pair u1, out;
    u1.f = a;
    SoftFp_DispatchTrap((int)&out, u1, u1, op);
    return out.f;
}
#pragma pop

#pragma push
#pragma defer_codegen off

extern unsigned int __ieee_status(unsigned int mask, unsigned int flags);
extern int raise(int sig);

typedef void (*DispatchFn)(int a0, Pair p1, Pair p2, unsigned int flags);

typedef struct FpHandlerTable {
    unsigned int head;
    DispatchFn handler[5];
} FpHandlerTable;
extern void* SoftFp_GetHandlerTable(void);

void SoftFp_DispatchTrap(int a0, Pair p1, Pair p2, unsigned int flags)
{
    FpHandlerTable* table = (FpHandlerTable*)SoftFp_GetHandlerTable();
    DispatchFn fn;
    if ((flags & SOFTFP_ROUNDING_MASK) == 0) {
        flags |= __ieee_status(0, 0) & SOFTFP_ROUNDING_MASK;
    }
    switch (flags & SOFTFP_EXC_MASK) {
        case SOFTFP_EXC_INEXACT:
            fn = table->handler[SOFTFP_HANDLER_INEXACT];
            break;

        case SOFTFP_EXC_INVALID:
            fn = table->handler[0];
            break;

        case SOFTFP_EXC_OVERFLOW:
            fn = table->handler[2];
            break;

        case SOFTFP_EXC_UNDERFLOW:
            fn = table->handler[3];
            break;

        case SOFTFP_EXC_DIVBYZERO:
            fn = table->handler[1];
            break;

        default:
            fn = 0;
            break;
    }

    if (fn == 0) {
        raise(SIGFPE);
    }
    fn(a0, p1, p2, flags);
}
#pragma pop

#pragma push
#pragma defer_codegen off

extern int __read_console(__file_handle, unsigned char*, size_t*, __idle_proc);
extern int __write_console(__file_handle, unsigned char*, size_t*, __idle_proc);
extern int __close_console(__file_handle);
extern unsigned char stdin_buff[], stdout_buff[], stderr_buff[];

FILE __files[3] = {
    { 0,
      { 0, __read, 1, __console_file, 0, 0 },
      { 0, 0, 0, 0 },
      0,
      0,
      0,
      { 0, 0 },
      0,
      stdin_buff,
      256,
      stdin_buff,
      0,
      0,
      0,
      0,
      0,
      __read_console,
      __write_console,
      __close_console,
      0 },
    { 1,
      { 0, __write, 1, __console_file, 0, 0 },
      { 0, 0, 0, 0 },
      0,
      0,
      0,
      { 0, 0 },
      0,
      stdout_buff,
      256,
      stdout_buff,
      0,
      0,
      0,
      0,
      0,
      __read_console,
      __write_console,
      __close_console,
      0 },
    { 2,
      { 0, __write, 0, __console_file, 0, 0 },
      { 0, 0, 0, 0 },
      0,
      0,
      0,
      { 0, 0 },
      0,
      stderr_buff,
      256,
      stderr_buff,
      0,
      0,
      0,
      0,
      0,
      __read_console,
      __write_console,
      __close_console,
      0 },
};

int __flush_all(void)
{
    int result = 0;
    FILE* file = &__files[0];
    int i = 1;
    do {
        if (file->mode.file_kind != __closed_file) {
            if (fflush(file)) {
                result = -1;
            }
        }
        file = (i < STD_FILE_COUNT) ? &__files[i++] : 0;
    } while (file);
    return result;
}
#pragma pop
}

#pragma push
#pragma defer_codegen off
extern "C" {
int abs(int x)
{
    return x < 0 ? -x : x;
}
}
#pragma pop

extern "C" {
#pragma push
#pragma defer_codegen off
void __convert_from_newlines(unsigned char* buffer, size_t* count);
void __prep_buffer(FILE* file);

int __flush_buffer(FILE* file, size_t* bytes_flushed)
{
    size_t buffer_len = file->buffer_ptr - file->buffer;
    if (buffer_len != 0) {
        int ioresult;
        file->buffer_len = buffer_len;
        if (!file->mode.binary_io) {
            __convert_from_newlines(file->buffer, &file->buffer_len);
        }
        ioresult = (*file->write_proc)(file->handle, file->buffer, &file->buffer_len, file->idle_proc);
        if (bytes_flushed != 0) {
            *bytes_flushed = file->buffer_len;
        }
        if (ioresult != 0) {
            return ioresult;
        }
        file->position += file->buffer_len;
    }
    __prep_buffer(file);
    return 0;
}
#pragma pop

#pragma push
#pragma defer_codegen off
void __prep_buffer(FILE* file)
{
    file->buffer_ptr = file->buffer;
    file->buffer_len = file->buffer_size;
    file->buffer_len -= file->position & file->buffer_alignment;
    file->buffer_pos = file->position;
}
#pragma pop

#pragma push
#pragma defer_codegen off
void __convert_from_newlines(unsigned char* buffer, size_t* count)
{ }
#pragma pop

#pragma push
#pragma defer_codegen off

int fflush(FILE* file)
{
    if (file == 0) {
        return __flush_all();
    }

    if (file->state.error != 0 || file->mode.file_kind == __closed_file)
        return -1;

    if (file->mode.io_mode == __read)
        return 0;

    if (file->state.io_state >= __rereading)
        file->state.io_state = __reading;

    if (file->state.io_state == __reading)
        file->buffer_len = 0;

    if (file->state.io_state != __writing) {
        file->state.io_state = __neutral;
        return 0;
    }

    if (__flush_buffer(file, 0) != 0) {
        file->state.error = 1;
        file->buffer_len = 0;
        return -1;
    }
    file->state.io_state = __neutral;
    file->position = 0;
    file->buffer_len = 0;
    return 0;
}
#pragma pop

#pragma push
#pragma defer_codegen off
int wctomb(char* s, unsigned short wchar);

u32 wcstombs(char* dst, u16* src, u32 max)
{
    u32 total = 0;
    char buf[WCTOMB_BUF_SIZE];
    char* bp;
    if (dst == 0 || src == 0)
        return 0;
    bp = buf;
    for (;;) {
        u16 code = *src;
        int len;
        if (code == 0) {
            dst[total] = 0;
            break;
        }
        src++;
        len = wctomb(bp, code);
        if (total + len > max)
            break;
        strncpy(dst + total, bp, len);
        total += len;
        if (total > max)
            break;
    }
    return total;
}
#pragma pop

#pragma push
#pragma defer_codegen off
extern void* _current_locale[];

int wctomb(char* s, unsigned short wchar)
{
    void** p = (void**)_current_locale[2];
    return ((int (*)(char*, unsigned short))p[1])(s, wchar);
}
#pragma pop

#pragma push
#pragma defer_codegen off
int __wctomb_noconv(unsigned char* p, unsigned char v)
{
    if (p == 0)
        return 0;
    *p = v;
    return 1;
}
#pragma pop

#pragma push
#pragma defer_codegen off
int __mbtowc_noconv(unsigned short* dst, unsigned char* src, int flag)
{
    if (src == 0)
        return 0;
    if (flag == 0)
        return -1;
    if (dst != 0)
        *dst = *src;
    if (*src == 0)
        return 0;
    return 1;
}
#pragma pop

#pragma push
#pragma defer_codegen off
int memcmp(const void* src1, const void* src2, unsigned int n)
{
    const u8* a = (const u8*)src1;
    const u8* b = (const u8*)src2;
    while (n != 0) {
        u8 ca = *a++;
        u8 cb = *b++;
        if (ca != cb) {
            if (a[-1] < b[-1])
                return -1;
            return 1;
        }
        n--;
    }
    return 0;
}
#pragma pop

#pragma push
#pragma defer_codegen off
void* memchr(const void* src, int c, unsigned int n)
{
    const u8* p = (const u8*)src;
    u8 ch = (u8)c;
    if (n != 0) {
        do {
            if (*p++ == ch)
                return (void*)(p - 1);
        } while (--n != 0);
    }
    return 0;
}
#pragma pop

#pragma push
#pragma defer_codegen off

extern void __fill_mem(void* dst, int val, unsigned int n);
void* memset(void* dst, int val, unsigned int n)
{
    __fill_mem(dst, val, n);
    return dst;
}
#pragma pop

#pragma push
#pragma defer_codegen off
void* memcpy(void* dst, const void* src, unsigned int n)
{
    unsigned char* d = (unsigned char*)dst;
    const unsigned char* s = (const unsigned char*)src;
    while (n != 0) {
        *d++ = *s++;
        n--;
    }
    return dst;
}
#pragma pop

typedef struct {
    unsigned char justification_options;
    unsigned char sign_options;
    unsigned char precision_specified;
    unsigned char alternate_form;
    unsigned char argument_options;
    unsigned char conversion_char;
    char fill_char;
    char pad7;
    int field_width;
    int precision;
} print_format;

enum {
    only_minus = 0,
    sign_always = 1,
    space_holder = 2
};
enum {
    left_justification = 0,
    right_justification = 1,
    zero_fill = 2
};
enum {
    normal_argument = 0,
    char_argument,
    short_argument,
    long_argument,
    intmax_argument,
    size_t_argument,
    ptrdiff_argument,
    long_long_argument,
    long_double_argument,
    wchar_argument
};

#define MAX_BUFF 512

extern unsigned char* parse_conversion(unsigned char* format_string, char** arg, print_format* format);

typedef struct {
    char* char_str;
    size_t max_char_count;
    size_t CharsWritten;
} __OutStrCtrl;

extern int __StringWrite(void* osc, const char* Buffer, size_t NumChars);
extern int __pformatter(
        int (*WriteProc)(void*, const char*, size_t),
        void* write_proc_arg,
        const unsigned char* format_str,
        char* arg
);
extern char* format_float(double x, char* buff_end, print_format format);
extern char* format_double_hex(double x, char* buff_end, print_format format);
extern char* format_long_long(long long num, char* buff_end, print_format format);
extern char* format_long(long num, char* buff_end, print_format format);

extern unsigned short sPrintfNullWideString[];
extern char sPrintfNullString[];

#pragma push
#pragma defer_codegen off

void __fill_mem(void* dst, int val, u32 n)
{
    u8* p = (u8*)dst;
    u32 c = (u32)val & FILL_BYTE_MASK;

    if (n >= FILL_BLOCK_BYTES) {
        u32 k;
        u32* lp;

        k = (u32)(-(int)p) & FILL_WORD_ALIGN_MASK;
        if (k != 0) {
            n -= k;
            do {
                *p++ = (u8)c;
            } while (--k);
        }

        if (c != 0) {
            c |= (c << 24) | (c << 16) | (c << 8);
        }

        lp = (u32*)p;
        k = n >> 5;
        if (k != 0) {
            do {
                *lp++ = c;
                *lp++ = c;
                *lp++ = c;
                *lp++ = c;
                *lp++ = c;
                *lp++ = c;
                *lp++ = c;
                *lp++ = c;
            } while (--k);
        }

        k = (n & (FILL_BLOCK_BYTES - 1)) >> 2;
        if (k != 0) {
            do {
                *lp++ = c;
            } while (--k);
        }
        p = (u8*)lp;

        n &= FILL_WORD_ALIGN_MASK;
    }

    if (n != 0) {
        do {
            *p++ = (u8)c;
        } while (--n);
    }
}
#pragma pop

#pragma push
#pragma defer_codegen off

int vsnprintf(char* s, size_t n, const char* format, char* arg)
{
    int end;
    __OutStrCtrl osc;
    osc.char_str = s;
    osc.max_char_count = n;
    osc.CharsWritten = 0;
    end = __pformatter(__StringWrite, &osc, (const unsigned char*)format, arg);
    if (s) {
        if (end < n)
            s[end] = 0;
        else if (n > 0)
            s[n - 1] = 0;
    }
    return end;
}
#pragma pop

#pragma push
#pragma defer_codegen off

int __StringWrite(void* osc, const char* Buffer, size_t NumChars)
{
    __OutStrCtrl* oscp = (__OutStrCtrl*)osc;
    size_t chars_to_be_written = (oscp->CharsWritten + NumChars <= oscp->max_char_count)
            ? NumChars
            : oscp->max_char_count - oscp->CharsWritten;
    memcpy(oscp->char_str + oscp->CharsWritten, Buffer, chars_to_be_written);
    oscp->CharsWritten += chars_to_be_written;
    return 1;
}
#pragma pop

#pragma push
#pragma defer_codegen off

int __pformatter(
        int (*WriteProc)(void*, const char*, size_t),
        void* write_proc_arg,
        const unsigned char* format_str,
        char* arg
)
{
    int num_chars;
    long long long_long_num;
    const unsigned char* curr_format;
    int n;
    int chars_written;
    long long_num;
    long double long_double_num;
    unsigned char* buff_ptr;
    unsigned char fill_char = ' ';
    char blank;
    print_format format;
    char conv_buff[MAX_BUFF];

    num_chars = 0;

    while (*format_str) {
        curr_format = (unsigned char*)strchr((const char*)format_str, '%');

        if (curr_format == 0) {
            num_chars += (n = strlen((const char*)format_str));
            if (n && !(*WriteProc)(write_proc_arg, (const char*)format_str, n))
                return -1;
            break;
        }

        num_chars += (n = curr_format - format_str);
        if (n && !(*WriteProc)(write_proc_arg, (const char*)format_str, n))
            return -1;

        format_str = parse_conversion((unsigned char*)curr_format, &arg, &format);

        switch (format.conversion_char) {
            case 'd':
            case 'i':
                if (format.argument_options == long_argument)
                    long_num = va_arg(arg, long);
                else if (format.argument_options == long_long_argument)
                    long_long_num = va_arg(arg, long long);
                else if (format.argument_options == intmax_argument)
                    long_num = (long)va_arg(arg, long long);
                else if (format.argument_options == size_t_argument)
                    long_num = va_arg(arg, long);
                else if (format.argument_options == ptrdiff_argument)
                    long_num = va_arg(arg, long);
                else
                    long_num = va_arg(arg, int);

                if (format.argument_options == short_argument)
                    long_num = (short)long_num;
                if (format.argument_options == char_argument)
                    long_num = (signed char)long_num;

                if (format.argument_options == long_long_argument) {
                    if (!(buff_ptr
                          = (unsigned char*)format_long_long(long_long_num, conv_buff + MAX_BUFF, format)))
                        goto invalid_conversion;
                } else {
                    if (!(buff_ptr = (unsigned char*)format_long(long_num, conv_buff + MAX_BUFF, format)))
                        goto invalid_conversion;
                }
                n = &conv_buff[MAX_BUFF - 1] - (char*)buff_ptr;
                break;

            case 'o':
            case 'u':
            case 'x':
            case 'X':
                if (format.argument_options == long_argument)
                    long_num = va_arg(arg, long);
                else if (format.argument_options == long_long_argument)
                    long_long_num = va_arg(arg, long long);
                else if (format.argument_options == intmax_argument)
                    long_num = (long)va_arg(arg, long long);
                else if (format.argument_options == size_t_argument)
                    long_num = va_arg(arg, long);
                else if (format.argument_options == ptrdiff_argument)
                    long_num = va_arg(arg, long);
                else
                    long_num = va_arg(arg, int);

                if (format.argument_options == short_argument)
                    long_num = (unsigned short)long_num;
                if (format.argument_options == char_argument)
                    long_num = (unsigned char)long_num;

                if (format.argument_options == long_long_argument) {
                    if (!(buff_ptr
                          = (unsigned char*)format_long_long(long_long_num, conv_buff + MAX_BUFF, format)))
                        goto invalid_conversion;
                } else {
                    if (!(buff_ptr = (unsigned char*)format_long(long_num, conv_buff + MAX_BUFF, format)))
                        goto invalid_conversion;
                }
                n = &conv_buff[MAX_BUFF - 1] - (char*)buff_ptr;
                break;

            case 'f':
            case 'F':
            case 'e':
            case 'E':
            case 'g':
            case 'G':
                if (format.argument_options == long_double_argument)
                    long_double_num = va_arg(arg, long double);
                else
                    long_double_num = va_arg(arg, double);
                if (!(buff_ptr = (unsigned char*)format_float(long_double_num, conv_buff + MAX_BUFF, format)))
                    goto invalid_conversion;
                n = &conv_buff[MAX_BUFF - 1] - (char*)buff_ptr;
                break;

            case 'a':
            case 'A':
                if (format.argument_options == long_double_argument)
                    long_double_num = va_arg(arg, long double);
                else
                    long_double_num = va_arg(arg, double);
                if (!(buff_ptr = (unsigned char*)format_double_hex(long_double_num, conv_buff + MAX_BUFF, format)))
                    goto invalid_conversion;
                n = &conv_buff[MAX_BUFF - 1] - (char*)buff_ptr;
                break;

            case 's':
                if (format.argument_options == wchar_argument) {
                    unsigned short* ws = va_arg(arg, unsigned short*);
                    if (ws == 0)
                        ws = sPrintfNullWideString;
                    if ((int)wcstombs(conv_buff, ws, MAX_BUFF) < 0)
                        goto invalid_conversion;
                    buff_ptr = (unsigned char*)conv_buff;
                } else {
                    buff_ptr = va_arg(arg, unsigned char*);
                }
                if (buff_ptr == 0)
                    buff_ptr = (unsigned char*)sPrintfNullString;
                if (format.alternate_form) {
                    n = *buff_ptr++;
                    if (format.precision_specified && n > format.precision)
                        n = format.precision;
                } else if (format.precision_specified) {
                    unsigned char* e;
                    n = format.precision;
                    if ((e = (unsigned char*)memchr(buff_ptr, 0, n)) != 0)
                        n = e - buff_ptr;
                } else {
                    n = strlen((const char*)buff_ptr);
                }
                break;

            case 'n': {
                void* p = va_arg(arg, void*);
                switch (format.argument_options) {
                    case normal_argument:
                        *(int*)p = num_chars;
                        break;
                    case short_argument:
                        *(short*)p = num_chars;
                        break;
                    case long_argument:
                        *(long*)p = num_chars;
                        break;
                    case long_long_argument:
                        *(long long*)p = num_chars;
                        break;
                }
                continue;
            }

            case 'c':
                conv_buff[0] = (char)va_arg(arg, int);
                buff_ptr = (unsigned char*)conv_buff;
                n = 1;
                break;

            case '%':
                conv_buff[0] = '%';
                buff_ptr = (unsigned char*)conv_buff;
                n = 1;
                break;

            case FORMAT_INVALID_CHAR:
            default:
            invalid_conversion:
                num_chars += (n = strlen((const char*)curr_format));
                if (n && !(*WriteProc)(write_proc_arg, (const char*)curr_format, n))
                    return -1;
                return num_chars;
        }

        chars_written = n;

        if (format.justification_options != left_justification) {
            fill_char = (format.justification_options == zero_fill) ? '0' : ' ';

            if ((*buff_ptr == '+' || *buff_ptr == '-' || *buff_ptr == ' ') && fill_char == '0') {
                if (!(*WriteProc)(write_proc_arg, (const char*)buff_ptr, 1))
                    return -1;
                buff_ptr++;
                n--;
            }

            while (chars_written < format.field_width) {
                if (!(*WriteProc)(write_proc_arg, (const char*)&fill_char, 1))
                    return -1;
                chars_written++;
            }
        }

        if (n && !(*WriteProc)(write_proc_arg, (const char*)buff_ptr, n))
            return -1;

        if (format.justification_options == left_justification) {
            while (chars_written < format.field_width) {
                blank = ' ';
                if (!(*WriteProc)(write_proc_arg, &blank, 1))
                    return -1;
                chars_written++;
            }
        }

        num_chars += chars_written;
    }

    return num_chars;
}
#pragma pop
}
