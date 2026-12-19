#include "nitro/os/os_formatted_print.h"
#include "boot/boot.h"

void PutStartupNewlines(void) {
    OS_PutString(sStartupNewlines);
}
