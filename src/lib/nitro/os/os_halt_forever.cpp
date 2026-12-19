#include "base_types.h"
#include "nitro/os/os_cpu_mode.h"

extern "C" {
extern void GameExceptionHandler(u32 context, void *arg);

extern u8 gTerminateHandlerRan;

void OS_Terminate(void) {
    OS_DisableInterrupts();
    if (gTerminateHandlerRan == 0) {
        gTerminateHandlerRan = 1;
        GameExceptionHandler(0, 0);
    }
    for (;;) {
        OS_DisableInterrupts();
        OS_Halt();
    }
}
}
