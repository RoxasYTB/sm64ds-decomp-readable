#include "nitro/hw/registers.h"

void MI_SetWramBank(int cnt) {
    REG_WRAMCNT = cnt;
}
