#include "game/framework/process_base.h"
#include "nitro/hw/io_registers.h"

extern "C" { }
extern void run_crash_screen_frame(void);

static inline int OS_DisableIrq(void)
{
    u16 prep = REG_IME;
    REG_IME = 0;
    return prep;
}

#include "boot/fatal_halt.h"

void FatalHaltLoop::spin_on_crash_screen()
{
    (void)OS_DisableIrq();
    for (;;)
        run_crash_screen_frame();
}

void dBase_c::after_init_resources(u32 vf_success)
{
    if (vf_success == 1)
        mark_for_destruction();
    fBase_c::after_init_resources(vf_success);
}

fBase_c* dBase_c::spawn(u32 actor_id_value, fBase_c* parent, int a, int b)
{
    return create_child(actor_id_value, parent, a, b);
}

int spawn_root(int a, int b, int c)
{
    return fBase_c::create_root(a, b, c);
}
