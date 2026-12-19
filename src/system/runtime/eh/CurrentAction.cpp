#include "private/arm9_action_walk.h"

/* EH runtime: the current action's opcode, the low 5 bits of the byte at
   the iterator's action pointer, or 0 when there is none. The handler
   search and the rethrow switch on it. */
unsigned char ActionWalk::CurrentAction() {
    unsigned char *p = iterator.mAction;
    int r;
    if (p)
        r = p[0] & EH_ACTION_OP_MASK;
    else
        r = 0;
    return (unsigned char)r;
}
