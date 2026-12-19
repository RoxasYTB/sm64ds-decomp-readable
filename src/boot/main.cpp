#include "engine/heap/heap_core.h"
#include "engine/heap/memory_api.h"
#include "nitro/os/os_exceptions.h"
#include "nitro/os/os_threads.h"
#include "nitro/os/os_alarms.h"
#include "nitro/os/os_ticks.h"

#define HEAP_NODE_ID_INIT 2
#define HEAP_NODE_ID_MAIN 3

extern "C" void OS_SetUserExceptionHandler(OSExceptionHandler handler, void *arg);
extern void init_game(void);
extern void run_main_loop(void);
extern "C" {
extern void GameExceptionHandler(u32 context, void *arg);
}

void NitroMain(void) {
    OS_InitTick();
    OS_InitAlarm();
    OS_SetUserExceptionHandler(GameExceptionHandler, &OSi_LauncherThread);
    Memory::root_heap_ptr->set_node_id(HEAP_NODE_ID_INIT);
    init_game();
    Memory::root_heap_ptr->set_node_id(HEAP_NODE_ID_MAIN);
    run_main_loop();
}
