//cpp
/* Which Wiggler (MG_HANACHAN): the scene factory and the constructor for
 * the five 8-byte entries inside each of its fifteen 0x98-byte elements.
 * The scene's own methods are in src/minigames/d_s_mg_hanachan_methods.cpp.
 */

#include "dScMgHanachan_c.h"

void *dScMgHanachan_c_classInit(void);

void *dScMgHanachan_c_classInit(void) {
    return new dScMgHanachan_c;
}

/* Wiggler's empty inline constructor (dScMgHanachan_c.h), emitted here. */
