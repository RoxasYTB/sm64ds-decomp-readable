#include "base_types.h"
#include "msl/msl_file.h"

asm void sys_writec(const unsigned char *c) {
    str lr, [sp, #-4]!
    mov r1, r0
    mov r0, #3
    swi 0x123456
    ldr pc, [sp], #4
}

asm unsigned char sys_readc(void) {
    str lr, [sp, #-4]!
    mov r1, #0
    mov r0, #7
    swi 0x123456
    ldr pc, [sp], #4
}

asm void sys_exit(void) {
    mov r1, #0
    mov r0, #0x18
    swi 0x123456
    mov pc, lr
}

int __read_console(__file_handle handle, unsigned char *buffer, size_t *count,
                   __idle_proc idle_proc) {
    unsigned int i;
    unsigned int n = *count;
    i = 0;
    while (i < n) {
        unsigned char c;
        buffer[i] = sys_readc();
        c = buffer[i];
        if (c == '\r' || c == '\n') {
            *count = i + 1;
            break;
        }
        i++;
    }
    return 0;
}

int __write_console(__file_handle handle, unsigned char *buffer, size_t *count,
                    __idle_proc idle_proc) {
    size_t i;
    size_t n = *count;
    for (i = 0; i < n; i++) {
        sys_writec(buffer + i);
    }
    return 0;
}

int __close_console(__file_handle handle) {
    return 0;
}
