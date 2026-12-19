#include "base_types.h"
#include "engine/render/sprite_oam.h"
#include "engine/render/graphics_callback.h"
#include "nitro/gx/gx_display.h"
#include "nitro/gx/gx_vram_banks.h"
#include "nitro/gx/gx_vram_load.h"
#include "nitro/gx/gx_background_control.h"
#include "nitro/gx/gx_2d.h"
#include "nitro/gx/gx_3d_engine.h"
#include "nitro/gx/gx_3d_immediate_commands.h"
#include "nitro/hw/io_registers.h"
#include "nitro/hw/memory_map.h"
#include "nitro/mi/mi_memory_ops.h"

#define DISPCNT_BG0_3D 8
#define OAM_HIDDEN_ENTRY 0xc0

extern "C" void sound_set_output_effect(int mode);
extern "C" void display_power_on_stub(void);
extern "C" void frame_start_hook_stub(void);
extern "C" void display_init_hook_stub(void);
extern void reset_matrix_stacks(void);
extern void initialise3_d_graphics_and_view(void);
extern void advance_transition_fader(void);
extern void advance_active_scene_fader(void);
extern void advance_soft_reset_fader(void);
extern "C" int are3_d_engines_powered(void);

class dFdBrightness_c;

u8 g3_d_engines_powered = 1;

u8 g_sub_screen_layers;
u8 g_sub_screen_windows;
u8 g_main_screen_layers;
u8 g_main_screen_windows;
u8 g3_d_swap_pending;
short g_bg0_h_offset;
short g_bg0_v_offset;
short g_sub_bg2_v_offset;
short g_sub_bg3_h_offset;
short g_bg2_v_offset;
short g_sub_bg2_h_offset;
short g_sub_bg1_v_offset;
short g_sub_bg1_h_offset;
short g_sub_bg3_v_offset;
short g_bg3_h_offset;
short g_bg3_v_offset;
short g_sub_bg0_h_offset;
short g_sub_bg0_v_offset;
short g_bg2_h_offset;
short g_bg1_v_offset;
short g_bg1_h_offset;
dGraph_c::callback_c* g_graph_callback;
dFdBrightness_c* g_active_scene_fader;
dFdBrightness_c* g_transition_fader;
union SoundModeStorage {
    u8 byte;
    u32 word;
};
union SoundModeStorage g_sound_mode;

extern "C" int get_sound_mode(void)
{
    return g_sound_mode.byte;
}

extern "C" void set_sound_mode(int mode)
{
    g_sound_mode.byte = mode;
    switch (mode) {
        case 0:
            sound_set_output_effect(1);
            break;
        case 1:
            sound_set_output_effect(2);
            break;
        default:
            sound_set_output_effect(0);
            break;
    }
}

void init_display_engines(void)
{
    volatile int b;
    volatile int a;
    volatile int c;
    display_power_on_stub();
    GX_SetPower(GX_POWER_ALL);
    GX_VBlankIntr(1);
    GX_SetBankForLCDC(GX_VRAM_LCDC_ALL);
    a = 0;
    MI_CpuFillFast((void*)HW_LCDC_VRAM, a, HW_LCDC_VRAM_SIZE);
    GX_DisableBankForLCDC();
    b = OAM_HIDDEN_ENTRY;
    MI_CpuFillFast((void*)HW_OAM, b, HW_OAM_SIZE);
    c = 0;
    MI_CpuFillFast((void*)HW_PLTT, c, HW_PLTT_SIZE);
    g_graph_callback = 0;
    g_active_scene_fader = 0;
    g_transition_fader = 0;
    initialise3_d_graphics_and_view();
    display_init_hook_stub();
}

void run_graph_callback1(void)
{
    dGraph_c::callback_c* callback = g_graph_callback;
    if (!callback)
        return;
    callback->graph_callback1();
}

void BeginFrame(void)
{
    dGraph_c::callback_c* callback = g_graph_callback;
    if (callback != 0) {
        if (callback->graph_callback0() == 0) {
            advance_soft_reset_fader();
            advance_active_scene_fader();
            return;
        }
    }
    g_oam::reset();
    if (are3_d_engines_powered() != 0) {
        reset_matrix_stacks();
    }
    frame_start_hook_stub();
    advance_soft_reset_fader();
    advance_active_scene_fader();
    advance_transition_fader();
}

void commit_display_state(void)
{
    dGraph_c::callback_c* callback = g_graph_callback;
    if (callback != 0) {
        if (callback->graph_callback2() == 0)
            return;
    }
    g_oam::Flush();
    g_oam::load();
    GX_SetVisiblePlane(g_main_screen_layers);
    GXS_SetVisiblePlane(g_sub_screen_layers);
    if (!(REG_DISPCNT & DISPCNT_BG0_3D)) {
        G2_SetBG0Offset(g_bg0_h_offset, g_bg0_v_offset);
    } else {
        G3X_SetHOffset(g_bg0_h_offset);
    }
    G2_SetBG1Offset(g_bg1_h_offset, g_bg1_v_offset);
    G2_SetBG2Offset(g_bg2_h_offset, g_bg2_v_offset);
    G2_SetBG3Offset(g_bg3_h_offset, g_bg3_v_offset);
    REG_DISPCNT_SUB;
    G2S_SetBG0Offset(g_sub_bg0_h_offset, g_sub_bg0_v_offset);
    G2S_SetBG1Offset(g_sub_bg1_h_offset, g_sub_bg1_v_offset);
    G2S_SetBG2Offset(g_sub_bg2_h_offset, g_sub_bg2_v_offset);
    G2S_SetBG3Offset(g_sub_bg3_h_offset, g_sub_bg3_v_offset);
}

extern "C" void run_graph_callback3(void)
{
    dGraph_c::callback_c* o = g_graph_callback;
    if (o)
        o->graph_callback3();
    g3_d_swap_pending = 0;
}

extern "C" void swap_buffers3_d(void)
{
    if (are3_d_engines_powered() == 0)
        return;
    G3_SwapBuffers(GX_SORTMODE_MANUAL, GX_BUFFERMODE_W);
    g3_d_swap_pending = 1;
}

extern "C" void enable3_d_engines(void)
{
    swap_buffers3_d();
    REG_POWCNT1 |= 8;
    REG_POWCNT1 |= 4;
    g3_d_engines_powered = 1;
}

extern "C" void disable3_d_engines(void)
{
    swap_buffers3_d();
    REG_POWCNT1 &= ~8;
    REG_POWCNT1 &= ~4;
    g3_d_engines_powered = 0;
}

extern "C" int are3_d_engines_powered(void)
{
    return g3_d_engines_powered;
}

extern "C" void set_bg0_offset(int a, int b)
{
    g_bg0_h_offset = a;
    g_bg0_v_offset = b;
}

extern "C" void set_bg1_offset(int a, int b)
{
    g_bg1_h_offset = a;
    g_bg1_v_offset = b;
}

extern "C" void set_bg2_offset(int a, int b)
{
    g_bg2_h_offset = a;
    g_bg2_v_offset = b;
}

extern "C" void set_bg3_offset(int a, int b)
{
    g_bg3_h_offset = a;
    g_bg3_v_offset = b;
}

extern "C" void set_sub_bg0_offset(int a, int b)
{
    g_sub_bg0_h_offset = a;
    g_sub_bg0_v_offset = b;
}

extern "C" void set_sub_bg1_offset(int a, int b)
{
    g_sub_bg1_h_offset = a;
    g_sub_bg1_v_offset = b;
}

extern "C" void set_sub_bg2_offset(int a, int b)
{
    g_sub_bg2_h_offset = a;
    g_sub_bg2_v_offset = b;
}

extern "C" void set_sub_bg3_offset(int a, int b)
{
    g_sub_bg3_h_offset = a;
    g_sub_bg3_v_offset = b;
}
