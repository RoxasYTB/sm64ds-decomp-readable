#include "nitro/hw/io_registers.h"

void MI_SetWramBank(int cnt) {
    REG_WRAMCNT = cnt;
}
