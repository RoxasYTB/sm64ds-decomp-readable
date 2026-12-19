#include "base_types.h"
#include "nitro/mb/mb_api.h"
#include "nitro/wm/wm_types.h"
#include "nitro/wm/wm_internal_views.h"
#include "nitro/mi/mi_memory_ops.h"

#define MB_GAME_INFO_LEN_NO_USER 0x10

void MB_ReadMultiBootParentBssDesc(WMBssDesc *p_desc, u16 parent_max_size, u16 child_max_size,
                                   int ks_flag, int cs_flag) {
    const MBParentBssDesc *parentInfo = MB_GetMultiBootParentBssDesc();
    int flags;
    MI_CpuCopy8(parentInfo, p_desc, sizeof(MBParentBssDesc));
    p_desc->gameInfoLength = MB_GAME_INFO_LEN_NO_USER;
    p_desc->gameInfo.ggid[0] = p_desc->ssid[0];
    p_desc->gameInfo.ggid[1] = p_desc->ssid[1];
    p_desc->gameInfo.tgid = p_desc->ssid[2];
    p_desc->gameInfo.userGameInfoLength = 0;
    flags = (ks_flag ? WM_ATTR_FLAG_KS : 0) | (cs_flag ? WM_ATTR_FLAG_CS : 0);
    p_desc->gameInfo.parentMaxSize = parent_max_size;
    p_desc->gameInfo.childMaxSize = child_max_size;
    flags |= WM_ATTR_FLAG_ENTRY;
    p_desc->gameInfo.attribute = (u8)flags;
}
