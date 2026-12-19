#include "base_types.h"
#include "engine/heap/heap_core.h"
#include "engine/heap/memory_api.h"
#include "nitro/os/os_startup.h"

extern "C" {
extern void put_startup_newlines(void);
extern void register_card_pulled_out_callback(void);

void NitroStartUp(void)
{
    OS_Init();
    put_startup_newlines();
    register_card_pulled_out_callback();
    mHeap::Heap_t::initialize_root_heap();
    Memory::root_heap_ptr->set_node_id(1);
}
}
