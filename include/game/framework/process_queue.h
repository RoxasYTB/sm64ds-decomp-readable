#ifndef PROCESSLIST_H
#define PROCESSLIST_H

#include "game/framework/process_root.h"

typedef char
    fBase_c_ProcessFunction_size_must_be_0x8[sizeof(fBase_c::ProcessFunction) == 0x8 ? 1 : -1];

struct ProcessList {
    fLiNdBaPr_c *head;
    fLiNdBaPr_c *tail;
    fBase_c::ProcessFunction callback;

    ProcessList(fBase_c::ProcessFunction &p) {
        head = 0;
        tail = 0;
        callback = p;
    }

    static const char *GetLoopProcName(int);
};

#endif
