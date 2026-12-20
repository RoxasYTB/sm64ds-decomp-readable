#include "minigame/dual_screen_3d_base.h"

#define D3D_OAM_ENTRIES          128
#define D3D_OAM_BYTES            0x400
#define D3D_SCREEN_W             256
#define D3D_SCREEN_H             192
#define D3D_CAPTURE_TILE_PX      64
#define D3D_CAPTURE_TILE_STEP    8
#define D3D_CAPTURE_OAM_FLAGS    0xc0000c00
#define D3D_CAPTURE_OAM_ATTR2    0xf000
#define D3D_SUB_OBJ_CHAR_OFFSET  0x2000
#define D3D_MAIN_OBJ_CHAR_OFFSET 0x4000
#define D3D_OBJ_PLTT_BYTES       0x100
#define D3D_LATE_LINE            0xb9
#define D3D_VF_SUCCESS           2
#define D3D_SOUND_X_BIAS         FX32_CONST(128)
#include "nitro/hw/io_registers.h"
#include "nitro/gx/gx_3d_immediate_light.h"
#include "game/game_decls.h"
#include "base_types.h"
#include "nitro/gx/gx_display.h"
#include "nitro/gx/gx_vram_banks.h"
#include "nitro/gx/gx_vram_load.h"
#include "engine/render/graphics_state.h"
#include "nitro/gx/gx_background_control.h"
#include "nitro/os/os_cache_ops.h"
#include "audio/sound_ids.h"
#include "minigame/minigame_display_modes.h"

#define ASSET_D_2D_MG_COMMON_NCL_BIN 0x00c3

#define ASSET_D_2D_MG_BG_OPTION_NSC_BIN 0x005b

typedef struct Oam {
    u32 attr01;
    u16 attr2;
    u16 aff;
} Oam;

extern "C" {
MinigameCamera* s_mg_cur_camera;
void* s_d3_d_sub_obj_palette;
MinigameCamera* s_mg_sub_camera;
MinigameCamera* s_mg_main_camera;
void* s_d3_d_language_file;
Oam s_d3_d_oam_shadow[128];
extern const unsigned char s_d3_d_sound_pan_offsets[8] = { 0x00, 0x40, 0x80, 0xc0, 0xc0, 0x00, 0x00, 0x00 };
extern char s_mg_menu_screen_english[];
extern char s_mg_menu_screen_spanish[];
extern char s_mg_menu_screen_french[];
extern char s_mg_menu_screen_german[];
extern char s_mg_menu_screen_italian[];
unsigned int s_d3_d_sub_screen_bg_by_language[5] = { (unsigned int)s_mg_menu_screen_english,
                                                     (unsigned int)s_mg_menu_screen_spanish,
                                                     (unsigned int)s_mg_menu_screen_french,
                                                     (unsigned int)s_mg_menu_screen_german,
                                                     (unsigned int)s_mg_menu_screen_italian };
unsigned int s_d3_d_common_ncg_by_language[5] = {
    194, 196, 191, 192, 193,
};
unsigned int s_d3_d_option_ncg_by_language[5] = {
    222, 223, 219, 220, 221,
};

extern unsigned char g_sub_screen_layers;
extern unsigned char g_main_screen_layers;
extern unsigned char g_oam_main_screen_only;
extern unsigned char g_wipe_main_screen_only;
extern dGraph_c::callback_c* g_graph_callback;
extern int g_global_timer;
extern int g_frame_step;
extern dScMgBase_c::graphCallback_c s_mg_graph_callback;

void* ov004_load_file(int id);
void mg_reset_overlays(void);
void mg_reset_bg_offsets(void);
void mg_disable_all_banks(void);
int get_game_language(void);
void decompress_lz16(void* src, void* dst);

u32 load_compressed_file_at(int fileID, void* target);
void ov004_deallocate(void* ptr);
}
int screen_x_to_pan(int a);
void play_bank2_with_track_params(int index, int flags, int volume, int pitch, int pan);
void play_sound_with_track_params(int seq_arc_no, int index, int flags, int volume, int pitch, int pan);
void d3_d_init_dual_screen(void);
void d3_d_clear_capture_table(void);
void d3_d_draw_sprite_table(void);
void d3_d_capture_to_sub(void);
void d3_d_capture_to_main(void);
void d3_d_release_sub_bg1(void* self);
int d3_d_pan_for_x(int a);

namespace ParticleFx {
void render_all();
}

void d3_d_capture_to_main(void)
{
    GX_SetDispSelect(GX_DISP_SELECT_MAIN_SUB);
    GX_ResetBankForSubOBJ();
    GX_SetBankForSubBG(GX_VRAM_SUB_BG_128_C);
    GX_SetBankForLCDC(GX_VRAM_LCDC_D);
    REG_DISPCAPCNT = 0x80330010;
    g_sub_screen_layers &= ~DISPLAY_LAYER_OBJ;
    g_sub_screen_layers |= DISPLAY_LAYER_BG2;
    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | (g_sub_screen_layers << 8);
    G2S_SetBG2ControlDCBmp(GX_BG_SCRSIZE_DCBMP_256x256, GX_BG_AREAOVER_XLU, GX_BG_BMPSCRBASE_0x08000);
    G2S_SetBG2Priority(0);
    G2S_BG2Mosaic(false);
}

void d3_d_capture_to_sub(void)
{
    GX_SetDispSelect(GX_DISP_SELECT_SUB_MAIN);
    GX_ResetBankForSubBG();
    GX_SetBankForSubOBJ(GX_VRAM_SUB_OBJ_128_D);
    GX_SetBankForLCDC(GX_VRAM_LCDC_C);
    REG_DISPCAPCNT = 0x80360010;
    GXS_SetGraphicsMode(GX_BGMODE_5);
    g_sub_screen_layers |= DISPLAY_LAYER_OBJ;
    g_sub_screen_layers &= ~DISPLAY_LAYER_BG2;
    REG_DISPCNT_SUB = (REG_DISPCNT_SUB & ~0x1f00) | (g_sub_screen_layers << 8);
}

void d3_d_draw_sprite_table(void)
{
    int entry;
    int x;
    int y;
    int sprite;
    int tile_y;
    int tile_x;
    u32 display_control;

    display_control = REG_DISPCNT_SUB;
    REG_DISPCNT_SUB = (display_control & 0xffbfff9f) | 0x20;

    sprite = 0;
    for (entry = 0; entry < D3D_OAM_ENTRIES; entry++) {
        s_d3_d_oam_shadow[entry].attr01 = 0;
        *(u32*)&s_d3_d_oam_shadow[(((long long)entry))].attr2 = 0;
    }

    y = 0;
    tile_y = 0;
    for (; y < D3D_SCREEN_H; y += D3D_CAPTURE_TILE_PX) {
        x = 0;
        tile_x = 0;
        for (; x < D3D_SCREEN_W; x += D3D_CAPTURE_TILE_PX) {
            s_d3_d_oam_shadow[sprite].attr01 = ((y & 0xff) | D3D_CAPTURE_OAM_FLAGS) | ((x & 0x1ff) << 16);
            s_d3_d_oam_shadow[sprite].attr2
                    = (((int)(((long long)tile_x)) + ((int)(((long long)tile_y)) << 5))
                       | D3D_CAPTURE_OAM_ATTR2);
            tile_x += D3D_CAPTURE_TILE_STEP;
            sprite++;
        }
        tile_y += D3D_CAPTURE_TILE_STEP;
    }

    DC_FlushRange(s_d3_d_oam_shadow, D3D_OAM_BYTES);
    GXS_LoadOAM(s_d3_d_oam_shadow, 0, D3D_OAM_BYTES);
}

void d3_d_clear_capture_table(void)
{
    GXS_LoadOAM(s_d3_d_oam_shadow, 0, D3D_OAM_BYTES);
}

void d3_d_init_dual_screen(void)
{
    GX_ResetBankForSubBG();
    GX_ResetBankForSubOBJ();
    GX_SetBankForSubOBJ(GX_VRAM_SUB_OBJ_128_D);
    GX_SetBankForSubBG(GX_VRAM_SUB_BG_128_C);
    REG_DISPCNT_SUB &= ~0x300010;
}

void dScMgD3DBase_c::init_sub_screen_bg()
{
    m_saved_sub_obj_bank = GX_GetBankForSubOBJ();
    GX_SetBankForSubOBJ(GX_VRAM_SUB_OBJ_16_I);
    load_compressed_file_at(s_d3_d_common_ncg_by_language[get_game_language()], G2S_GetOBJCharPtr());
    decompress_lz16(
            (void*)s_d3_d_sub_screen_bg_by_language[get_game_language()],
            (u8*)G2S_GetOBJCharPtr() + D3D_SUB_OBJ_CHAR_OFFSET
    );
    GX_SetBankForSubOBJ(m_saved_sub_obj_bank);
    m_sub_bg_bank = GX_GetBankForSubBG();
    GX_SetBankForSubBG(GX_VRAM_SUB_BG_32_H);
    G2S_SetBG1Control(
            GX_BG_SCRSIZE_TEXT_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE_0x4000,
            GX_BG_CHARBASE_0x00000,
            GX_BG_EXTPLTT_01
    );
    G2S_SetBG1Priority(0);
    G2S_BG1Mosaic(false);
    set_sub_bg1_offset(0, 0);
    g_sub_screen_layers &= ~DISPLAY_LAYER_BG1;
    {
        s32 language = get_game_language();
        load_compressed_file_at(s_d3_d_option_ncg_by_language[language], G2S_GetBG1CharPtr());
    }
    load_compressed_file_at(ASSET_D_2D_MG_BG_OPTION_NSC_BIN, G2S_GetBG1ScrPtr());
    GX_SetBankForSubBG(m_sub_bg_bank);
}

void dScMgD3DBase_c::init_engines()
{
    void* file;

    GXS_DispOn();
    g_main_screen_layers = DISPLAY_LAYER_OBJ;
    g_sub_screen_layers = DISPLAY_LAYER_OBJ;
    mg_reset_bg_offsets();
    mg_disable_all_banks();
    g_oam_main_screen_only = 1;
    Gfx::disable_all_banks();
    GX_SetBankForTex(GX_VRAM_TEX_0_A);
    GX_SetBankForTexPltt(GX_VRAM_TEXPLTT_0_G);
    REG_DISPCNT &= ~0x7000000u;
    REG_DISPCNT &= ~0x38000000u;
    GX_SetBankForBGExtPltt(GX_VRAM_BGEXTPLTT_NONE);
    GX_SetBankForOBJ(GX_VRAM_OBJ_64_E);
    GX_SetBankForBG(GX_VRAM_BG_128_B);
    file = ov004_load_file(s_d3_d_common_ncg_by_language[get_game_language()]);
    s_d3_d_language_file = file;
    decompress_lz16(file, (u8*)G2_GetOBJCharPtr() + D3D_MAIN_OBJ_CHAR_OFFSET);
    file = ov004_load_file(ASSET_D_2D_MG_COMMON_NCL_BIN);
    s_d3_d_sub_obj_palette = file;
    GX_LoadOBJPltt(file, D3D_OBJ_PLTT_BYTES, D3D_OBJ_PLTT_BYTES);
    GXS_LoadOBJPltt(s_d3_d_sub_obj_palette, D3D_OBJ_PLTT_BYTES, D3D_OBJ_PLTT_BYTES);
    initialise_vram_globals();
    mg_reset_overlays();
    d3_d_draw_sprite_table();
    g_frame_step = 1;
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BG0_AS_3D);
    GXS_SetGraphicsMode(GX_BGMODE_5);
    REG_DISPCNT &= 0xffcfffefu;
    s_mg_cur_camera = &m_cameras[0];
    s_mg_main_camera = &m_cameras[0];
    s_mg_sub_camera = &m_cameras[1];
    s_mg_graph_callback.m_scene = this;
    g_graph_callback = &s_mg_graph_callback;
}

void d3_d_release_sub_bg1(void*)
{
    g_oam_main_screen_only = 0;
}

bool dScMgD3DBase_c::before_init_resources()
{
    if (dScMgBase_c::before_init_resources() == 0)
        return 0;
    m_unused_tail_word = 0;
    return 1;
}

void dScMgD3DBase_c::after_init_resources(unsigned int vf_success)
{
    dScMgBase_c::after_init_resources(vf_success);
    m_particle.initialise();
}

int dScMgD3DBase_c::before_behavior()
{
    if (dScMgBase_c::before_behavior() == 0)
        return 0;
    if (g_global_timer & 1)
        m_particle.refresh_frame();
    return 1;
}

int dScMgD3DBase_c::before_render()
{
    if (dScMgBase_c::before_render() == 0) {
        return 0;
    }

    ParticleFx::render_all();
    return 1;
}

void dScMgD3DBase_c::after_render(unsigned int arg)
{
    int line = REG_VCOUNT;

    if (line > D3D_LATE_LINE && line <= D3D_SCREEN_H) {
        while ((int)REG_VCOUNT < D3D_SCREEN_H) {
        }
    }

    dScene_c::after_render(arg);
}

void dScMgD3DBase_c::after_cleanup_resources(unsigned int vf_success)
{
    if (vf_success == D3D_VF_SUCCESS) {
        clean_common_model_data_arr();
        G3_LightVector(GX_LIGHTID_0, 0, -FX16_CONST(0.707), -FX16_CONST(0.707));
        G3_LightColor(GX_LIGHTID_0, GX_RGB(31, 31, 31));
        G3_LightVector(GX_LIGHTID_1, 0, -FX16_CONST(0.707), -FX16_CONST(0.707));
        G3_LightColor(GX_LIGHTID_1, GX_RGB(31, 31, 31));
        d3_d_release_sub_bg1(this);
        ov004_deallocate(s_d3_d_language_file);
        ov004_deallocate(s_d3_d_sub_obj_palette);
    }
    g_wipe_main_screen_only = 0;
    dScMgBase_c::after_cleanup_resources(vf_success);
}

int dScMgD3DBase_c::on_graph_callback2()
{
    if (dScMgBase_c::on_graph_callback2() == 0)
        return 0;
    if (m_menu_open == 0) {
        if (g3_d_swap_pending == 0)
            return 0;
        if (m_draw_sub_screen == 0)
            m_draw_sub_screen = 1;
        else
            m_draw_sub_screen = 0;
        MinigameCamera* camera = &m_cameras[m_draw_sub_screen];
        s_mg_cur_camera = camera;
        camera_update_matrices(camera);
        if (m_draw_sub_screen == 1) {
            d3_d_capture_to_sub();
        } else {
            d3_d_capture_to_main();
            if (g_wipe_main_screen_only == 0) {
                REG_DISPCNT_SUB &= ~0xe000;
                g_wipe_main_screen_only = 1;
            }
        }
    }
    return 1;
}

int dScMgD3DBase_c::on_graph_callback3()
{
    return dScMgBase_c::on_graph_callback3() != 0;
}

int dScMgD3DBase_c::get_display_mode()
{
    return MG_DISPLAY_D3D;
}

void d3_d_play_se_at_x(int a, int b)
{
    play_bank2_at_screen_x(a, b + D3D_SOUND_X_BIAS);
}

void sound_play_bank1_panned(int character, int voice, int x)
{
    voice += s_d3_d_sound_pan_offsets[character];
    int pan = d3_d_pan_for_x(x);
    play_sound_with_track_params(NCS_SEQARC_VOICE, voice, 4, 0, 0, pan);
}

void d3_d_play_se_panned_loop(int sound_id, int x, int pitch)
{
    int pan = screen_x_to_pan(x + D3D_SOUND_X_BIAS);
    play_bank2_with_track_params(sound_id, 6, 0, pitch, pan);
}

int d3_d_pan_for_x(int a)
{
    return screen_x_to_pan(a + D3D_SOUND_X_BIAS);
}

void dScMgD3DBase_c::open_menu()
{
    dScMgBase_c::open_menu();
}

void dScMgD3DBase_c::close_menu()
{
    dScMgBase_c::close_menu();
}

void dScMgD3DBase_c::save_screen_for_menu()
{
    d3_d_init_dual_screen();
    GXS_LoadOBJPltt(s_d3_d_sub_obj_palette, D3D_OBJ_PLTT_BYTES, D3D_OBJ_PLTT_BYTES);
    g_oam_main_screen_only = 0;
    m_sub_bg_bank = GX_GetBankForSubBG();
    GX_SetBankForSubBG(GX_VRAM_SUB_BG_32_H);
    m_saved_sub_obj_bank = GX_GetBankForSubOBJ();
    GX_SetBankForSubOBJ(GX_VRAM_SUB_OBJ_16_I);
    dScMgBase_c::save_screen_for_menu();
}

void dScMgD3DBase_c::restore_screen_from_menu()
{
    GX_SetBankForSubBG(m_sub_bg_bank);
    GX_SetBankForSubOBJ(m_saved_sub_obj_bank);
    g_oam_main_screen_only = 1;
    d3_d_clear_capture_table();
    dScMgBase_c::restore_screen_from_menu();
    if (m_draw_sub_screen == 1) {
        d3_d_capture_to_sub();
    } else {
        d3_d_capture_to_main();
        if (g_wipe_main_screen_only == 0)
            g_wipe_main_screen_only = 1;
    }
}
