#include "runtime/cxx_runtime.h"

extern struct EhIndexEntry gExceptionIndexTable;

extern "C" void ARM9_INIT_START(void);

int EH_GetIndexTableBounds(EhActionIterator* info, int pc)
{
    info->indexBegin = &gExceptionIndexTable;
    info->indexEnd = (struct EhIndexEntry*)ARM9_INIT_START;
    return 1;
}
