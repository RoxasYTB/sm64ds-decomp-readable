#include "types.h"

/* The pad-record unit's allocation tag and the menu memory test's sentinel
 * word. The pad unit (Pad_ClearFrameCounts..Light_Load) is not yet
 * one folded translation unit, and the sentinel's only writer
 * Menu_StampDataMagic sits in a text-only shard, so these eight bytes keep
 * the data-file home they had before the fold. */
char gPadHeapName[] = "pad";
int gDataMagicWord[] = {0x98765432};
