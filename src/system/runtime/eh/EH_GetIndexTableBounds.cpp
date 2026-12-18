#include "MWCPlusLib.h"

/* The exception index table: gExceptionIndexTable up to the start of .init. */
extern struct EHIndexEntry gExceptionIndexTable;
/* __sinit_d_camera.cpp, the first contribution in arm9 .init. The C lexer
   cannot spell that dotted linker name; ARM9_INIT_START is that base. */
extern "C" void ARM9_INIT_START(void);

/* EH runtime: give EH_FindActionTable the bounds of the one exception index
   table and return 1. The code address it also passes (pc) would pick a
   module's table; this image has one, so it goes unread. */
int EH_GetIndexTableBounds(ActionIterator *info, int pc) {
    info->indexBegin = &gExceptionIndexTable;
    info->indexEnd = (struct EHIndexEntry *)ARM9_INIT_START;
    return 1;
}
