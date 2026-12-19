#ifndef CAPICONMGR_H
#define CAPICONMGR_H

#include "menu/hud/cap_status_icon.h"

#define CAPICON_NUM_CHARACTERS 3

#define CAPREQ_STATE_MASK       0x03
#define CAPREQ_STATE_UNSET      0x00
#define CAPREQ_STATE_ACTIVE     0x01
#define CAPREQ_STATE_SUPPRESSED 0x02
#define CAPREQ_FORCE_DISPATCH   0x08
#define CAPREQ_UNLOCKED         0x10
#define CAPREQ_KIND2_SEEN       0x20
#define CAPREQ_STAR_PICKED      0x40
#define CAPREQ_PICKED_COLLECTED 0x80
#define CAPREQ_UNLOCKED_OR_KIND2 (CAPREQ_UNLOCKED | CAPREQ_KIND2_SEEN)
#define CAPREQ_PICKED_BOTH      (CAPREQ_STAR_PICKED | CAPREQ_PICKED_COLLECTED)

#define CAPDISP_COMMITTED   0x01
#define CAPDISP_NOCAP_DONE  0x02
#define CAPDISP_DONE_MASK   (CAPDISP_COMMITTED | CAPDISP_NOCAP_DONE)
#define CAPDISP_COMMIT_SEEN 0x80

extern "C" {
extern u8 g_cap_icon_flash_timer;
extern u8 g_cap_icon_dispatch_locked;
extern u8 g_cap_icon_request_flags[3];
extern u8 g_cap_icon_dispatch_flags[3];
extern u8 g_cap_icon_counts[4];
extern dCapIcon_c* g_cap_icon_list_heads[3];
}

#endif
