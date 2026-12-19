#include "game/scene/scene_base.h"
#include "game/actor/profile_ids.h"
#include "game/stage/stage_scene.h"
#include "engine/display/fader_color.h"
#include "nitro/gx/gx_display.h"
#include "nitro/gx/gx_vram_banks.h"
#include "nitro/gx/gx_2d.h"
#include "nitro/gx/gx_3d_engine.h"
#include "engine/render/graphics_state.h"
#include "nitro/hw/io_registers.h"
#include "nitro/gx/gx_3d_immediate_light.h"
#include "nitro/gx/gx_background_control.h"

#include "engine/math/matrix_2d.h"

namespace Gfx {
void disable_all_banks();
}

extern "C" {
extern Mat2x2 s_identity_matrix2_x2;

extern void initialise3_d_graphics(int arg);

fBase_c* g_current_scene;

extern dFader_c* g_soft_reset_fader;

struct SndRegTable;
extern SndRegTable g_sound_registry;

extern u8 g_scene_alive;

extern u8 g_soft_reset_pending;

dFdBrightness_c* g_scene_fader;

extern u16 g_next_scene_id;
#define NO_SCENE_PENDING PROFILE_COUNT
#define SCENE_FADE_FRAMES      30
#define SOFT_RESET_FADE_FRAMES 16

extern void clear_soft_reset(void);

u32 g_next_scene_param;

extern int link_is_host(void);

extern dFdBrightness_c* g_active_scene_fader;
}
extern void reset_music_volumes(void);
extern void snd_reg_table_unlink_all(void* object);
extern int spawn_root(s32 scene_id, s32 param, int a);

dFdColor_c g_scene_color_fader;
dFdBrightness_c g_soft_reset_brightness_fader;

void dScene_c::reset_hardware_registers()
{
    Mat2x2 m = s_identity_matrix2_x2;

    GX_SetDispSelect(GX_DISP_SELECT_MAIN_SUB);
    GX_SetPower(GX_POWER_ALL);
    REG_POWCNT1 |= 1;

    Gfx::disable_all_banks();
    GX_HBlankIntr(0);
    GX_VBlankIntr(1);
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BG0_AS_2D);

    GX_SetVisiblePlane(0);
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GX_SetBGScrOffset(0);
    GX_SetBGCharOffset(0);
    GX_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_2D);
    GX_SetOBJVRamModeBmp(GX_OBJVRAMMODE_BMP_2D_W128);
    GX_HBlankOBJProc(0);
    REG_DISPCAPCNT = 0x80000000;

    G2_SetBG0Control(
            GX_BG_SCRSIZE_TEXT_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE_0x0000,
            GX_BG_CHARBASE_0x00000,
            GX_BG_EXTPLTT_01
    );
    G2_SetBG1Control(
            GX_BG_SCRSIZE_TEXT_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE_0x0000,
            GX_BG_CHARBASE_0x00000,
            GX_BG_EXTPLTT_01
    );
    G2_SetBG2ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x0000, GX_BG_CHARBASE_0x00000
    );
    G2_SetBG3ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x0000, GX_BG_CHARBASE_0x00000
    );
    G2_BG0Mosaic(0);
    G2_BG1Mosaic(0);
    G2_BG2Mosaic(0);
    G2_BG3Mosaic(0);
    G2_SetBG0Priority(0);
    G2_SetBG1Priority(0);
    G2_SetBG2Priority(0);
    G2_SetBG3Priority(0);

    G2_SetBG0Offset(0, 0);
    G2_SetBG1Offset(0, 0);
    G2_SetBG2Offset(0, 0);
    G2_SetBG3Offset(0, 0);

    G2_SetBG2Affine(&m, 0, 0, 0, 0);
    G2_SetBG3Affine(&m, 0, 0, 0, 0);

    G2_SetWnd0InsidePlane(GX_WND_PLANEMASK_NONE, 0);
    G2_SetWnd1InsidePlane(GX_WND_PLANEMASK_NONE, 0);
    G2_SetWndOutsidePlane(GX_WND_PLANEMASK_NONE, 0);
    G2_SetWndOBJInsidePlane(GX_WND_PLANEMASK_NONE, 0);

    G2_SetWnd0Position(0, 0, 0, 0);
    G2_SetWnd1Position(0, 0, 0, 0);
    REG_MOSAIC_BG = 0;
    REG_MOSAIC_OBJ = 0;

    GX_SetMasterBrightness(0);
    GXS_SetGraphicsMode(GX_BGMODE_0);

    GXS_SetVisiblePlane(0);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_2D);
    GXS_SetOBJVRamModeBmp(GX_OBJVRAMMODE_BMP_2D_W128);
    GXS_HBlankOBJProc(0);

    G2S_SetBG0Control(
            GX_BG_SCRSIZE_TEXT_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE_0x0000,
            GX_BG_CHARBASE_0x00000,
            GX_BG_EXTPLTT_01
    );
    G2S_SetBG1Control(
            GX_BG_SCRSIZE_TEXT_256x256,
            GX_BG_COLORMODE_16,
            GX_BG_SCRBASE_0x0000,
            GX_BG_CHARBASE_0x00000,
            GX_BG_EXTPLTT_01
    );
    G2S_SetBG2ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x0000, GX_BG_CHARBASE_0x00000
    );
    G2S_SetBG3ControlText(
            GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0x0000, GX_BG_CHARBASE_0x00000
    );
    G2S_BG0Mosaic(0);
    G2S_BG1Mosaic(0);
    G2S_BG2Mosaic(0);
    G2S_BG3Mosaic(0);
    G2S_SetBG0Priority(0);
    G2S_SetBG1Priority(0);
    G2S_SetBG2Priority(0);
    G2S_SetBG3Priority(0);

    G2S_SetBG0Offset(0, 0);
    G2S_SetBG1Offset(0, 0);
    G2S_SetBG2Offset(0, 0);
    G2S_SetBG3Offset(0, 0);

    G2S_SetBG2Affine(&m, 0, 0, 0, 0);
    G2S_SetBG3Affine(&m, 0, 0, 0, 0);

    G2S_SetWnd0InsidePlane(GX_WND_PLANEMASK_NONE, 0);
    G2S_SetWnd1InsidePlane(GX_WND_PLANEMASK_NONE, 0);
    G2S_SetWndOutsidePlane(GX_WND_PLANEMASK_NONE, 0);
    G2S_SetWndOBJInsidePlane(GX_WND_PLANEMASK_NONE, 0);

    G2S_SetWnd0Position(0, 0, 0, 0);
    G2S_SetWnd1Position(0, 0, 0, 0);
    REG_DB_MOSAIC_BG = 0;
    REG_DB_MOSAIC_OBJ = 0;

    GXS_SetMasterBrightness(0);
}

namespace Gfx {
void disable_all_banks()
{
    GX_DisableBankForLCDC();
    GX_DisableBankForBG();
    GX_DisableBankForOBJ();
    GX_DisableBankForARM7();
    GX_DisableBankForTex();
    GX_DisableBankForTexPltt();
    GX_DisableBankForClearImage();
    GX_DisableBankForBGExtPltt();
    GX_DisableBankForOBJExtPltt();
    GX_DisableBankForSubBG();
    GX_DisableBankForSubOBJ();
    GX_DisableBankForSubBGExtPltt();
    GX_DisableBankForSubOBJExtPltt();
}
}

void dScStage_c::set_vram_banks()
{
    Gfx::disable_all_banks();
    GX_SetBankForTex(GX_VRAM_TEX_01_AB);
    GX_SetBankForTexPltt(GX_VRAM_TEXPLTT_01234_EF);
    GX_SetBankForBG(GX_VRAM_BG_128_D);
    GX_SetBankForOBJ(GX_VRAM_OBJ_16_G);
    GX_SetBankForSubBG(GX_VRAM_SUB_BG_128_C);
    GX_SetBankForSubBGExtPltt(GX_VRAM_SUB_BGEXTPLTT_0123_H);
    GX_SetBankForSubOBJ(GX_VRAM_SUB_OBJ_16_I);
}

void dScene_c::initialise3_d_graphics()
{
    reset_hardware_registers();
    G3X_Init();
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BG0_AS_3D);
    G3_LightVector(GX_LIGHTID_0, 0, -FX16_CONST(0.707), -FX16_CONST(0.707));
    G3_LightColor(GX_LIGHTID_0, GX_RGB(31, 31, 31));
    REG_DIF_AMB = GX_RGB(31, 31, 31);
    REG_SPE_EMI = 0;
    ::initialise3_d_graphics(0);
}

bool dScene_c::reset_faders_and_sound()
{
    g_current_scene = this;
    if (!fBase_c::before_init_resources())
        return 0;
    set_faders(&g_scene_color_fader);
    g_soft_reset_fader = 0;
    reset_music_volumes();
    return 1;
}

bool dScene_c::before_init_resources()
{
    if (!reset_faders_and_sound())
        return false;
    initialise3_d_graphics();
    return true;
}

void dScene_c::after_init_resources(u32 vf_success)
{
    dBase_c::after_init_resources(vf_success);
}

int dScene_c::before_cleanup_resources()
{
    if (!fBase_c::before_cleanup_resources())
        return 0;
    snd_reg_table_unlink_all(&g_sound_registry);
    return 1;
}

void dScene_c::after_cleanup_resources(u32 vf_success)
{
    if (vf_success == FBASE_PROCESS_SUCCESS)
        g_scene_alive = 0;
    fBase_c::after_cleanup_resources(vf_success);
}

static inline int is_actor_id(fBase_c* base, int id)
{
    return base->actor_id_value == id;
}

int dScene_c::before_behavior()
{
    if (!fBase_c::before_behavior())
        return 0;

    if (g_soft_reset_pending != 0) {
        if (is_actor_id(g_current_scene, PROFILE_BOOT)) {
            clear_soft_reset();
        } else {
            if (g_soft_reset_fader == 0) {
                g_soft_reset_brightness_fader.curr_interp = 0;
                g_soft_reset_brightness_fader.dFdBrightness_c::set_forward_time(SOFT_RESET_FADE_FRAMES, 0);
                g_soft_reset_fader = &g_soft_reset_brightness_fader;
            } else if (g_soft_reset_brightness_fader.dFdBrightness_c::is_at_end()) {
                start_scene_fade(PROFILE_DSMT, 0, FADE_COLOR_BLACK);
                g_scene_color_fader.set_forward_time(0, 0);
                mark_for_destruction();
            }
            return 0;
        }
    }

    if (g_next_scene_id != NO_SCENE_PENDING) {
        if (g_scene_fader->is_at_start() != 0) {
            g_scene_fader->set_forward_time(SCENE_FADE_FRAMES, 0);
        } else if (g_scene_fader->is_at_end() != 0) {
            mark_for_destruction();
        }
        return 1;
    }

    if ((pause_flags & FBASE_PAUSE_CHILDREN) != 0) {
        if (check_child_process_create_state() == 0) {
            pause_flags &= ~FBASE_PAUSE_CHILDREN;
            pause_flags &= ~FBASE_HIDE_CHILDREN;
        }
        return 0;
    } else {
        if (g_scene_fader->is_at_end() != 0) {
            g_scene_fader->set_backward_time(SCENE_FADE_FRAMES, 0);
        }
        return 1;
    }
}

void dScene_c::after_behavior(u32 vf_success)
{
    fBase_c::after_behavior(vf_success);
}

int dScene_c::before_render()
{
    return fBase_c::before_render() != 0;
}

void dScene_c::after_render(u32 vf_success)
{
    fBase_c::after_render(vf_success);
}

int dScene_c::set_scene_to_spawn(u32 scene_id, u32 param)
{
    if (scene_id != g_next_scene_id) {
        g_next_scene_id = scene_id;
        g_next_scene_param = param;
        return 1;
    }
    return 0;
}

void dScene_c::start_scene_fade(u32 scene_id, u32 param, u16 fade_color)
{
    if (set_scene_to_spawn(scene_id, param))
        g_scene_color_fader.color = fade_color;
}

void dScene_c::prepare_to_spawn_boot()
{
    if (link_is_host())
        g_next_scene_id = PROFILE_BOOT;
    else
        g_next_scene_id = PROFILE_MULTIBOOT;
    g_scene_alive = 0;
}

int dScene_c::spawn_if_necessary()
{
    u16 scene_id;
    if (g_scene_alive != 0 || (scene_id = g_next_scene_id) == NO_SCENE_PENDING)
        return 0;
    {
        int spawned = spawn_root(scene_id, g_next_scene_param, 1);
        if (spawned == 0)
            return 0;
        g_next_scene_id = NO_SCENE_PENDING;
        g_scene_alive = 1;
        return spawned;
    }
}

void dScene_c::set_faders(dFdBrightness_c* fader)
{
    if (g_scene_fader) {
        if (g_scene_fader->is_at_start()) {
            fader->set_to_start();
        } else if (g_scene_fader->is_at_end()) {
            fader->set_to_end();
        }
    }
    g_scene_fader = fader;
    g_active_scene_fader = fader;
}

void dScene_c::set_and_stop_color_fader()
{
    set_faders(&g_scene_color_fader);
    g_scene_color_fader.speed = 0;
}
