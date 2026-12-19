#ifndef CAPICONMGR_H
#define CAPICONMGR_H

#include "CapIcon.h"

/* Number of per-character cap-icon lists (heads, request and dispatch flags). */
#define CAPICON_NUM_CHARACTERS 3

/* gCapIconRequestFlags[character]. Bits 0-1 are the list's request state. */
#define CAPREQ_STATE_MASK       0x03
#define CAPREQ_STATE_UNSET      0x00 /* picked at the first dispatch pass */
#define CAPREQ_STATE_ACTIVE     0x01 /* the list takes part in dispatch */
#define CAPREQ_STATE_SUPPRESSED 0x02 /* the list is no longer processed */
#define CAPREQ_FORCE_DISPATCH   0x08 /* Link of a kind-3 icon: dispatch the list once more */
#define CAPREQ_UNLOCKED         0x10 /* the character is unlocked (set by the list reset) */
#define CAPREQ_KIND2_SEEN       0x20 /* a node of kind 2 or more was seen in the list */
#define CAPREQ_STAR_PICKED      0x40 /* the character was picked on the star select */
#define CAPREQ_PICKED_COLLECTED 0x80 /* with CAPREQ_STAR_PICKED: the local player collected a cap */
#define CAPREQ_UNLOCKED_OR_KIND2 (CAPREQ_UNLOCKED | CAPREQ_KIND2_SEEN)
#define CAPREQ_PICKED_BOTH      (CAPREQ_STAR_PICKED | CAPREQ_PICKED_COLLECTED)

/* gCapIconDispatchFlags[character]. */
#define CAPDISP_COMMITTED   0x01 /* CapIconMgr_Commit ran for the list */
#define CAPDISP_NOCAP_DONE  0x02 /* the no-cap reset pass committed the list */
#define CAPDISP_DONE_MASK   (CAPDISP_COMMITTED | CAPDISP_NOCAP_DONE)
#define CAPDISP_COMMIT_SEEN 0x80 /* a first commit ran: later ones may flash the icon */

// Reconstructed names for the shared cap-icon manager/list state.
extern "C" {
extern u8 gCapIconFlashTimer;
extern u8 gCapIconDispatchLocked;
// Observed character indices are 0..2. Three entries plus natural alignment
// and an original four-entry declaration cannot be distinguished in the ROM.
extern u8 gCapIconRequestFlags[3];
extern u8 gCapIconDispatchFlags[3];
// Unlink also reads index 3 after setting mCharacter to its sentinel value.
extern u8 gCapIconCounts[4];
extern dCapIcon_c *gCapIconListHeads[3];
}

#endif
