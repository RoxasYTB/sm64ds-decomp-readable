#ifndef ARM9_ACTION_WALK_H
#define ARM9_ACTION_WALK_H

#include "types.h"
#include "MWCPlusLib.h"
#include "private/throw_context.h"
#include "private/eh_action.h"

/* The 0x18-byte cursor EH_HandleThrow keeps on its stack: the action iterator
 * EH_FindActionTable fills, and one word nothing in this image reads.
 * FindHandler and EH_FindRethrowCatchInfo copy it member by member into the front of
 * an ActionWalk. */
struct ActionCursor {
    ActionIterator iterator; /* 0x00..0x13 */
    int unknown_14;
};

/* Walk buffer shared with CurrentAction. The exception-table cursor fills
 * 0x00..0x13; the word at 0x14 remains unknown. The throw context
 * UnwindFrame reads begins at 0x18. */
struct ActionWalk {
    ActionIterator iterator; /* 0x00..0x13 */
    int unknown_14;
    ThrowContext mThrow; /* 0x18 */
#ifdef __cplusplus
    unsigned char CurrentAction();
#endif
};

typedef char
    ActionWalk_throw_state_must_start_at_0x18[(int)&((struct ActionWalk *)0)->mThrow == 0x18 ? 1
                                                                                             : -1];

#endif
