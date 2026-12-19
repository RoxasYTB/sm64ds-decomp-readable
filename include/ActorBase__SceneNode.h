/* fBase_c::SceneNode, as much of it as Reset() needs: the four words Reset()
 * clears.
 *
 * include/fBase_c.h has the complete nested `fBase_c::SceneNode`, which adds
 * the owner back-pointer at 0x10 that fBase_c's
 * constructor writes and Reset() deliberately leaves alone -- that fifth field
 * is what makes the real object 0x14 bytes rather than the 0x10 below. Prefer
 * that one in new code; see notes/actor-core-provenance.md.
 *
 * Field names are fBase_c::SceneNode's: nothing in the tree does anything
 * with these four words here except zero them.
 *
 * Originally emitted by tools/gen_header.py from matched-function evidence.
 */
#ifndef ACTORBASE__SCENENODE_H
#define ACTORBASE__SCENENODE_H
#include "types.h"

struct ActorBase__SceneNode {
    s32 parent;            /* 0x000 */
    s32 child;            /* 0x004 */
    s32 prev;            /* 0x008 */
    s32 next;            /* 0x00c */
};

#endif
