#include "base_types.h"
#include "nitro/mb/mb_api.h"
#include "nitro/wm/wm_types.h"
#include "nitro/wm/wm_internal_views.h"
#include "nitro/mi/mi_memory_ops.h"

#define MB_GAME_INFO_LEN_NO_USER 0x10

void MB_ReadMultiBootParentBssDesc(
        WMBssDesc* desc, u16 parent_max_size, u16 child_max_size, int ks_flag, int cs_flag
)
{
    const MBParentBssDesc* parent_info = MB_GetMultiBootParentBssDesc();
    int flag_bits;
    MI_CpuCopy8(parent_info, desc, sizeof(MBParentBssDesc));
    desc->gameInfoLength = MB_GAME_INFO_LEN_NO_USER;
    desc->gameInfo.ggid[0] = desc->ssid[0];
    desc->gameInfo.ggid[1] = desc->ssid[1];
    desc->gameInfo.tgid = desc->ssid[2];
    desc->gameInfo.userGameInfoLength = 0;
    flag_bits = (ks_flag ? WM_ATTR_FLAG_KS : 0) | (cs_flag ? WM_ATTR_FLAG_CS : 0);
    desc->gameInfo.parentMaxSize = parent_max_size;
    desc->gameInfo.childMaxSize = child_max_size;
    flag_bits |= WM_ATTR_FLAG_ENTRY;
    desc->gameInfo.attribute = (u8)flag_bits;
}
