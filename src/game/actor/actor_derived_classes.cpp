#include "game/framework/process_base.h"
#include "nitro/hw/io_registers.h"

extern "C" {
}
extern void RunCrashScreenFrame(void);

static inline int OS_DisableIrq(void) {
    u16 prep = REG_IME;
    REG_IME = 0;
    return prep;
}

#include "boot/fatal_halt.h"

void FatalSpin::SpinOnCrashScreen() {
    (void)OS_DisableIrq();
    for (;;)
        RunCrashScreenFrame();
}

void dBase_c::AfterInitResources(u32 vfSuccess)
{
    if (vfSuccess == 1)
        MarkForDestruction();
    fBase_c::AfterInitResources(vfSuccess);
}

fBase_c *dBase_c::Spawn(u32 actorID, fBase_c *parent, int a, int b) {
    return createChild(actorID, parent, a, b);
}

int SpawnRoot(int a, int b, int c) {
    return fBase_c::createRoot(a, b, c);
}
