#ifndef MSL_FILE_STRUC_H
#define MSL_FILE_STRUC_H

#include "base_types.h"

typedef unsigned long __file_handle;

typedef void (*__idle_proc)(void);

typedef int (*__pos_proc)(__file_handle file, unsigned long* position, int mode, __idle_proc idle_proc);
typedef int (*__io_proc)(__file_handle file, unsigned char* buff, size_t* count, __idle_proc idle_proc);
typedef int (*__close_proc)(__file_handle file);

enum __io_modes {
    __read = 1,
    __write = 2,
    __read_write = 3,
    __append = 4
};

enum __file_kinds {
    __closed_file,
    __disk_file,
    __console_file,
    __unavailable_file
};

enum __io_states {
    __neutral,
    __writing,
    __reading,
    __rereading
};

typedef struct {
    unsigned int open_flags : 2;
    unsigned int io_direction : 3;
    unsigned int buffering : 2;
    unsigned int file_type : 3;
    unsigned int file_orient : 2;
    unsigned int binary_mode : 1;
} __file_modes;

typedef struct {
    unsigned int io_status : 3;
    unsigned int owns_buffer : 1;
    unsigned char at_eof;
    unsigned char error;
} __file_state;

struct _FILE {
    __file_handle handle;
    __file_modes mode;
    __file_state state;
    unsigned char is_dynamically_allocated;
    char char_buffer;
    char char_buffer_overflow;
    char ungetc_buffer[2];
    unsigned long position;
    unsigned char* buffer;
    unsigned long buffer_size;
    unsigned char* buffer_ptr;
    unsigned long buffer_len;
    unsigned long buffer_alignment;
    unsigned long saved_buffer_len;
    unsigned long buffer_pos;
    __pos_proc position_proc;
    __io_proc read_proc;
    __io_proc write_proc;
    __close_proc close_proc;
    __idle_proc idle_proc;
};
typedef struct _FILE FILE;

typedef char FILESizeMustBe0x4c[sizeof(FILE) == 0x4c ? 1 : -1];

#endif
