#include "runtime/cxx_runtime.h"

extern struct EHIndexEntry gExceptionIndexTable;

extern "C" void ARM9_INIT_START(void);

int EH_GetIndexTableBounds(ActionIterator *info, int pc) {
    info->indexBegin = &gExceptionIndexTable;
    info->indexEnd = (struct EHIndexEntry *)ARM9_INIT_START;
    return 1;
}
