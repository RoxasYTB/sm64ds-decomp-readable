#include "base_types.h"
#include "engine/heap/heap_core.h"
#include "nitro/os/os_cpu_mode.h"
#include "nitro/os/os_interrupts.h"
#include "nitro/fx/fx_types.h"
#include "nitro/gx/gx_display.h"
#include "game/scene/scene_base.h"
#include "engine/watchdog/hang_detector.h"
#include "nitro/gx/gx_3d_immediate_light.h"
#include "nitro/hw/io_registers.h"
#include "nitro/mb/mb_api.h"
#include "nitro/pxi/pxi_setup.h"

#define GAME_HEAP_SIZE 0x3b000

static inline int OS_EnableIrq(void)
{
    u16 prep = REG_IME;
    REG_IME = 1;
    return prep;
}

extern "C" void OS_InitTick_Veneer(void);
extern "C" u64 tick_get_microseconds(void);
extern "C" {
extern void pxi_boot_stub(void);
}

extern void clear_save_block(void);
extern void install_v_blank_handler(void);
extern "C" {
extern void init_touch_panel(void);
}

extern void touch_boot_stub(void);
extern void start_link(void);
extern void init_save_card(int backup_type, unsigned char* magic);
extern "C" {
extern void init_file_system(void);
}

extern void load_build_time_string(void);
extern void init_display_engines(void);
extern void init_sound(void);
extern "C" {
extern void reset_global_timers(void);
extern void debug_font_boot_stub(void);
extern void init_backlight_and_random(void);
extern void install_scene_overlay_hooks(void);
}

char s_save_magic[12] = "ds mario";
extern char g_actor_spawn_table[];
extern void* g_actor_info_table;
struct DebugSettings {
    char pad[0x44];
    u32 unread_44;
};
extern struct DebugSettings g_debug_settings;

void init_game(void)
{
    int is_child = MB_IsMultiBootChild();
    OS_InitTick_Veneer();
    tick_get_microseconds();
    FX_Init();
    GX_Init();
    PXI_Init();
    pxi_boot_stub();
    clear_save_block();
    install_v_blank_handler();
    OS_EnableIrqMask(OS_IE_V_BLANK);
    OS_EnableIrq();
    OS_EnableInterrupts();
    GX_VBlankIntr(1);
    init_touch_panel();
    touch_boot_stub();
    if (!is_child)
        start_link();
    init_save_card(0xd01, (unsigned char*)s_save_magic);
    if (!is_child)
        init_file_system();
    if (is_child)
        OS_DisableIrqMask(OS_IE_CARD_IREQ);
    if (!is_child)
        load_build_time_string();
    watchdog_reset_base(&g_watchdog);
    mHeap::Heap_t::initialize_game_heap(GAME_HEAP_SIZE, 0);
    watchdog_reset_base(&g_watchdog);
    init_display_engines();
    if (!is_child)
        init_sound();
    reset_global_timers();
    g_actor_info_table = g_actor_spawn_table;
    debug_font_boot_stub();
    dScene_c::prepare_to_spawn_boot();
    init_backlight_and_random();
    g_debug_settings.unread_44 = 0x100;
    G3_LightVector(GX_LIGHTID_0, 0, -FX16_CONST(0.707), -FX16_CONST(0.707));
    G3_LightColor(GX_LIGHTID_0, GX_RGB(31, 31, 31));
    REG_DIF_AMB = GX_RGB(31, 31, 31);
    REG_SPE_EMI = 0;
    install_scene_overlay_hooks();
}
