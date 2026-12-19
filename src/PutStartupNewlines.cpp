#include "nitro/os/printf.h"
#include "system/boot.h"

void PutStartupNewlines(void) {
    OS_PutString(sStartupNewlines);
}
