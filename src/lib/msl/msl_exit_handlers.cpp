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
int fflush(FILE* file_ptr);
extern void _ExitProcess(void);

extern volatile int __atexit_curr_func;
extern void (*__atexit_funcs[])(void);
extern void (*__console_exit)(void);

void __exit(int status)
{
    if (OS_TryLockMutex(&__cs[MSL_LOCK_ATEXIT_FUNCS]) == 0) {
        __cs_id[MSL_LOCK_ATEXIT_FUNCS] = OSi_ThreadInfo.current->id;
        __cs_ref[MSL_LOCK_ATEXIT_FUNCS] = 1;
    } else if (__cs_id[MSL_LOCK_ATEXIT_FUNCS] == OSi_ThreadInfo.current->id) {
        __cs_ref[MSL_LOCK_ATEXIT_FUNCS]++;
    } else {
        OS_LockMutex(&__cs[MSL_LOCK_ATEXIT_FUNCS]);
        __cs_id[MSL_LOCK_ATEXIT_FUNCS] = OSi_ThreadInfo.current->id;
        __cs_ref[MSL_LOCK_ATEXIT_FUNCS] = 1;
    }

    while (__atexit_curr_func > 0) {
        int num_items = __atexit_curr_func - 1;
        __atexit_curr_func = num_items;
        __atexit_funcs[num_items]();
    }

    __cs_ref[MSL_LOCK_ATEXIT_FUNCS]--;
    if (__cs_ref[MSL_LOCK_ATEXIT_FUNCS] == 0) {
        OS_UnlockMutex(&__cs[MSL_LOCK_ATEXIT_FUNCS]);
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
typedef void (*ExitHandler)(void);

extern int __aborting;
extern ExitHandler __stdio_exit;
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
s32 raise(s32 significand);
extern int __aborting;

void abort(void)
{
    raise(1);
    __aborting = 1;
    exit(1);
}
#pragma pop

typedef union IntOrFloat {
    double d;
    float as_float;
    struct {
        int x, y;
    } w;
} IntOrFloat;
void SoftFp_DispatchTrap(int op_code, IntOrFloat lhs, IntOrFloat rhs, unsigned int flags);

#pragma push
#pragma defer_codegen off
float SoftFp_TrapDoubleFloatResult(double a, double b, int op)
{
    IntOrFloat u1, u2, out;
    u1.d = a;
    u2.d = b;
    SoftFp_DispatchTrap((int)&out, u1, u2, op);
    return out.as_float;
}
#pragma pop

#pragma push
#pragma defer_codegen off
double SoftFp_TrapDoubleDoubleResult(double a, double b, int op)
{
    IntOrFloat u1, u2, out;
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
    IntOrFloat u1, u2, out;
    u1.as_float = a;
    u2.as_float = b;
    SoftFp_DispatchTrap((int)&out, u1, u2, op);
    return out.as_float;
}
#pragma pop

#pragma push
#pragma defer_codegen off
double SoftFp_TrapDoubleUnary(double a, int op)
{
    IntOrFloat u1, out;
    u1.d = a;
    SoftFp_DispatchTrap((int)&out, u1, u1, op);
    return out.d;
}
#pragma pop

#pragma push
#pragma defer_codegen off
float SoftFp_TrapFloatUnary(float a, int op)
{
    IntOrFloat u1, out;
    u1.as_float = a;
    SoftFp_DispatchTrap((int)&out, u1, u1, op);
    return out.as_float;
}
#pragma pop

#pragma push
#pragma defer_codegen off

extern unsigned int __ieee_status(unsigned int mask, unsigned int flags);
extern int raise(int significand);

typedef void (*DispatchFn)(int op_code, IntOrFloat lhs, IntOrFloat rhs, unsigned int flags);

typedef struct FpHandlerTable {
    unsigned int head;
    DispatchFn handler[5];
} FpHandlerTable;
extern void* SoftFp_GetHandlerTable(void);

void SoftFp_DispatchTrap(int op_code, IntOrFloat lhs, IntOrFloat rhs, unsigned int flags)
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
    fn(op_code, lhs, rhs, flags);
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
    FILE* file_ptr = &__files[0];
    int i = 1;
    do {
        if (file_ptr->mode.file_type != __closed_file) {
            if (fflush(file_ptr)) {
                result = -1;
            }
        }
        file_ptr = (i < STD_FILE_COUNT) ? &__files[i++] : 0;
    } while (file_ptr);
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
void __prep_buffer(FILE* file_ptr);

int __flush_buffer(FILE* file_ptr, size_t* bytes_flushed)
{
    size_t buffer_len = file_ptr->buffer_ptr - file_ptr->buffer;
    if (buffer_len != 0) {
        int ioresult;
        file_ptr->buffer_len = buffer_len;
        if (!file_ptr->mode.binary_mode) {
            __convert_from_newlines(file_ptr->buffer, &file_ptr->buffer_len);
        }
        ioresult = (*file_ptr->write_proc)(file_ptr->handle, file_ptr->buffer, &file_ptr->buffer_len, file_ptr->idle_proc);
        if (bytes_flushed != 0) {
            *bytes_flushed = file_ptr->buffer_len;
        }
        if (ioresult != 0) {
            return ioresult;
        }
        file_ptr->position += file_ptr->buffer_len;
    }
    __prep_buffer(file_ptr);
    return 0;
}
#pragma pop

#pragma push
#pragma defer_codegen off
void __prep_buffer(FILE* file_ptr)
{
    file_ptr->buffer_ptr = file_ptr->buffer;
    file_ptr->buffer_len = file_ptr->buffer_size;
    file_ptr->buffer_len -= file_ptr->position & file_ptr->buffer_alignment;
    file_ptr->buffer_pos = file_ptr->position;
}
#pragma pop

#pragma push
#pragma defer_codegen off
void __convert_from_newlines(unsigned char* buffer, size_t* count)
{ }
#pragma pop

#pragma push
#pragma defer_codegen off

int fflush(FILE* file_ptr)
{
    if (file_ptr == 0) {
        return __flush_all();
    }

    if (file_ptr->state.error != 0 || file_ptr->mode.file_type == __closed_file)
        return -1;

    if (file_ptr->mode.io_direction == __read)
        return 0;

    if (file_ptr->state.io_status >= __rereading)
        file_ptr->state.io_status = __reading;

    if (file_ptr->state.io_status == __reading)
        file_ptr->buffer_len = 0;

    if (file_ptr->state.io_status != __writing) {
        file_ptr->state.io_status = __neutral;
        return 0;
    }

    if (__flush_buffer(file_ptr, 0) != 0) {
        file_ptr->state.error = 1;
        file_ptr->buffer_len = 0;
        return -1;
    }
    file_ptr->state.io_status = __neutral;
    file_ptr->position = 0;
    file_ptr->buffer_len = 0;
    return 0;
}
#pragma pop

#pragma push
#pragma defer_codegen off
int wctomb(char* s, unsigned short wchar);

u32 wcstombs(char* dest, u16* source, u32 max)
{
    u32 total = 0;
    char buf_ptr[WCTOMB_BUF_SIZE];
    char* bp;
    if (dest == 0 || source == 0)
        return 0;
    bp = buf_ptr;
    for (;;) {
        u16 code = *source;
        int length;
        if (code == 0) {
            dest[total] = 0;
            break;
        }
        source++;
        length = wctomb(bp, code);
        if (total + length > max)
            break;
        strncpy(dest + total, bp, length);
        total += length;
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
int __mbtowc_noconv(unsigned short* dest, unsigned char* source, int flag)
{
    if (source == 0)
        return 0;
    if (flag == 0)
        return -1;
    if (dest != 0)
        *dest = *source;
    if (*source == 0)
        return 0;
    return 1;
}
#pragma pop

#pragma push
#pragma defer_codegen off
int memcmp(const void* src1, const void* src2, unsigned int num_items)
{
    const u8* a = (const u8*)src1;
    const u8* b = (const u8*)src2;
    while (num_items != 0) {
        u8 ca = *a++;
        u8 cb = *b++;
        if (ca != cb) {
            if (a[-1] < b[-1])
                return -1;
            return 1;
        }
        num_items--;
    }
    return 0;
}
#pragma pop

#pragma push
#pragma defer_codegen off
void* memchr(const void* source, int c, unsigned int num_items)
{
    const u8* p = (const u8*)source;
    u8 ch = (u8)c;
    if (num_items != 0) {
        do {
            if (*p++ == ch)
                return (void*)(p - 1);
        } while (--num_items != 0);
    }
    return 0;
}
#pragma pop

#pragma push
#pragma defer_codegen off

extern void __fill_mem(void* dest, int val, unsigned int num_items);
void* memset(void* dest, int val, unsigned int num_items)
{
    __fill_mem(dest, val, num_items);
    return dest;
}
#pragma pop

#pragma push
#pragma defer_codegen off
void* memcpy(void* dest, const void* source, unsigned int num_items)
{
    unsigned char* d = (unsigned char*)dest;
    const unsigned char* s = (const unsigned char*)source;
    while (num_items != 0) {
        *d++ = *s++;
        num_items--;
    }
    return dest;
}
#pragma pop

typedef struct {
    u8 justification_options;
    u8 sign_options;
    u8 precision_specified;
    u8 alternate_form;
    u8 argument_options;
    u8 conversion_char;
    char fill_char;
    char pad_byte_07;
    s32 field_width;
    s32 precision;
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
    ARG_NORMAL = 0,
    ARG_CHAR,
    ARG_SHORT,
    ARG_LONG,
    bits_k,
    ARG_SIZE_T,
    ARG_PTRDIFF,
    ARG_LONG_LONG,
    ARG_LONG_DOUBLE,
    ARG_WCHAR
};

#define EXIT_BUFFER_SIZE 512

extern unsigned char* parse_conversion(unsigned char* format_string, char** argument, print_format* format);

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
        char* argument
);
extern char* format_float(double x, char* buff_end, print_format format);
extern char* format_double_hex(double x, char* buff_end, print_format format);
extern char* format_long_long(long long num, char* buff_end, print_format format);
extern char* format_long(long num, char* buff_end, print_format format);

extern unsigned short sPrintfNullWideString[];
extern char sPrintfNullString[];

#pragma push
#pragma defer_codegen off

void __fill_mem(void* dest, int val, u32 num_items)
{
    u8* p = (u8*)dest;
    u32 c = (u32)val & FILL_BYTE_MASK;

    if (num_items >= FILL_BLOCK_BYTES) {
        u32 ARG_INTMAX;
        u32* word_ptr;

        ARG_INTMAX = (u32)(-(int)p) & FILL_WORD_ALIGN_MASK;
        if (ARG_INTMAX != 0) {
            num_items -= ARG_INTMAX;
            do {
                *p++ = (u8)c;
            } while (--ARG_INTMAX);
        }

        if (c != 0) {
            c |= (c << 24) | (c << 16) | (c << 8);
        }

        word_ptr = (u32*)p;
        ARG_INTMAX = num_items >> 5;
        if (ARG_INTMAX != 0) {
            do {
                *word_ptr++ = c;
                *word_ptr++ = c;
                *word_ptr++ = c;
                *word_ptr++ = c;
                *word_ptr++ = c;
                *word_ptr++ = c;
                *word_ptr++ = c;
                *word_ptr++ = c;
            } while (--ARG_INTMAX);
        }

        ARG_INTMAX = (num_items & (FILL_BLOCK_BYTES - 1)) >> 2;
        if (ARG_INTMAX != 0) {
            do {
                *word_ptr++ = c;
            } while (--ARG_INTMAX);
        }
        p = (u8*)word_ptr;

        num_items &= FILL_WORD_ALIGN_MASK;
    }

    if (num_items != 0) {
        do {
            *p++ = (u8)c;
        } while (--num_items);
    }
}
#pragma pop

#pragma push
#pragma defer_codegen off

int vsnprintf(char* s, size_t num_items, const char* format, char* argument)
{
    int end;
    __OutStrCtrl osc;
    osc.char_str = s;
    osc.max_char_count = num_items;
    osc.CharsWritten = 0;
    end = __pformatter(__StringWrite, &osc, (const unsigned char*)format, argument);
    if (s) {
        if (end < num_items)
            s[end] = 0;
        else if (num_items > 0)
            s[num_items - 1] = 0;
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
        char* argument
)
{
    int num_chars;
    long long long_long_num;
    const unsigned char* curr_format;
    int num_items;
    int chars_written;
    long long_num;
    long double long_double_num;
    unsigned char* buff_ptr;
    u8 fill_char = ' ';
    char blank;
    print_format format;
    char conv_buff[EXIT_BUFFER_SIZE];

    num_chars = 0;

    while (*format_str) {
        curr_format = (unsigned char*)strchr((const char*)format_str, '%');

        if (curr_format == 0) {
            num_chars += (num_items = strlen((const char*)format_str));
            if (num_items && !(*WriteProc)(write_proc_arg, (const char*)format_str, num_items))
                return -1;
            break;
        }

        num_chars += (num_items = curr_format - format_str);
        if (num_items && !(*WriteProc)(write_proc_arg, (const char*)format_str, num_items))
            return -1;

        format_str = parse_conversion((unsigned char*)curr_format, &argument, &format);

        switch (format.conversion_char) {
            case 'd':
            case 'i':
                if (format.argument_options == ARG_LONG)
                    long_num = va_arg(argument, long);
                else if (format.argument_options == ARG_LONG_LONG)
                    long_long_num = va_arg(argument, long long);
                else if (format.argument_options == bits_k)
                    long_num = (long)va_arg(argument, long long);
                else if (format.argument_options == ARG_SIZE_T)
                    long_num = va_arg(argument, long);
                else if (format.argument_options == ARG_PTRDIFF)
                    long_num = va_arg(argument, long);
                else
                    long_num = va_arg(argument, int);

                if (format.argument_options == ARG_SHORT)
                    long_num = (short)long_num;
                if (format.argument_options == ARG_CHAR)
                    long_num = (signed char)long_num;

                if (format.argument_options == ARG_LONG_LONG) {
                    if (!(buff_ptr
                          = (unsigned char*)format_long_long(long_long_num, conv_buff + EXIT_BUFFER_SIZE, format)))
                        goto invalid_conversion;
                } else {
                    if (!(buff_ptr = (unsigned char*)format_long(long_num, conv_buff + EXIT_BUFFER_SIZE, format)))
                        goto invalid_conversion;
                }
                num_items = &conv_buff[EXIT_BUFFER_SIZE - 1] - (char*)buff_ptr;
                break;

            case 'o':
            case 'u':
            case 'x':
            case 'X':
                if (format.argument_options == ARG_LONG)
                    long_num = va_arg(argument, long);
                else if (format.argument_options == ARG_LONG_LONG)
                    long_long_num = va_arg(argument, long long);
                else if (format.argument_options == bits_k)
                    long_num = (long)va_arg(argument, long long);
                else if (format.argument_options == ARG_SIZE_T)
                    long_num = va_arg(argument, long);
                else if (format.argument_options == ARG_PTRDIFF)
                    long_num = va_arg(argument, long);
                else
                    long_num = va_arg(argument, int);

                if (format.argument_options == ARG_SHORT)
                    long_num = (unsigned short)long_num;
                if (format.argument_options == ARG_CHAR)
                    long_num = (unsigned char)long_num;

                if (format.argument_options == ARG_LONG_LONG) {
                    if (!(buff_ptr
                          = (unsigned char*)format_long_long(long_long_num, conv_buff + EXIT_BUFFER_SIZE, format)))
                        goto invalid_conversion;
                } else {
                    if (!(buff_ptr = (unsigned char*)format_long(long_num, conv_buff + EXIT_BUFFER_SIZE, format)))
                        goto invalid_conversion;
                }
                num_items = &conv_buff[EXIT_BUFFER_SIZE - 1] - (char*)buff_ptr;
                break;

            case 'f':
            case 'F':
            case 'e':
            case 'E':
            case 'g':
            case 'G':
                if (format.argument_options == ARG_LONG_DOUBLE)
                    long_double_num = va_arg(argument, long double);
                else
                    long_double_num = va_arg(argument, double);
                if (!(buff_ptr = (unsigned char*)format_float(long_double_num, conv_buff + EXIT_BUFFER_SIZE, format)))
                    goto invalid_conversion;
                num_items = &conv_buff[EXIT_BUFFER_SIZE - 1] - (char*)buff_ptr;
                break;

            case 'a':
            case 'A':
                if (format.argument_options == ARG_LONG_DOUBLE)
                    long_double_num = va_arg(argument, long double);
                else
                    long_double_num = va_arg(argument, double);
                if (!(buff_ptr = (unsigned char*)format_double_hex(long_double_num, conv_buff + EXIT_BUFFER_SIZE, format)))
                    goto invalid_conversion;
                num_items = &conv_buff[EXIT_BUFFER_SIZE - 1] - (char*)buff_ptr;
                break;

            case 's':
                if (format.argument_options == ARG_WCHAR) {
                    unsigned short* ws = va_arg(argument, unsigned short*);
                    if (ws == 0)
                        ws = sPrintfNullWideString;
                    if ((int)wcstombs(conv_buff, ws, EXIT_BUFFER_SIZE) < 0)
                        goto invalid_conversion;
                    buff_ptr = (unsigned char*)conv_buff;
                } else {
                    buff_ptr = va_arg(argument, unsigned char*);
                }
                if (buff_ptr == 0)
                    buff_ptr = (unsigned char*)sPrintfNullString;
                if (format.alternate_form) {
                    num_items = *buff_ptr++;
                    if (format.precision_specified && num_items > format.precision)
                        num_items = format.precision;
                } else if (format.precision_specified) {
                    unsigned char* e;
                    num_items = format.precision;
                    if ((e = (unsigned char*)memchr(buff_ptr, 0, num_items)) != 0)
                        num_items = e - buff_ptr;
                } else {
                    num_items = strlen((const char*)buff_ptr);
                }
                break;

            case 'n': {
                void* p = va_arg(argument, void*);
                switch (format.argument_options) {
                    case ARG_NORMAL:
                        *(int*)p = num_chars;
                        break;
                    case ARG_SHORT:
                        *(short*)p = num_chars;
                        break;
                    case ARG_LONG:
                        *(long*)p = num_chars;
                        break;
                    case ARG_LONG_LONG:
                        *(long long*)p = num_chars;
                        break;
                }
                continue;
            }

            case 'c':
                conv_buff[0] = (char)va_arg(argument, int);
                buff_ptr = (unsigned char*)conv_buff;
                num_items = 1;
                break;

            case '%':
                conv_buff[0] = '%';
                buff_ptr = (unsigned char*)conv_buff;
                num_items = 1;
                break;

            case FORMAT_INVALID_CHAR:
            default:
            invalid_conversion:
                num_chars += (num_items = strlen((const char*)curr_format));
                if (num_items && !(*WriteProc)(write_proc_arg, (const char*)curr_format, num_items))
                    return -1;
                return num_chars;
        }

        chars_written = num_items;

        if (format.justification_options != left_justification) {
            fill_char = (format.justification_options == zero_fill) ? '0' : ' ';

            if ((*buff_ptr == '+' || *buff_ptr == '-' || *buff_ptr == ' ') && fill_char == '0') {
                if (!(*WriteProc)(write_proc_arg, (const char*)buff_ptr, 1))
                    return -1;
                buff_ptr++;
                num_items--;
            }

            while (chars_written < format.field_width) {
                if (!(*WriteProc)(write_proc_arg, (const char*)&fill_char, 1))
                    return -1;
                chars_written++;
            }
        }

        if (num_items && !(*WriteProc)(write_proc_arg, (const char*)buff_ptr, num_items))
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
