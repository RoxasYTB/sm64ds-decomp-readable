#include "nitro/os/printf.h"

extern char sStartupNewlines[];

void PutStartupNewlines(void) {
    OS_PutString(sStartupNewlines);
}
