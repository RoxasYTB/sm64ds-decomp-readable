#include "nitro/hw/memory_map_shared.h"
#include "nitro/isd/isd_debugger_block.h"

int Isd_IsDebuggerFlagSet(int mask)
{
    struct DebuggerBlock *sh = (struct DebuggerBlock *)HW_ISD_RESERVED;
    return (mask & sh->flags) != 0;
}
