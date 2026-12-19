#include "nitro/os/os_formatted_print.h"
#include "boot/boot.h"

void put_startup_newlines(void)
{
    OS_PutString(s_startup_newlines);
}
