#include "nitro/hw/mmap_shared.h"
#include "private/debugger_block.h"

int Isd_IsDebuggerFlagSet(int mask)
{
    struct DebuggerBlock *sh = (struct DebuggerBlock *)HW_ISD_RESERVED;
    return (mask & sh->flags) != 0;
}
