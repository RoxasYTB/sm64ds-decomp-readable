enum DSMgSingle3DBaseAssetId {
    ASSET_D_2D_MG_BG_CARD2_NCG_BIN = 0x0026,
    ASSET_D_2D_MG_BG_CARD2_NCL_BIN = 0x0027,
    ASSET_D_2D_MG_BG_CARD2_NSC_BIN = 0x0028
};

#include "minigame/single_screen_3d_base.h"
#include "base_types.h"
#include "game/game_decls.h"
#include "nitro/hw/io_registers.h"
#include "nitro/gx/gx_3d_immediate_light.h"
#include "nitro/gx/gx_display.h"
#include "nitro/gx/gx_vram_banks.h"
#include "nitro/gx/gx_vram_load.h"
#include "engine/render/graphics_state.h"
#include "nitro/gx/gx_background_control.h"
#include "nitro/gx/gx_2d.h"
#include "nitro/gx/gx_3d_engine.h"
#include "minigame/minigame_display_modes.h"
#include "minigame/minigame_banner_ids.h"

#define ASSET_D_2D_MG_COMMON_NCL_BIN 0x00c3
#define SINGLE3D_OBJ_CHAR_OFFSET 0x4000
#define SINGLE3D_OBJ_PLTT_BYTES  0x100u
#define SINGLE3D_VF_SUCCESS      2
#define SINGLE3D_BG_PLTT_OFFSET  0xa0
#define SINGLE3D_BG_PLTT_BYTES   0x160
#define SINGLE3D_SCREEN_BYTES    0x800

#include "nitro/os/os_cache_ops.h"

extern "C" {
void* load_file(int sound_file_id);
void decompress_lz16(void* src, void* dst);
void ov004_deallocate(void* ptr);
void mg_reset_bg_offsets(void);
void mg_disable_all_banks(void);
s32 get_game_language(void);

void* ov004_load_file(int sound_file_id);
void mg_reset_overlays(void);
void free_gfx_slots_by_id(int id);
extern u8 g_sub_screen_layers;
extern u8 g_main_screen_layers;
extern s32 g_global_timer;
extern int s_mg_top_screen_y_offset;
extern dScMgBase_c::graphCallback_c s_mg_graph_callback;
extern int s_single3_d_common_ncg_by_language[];
extern int g_frame_step;
extern dGraph_c::callback_c* g_graph_callback;
}

void dScMgSingle3DBase_c::init_engines()
{
    void* file_data;

    GXS_DispOn();
    s_mg_top_screen_y_offset = 0;
    mg_reset_bg_offsets();
    mg_disable_all_banks();
    g_main_screen_layers = DISPLAY_LAYER_OBJ;
    g_sub_screen_layers = DISPLAY_LAYER_OBJ;
    GX_SetBGCharOffset(0);
    GX_SetBGScrOffset(0);
    GX_SetBankForBG(GX_VRAM_BG_128_B);
    GX_SetBankForOBJ(GX_VRAM_OBJ_64_E);
    GX_SetBankForTex(GX_VRAM_TEX_0_A);
    GX_SetBankForTexPltt(GX_VRAM_TEXPLTT_0_F);
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BG0_AS_3D);
    GX_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_2D);
    GX_SetBankForSubBG(GX_VRAM_SUB_BG_128_C);
    GX_SetBankForSubOBJ(GX_VRAM_SUB_OBJ_128_D);
    file_data = ov004_load_file(s_single3_d_common_ncg_by_language[get_game_language()]);
    decompress_lz16(file_data, (u8*)G2_GetOBJCharPtr() + SINGLE3D_OBJ_CHAR_OFFSET);
    decompress_lz16(file_data, (u8*)G2S_GetOBJCharPtr() + SINGLE3D_OBJ_CHAR_OFFSET);
    ov004_deallocate(file_data);
    file_data = ov004_load_file(ASSET_D_2D_MG_COMMON_NCL_BIN);
    DC_FlushRange(file_data, SINGLE3D_OBJ_PLTT_BYTES);
    GX_LoadOBJPltt(file_data, SINGLE3D_OBJ_PLTT_BYTES, SINGLE3D_OBJ_PLTT_BYTES);
    GXS_LoadOBJPltt(file_data, SINGLE3D_OBJ_PLTT_BYTES, SINGLE3D_OBJ_PLTT_BYTES);
    ov004_deallocate(file_data);
    mg_reset_overlays();
    g_frame_step = 1;
    G3X_SetFog(false, 0, 2, 0x1000);
    initialise_vram_globals();
    free_gfx_slots_by_id(MG_BANNER_NONE);
    s_mg_graph_callback.m_scene = this;
    g_graph_callback = &s_mg_graph_callback;
    G3_LightColor(GX_LIGHTID_0, GX_RGB(31, 31, 31));
    G3_LightColor(GX_LIGHTID_1, GX_RGB(31, 31, 31));
}

void dScMgSingle3DBase_c::after_init_resources(u32 vf_success)
{
    dScMgBase_c::after_init_resources(vf_success);
    m_particle.initialise();
}

int dScMgSingle3DBase_c::before_behavior()
{
    if (dScMgBase_c::before_behavior() == 0)
        return 0;
    if (g_global_timer & 1)
        m_particle.refresh_frame();
    return 1;
}

int dScMgSingle3DBase_c::before_render()
{
    if (!dScMgBase_c::before_render())
        return 0;
    ParticleFx::render_all();
    return 1;
}

void dScMgSingle3DBase_c::after_cleanup_resources(u32 vf_success)
{
    if (vf_success == SINGLE3D_VF_SUCCESS) {
        G3_LightVector(GX_LIGHTID_0, 0, -FX16_CONST(0.707), -FX16_CONST(0.707));
        G3_LightColor(GX_LIGHTID_0, GX_RGB(31, 31, 31));
        clean_common_model_data_arr();
    }
    dScMgBase_c::after_cleanup_resources(vf_success);
}

int dScMgSingle3DBase_c::get_display_mode()
{
    return MG_DISPLAY_SINGLE3D;
}

void load_card2_sub_bg3(void*)
{
    void* file_data = load_file(ASSET_D_2D_MG_BG_CARD2_NCG_BIN);
    g_sub_screen_layers |= DISPLAY_LAYER_BG3;
    G2S_SetBG3ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x1000, GX_BG_CHARBASE_0x14000
    );
    decompress_lz16(file_data, G2S_GetBG3CharPtr());
    ov004_deallocate(file_data);
    file_data = load_file(ASSET_D_2D_MG_BG_CARD2_NCL_BIN);
    GXS_LoadBGPltt(file_data, SINGLE3D_BG_PLTT_OFFSET, SINGLE3D_BG_PLTT_BYTES);
    deallocate(file_data);
    file_data = load_file(ASSET_D_2D_MG_BG_CARD2_NSC_BIN);
    GXS_LoadBG3Scr(file_data, 0, SINGLE3D_SCREEN_BYTES);
    deallocate(file_data);
    G2S_BG3Mosaic(false);
    G2S_SetBG3Offset(0, 0);
    G2S_SetBG3Priority(1);
}
