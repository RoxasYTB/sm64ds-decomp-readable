#ifndef PROCESSLIST_H
#define PROCESSLIST_H

#include "game/framework/process_root.h"

typedef char
    FBaseCProcessFunctionSizeMustBe0x8[sizeof(fBase_c::process_function) == 0x8 ? 1 : -1];

struct ProcessList {
    FLiNdBaPrC *head;
    FLiNdBaPrC *tail;
    fBase_c::process_function callback;

    ProcessList(fBase_c::process_function &p) {
        head = 0;
        tail = 0;
        callback = p;
    }

    static const char *get_loop_proc_name(int);
};

#endif
