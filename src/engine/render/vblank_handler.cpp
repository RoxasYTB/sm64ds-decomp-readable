#include "base_types.h"
#include "nitro/os/os_interrupts.h"
#include "nitro/os/os_irq_check.h"
#include "nitro/os/os_threads.h"

extern "C" {
extern int g_v_blanks_this_frame;
extern int g_frame_step;
extern u8 g_waiting_for_frame;
extern u16 g_frame_thread_queue;
extern u16 g_v_blank_thread_queue;
extern void run_graph_callback3(void);
extern u8 g_v_blank_handler_installed;
}
extern void commit_display_state(void);

namespace InterruptState {
void v_blank_handler(void)
{
    u16* waiter;
    g_v_blanks_this_frame = g_v_blanks_this_frame + 1;
    if ((g_v_blanks_this_frame >= g_frame_step) && (g_waiting_for_frame != 0)) {
        OS_WakeupThread(&g_frame_thread_queue);
        g_v_blanks_this_frame = 0;
        commit_display_state();
    }
    waiter = &g_v_blank_thread_queue;
    OS_WakeupThread(waiter);
    OS_SetIrqCheckFlag(OS_IE_V_BLANK);
    run_graph_callback3();
}
}

void install_v_blank_handler(void)
{
    g_v_blank_thread_queue = 0;
    g_frame_thread_queue = 0;
    OS_SetIrqFunction(OS_IE_V_BLANK, InterruptState::v_blank_handler);
    g_v_blank_handler_installed = 1;
}

extern "C" void wait_for_v_blank(void)
{
    OS_SleepThread(&g_v_blank_thread_queue);
}

extern "C" void wait_for_next_frame(void)
{
    OS_SleepThread(&g_frame_thread_queue);
}
